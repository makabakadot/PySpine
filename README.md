# PySpine —— 8 个 Spine 版本的 Python 绑定

本仓库只包含**绑定源码**，不包含官方 Spine SDK。编译时需把对应官方 SDK 放到
`Tools\Lib\Spine\<ver>\sdk\`（或改 `.vcxproj` 的 `$(LibRoot)`）；官方 SDK 代码没有上传。

每个版本一个目录、一个绑定工程、一个解决方案（`<ver>.sln` + `.slnx`）。

| 目录 | SDK 源码（外部，不随仓库上传） | 绑定工程 | 解决方案 | 产物 |
| --- | --- | --- | --- | --- |
| `2.1/` | `sdk/spine-cpp/` | `Spine210/Spine210/` | `2.1.sln` | `Spine210.pyd` |
| `3.6/` | `sdk/spine-c/` | `Spine360Binding/Spine360Binding/`（+ 共享源码 `Original/`） | `3.6.sln` | `Spine360.pyd` |
| `3.7/` | `sdk/spine-cpp/` | `Spine370Binding/Spine370Binding/` | `3.7.sln` | `Spine370.pyd` |
| `3.8/` | `sdk/spine-cpp/spine-cpp/` | `Spine3.8-py/*.vcxproj` | `3.8.sln` | `Spine380.pyd` |
| `4.0/` | `sdk/include/` + `sdk/src/` | `Spine400Binding/Spine400Binding/` | `4.0.sln` | `Spine400.pyd` |
| `4.1/` | `sdk/include/` + `sdk/src/` | `Spine410/Spine410/` | `4.1.sln` | `Spine410.pyd` |
| `4.2/` | `sdk/include/` + `sdk/src/` | `Spine420Binding/Spine420Binding/` | `4.2.sln` | `Spine420.pyd` |
| `4.3/` | `sdk/include/` + `sdk/src/` | `Spine430Binding/Spine430Binding/` | `4.3.sln` | `Spine430.pyd` |

模块名（`PYBIND11_MODULE`）与 `render/spine/SpineOperator.py` 的 `_SPINE_MODULES` 一一对应：
`Spine210` `Spine360` `Spine370` `Spine380` `Spine400` `Spine410` `Spine420` `Spine430`。

## 2026-12-13 状态

- **8 个版本的绑定源码都已暴露 `GLArray.blendRanges`**：
  - `GLArray.h` 增加 `std::vector<int> blendRanges`；
  - `AssemblyBinding.cpp` 为 `GLArray` / `GLArraySetUp` 增加 `def_readonly("blendRanges")`；
  - `CustomSkeleton.cpp` 改为单遍 `BuildMeshData`，在构建 VBO/IBO 时直接填 `blendRanges`；
  - 补 `#include <spine/SlotData.h>`，保留 UTF-8 BOM（MSVC 才能正确识别中文注释）。
- 8 个 pyd 已用 MSBuild `Release|x64` 重编译，均验证 `import` 成功且 `hasattr(GLArray, "blendRanges") == True`。
- `SpineOperator._SPINE_MODULES` 补 `4.3 -> Spine430`。
- 编译中间文件（`x64/`）已移到 `_Delete\Spine_build_x64_20261213`，避免打进发布包。

| 解决方案 | pyd | 大小 | import | blendRanges |
| --- | --- | ---: | --- | --- |
| `2.1` | `Spine210.pyd` | 521,216 | ✅ | ✅ |
| `3.6` | `Spine360.pyd` | 390,144 | ✅ | ✅ |
| `3.7` | `Spine370.pyd` | 507,392 | ✅ | ✅ |
| `3.8` | `Spine380.pyd` | 548,352 | ✅ | ✅ |
| `4.0` | `Spine400.pyd` | 591,872 | ✅ | ✅ |
| `4.1` | `Spine410.pyd` | 605,184 | ✅ | ✅ |
| `4.2` | `Spine420.pyd` | 611,328 | ✅ | ✅ |
| `4.3` | `Spine430.pyd` | 698,880 | ✅ | ✅ |

## 构建

```bat
call "E:\progamme\VS\Base\VC\Auxiliary\Build\vcvars64.bat"

msbuild Spine\2.1\Spine210\Spine210\Spine210.vcxproj /p:Configuration=Release /p:Platform=x64 /p:PythonRoot=E:\python\python313or /m
msbuild Spine\3.6\Spine360Binding\Spine360Binding\Spine360Binding.vcxproj /p:Configuration=Release /p:Platform=x64 /p:PythonRoot=E:\python\python313or /m
msbuild Spine\3.7\Spine370Binding\Spine370Binding\Spine370Binding.vcxproj /p:Configuration=Release /p:Platform=x64 /p:PythonRoot=E:\python\python313or /m
msbuild Spine\3.8\Spine3.8-py\Spine380Binding.vcxproj /p:Configuration=Release /p:Platform=x64 /p:PythonRoot=E:\python\python313or /m
msbuild Spine\4.0\Spine400Binding\Spine400Binding\Spine400Binding.vcxproj /p:Configuration=Release /p:Platform=x64 /p:PythonRoot=E:\python\python313or /m
msbuild Spine\4.1\Spine410\Spine410\Spine410.vcxproj /p:Configuration=Release /p:Platform=x64 /p:PythonRoot=E:\python\python313or /m
msbuild Spine\4.2\Spine420Binding\Spine420Binding\Spine420Binding.vcxproj /p:Configuration=Release /p:Platform=x64 /p:PythonRoot=E:\python\python313or /m
msbuild Spine\4.3\Spine430Binding\Spine430Binding\Spine430Binding.vcxproj /p:Configuration=Release /p:Platform=x64 /p:PythonRoot=E:\python\python313or /m
```

产物在各自工程下的 `x64\Release\SpineXXX.pyd`；发布前复制到：

```text
G:\VB\Tools\Archiver\render\spine\
G:\VB\Tools\ArchiverDev\render\spine\
```

## 2026-12-13 修复

- 8 个版本全部改为单遍 `BuildMeshData`，不再使用两遍 `vLen/iboLen + OffsetVboCount`：
  - `2.1 / 3.7 / 4.0`：`BuildMeshData21/37/40`；
  - `3.6`：`BuildMeshData36`（spine-c API）；
  - `3.8`：`BuildMeshData38`；
  - `4.1 / 4.2`：`BuildMeshData41/42`，保留 Sequence 分支；
  - `4.3`：`BuildMeshData43`。
- 空 region / 空 page 统一改为 `continue`，不再 `throw` 或解引用空指针。
- 4.1 的 `GetRenderOrder()`（开头无条件 `throw "out of time"` 的废弃函数）已删除。
- 8 个 pyd 均重新编译；`blendRanges` 全部暴露。
- 编译中间文件在 `_Delete\Spine_build_x64_20261213`，不进入发布包。

## 清理完成

以下旧函数已从 `CustomSkeleton.cpp/.h` 删除（8 个版本）：

- `ComputeMeshVertices()`
- `ComputeRegionVertices()`
- `GetRenderOrder()`
- 临时辅助 `AppendBlendRanges()`

`CustomSkeleton` 现在只保留 Python API 实际使用的：

```text
UpdateWorldTransform / SetToSetupPose / SetSlotsToSetupPose / SetSkin / Update / SetScale
GetAnimationNames / GetSkinNames
OriginalBuffer (getGLBuffer) / RangeBuffer (getInitBuffer)
```

8 个 pyd 已重新编译并通过 `import` + `blendRanges` 检查。

