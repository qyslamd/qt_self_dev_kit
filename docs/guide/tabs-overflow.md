# 标签很多时的滚动与标题栏拖动

## 结论

标签条外面套一层滚动容器（`src/app/ui/tabs/tab_scroll_frame.*`），两端箭头由它
自己提供，`QTabBar` 的 `usesScrollButtons` 关掉。这样按钮样式完全可控，也不会和
自定义标签绘制抢位置。

验证过的内容（临时把页面加到 51 个）：

- 顶部模式：可见 首页～页面 8，左右各一个白色箭头；点右箭头依次滚到
  页面 5～13；最右侧与系统按钮之间保留 40px 空白，能按住拖窗口
- 左侧模式：上下箭头分别出现，点下箭头从 页面 1 滚到 页面 3～10
- 「关于」「设置」固定在最后，滚到末尾可见
- 恢复三页后 `funq_smoke` 通过

## 为什么要外部箭头

`QTabBar` 自带的滚动按钮有两个问题：

1. 它是内部 `QToolButton` 子控件，几何由 `QStyle` 的子元素矩形决定。本仓标签条
   用的是自绘 `QProxyStyle`，底座 `QStyleSheetStyle` 因为没有 `QTabBar` 规则而
   返回空矩形，按钮会和标签重叠。
2. 想用 QSS 给它加箭头时，虽然能命中（实测把背景涂红能看到按钮），但按钮仍浮在
   标签绘制之上，透明背景下会露出半个标签图标。

横竖两种方向都受这个影响，所以统一交给外层容器：容器只做「裁切 + 平移 + 两端
按钮」，标签条本身仍按正常几何排版。

## 结构

```mermaid
flowchart LR
    A[TabScrollFrame] --> B[上一个按钮]
    A --> C[可见区 QWidget]
    A --> D[下一个按钮]
    C --> E[QTabBar<br/>宽度等于全部标签总宽]
```

- 可见区宽度变化时重算：内容长度取 `QTabBar::sizeHint()`，超出才显示按钮
- 按钮一次滚 240px（约三个标签），到头自动禁用
- 切页时 `EnsureTabVisible` 把选中的标签滚进视野

## 坑

1. **基类构造时还没有页面。** `BuildUi` 在派生类 `AddPage` 之前执行，
   这时 `sizeHint()` 的高度是 0，直接用它设容器高度会让标签条彻底不可见。
   顶部高度用常量 36（与标题栏一致）。
2. **加页面要通知容器。** `QTabBar` 没有公开的标签增删信号（`tabInserted` 是
   protected），`AddPage` 里显式调 `TabScrollFrame::Refresh()` 重算内容长度。
3. **构造期的 `currentChanged` 会把滚动量算歪。** 标签条还没显示时 `tabRect()`
   不可靠，`EnsureTabVisible` 里先判断 `isVisible()` 和是否真的溢出，否则会出现
   首屏标签被裁掉半截。
4. **标题栏扩展区要能变宽。** `title-extra` 改成 `Expanding` 并去掉 `addStretch`，
   滚动容器才能跟着窗口变宽；最右侧保留 40px 空白专门给拖动。
