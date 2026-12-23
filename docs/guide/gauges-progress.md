# 仪表盘族与自绘进度条

## 结论

从 `qt-libui` 移植了两组自绘控件，放在 `src/widgets/` 下：

- 仪表盘族：`GaugeBase`、`ArcGauge`、`RingGauge`、`HalfGauge`、`NeedleGauge`、`AttitudeIndicator`
- 进度条族：`ProgressBase`、`CircleProgress`、`DotCircleProgress`、`HourglassProgress`、`WaterProgress`、`Win10Progress`

默认配色全部改为跟随本仓主题令牌（`theme_style::CurrentThemePalette()`），亮色/暗色主题与主题色切换后即时重绘，不需要重启。演示入口是首页的「仪表盘」卡片（`app/qsdk_gallery/pages/gauges/gauges_page.*`），底部「忙碌态」开关会把进度条族切到不确定进度。

两个卡片右侧各有一列可滚动属性面板：`gauges-inspector` 编辑仪表盘族，`gauges-progress-inspector` 编辑进度条族。顶部下拉切换当前编辑的控件，下面按「基础与动画 / 控件专属 / 配色」分组开放数值、量程刻度、几何尺寸、样式枚举、文字、动画与颜色；配色按钮点击打开取色器，"恢复主题色" 会清空颜色覆盖并重新跟随主题。顶部仪表盘面板的预设下拉选择 Default 同样会清空颜色覆盖。

## 文件

| 文件 | 说明 |
| --- | --- |
| `theme/theme_paint.h` | 主题色回退、调色板事件判断、默认轨道色 |
| `widgets/gauge_base.*` | 仪表盘基类：值/量程、设计坐标缩放、预设、值动画 |
| `widgets/arc_gauge.*` | 圆弧表盘：圆环、三色弧带、刻度、指针、数值 |
| `widgets/ring_gauge.*` | 圆环仪表：轨道、渐变进度弧、中心数值与说明 |
| `widgets/half_gauge.*` | 半圆仪表：180° 弧、刻度、指示点、发光 |
| `widgets/needle_gauge.*` | 指针仪表：270° 轨道、进度弧、警戒色、指针与中心毂 |
| `widgets/attitude_indicator.*` | 姿态仪（地平仪）：俯仰/横滚球体、坡度刻度、固定小飞机 |
| `widgets/progress_base.*` | 自绘进度条基类：值/量程、忙碌态、可见时才运行的定时器 |
| `widgets/circle_progress.*` | 圆环进度条，忙碌态为一段 90° 弧扫掠 |
| `widgets/dot_circle_progress.*` | 圆点拖尾进度条，忙碌态亮点绕圈 |
| `widgets/hourglass_progress.*` | 沙漏进度条，忙碌态漏空、翻转、反向漏空再翻回 |
| `widgets/water_progress.*` | 水波进度条，水位随进度上升，波浪常态动画 |
| `widgets/win10_progress.*` | Win10 加载环：头部亮点带等距拖尾，缓动进出 |

## 主题适配方式

所有颜色的成员默认都是无效 `QColor`，表示“跟随当前主题”；绘制时通过 `theme_paint::Resolve(override, fallback)` 取值：

- 显式调用 `SetXxxColor(...)` 后，该成员变为有效颜色，优先级高于主题默认值
- 仪表盘的 `SetPreset(Preset::Default)` 会把所有颜色覆盖清空，重新回到主题默认；其余预设保留独立的固定配色
- `GaugeBase`、`AttitudeIndicator`、`ProgressBase` 都重写 `changeEvent`，收到 `PaletteChange` / `ApplicationPaletteChange` / `StyleChange` 时 `update()`
- `AttitudeIndicator` 的主题色默认取当前主题色；天空与地面保持航空仪表语义色，可用 `SetSkyColors` / `SetGroundColors` 覆盖

默认映射：

| 控件 | 主题令牌 |
| --- | --- |
| 仪表轨道/边框 | `palette.border` |
| 仪表盘面/指示点描边 | `palette.card` |
| 主指针/进度弧 | `palette.accent.accent`（渐变从 `accent.hover` 到 `accent.pressed`） |
| 刻度/说明文字 | `palette.ink_muted` |
| 数值文字 | `palette.ink` |
| 警告色 | `palette.danger` |
| 成功/警告/危险弧带 | `palette.success`、`design_tokens::WarningColor()`、`palette.danger` |
| 进度条轨道 | 深色主题为白色 40 透明，浅色主题为黑色 30 透明 |

## 进度条的忙碌态约定

沿用 `QProgressBar` 的约定：`SetRange(0, 0)` 表示忙碌态。此时 `Ratio()` 无意义，各控件绘制自己的不确定动画；`IsAnimated()` 决定定时器是否启动，基类只在控件可见且需要动画时运行 30ms 定时器，隐藏时自动停止。忙碌态退出后恢复原来的范围与数值。

## funq 接口与探针

- 页面 id `gauges`，标题「仪表盘」，别名见 `tests/ui/funq_target.alias` 的 `gauges_*`
- `GaugeBase` 暴露 `value`、`animationDuration`、`animationEnabled` 属性
- `AttitudeIndicator` 暴露 `pitch`、`roll`
- `ProgressBase` 暴露 `value`、`minimum`、`maximum`、`textVisible`、`busy`；各进度条暴露自身线宽、颜色、拖尾数、边框宽度等属性
- 探针 `tests/ui/probe_gauges.py`（`funq_gauges`）覆盖初值、`value` 变化后位图变化、水波动画、忙碌态切换与恢复、属性面板切换与属性修改、亮/暗主题切换后位图变化

验证过：

- `build.bat -a x86 -t relwithdebinfo` 编译通过
- 12 个 C++ 单元测试全部通过
- `ctest -R "^funq_gauges$"`、`funq_smoke`、`funq_home` 通过
