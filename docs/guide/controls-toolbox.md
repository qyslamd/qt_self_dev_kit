# 控件工具箱（含 Toast 浮层演示）

## 结论

`控件工具箱` 一页把可复用的自绘控件和临时提示集中展示，Toast 浮层直接放在控件工具箱页的卡片里，不再单独占一个页面：

- 开关、悬停按钮、Material 3 按钮是自绘控件：动画、水波纹、状态层与手绘元素
  QSS 表达不了，所以继承 `QAbstractButton` 自己画
- 下拉使用 `Md3ComboBox`：继承 `QComboBox`，字段自绘 MD3 Outlined 样式，弹出菜单项由 delegate 绘制，并处理系统弹窗阴影
- Toast 是宿主窗口上的浮层，不是页面子控件；切换页签、窗口缩放都跟随正确

验证过的内容：

- `funq_toolbox`：点亮开关、点两个悬停按钮（计数到 2）、点五个 Md3Button（计数到 5）、
  切换下拉，状态同步
- `funq_toast`：在控件工具箱里点信息提示出现浮层且文案正确，2.8 秒后自动消失；错误提示
  文案切换正常

## Md3Switch（`widgets/md3_switch.*`）

- Material Design 3 Switch：52×32 轨道 + 16/24 随选中态变化的圆形手柄；
  控件尺寸 60×40，留出 4px 给 40px 状态层，避免圆被裁掉
- 关：轨道 `surface-container-highest` + 2px `outline` 描边 + `outline` 手柄；
  开：轨道 `primary` + `on-primary` 手柄；禁用按 MD3 12% 容器 / 38% 内容
- 状态层：hover 8%、focus/pressed 10%，40px 圆形跟随手柄移动，120ms 过渡；
  手柄位置与尺寸变化用 `QVariantAnimation`，220ms OutCubic
- 键盘焦点通过状态层表达，不再画额外虚线环；`WA_Hover` 负责 enter/leave

坑：`QAbstractButton` 的 `toggled` 在程序里 `setChecked(true)` 也会触发；
页面还没显示时（`!isVisible()`）直接把手柄落到目标位置，避免打开页面时播放一次初始化动画。

## HoverButton（`widgets/hover_button.*`）

- hover 进度是 `Q_PROPERTY(qreal hoverProgress)`，配 `QPropertyAnimation`
  220ms OutCubic，`paintEvent` 只读进度
- 文字随进度右滑 12px，颜色从基色混到白色；Primary 实心 accent，
  Secondary 浅底 + 细边框，未 hover 时可带前导图标
- 右侧手绘箭头随进度淡入；焦点虚线环与禁用态降透明度
- 配色默认取 `QPalette::Highlight/Base/Mid/Text`，可用 `SetAccentColor`
  覆盖

坑：`paintEvent` 里不要起动画；动画只在 `enterEvent/leaveEvent` 触发，
否则每帧重启动画，进度永远到不了 1。

## Md3Button（`widgets/md3_button.*`）

- Material Design 3 的 Filled / FilledTonal / Elevated / Outlined / Text 五种变体
- 悬停 0.08、键盘焦点 0.10、按下 0.10 的状态层叠加在容器之上；按下时从落点扩散
  400ms 水波纹，裁剪到圆角路径内
- 键盘 Tab 焦点画虚线环，鼠标点击得到的焦点不画；禁用态整体 0.38 透明度
- 默认配色直接取 MD3 角色：Filled 用 `primary` / `on-primary`，
  FilledTonal 用 `secondary-container` / `on-secondary-container`，
  Elevated 用 `surface-container-low` / `primary` + 柔和阴影，
  Outlined 用透明底 + `primary` / `outline`，Text 用透明底 + `primary`；
  可用 `SetContainerColor` / `SetContentColor` / `SetStateLayerColor` / `SetOutlineColor` 覆盖，
  切换变体会清空覆盖恢复主题默认
- 固定高度 40，圆角默认全圆角（高度/2），可用 `SetCornerRadius` 改半径
- 工具箱卡片 `toolbox-md3-card` 展示五种变体、禁用态和点击计数

## Md3ComboBox（`widgets/md3_combobox.*`）

- `QComboBox` 子类，保留现有模型、键盘操作和弹出容器；非 editable 时字段完全自绘
- Outlined 字段：透明底 + `outline` 1px 描边，hover 改 `on-surface`，键盘焦点 / 弹出时 `primary` 2px（向内绘制不撑布局）
- 状态层：hover 8%、focus 10%、pressed 10% `on-surface`，用 `QVariantAnimation` 做 120ms 过渡
- 尾部箭头是字段内的 24px trailing icon，无左侧分隔线；弹出时 180° 旋转
- 弹出仍走原生 `QComboBoxPrivateContainer::QComboBoxListView`，保留 `funq select_combo_row` 的路径兼容；菜单项用 `Md3MenuItemDelegate`：48px 行高、hover/focus 状态层、选中项尾部 check，不再画色块 + 1px 边框
- 原 `NoShadowQComboBox` 的 `NoDropShadowWindowHint` / `FramelessWindowHint` / `WA_TranslucentBackground` 逻辑并入本控件
- 原生 `QComboBox` 仍由 `input.qss` 的 `.QComboBox` 规则兜底（类选择器不命中 `Md3ComboBox` 子类）

## Toast（`widgets/toast.*`）

接口只有两个：

```cpp
enum class ToastKind { kInfo, kSuccess, kWarning, kError };
void ShowToast(QWidget* host, const QString& text, ToastKind kind = ToastKind::kInfo,
               int duration_ms = 2200);
```

- 浮层是宿主窗口的子控件（`toast-overlay`），底部居中、`WA_TransparentForMouseEvents`
- 同一宿主只保留一个实例：`findChild` 复用，重复调用更新文案并重置计时
- 出现 140ms 淡入，停留 `duration_ms`，200ms 淡出后 `hide()`
- 宿主 Resize 时在事件过滤器里重算位置，不会跑到窗口外
- 自带只读 `text` 属性，funq 可直接断言提示内容

坑：

1. **类定义写在 `.cpp` 时别忘了 `#include "toast.moc"`**，否则 `Q_OBJECT`/
   `Q_PROPERTY` 不生效（funq 读不到 text）。
2. 浮层不要用 `Qt::Tool`/顶层窗口：它应该跟着宿主走，而且要能被
   `findChild` 按 objectName 找到；子控件 + `raise()` 足够。
3. 浮层要 `WA_TransparentForMouseEvents`，否则会挡住底部按钮的点击。

## 外部驱动

别名表里已登记：

```
toolbox_page / toolbox_switch / toolbox_primary / toolbox_secondary / toolbox_combo
toolbox_md3_filled / toolbox_md3_tonal / toolbox_md3_elevated / toolbox_md3_outlined /
toolbox_md3_text / toolbox_md3_disabled / toolbox_md3_value
toolbox_toast_info / toolbox_toast_success / toolbox_toast_warning / toolbox_toast_error
toast_overlay
```

`funq_toolbox`（端口 9024）与 `funq_toast`（端口 9025）两个用例覆盖了
“控件状态变化”和“浮层出现/自动消失”两类断言，后续加控件照这个写法补。
