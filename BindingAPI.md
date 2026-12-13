# PySpine Binding API

8 个版本（2.1 / 3.6 / 3.7 / 3.8 / 4.0 / 4.1 / 4.2 / 4.3）的 Python 绑定统一暴露以下 API。
仓库只包含**绑定源码**，不包含官方 Spine SDK；编译时把各版本 `sdk/` 放到 `Tools\Lib\Spine\<ver>\`
（或修改 `.vcxproj` 的 `$(LibRoot)`）即可。

## 模块

| Python 模块 | 版本 |
| --- | --- |
| `Spine210` | 2.1 |
| `Spine360` | 3.6 |
| `Spine370` | 3.7 |
| `Spine380` | 3.8 |
| `Spine400` | 4.0 |
| `Spine410` | 4.1 |
| `Spine420` | 4.2 |
| `Spine430` | 4.3 |

## `SpineData`

```python
SpineData(skeleton_path: str, atlas_paths: list[str], is_binary: bool, mix_time: float)
```

- `getSkeleton() -> cSkeleton`
- `getAnimationState() -> cAnimationState`

## `cSkeleton`

- `UpdateWorldTransform()`
- `SetToSetupPose()`
- `SetSlotsToSetupPose()`
- `SetSkin(name)`
- `Update(delta)`
- `SetScale(x, y)`
- `GetAnimationNames() -> list[str]`
- `GetSkinNames() -> list[str]`
- `getGLBuffer() -> GLArray`
- `getInitBuffer() -> GLArraySetUp`

## `cAnimationState`

- `SetAnimation(track, name, loop)`
- `SetEmptyAnimation(track, mix_duration)`
- `ClearTracks()`
- `SetAllEmptyAnimations(mix_duration)`
- `ClearTrack(track)`
- `Apply()`
- `Update(delta)`
- `SetStaticAnimation(track, name)`
- `SetAnimationTime(track, normalized_time)`

## `GLArray` / `GLArraySetUp`

- `path: list[str]`：本帧使用的纹理页，顺序对应 VBO 里的 `layer`
- `blendRanges: list[int]`：三连一组 `(ibo_start, ibo_count, blend_mode)`
  - 0 = Normal
  - 1 = Additive
  - 2 = Multiply
  - 3 = Screen
- `getIbo() -> iboBuffer`
- buffer protocol：`numpy.frombuffer(gl_array, dtype="f4")`，每顶点 9 个 float：
  `x, y, u, v, layer, r, g, b, a`
- `GLArraySetUp.getXSize()` / `getYSize()`：本帧包围盒

## 构建

```bat
msbuild <version>\<project>.vcxproj /p:Configuration=Release /p:Platform=x64 /p:PythonRoot=<python313>
```

产物为 `x64\Release\SpineXXX.pyd`；把 pyd 复制到 `render/spine/` 使用。
