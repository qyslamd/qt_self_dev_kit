# Windows 资源文件与应用图标

## 结论

exe 的图标、版本信息、应用清单都由一个生成出来的 `app.rc` 携带：

- 模板：`cmake/template/app.rc.in`
- 生成位置：构建目录 `app/qsdk_gallery/app.rc`（`configure_file`，`@ONLY`）
- 资源源文件：`app/qsdk_gallery/resources/icons/app_icon.ico`、
  `app/qsdk_gallery/resources/app.manifest`

验证过的内容（x64 Debug）：

- `(Get-Item exe).VersionInfo` 能读到 `FileVersion 0.1.0.0`、产品名等字段
- `ExtractAssociatedIcon` 取出 32x32 图标，与设计稿一致
- `mt.exe -inputresource:exe;#1` 取出的清单含 Common-Controls 6.0、
  `dpiAware true`、四个 `supportedOS`

## 图标

| 文件 | 用途 |
| --- | --- |
| `resources/icons/app_icon.svg` | 256 设计稿（细版），关于页大图 |
| `src/resources/icons/app_icon_small.svg` | 小尺寸简化版，标题栏与窗口图标（库资源） |
| `resources/icons/app_icon.ico` | 多尺寸图标，编进 exe |

ICO 内含 16/20/24/32/40/48/64/128/256 九档。128 与 256 用 PNG 压缩
（Vista 起支持），64 及以下用位图条目，兼容旧外壳。

重新生成（改设计稿之后）：

```bash
for s in 256 128 64 48; do magick -background none app_icon.svg -resize ${s}x${s} -strip ico_${s}.png; done
for s in 40 32 24 20 16; do magick -background none app_icon_small.svg -resize ${s}x${s} -strip ico_${s}.png; done
magick ico_256.png ico_128.png ... ico_16.png app_icon.ico   # 先得到全位图版
```

再把 128/256 两条换成 PNG 压缩；直接用 PIL 也行，但它会从 256 一张图缩所有
尺寸，丢掉小尺寸专用稿，所以这里按尺寸分别渲染再拼装。

## 清单

`resources/app.manifest` 声明三件事：

- 公共控件 6.0：按钮、滚动条按系统主题绘制
- `dpiAware true`：系统 DPI 感知，与 Qt5 的 `AA_EnableHighDpiScaling` 配套
- `supportedOS`：Win7/8/8.1/10+，不声明时部分系统特性会走兼容模式

## 坑

1. **链接器会再生成一份清单，和 .rc 里的撞车。** 现象是
   `CVTRES CVT1100 资源重复：MANIFEST 类型 1 语言 0x0409`。对策：
   `target_link_options(... "/MANIFEST:NO")`，只保留 .rc 里那份。
2. **版本号变量名要和 CMake 对得上。** 模板里写 `@APP_VERSION_MAJOR@` 但
   project 定义的是 `PROJECT_VERSION_MAJOR` 时，rc 里会变成空串，报
   `RC2127: version WORDs separated by commas expected`。模板统一用
   `PROJECT_VERSION_*`。
3. **图标不刷新是缓存。** 覆盖 exe 后资源管理器可能还显示旧图标，
   重启 explorer 或换个目录看，别急着改代码。
