# 控件库移植控件说明

本仓从 FluentQtWidgets 的交互与功能中挑选了第一梯队控件，按本仓的主题接口、
QSS token 与目录规范重新实现，放在 `src/widgets/` 下，演示页是
`app/qsdk_gallery/pages/controls/controls_page.cpp`（标签名「控件库」）。

FluentQtWidgets 采用 GPLv3，本仓不直接复制其代码；这里只参考控件能力与交互，
实现全部重写，颜色统一从 `theme_style::CurrentThemePalette()` 与 QSS token 取。

## 控件清单

| 控件 | 文件 | 说明 |
| --- | --- | --- |
| SVG 图标引擎 | `theme/svg_icon.*` | 用 QSvgRenderer 渲染资源，按 DPR 缓存、可染色，`MakeThemedSvgIcon` 按当前主题在亮/暗图间切换 |
| 图标染色 | `theme/icon_tint.*` | `TintPixmap` / `TintedIconPixmap` 统一按 alpha 染色并保留源图 DPR，供控件与示例复用 |
| 平滑滚动 | `widgets/smooth_scroll_delegate.*` | 挂在 QAbstractScrollArea 的 viewport 上，把整格滚轮拆成多帧小步长直接驱动原生滚动条；支持 5 种曲线，替换滚动条和改 QSS 都不需要 |
| 进度条族 | `widgets/progress_bar.*` | `ProgressBar`、`IndeterminateProgressBar`、`ProgressRing`、`IndeterminateProgressRing`，数值补间与循环动画，隐藏时暂停不确定态 |
| 滚轮列与弹层 | `widgets/picker_column.*`、`widgets/picker_panel.*` | `PickerColumn` 是固定行数的居中滚轮列（滚轮/方向键/点击）；`PickerPanel` 是带确定/重置/取消的 Qt::Popup 弹层 |
| 日期与时间 | `widgets/date_picker.*`、`widgets/time_picker.*` | 年/月/日或月/日/年分段按钮，时间支持秒与上午/下午，点开弹层确认后回写 |
| 日历 | `widgets/calendar_picker.*` | `CalendarPicker` 按钮 + `CalendarView` 弹层，日/月/年三级视图，上下箭头与滚轮翻页 |
| 图表 | `widgets/chart_widget.*` | 接收类 ECharts 的 JSON option，支持折线/面积/柱状/散点/饼图/雷达/仪表盘/热力图与悬停提示 |
| 实时曲线 | `widgets/realtime_plot_widget.*` | 多序列滚动曲线：自动/手动 X 范围、自动 Y 范围、网格、面积填充、图例点击显隐、右侧值标签、十字线与悬停读数、拖拽平移、滚轮缩放、双击复位 |

## 与本仓约定对齐的几处

- 颜色：自绘控件在 `paintEvent` 里取 `theme_style::CurrentThemePalette()`
  （优先读 `md3` 角色），监听 `ApplicationPaletteChange` 后重绘；QSS 只负责外框与按钮，
  全部走 `@md-surface`、`@md-outline-variant`、`@md-on-surface`、`@md-primary` 等 MD3 token。
- 字体：不引入 FluentQtWidgets 的 FontUtils（它使用 Qt 5.13+ 的 `QFont::setFamilies`），
  沿用控件自身 `font()`，保证 WSL 的 Qt 5.12 也能编译。
- 命名：类型与函数 `PascalCase`，成员 `snake_case_`，头文件保护统一 `QWIDGET_NEW_UI_SHARED_*_H_`。
- 探针：`tests/ui/probe_controls.py` 覆盖四个区域；参数读写走 `Q_PROPERTY`，
  日历与滚轮弹层按 `::calendar-view`、`::picker-panel` 路径实时定位，不依赖固定下标。
