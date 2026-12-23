# 聚光灯引导（tour 库）

## 结论

引导能力已经从页面里抽成项目级库，目录 `src/tour` 与 `src/funq_embed` 同级，
源码直接采用 `eph2805-new` 仓库 `src/tour` 的完整实现：

- `TourCatalog` / `TourTopic` / `TourStep`：主题、步骤与回调
- `TourController`：流程推进、跨主题切换、自动/手动模式
- `TourOverlay` / `TourOverlayMask` / `TourBubbleView` / `TourCountdown`：
  顶层遮罩、气泡、倒计时
- `TourHomePage` / `TourMenu`：主题卡片首页与菜单入口（宿主可选）
- `TourBridge`：外部高亮桥接，按 SOLID 拆成独立组件

本仓的「引导演示」标签页直接放库自带的 `TourHomePage`（embedded 模式）：
主题卡片页面本身就是页面栈里的一页，点击卡片后在真实应用界面上开始演示。
不再做示例靶控件；主题定义在 `app/qsdk_gallery/pages/guide/tour_topics.*`，步骤目标按
“页面 id + objectName”在进入步骤时动态解析，配合本仓懒创建的页面。

## 结构

```
src/tour/
  tour_catalog.*          主题 / 步骤 / 目录（纯类）
  tour_controller.*       流程控制器（视口、主题切换、自动模式）
  tour_overlay.*          演示层协调：遮罩 + 气泡 + 倒计时
  tour_overlay_mask.*     遮罩绘制与高亮命中
  tour_bubble_view.*      气泡绘制、箭头、倒计时条
  tour_bubble_placer.*    气泡摆位纯几何
  tour_mask_geometry.*    遮罩铺放纯几何
  tour_countdown.*        倒计时状态
  tour_homepage.*         引导主题卡片首页
  tour_menu.*             菜单挂载辅助
  tour_style.*            库样式模板与令牌替换钩子
  tour_colors.*           自绘颜色钩子
  resources/styles/tour_default.qss
  tour_highlight_* / tour_target_resolver.* / tour_widget_resolver.* /
  tour_overlay_presenter.* / tour_bridge.*   外部高亮桥（见下）
app/qsdk_gallery/pages/guide/tour_topics.*  本仓真实界面的引导主题（目标运行时解析）
app/qsdk_gallery/theme/tour_theme_bridge.*  把本仓 theme_style 接到 tour
tests/unit/tour_geometry_test.cpp   几何单测
```

## 主题接线

tour 库不直接 include 应用的 `theme_style`，而是留两个钩子：

- `TourStyle::setTokenReplacer`：替换 `tour_default.qss` 里的令牌
- `SetTourColorProvider`：给自绘的遮罩底、气泡底、高亮 accent 取色

应用的 `app/qsdk_gallery/theme/tour_theme_bridge.cpp` 在启动时把二者接到
`theme_style::ApplyStyleTokens` / `CurrentThemePalette()`，同时用
`theme_style::RegisterStyleSheetProvider` 把 `TourStyle::styleSheet()` 并入
应用样式表流水线。这样：

- 浅色/深色与主题色都会同时作用于引导界面
- 主题即时切换重套样式表时，tour 的模板会被一起重新替换，不会像 eph205 那样
  只追加一次后丢失；自绘颜色每次读取当前 palette，切主题后重绘即可跟上

`tour_default.qss` 已从硬编码浅色改为本仓 MD3 令牌（`@md-surface-container-low` /
`@md-outline-variant` / `@md-on-surface` / `@md-secondary-container` /
`@radius-*` / `@font-*` 等），没有未定义令牌。

## 两个纯几何函数

`PlaceBubble(anchor, bubble, viewport, gap)`：

- 空锚点（纯讲解步）→ 视口居中，侧边返回 `kCentred`
- 非空：比较四向剩余空间，放得下的方向里挑最大；都放不下时落回空间较大的一侧，
  再钳进 `[20, 视口 - 20 - 气泡]`
- 缝 `gap` 由调用方给，不写死，避免和布局边距脱钩

`PlaceMask(host, minimum, screen_available)`：

- 遮罩 = 宿主矩形 ∪ 以宿主中心为中心的“最小视口”，再裁到屏幕可用区
- 宿主比气泡还小时（登录框、小弹窗）把遮罩撑大，气泡四个方向才有地方摆

## 外部高亮桥（SOLID 拆分）

`TourBridge` 只做 funq 协议适配，不再一个类包办全部逻辑：

| 角色 | 文件 | 职责 |
| --- | --- | --- |
| 协议适配 | `tour_bridge.*` | `Q_INVOKABLE showHighlight/hideHighlight`，`QVariant` 进出；地址 `objectName=tourBridge` |
| 请求模型 | `tour_highlight_request.*` | 解析 `path/paths/name/tab/countdown/title/text` |
| 目标解析 | `tour_target_resolver.h`、`tour_widget_resolver.*` | 路径（funq 风格）或 objectName 解析成 `QWidget*` |
| 应用服务 | `tour_highlight_service.*` | 校验可见/同窗口、处理页签矩形靶、组装返回结果 |
| 展示端口 | `tour_highlight_presenter.h`、`tour_overlay_presenter.*` | 抽象高亮展示；实现调用 `TourOverlay` |

- **SRP**：适配、解析、校验、展示各归一处
- **DIP**：`TourHighlightService` 依赖 `TourTargetResolver` / `TourHighlightPresenter` 抽象，由 `MainWindow` 构造注入
- **OCP**：新增目标写法只需加解析实现或请求分支，不改桥和展示层
- **LSP**：解析器找不到返回空指针，不抛异常、不静默降级到别的实现
- **ISP**：展示端口只暴露高亮需要的操作，桥接层看不到倒计时/步骤等无关接口

调用协议：

```cpp
QVariant showHighlight(const QVariant& params);  // {"path"|"paths"|"name","title","text","tab","countdown"}
QVariant hideHighlight(const QVariant& params);
```

- 返回 `ok/message/count/rect/overlay/host`；`rect` 与 `overlay` 是
  `"x,y 宽x高"` 字符串，`host` 带窗口名与几何
- 目标必须可见且尺寸非空；额外靶还必须与锚点同窗口
- 被动模式下气泡只留标题/说明，不显示步骤号与按钮
- 别名：`tour_bridge`（顶层 `tourBridge`）、`tour_overlay`（顶层 `tourOverlay`）、
  `guide_bubble` / `guide_next` / `guide_prev` / `guide_skip` 指向气泡
  `bubble_self`（本仓主题是实操模式，气泡会提成独立顶层窗口）；`funq_guide_bridge`
  用例直接用 `call_slot` 高亮工具箱页控件（路径和 `name` 两种方式都测）

## funq 探针

`funq_target.alias` 里保留引导页与演示层别名：

- `guide_page`（嵌入的 `TourHomePage` 页面）
- `tour_overlay` / `guide_bubble` / `guide_next` / `guide_prev` / `guide_skip`
- `tour_bridge`

本仓主题（`tour_topics.cpp`）：

| 主题 | 页面 | 高亮的真实控件 |
| --- | --- | --- |
| 窗口导航 | 首页 | 首页卡片、`main-tabs`、标题栏布局图标 |
| 控件工具箱 | 控件工具箱 | `toolbox-switch`、`toolbox-primary`、`toolbox-combo` |
| 设置与主题 | 设置 | 主题三态控件、主题色、标签位置 |
| 环形菜单 | 环形菜单 | `donut-menu`、`donut-status`、`donut-preset-combo` |

主题都是实操式（`TourTopic::setInteractive(true)`）：遮罩对鼠标穿透，气泡提成
顶层窗口保持可点，用户可以边看边操作真实控件。点击卡片时 `embedded` 模式不会
隐藏 `TourHomePage` 自身，演示结束后切回「引导演示」标签页卡片仍然在。

`funq_guide` 打开引导页后逐一点击四张主题卡片，按标题 `(1/N)…(N/N)` 走完每一步，
每步断言遮罩可见且 `highlightCount == 1`（确实框到了真实控件）、当前页正确；
`funq_guide_bridge` 验证外部 `showHighlight/path/name`、`hideHighlight` 与返回几何。

## 坑

1. **`QRect::center()` 向下取整。** 宽 200 的矩形 400..599 的中心是 499；
   摆气泡与测试期望都按这个口径算。
2. **遮罩是独立顶层窗口。** 不用 Qt 父子关系，靠 `QPointer` 记宿主并手动
   `setGeometry/raise`；宿主销毁或隐藏时由控制器收尾。
3. **坐标要统一。** 靶控件取全局矩形后映射到遮罩局部坐标；`GlobalRect` 靶
   本身已是全局坐标，类型名保证口径不混。
4. **点空白退出、点洞口不算。** 遮罩逐个矩形判命中，不合并并集，否则多靶之间
   的空白也会算“在目标上”，引导关不掉。
5. **关闭引导页要收尾。** `MainWindow` 收到 `PageRemoved` 且被关的是
   `guide-page` 时调 `TourController::stop()`，避免浮层留在别的页面上。
6. **主题目标动态解析。** 页面懒创建/关闭会销毁控件，`tour_topics` 的步骤在
   `enterFunc` 里按页面 id + `objectName` 现找目标再 `setContent`，不长期持有
   页面控件指针。
7. **桥接控件必须可见。** `TourBridge` 是 0 尺寸、鼠标穿透的 `Qt::Tool` 顶层控件
   并显式 `show()`，funq 才能按顶层名 `tourBridge` 找到并 `call_slot`。
8. **返回值不要塞 `QRect`。** funq 的 JSON 编码不认识，桥接统一把矩形格式化成
   字符串返回。
