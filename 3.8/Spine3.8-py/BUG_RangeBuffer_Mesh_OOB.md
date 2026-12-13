# CustomSkeleton::RangeBuffer Mesh 循环越界读取 Bug 记录

状态：**已修复**（2026-08-29）
文件：`CustomSkeleton.cpp` → `CustomSkeleton::RangeBuffer()`（即 `getInitBuffer` 路径）
影响：离线批量渲染 Spine 时**间歇性访问冲突（0xC0000005）**，且可能随机崩在任意模型；
同时导致模型包围盒（minX/maxX/minY/maxY）计算错误。

> 2026-12-13：源码未改；本次按当前源码重新编译 `Spine380.pyd`（548,352 B），
> 并检查其余 7 个版本，未发现 `VboPtr[index * 9]` 与 `VboPtr += 9` 共存的同类写法。

---

## 1. 现象

- 批量渲染 1141 个 Spine 3.8 模型时，单进程处理约 25~150 个模型后随机崩溃；
- 崩溃栈指向 Python `getInitBuffer()` → C++ `RangeBuffer()`；
- 同一模型可能“这次崩、下次不崩”（与相邻堆内存布局有关）；
- 事件日志显示同一崩溃指令 RVA 反复出现（`Spine380.pyd + 0x5b673`）；
- 曾误判为“累积性内存泄漏/use-after-free”，实际是**确定性越界读 + 随机触发**。

---

## 2. 根因：指针前进与下标索引“双重偏移”

修复前 `RangeBuffer()` 的 Mesh 分支：

```cpp
case Mesh:
{
    MeshAttachment* ma = (MeshAttachment*)(data->attachmentPtr);
    size_t wvl = ma->getWorldVerticesLength();
    ma->computeWorldVertices(*((Slot*)(data->SlotPtr)), 0, wvl, VboPtr, 0, 9);
    float* uvs = ma->getUVs().buffer();
    unsigned short* tr_ibo = ma->getTriangles().buffer();
    size_t SizeOriginalIbo = ma->getTriangles().size();
    for (int index = 0; index < (wvl >> 1); index++)
    {
        if (VboPtr[index * 9] < gl_Array->minX)      // <== BUG
        {
            gl_Array->minX = VboPtr[index * 9];      // <== BUG
        }
        if (VboPtr[index * 9 + 1] < gl_Array->minY)  // <== BUG
        {
            gl_Array->minY = VboPtr[index * 9 + 1];  // <== BUG
        }
        if (VboPtr[index * 9] > gl_Array->maxX)      // <== BUG
        {
            gl_Array->maxX = VboPtr[index * 9];      // <== BUG
        }
        if (VboPtr[index * 9 + 1] > gl_Array->maxY)  // <== BUG
        {
            gl_Array->maxY = VboPtr[index * 9 + 1];  // <== BUG
        }
        VboPtr[2] = uvs[0];
        VboPtr[3] = uvs[1];
        VboPtr[4] = data->IndexTexture;
        VboPtr[5] = data->R;
        VboPtr[6] = data->G;
        VboPtr[7] = data->B;
        VboPtr[8] = data->A;

        VboPtr += 9;   // 每轮指针已前进 9 个 float
        uvs += 2;
    }
    ...
}
```

**问题**：`VboPtr` 每轮循环已 `+= 9` 前进，循环体内却又用 `VboPtr[index * 9]`
取当前顶点。第 `index` 轮实际读取偏移为：

```
实际偏移 = 指针已前进量 + 下标偏移 = index*9 + index*9 = index*18（float）
```

即读取位置是预期的 **2 倍**：

1. **min/max 边界取错**：包围盒取自顶点 `2*index` 而不是 `index`；
2. **越界读**：该 Mesh 分配了 `(wvl/2)*9` 个 float，而循环最大读到
   `((wvl/2)-1)*18+1` 个 float，对最后一个 Mesh 会超出整个 `gl_Array` 缓冲区
   约 2 倍顶点数。是否触发访问冲突取决于越界地址是否落在未映射页上，
   因此表现为“随机模型数后崩溃、同一模型时好时坏”。

> 对照：`Region` 分支使用 `VboPtr[index * 9]`（index 0..3）但**不**前进指针，
> 是正确写法；`OriginalBuffer()` 的 Mesh 循环用相对下标 `VboPtr[2..8]` 且前进指针，
> 也是正确的。只有 `RangeBuffer()` 的 Mesh 分支两者混用。

---

## 3. 修复

min/max 判断改为相对当前指针的 `VboPtr[0]` / `VboPtr[1]`：

```cpp
for (int index = 0; index < (wvl >> 1); index++)
{
    // VboPtr 每轮已 +9 前进，这里必须用相对偏移 VboPtr[0]/[1]
    if (VboPtr[0] < gl_Array->minX)
    {
        gl_Array->minX = VboPtr[0];
    }
    if (VboPtr[1] < gl_Array->minY)
    {
        gl_Array->minY = VboPtr[1];
    }
    if (VboPtr[0] > gl_Array->maxX)
    {
        gl_Array->maxX = VboPtr[0];
    }
    if (VboPtr[1] > gl_Array->maxY)
    {
        gl_Array->maxY = VboPtr[1];
    }
    VboPtr[2] = uvs[0];
    ...
    VboPtr += 9;
    uvs += 2;
}
```

配套修改：工程编译选项增加 `/utf-8`（源码含 UTF-8 中文注释，避免 MSVC 按系统
GBK 代码页解析时把注释末尾字节误当双字节前导符、吞掉换行导致语法错乱）。

---

## 4. 定位过程（参考）

1. **复现**：纯绑定循环（无 GL）在特定环境首模型即崩；批量渲染在随机模型数后崩。
2. **VEH 定位**（`AddVectoredExceptionHandler`，无需管理员）：
   - 崩溃指令 RVA：`Spine380.pyd + 0x5b673`；
   - 异常类型：读访问违规（fault_op=0）；
   - 读取地址：堆地址（越界读，非空指针）。
3. **反汇编**（capstone）确认该指令为：
   `movss xmm1, dword ptr [rdi + rax*4]`，位于“读 x/y → 比较 min/max → 写 uv/纹理/颜色 → 指针 +0x24(9 float) → index +9”的循环中。
4. **MAP 文件 + 符号**：定位到 `CustomSkeleton` 相关函数区间，结合源码人工核对，
   确认 `VboPtr[index * 9]` 与 `VboPtr += 9` 双偏移。
5. **排除项**：numpy 视图生命周期、Python 泄漏（tracemalloc 平稳）、
   spine 3.8 alloc/free 配对、Region 分支边界等均正常。
   （ASan 在模块加载期与 Python CRT 交互会误报“free 非 malloc 地址”，不可作为本 bug 依据。）

---

## 5. 验证结果

- 修复前：60 个模型单 worker 必崩；1141 全量需分块 + 重试才勉强完成（worker 反复崩溃）。
- 修复后：60 个模型单 worker 零崩溃；**全量 1141 个模型单进程跑完，
  1141/1141 成功、0 失败、全程无一次 worker 崩溃**。

---

## 6. 备注

- 其余 Spine 绑定工程（Spine210/360/370/400/410/420/430 等）未发现
  `VboPtr[index * 9]` 与 `VboPtr += 9` 共存的同类模式。
- 若后续修改顶点布局（9 float/顶点），Region 与 Mesh 两条路径需保持边界一致。

