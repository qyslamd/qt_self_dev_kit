# QComboBox 的 Material Design 3 差距与设计

日期：2026-12-24　状态：已实施（2026-12-24）
参考：`material-3` skill（`C:\Users\slamdd\.agents\skills\material-3`）、当前 `input.qss`、`NoShadowQComboBox`、`Md3Button` / `Md3SegmentedButton` / `Md3Switch` 的自绘实现

## 1. 结论摘要

> 实施结果：`NoShadowQComboBox` 已删除，落地为 `src/widgets/md3_combobox.h/.cpp` 的 `Md3ComboBox`；设置页、工具箱与 ribbon 设置页的调用点已迁移，`input.qss` 已收敛为原生 `QComboBox` 的 `.QComboBox` 兜底规则。

当前 `QComboBox` / `NoShadowQComboBox` 已经是“带 MD3 颜色令牌和圆角描边的现代下拉框”，但还不是 Material Design 3 的组件形态。主要差距不在颜色值，而在：

1. **形态混合**：现在是“填充背景 + 全边框 + 8px 圆角”的混合样式，不是 MD3 的 Outlined 或 Filled 文本域形态；
2. **交互态不符合 MD3**：hover 改边框为主色、focus 直接变 2px 边框（且鼠标点击也会出现，并可能引起内容跳动），缺少 MD3 的状态层（state layer）和“键盘可见焦点”区分；
3. **右侧下拉区是独立按钮**：32px 宽的下拉单元格带左分隔线和独立 hover 底色，MD3 把它视为整个字段容器的一部分，只有一个 24dp 的尾部箭头；
4. **弹出菜单不够 MD3**：菜单容器用了 `surface-container-high` + `outline` 边框，菜单项 hover/selected 是“高亮底 + 1px primary 边框”，没有采用 MD3 菜单的 48dp 行高、状态层、选中标记（check）和 tonal elevation 逻辑；
5. **缺少 MD3 的动效与表达**：箭头不旋转、hover/press 无状态层过渡、菜单没有出现动效；
6. **没有 Label / Supporting text / Error 能力**：MD3 的 exposed dropdown menu 本质是“Text field + Menu”，当前只是纯 select，无法表达字段标签、辅助说明、错误态。

建议：**不要只改 QSS 追样式**。把当前的 `NoShadowQComboBox` 升级为真正的 `Md3ComboBox : QComboBox`（自绘字段 + 自定义菜单项 delegate + 保留原生弹出容器），同时把全局 `input.qss` 的 QComboBox 规则收敛为兼容兜底。这样既能复用 QComboBox 现有 API/模型/键盘行为和 funq 探针，又能真正落地 MD3 视觉与交互。

## 2. MD3 中的对应组件

MD3 没有独立的“下拉选择框（Select）”组件：
- 规范上的标准做法是 **Exposed dropdown menu**：一个 Outlined / Filled **Text Field** 作为触发锚点，点击后弹出 **Menu**；
- Menu 本身是独立组件：容器为 `surface-container`，按 MD3 的 **tonal elevation（level 2）** 表达浮起，菜单项是 48dp 高的可交互行；
- 字段有 Outlined / Filled 两种变体：
  - **Outlined**：透明/表面容器 + 1px `outline` 边框，focus 时 2px `primary` 边框；
  - **Filled**：`surface-container-highest` 容器 + 底部指示线，底部圆角为 0，顶部圆角 4–8dp。

对应当前项目：

| MD3 概念 | 当前实现 |
| --- | --- |
| Exposed dropdown 的 Outlined Text Field | `input.qss` 的 `QComboBox` / `QComboBox::drop-down` |
| Menu 容器 | `QComboBox QAbstractItemView` |
| Menu item | `QComboBox QAbstractItemView::item` |
| 弹出浮层定位与阴影处理 | `NoShadowQComboBox`（去系统阴影/窗框/透明背景） |

## 3. 当前实现盘点

### 3.1 代码位置

- `src/widgets/no_shadow_combobox.h/.cpp`
  - 只做一件事：在 `showPopup()` 前给弹出容器设置 `Qt::NoDropShadowWindowHint`、`Qt::FramelessWindowHint`、`WA_TranslucentBackground`，避免系统方形阴影破坏 QSS 的圆角。
  - 类名表达的是“修补手段”，不是组件语义。
- `src/resources/styles/base/input.qss`（约 144–236 行）
  - `QComboBox`：`surface-container-high` 底、`outline` 1px 边框、8px 圆角、13px 字号、左 8px / 右 34px padding、min-height 20px（最终约 38px 高）。
  - `:hover`：边框改 `primary`。
  - `:focus`：边框改 2px `primary`。
  - `:disabled`：底色和边框不变，只把文字改成 `disabled-content`。
  - `::drop-down`：32px 宽、左侧 1px 分隔线、独立 hover/pressed 背景。
  - `::down-arrow`：16×8 SVG 箭头，展开时切到向上箭头。
  - `QComboBox QAbstractItemView`：`surface-container-high` 底、`outline` 1px 边框、8px 圆角、4px padding；item 内边距 10×14、圆角 6px、selected 为 `secondary-container` + `on-secondary-container` + 1px `primary` 边框。
- 应用中使用点：
  - `NoShadowQComboBox`：`settings_page.cpp`（界面字体、界面缩放、窗口大小、日志级别）、`controls_page.cpp`、`ribbon_gallery/pages/settings/settings_page.cpp`。
  - 原生 `QComboBox`：`gauges_page.cpp`、`tile_grid_page.cpp`、`ring_page.cpp`、`ribbon_gallery/mainwindow.cpp`、`log_panel.cpp`。

### 3.2 现状快速评估（按 material-3 skill 审计维度）

| 维度 | 评分 | 说明 |
| --- | --- | --- |
| 颜色令牌 | 5/10 | 使用了 MD3 token，但 hover/focus/selected 的语义配对不准确；selected item 多了一层 border |
| 排版 | 4/10 | 硬编码 13px，未区分 field value / label / supporting / menu item 的 MD3 类型角色 |
| 形状 | 7/10 | 8px 接近 MD3 small token（8dp，text field/menu），但值散落在 QSS，item 的 6px 是魔法数 |
| 高度/层次 | 4/10 | 用边框模拟浮起；菜单是 `surface-container-high` + outline，没有按 tonal elevation 分层；NoShadow 只是去阴影补丁 |
| 组件形态 | 4/10 | 填充底 + 全边框 + 下拉分隔单元格，是混合形态；缺 floating label / supporting / error |
| 交互状态 | 3/10 | hover 改主色边框、focus 用 QSS `:focus`（鼠标焦点也显示）、没有 8%/10% 状态层过渡 |
| 动效 | 2/10 | 箭头直接切图；无状态层过渡、无菜单出现动效 |
| 可访问性 | 5/10 | 继承 QComboBox 的键盘操作，但默认高度约 38px 小于 48dp 触控目标，方向键/焦点可见性依赖原生行为 |
| 主题/材质 | 7/10 | 能跟随主题色、深浅色和窗口材质令牌；字段/弹层保持实色是合理的（见 `qwindowkit.md`），但未显式声明该策略 |

## 4. 具体差距

### 4.1 容器形态：混合了 Filled 和 Outlined

当前是：
- `background: surface-container-high`（类似 Filled）
- `border: 1px solid outline`（Outlined）
- 四角 8px（Outlined 可以用 small；Filled 应该是顶部圆角、底部直角）

MD3 要么选 Outlined（容器透明/表面底 + `outline` 边框 + focus 2px `primary`），要么选 Filled（`surface-container-highest` + 底边指示线）。两者混用会显得重，也让状态变化没有清晰层次。

**建议本项目默认选 Outlined**：
- 设置页、工具箱里的下拉框都嵌在 `surface-container-low` / 玻璃卡片中，Outlined 的透明容器与卡片层级更兼容；
- 与现有卡片的 `outline-variant` 描边语言一致，视觉更轻；
- 不额外引入 Filled 变体，避免过度设计（如果后续需要独立表单，可再加 `SetVariant(Filled)`）。

### 4.2 状态变化：边框承担了不该承担的 hover/focus

当前：
- `:hover` 把边框改成 `primary` —— MD3 的 hover 主要体现在 **8% on-surface 状态层**，边框只从 `outline` 变为 `on-surface`；
- `:focus` 用 QSS static 2px 边框，且 QSS 的 `:focus` 无法区分鼠标焦点和键盘焦点，鼠标点击也会出现强焦点框；
- 边框从 1px 变 2px 会造成内容区域/文字位置微移（QSS 的 border 参与盒模型计算）。

MD3 期望：
- enabled：`outline` 1px；
- hover：state layer 8% `on-surface`，outline 变为 `on-surface`；
- focus-visible：outline 2px `primary`，叠加 focus 10% 状态层；
- disabled：内容 38% `on-surface`，outline 12% `on-surface`；
- pressed：state layer 10%；
- 焦点环只在键盘操作时显示，鼠标点击不显示（项目里 `Md3Button::FocusVisible()` 已经是这个约定）。

### 4.3 右侧下拉区域：不应是独立按钮

当前 `::drop-down { width: 32px; border-left: 1px solid outline; }` 并给 `::drop-down:hover` 单独加背景。这在 MD3 中是错误的层次：

- MD3 的字段是一个整体容器，箭头是容器内的 **24dp trailing icon**，没有竖向分隔线，也不是独立按钮；
- 悬停、按下、焦点状态都属于整个字段，而不是只有箭头区域响应；
- 箭头颜色应为 `on-surface-variant`，打开/聚焦时可用 `primary` 或 `on-surface`，并做 180° 旋转（当前只是换一张图）。

### 4.4 菜单与菜单项

当前弹出菜单：
- 容器：`surface-container-high` + `outline` 1px 边框 + 8px 圆角 + 4px padding；
- item：`padding: 10px 14px`、`margin: 2px 4px`、`border-radius: 6px`、`min-height: 24px`；
- hover：`surface-container-high-hover`；
- selected：`secondary-container` + `on-secondary-container` + **1px `primary` 边框**。

MD3 Menu 期望：
- 容器：`surface-container`（tonal elevation level 2），**无默认边框**；桌面端如果因为不能使用系统阴影而需要边界，可保留 1px `outline-variant` 作为可读性兜底（不能让它变成“描边 + 配色块”的双重强调）；
- 圆角：使用 MD3 `small` token（8px，与 `design_tokens::kRadiusMd` 一致）；
- 内边距：MD3 菜单有垂直 8dp 内边距；菜单项是 48dp 高的整行，不额外套“胶囊 + 边框”；
- 状态：
  - 普通：透明底，文字 `on-surface`；
  - hover/focus：`on-surface` 8% / 10% 状态层，圆角小矩形；
  - selected：**不是** `secondary-container` 大色块 + primary border；推荐用尾部 check 图标（`primary`）+ 文字 `primary` 或 `on-surface` 表达选中，删除 1px border；
  - disabled：38% `on-surface`；
  - 菜单项最小高度 48px，左右 16px 内边距，长文本省略；
- 菜单当前选中项与 `QComboBox::currentIndex` 对齐，键盘打开时初始焦点在选中项。

### 4.5 缺少 Label / Supporting / Error

MD3 Exposed dropdown menu 的标准形态是“Outlined Text Field + Menu”，Text Field 还包括：
- floating label；
- supporting text；
- error 状态与 error text；
- disabled 状态整体 38%/12%。

项目里设置页每一行已经有外部 `MakeRowLabel`（“界面字体”“界面缩放”等），因此**首期不需要强制引入 floating label**，否则会和外部行标签重复；但应该预留：
- 独立表单场景可在字段内部加标签；
- 错误态可后续通过 `SetError(bool)` + 辅助文本提供，先不扩 API。

### 4.6 动效与材质

- MD3 Expressive 使用 spring 物理动效；Qt Widgets 没有原生 M3 motion scheme，项目已有 `Md3Button` / `Md3Switch` 的 `QVariantAnimation + OutCurve` 约定，应沿用这个务实方案：
  - hover/focus 状态层淡入淡出：约 `kDurationFast`（120ms）；
  - 箭头旋转 180°：约 160ms `OutCubic`；
  - 菜单出现淡入：可选 140ms，不做 spring 以免在 Qt5 上引入额外依赖；
- 窗口材质模式下：字段与弹出菜单保持实色（`surface-container` / `outline` 语义），不把字段/菜单做成透明玻璃；项目 `docs/guide/qwindowkit.md` 已约定“输入框、按钮、下拉列表等保持实色，保证对比度与操作反馈”，本设计沿用该规则。

## 5. 设计方案

### 5.1 方案选择

| 方案 | 做法 | 优点 | 缺点 |
| --- | --- | --- | --- |
| A. 只改 QSS | 调整 `input.qss` 的 QComboBox 规则 | 成本最低、覆盖所有原生 QComboBox | 无法做状态层精确叠加、键盘焦点与鼠标焦点区分、箭头旋转、selected check、菜单项 delegate 绘制；QSS `:focus`/border 尺寸仍受限 |
| B. `Md3ComboBox : QComboBox` + 自定义 delegate（推荐） | 自绘字段；保留 QComboBox 的模型/弹出/键盘；弹出菜单用原生 QComboBoxListView + `Md3MenuItemDelegate` | 保留全部 QComboBox API 和 funq 探针路径；可做完整 MD3 状态/动效/菜单项；改造成本可控 | 需要维护一份自绘绘制代码；弹出容器仍受 Qt 内部限制 |
| C. 全新 `Md3Select : QWidget` | 自己管理字段、弹出窗口、列表、键盘 | 外观完全可控 | 丢掉 QComboBox 的 model、popup、键盘、可编辑、无障碍语义；现有代码/探针/测试路径全要改；过度设计 |

选择 **B**。A 作为过渡和兼容兜底保留；C 只在未来需要多选、搜索过滤、自定义复合条目时再考虑。

### 5.2 组件与 API 设计

新增/升级：

```text
src/widgets/md3_combobox.h/.cpp
  class Md3ComboBox : public QComboBox
    - 保留 QComboBox 全部公开 API（addItem/currentIndex/currentTextChanged 等）
    - 替换 NoShadowQComboBox 的弹窗设置逻辑（吸收 showPopup/ApplyPopupStyle）
    - 首期限定非 editable（项目当前没有 editable 用例）；editable 时回退基类绘制 + QSS
```

内部结构：

```mermaid
flowchart TB
    A["Md3ComboBox\n(QComboBox)"] --> B["paintEvent\n字段容器 / 描边 / 状态层 / 文本 / 箭头 / 焦点环"]
    A --> C["showPopup / hidePopup\n箭头旋转 / 打开态"]
    A --> D["QComboBox 原生 popup 容器"]
    D --> E["QComboBoxListView\n(保持原类名路径，funq 可用)"]
    E --> F["Md3MenuItemDelegate\n48dp 行 / 状态层 / 选中 check"]
```

关键实现点：

1. **字段绘制**
   - 继承 `QComboBox`，非 editable 时重写 `paintEvent`：
     - 容器形状：Outlined 模式，透明容器/当前表面底 + 8px 圆角；
     - 状态层：hover 8% / focus-visible 10% / pressed 10% `on-surface`（用 alpha 叠加，不需要预先混合 token）；
     - 描边：enabled `outline` 1px，hover `on-surface` 1px，focus-visible `primary` 2px，disabled `on-surface` 12% 1px；2px 焦点描边向内绘制，不影响文本布局；
     - 文本：`on-surface`，14px（对齐项目 body 尺寸），左 16px 内边距，长文本右侧省略；
     - 尾部箭头：24dp，右侧 12px 内边距，颜色 `on-surface-variant`，打开时 `primary`，旋转 180°。
   - 重写 `sizeHint()` / `minimumSizeHint()`，确保高度不依赖 QSS padding：
     - 紧凑桌面高度 40px（当前约 38px，变化不大）；
     - 如需触控目标，菜单项和可点击区域按 48px；字段高度是否升到 48px 作为统一 token 再评估，不影响设置页行高优先 40px。
   - editable 模式保留基类 `paintEvent` 和 `QLineEdit` QSS，不强行接管。

2. **焦点与键盘**
   - `StrongFocus`；
   - 记录 `last_focus_reason_`，只有非 `Qt::MouseFocusReason` 才画 focus-visible 描边（与 `Md3Button` 一致）；
   - 保留 QComboBox 原生键盘行为：Tab 进入、Up/Down 切换、Enter/Space/Alt+Down 打开、Esc 关闭；
   - `QAccessible` 名称沿用 QComboBox 自身语义，不改变对象名和 `currentIndex` 属性。

3. **弹出菜单**
   - 保留 `QComboBoxPrivateContainer` / `QComboBoxListView` 原生路径，避免破坏 `tests/ui/funq_kit/widgets.py::select_combo_row` 的路径查找；
   - 把 `NoShadowQComboBox` 的弹窗标志逻辑并入 `Md3ComboBox`：
     - `Qt::NoDropShadowWindowHint | Qt::FramelessWindowHint`、`WA_TranslucentBackground`；
     - 每次 `showPopup()` 前确保标志生效（继承 Qt 延迟创建 popup 的现实）。
   - `view()->setItemDelegate(new Md3MenuItemDelegate(...))`；
   - 容器样式由 `QComboBox QAbstractItemView` 负责：`surface-container`、8px 圆角、无系统阴影；桌面 Qt 用 1px `outline-variant` 兜底边界；
   - 菜单项 delegate：
     - `sizeHint`：高度 48px，左右 16px padding；
     - 普通项文字 `on-surface`，hover/focus 状态层 8%/10%，圆角 4px（extra-small）；
     - selected 项尾部画 18–24px check 图标（`primary`），文字用 `primary` 或 `on-surface`，**不再画边框**；
     - disabled 项 38% 透明度；
     - 支持 `Qt::DisplayRole`/`Qt::DecorationRole`，保持当前 QComboBox item 数据模型；
     - 菜单宽度不小于字段宽度，超长文本省略。
   - 弹出定位、滚动条、向上/向下自动翻转继续交给 QComboBox 原生逻辑；仅做样式和 delegate，不重写弹出窗口管理。

4. **主题与刷新**
   - `paintEvent` 直接读取 `theme_style::CurrentThemePalette()`，与 `Md3Button` / `Md3SegmentedButton` 一致；
   - `changeEvent` 处理 `EnabledChange` / `PaletteChange` / `StyleChange` / `FontChange` 触发 `update()`；
   - 弹出菜单 QSS 通过 `ThemeManager` 重套样式表自动刷新；delegate 在 `paint` 时读取当前 palette/theme，避免缓存过期；
   - 材质模式（`backdropActive`）下不改变字段/菜单的 token：保持 `surface-container` 实色，符合 `qwindowkit.md` 的对比度约定。

### 5.3 状态与颜色映射表

| 状态 | 字段容器 | 描边 | 文字/箭头 | 状态层/说明 |
| --- | --- | --- | --- | --- |
| Enabled | Outlined：透明（透出所在 surface/card） | `outline` 1px | `on-surface` / `on-surface-variant` | 无 |
| Hover | 同上 | `on-surface` 1px | 同上 | `on-surface` 8% |
| Focus-visible | 同上 | `primary` 2px（向内绘制） | `on-surface` / `primary`（箭头） | `on-surface` 10% |
| Pressed | 同上 | `on-surface` 1px | 同上 | `on-surface` 10% |
| Open（popup） | 同上 | `primary` 2px 或 focus 规则 | 箭头旋转 180°，`primary` | 菜单浮起 |
| Disabled | 同上 | `on-surface` 12% 1px | `on-surface` 38% | 无交互态 |
| Error（预留） | 同上 | `error` 1px / 2px focus | `on-surface` / `error` | supporting/error text 用 `error` |
| Menu 容器 | `surface-container` | 桌面兜底 `outline-variant` 1px | `on-surface` | tonal elevation 2 |
| Menu item 普通 | 透明 | 无 | `on-surface` | 48px 高 |
| Menu item hover/focus | 透明 | 无 | `on-surface` | `on-surface` 8%/10%，4px 圆角 |
| Menu item selected | 透明 | 无 | `primary` / `on-surface` | 尾部 check，`primary` |
| Menu item disabled | 透明 | 无 | `on-surface` 38% | 无状态层 |

> 说明：Material 3 的 Text Field 标准高度是 56dp，菜单项是 48dp。本项目是桌面高密度界面，设置页已有外部行标签；字段视觉高度取 **40px 紧凑值**，菜单项保持 **48px** 以保证点击/触控和列表可读性。若后续有独立表单页，可增加 `SetVariant(Filled)` 和 56px 标准高度，而不是把所有设置页行高拉大。

### 5.4 类型与圆角 token

- 字段文字：14px（项目 body 字号档；MD3 对应 body-large 的紧凑映射），不能再用 QSS 里的固定 13px 作为唯一来源；
- 菜单项文字：14px，行高 24px；
- 容器圆角：`design_tokens::kRadiusMd`（8px，对应 MD3 `small`，与当前字段/菜单一致）；
- 菜单项 hover 圆角：`design_tokens::kRadiusXs`（4px，对应 MD3 `extra-small`）；
- 字段高度/菜单行高/间距先定义在 `md3_combobox.cpp` 内部常量；若其他 MD3 控件也需要，再提升到 `theme_style.h` 的 `design_tokens` 命名空间，避免提前制造无使用的公共 token。

### 5.5 全局 QSS 兜底

对于尚未迁移的原生 `QComboBox`（`gauges_page`、`tile_grid_page`、`ring_page`、`ribbon_gallery/mainwindow.cpp`、`log_panel.cpp` 以及未来外部使用），`input.qss` 做低风险对齐：

| 规则 | 当前 | 建议 |
| --- | --- | --- |
| `QComboBox` 容器 | `surface-container-high` + 1px `outline` | Outlined：`transparent` + 1px `outline`；保留圆角 8px |
| `QComboBox:hover` | 边框 `primary` | 边框 `on-surface`（或用 hover 预混合底近似状态层） |
| `QComboBox:focus` | 2px `primary` | 保留 2px `primary`（QSS 无法区分焦点来源，作为兜底） |
| `QComboBox:disabled` | 底色/边框不变 | 文字/箭头 `disabled-content`，边框按 12% 语义用弱化色 |
| `::drop-down` | 32px + 左侧分隔线 + 独立 hover 背景 | 去掉分隔线；宽度 40px、透明底、不再单独 hover |
| `::down-arrow` | 16×8 SVG | 沿用 SVG；24dp 显示尺寸，打开切换向上（QSS 兜底不做旋转动画） |
| `QAbstractItemView` | `surface-container-high` + `outline` 边框 | `surface-container` + `outline-variant` 1px 兜底，8px 圆角，8px 垂直 padding |
| `::item` | 10×14 padding、6px 圆角、2×4 margin | 16px 水平 padding、min-height 48px、圆角 4px |
| `::item:hover` | `surface-container-high-hover` | `surface-container-hover` 或预混合状态层 |
| `::item:selected` | `secondary-container` + 1px `primary` border | 去掉 border；兜底可用 `secondary-container` + `on-secondary-container`（自绘 delegate 用 check 表达） |

`#mainQuickAccessBar QComboBox` 的紧凑覆盖（标题栏 22px）保留，不参与这次 MD3 字段规范。

## 6. 落地步骤

1. **新增 `Md3ComboBox` 与 `Md3MenuItemDelegate`**
   - 文件：`src/widgets/md3_combobox.h/.cpp`，加入 `src/CMakeLists.txt`；
   - 吸收 `NoShadowQComboBox` 的弹窗标志逻辑；
   - `NoShadowQComboBox` 删除（内部无兼容包袱，直接改调用点），或保留一个空的兼容别名用于过渡（不推荐长期保留两个名字）。
2. **迁移调用点**
   - `app/qsdk_gallery/pages/settings/settings_page.cpp`（4 处）
   - `app/qsdk_gallery/pages/controls/controls_page.cpp`
   - `app/ribbon_gallery/pages/settings/settings_page.cpp`
   - 保持所有 `objectName`（`settings-ui-font`、`settings-ui-scale`、`settings-window-size`、`settings-log-level` 等）与控件库预览路径同步，funq 别名不失效；
   - 后续可把 `gauges_page`、`tile_grid_page`、`ring_page`、`log_panel`、`ribbon_gallery/mainwindow` 的原生 `QComboBox` 一并迁移；在此之前由 5.5 的 QSS 兜底。
3. **收敛 `input.qss`**
   - 按 5.5 修改全局规则；
   - 保持 `QComboBox QAbstractItemView` 容器规则，delegate 负责 item 的精细绘制；
   - 不再为自定义 `Md3ComboBox` 写一套重复的 `#objectName QComboBox` 样式。
4. **测试与验收**
   - 单元/探针：
     - `funq_settings`（字体/缩放/窗口大小/日志级别下拉，`select_combo_row` 路径不变）；
     - `funq_toolbox`（控件库的 Md3ComboBox 预览）；
     - `funq_ribbon`（ribbon 设置页窗口大小下拉）；
     - 运行 `ctest` 现有单测；
   - 人工/截图检查：亮/暗色、Mica/Acrylic/关闭材质、hover、键盘 Tab 焦点、鼠标点击焦点、展开/收起箭头、长文本省略、禁用态、菜单靠近窗口边缘/滚动、100%/150% DPI。
5. **文档**
   - 更新 `docs/guide/controls-toolbox.md` 或新增控件说明，记录 `Md3ComboBox` 取代 `NoShadowQComboBox` 的原因；
   - 记录“字段 40px 紧凑高度、菜单项 48px、不使用系统阴影”的桌面适配决策。

## 7. 风险与取舍

1. **QComboBox 内部弹出容器仍属于 Qt 私有实现**
   我们保留 `QComboBoxPrivateContainer` / `QComboBoxListView` 路径以兼容 funq 探针；若未来要完全自定义弹出窗口（多选、搜索、分组），应新做 `Md3Select` 而不是继续改内部类。
2. **QSS 与自绘不能同时控制同一个区域**
   `Md3ComboBox` 自绘字段后，`input.qss` 中针对 `QComboBox` 的字段规则只服务原生兜底；弹出菜单的子视图仍由 QSS 控制容器，delegate 控制 item，两者职责必须写清楚，避免以后又在 QSS 里加 item 规则打架。
3. **不做伪 MD3 的“过度包装”**
   不引入完整 Exposed Text Field 的 floating label / supporting text / error 组合，除非有独立表单需求；设置页保留外部行标签，字段只承担选择值展示。
4. **不追求 Qt Widgets 里的 spring 物理动画**
   用项目现有 `QVariantAnimation` + `OutCubic` 保持一致，避免引入额外依赖；MD3 的层级和状态优先于动效花样。
5. **材质模式保持实色**
   弹出菜单和输入字段不跟随卡片变透明玻璃，避免壁纸上对比度不可控；这是与项目既有 `qwindowkit.md` 规则一致的刻意取舍。

## 8. 参考文件

- 当前实现：`src/widgets/no_shadow_combobox.h/.cpp`、`src/resources/styles/base/input.qss`（144–236 行）、`src/theme/md3_palette.h`、`src/theme/theme_style.cpp`
- 自绘控件范例：`src/widgets/md3_button.cpp`、`src/widgets/md3_segmented_button.cpp`、`src/widgets/md3_switch.cpp`
- 主题与材质约定：`docs/plan/05-应用级主题协调器设计.md`、`docs/guide/qwindowkit.md`、`docs/guide/design-tokens.md`
- MD3 规范参考：`C:\Users\slamdd\.agents\skills\material-3\SKILL.md`、`references/component-catalog.md`（Menu、Text Field）、`references/typography-and-shape.md`、`references/color-system.md`
