# 聚光灯引导（遮罩 + 气泡）实现记录

## 结论

`引导演示` 页用最小代价复刻了“聚光灯式引导”：

- 几何是**纯函数**（`PlaceBubble` / `PlaceMask`），逐分支单测
- 遮罩是**窗口级顶层浮层**（`Qt::Tool` 子窗口），不会被子控件裁剪
- 页面只负责“算矩形、推进步骤”，遮罩只负责“画洞、放气泡”

验证过的内容：

- 点击“开始引导”出现遮罩，三个步骤依次高亮按钮、输入框、卡片
- 最后一步按钮变“完成”，结束后遮罩隐藏
- `funq_guide` 用例通过：开始 → 三步推进 → 结束，全程不碰真实鼠标

## 结构

```
pages/guide/
  tour_geometry.*   纯几何：PlaceBubble / PlaceMask（只依赖 QtCore）
  tour_overlay.*    遮罩：半透明底 + 挖洞 + 虚线框 + 锚点动画
  tour_bubble.*     气泡：标题、说明、步骤号、上一步/下一步/跳过
  guide_page.*      页面：三个靶控件、步骤表、顶层浮层生命周期
tests/tour_geometry_test.cpp
```

```mermaid
flowchart LR
    A[GuidePage 步骤表] --> B[算靶控件全局矩形]
    B --> C[换算到遮罩局部坐标]
    C --> D[TourOverlay 开洞/动画]
    C --> E[PlaceBubble 摆气泡]
    D --> F[TourBubble 显示文案]
```

## 两个纯几何函数

`PlaceBubble(anchor, bubble, viewport, gap)`：

- 空锚点（纯讲解步）→ 视口居中，侧边返回 `kCentered`
- 非空：比较四向剩余空间，放得下的方向里挑最大；同等空间按 右、左、下、上
- 都放不下：落回空间较大的一侧，再钳进 `[20, 视口 - 20 - 气泡]`
- 缝 `gap` 由调用方给，不写死，避免和布局边距脱钩

`PlaceMask(host, minimum, screen_available)`：

- 遮罩 = 宿主矩形 ∪ 以宿主中心为中心的“最小视口”，再裁到屏幕可用区
- 为什么要放大：宿主比气泡还小时（登录框、小弹窗），四个方向都塞不下气泡，
  只能把遮罩撑大，气泡才能摆得下

## 坑

1. **`QRect::center()` 向下取整。** 宽 200 的矩形 400..599 的中心是 499 而不是
   500；摆气泡与测试期望都按这个口径算，否则差 1px 的断言会挂。
2. **遮罩必须是顶层窗口。** 放进页面布局会被页面裁剪，也无法覆盖标题栏；
   这里用 `Qt::Tool` + 父窗口，主窗口移动/缩放时在事件过滤器里跟着改几何。
3. **坐标要统一。** 靶控件用 `mapToGlobal` 取全局矩形，再减去遮罩全局左上角
   换成局部坐标；遮罩、气泡只认局部坐标。
4. **点空白退出、点洞口不算。** `mousePressEvent` 里逐个目标矩形判，不能合并
   并集——多靶时两块之间的空白如果也算“在目标上”，引导就关不掉了。
5. **切换页签/隐藏窗口要收尾。** 页面 `hideEvent` 里关掉遮罩，否则浮层会留在
   别的页面上；宿主 `Hide` 事件同理。
6. **动画与命中分离。** `shown_anchor_` 是动画当前值（画洞、命中用），
   `anchors_` 是本步目标（气泡摆位用）；两者在动画期间不同。

## 外部驱动（funq）

两个层面：

**1. 点页面按钮推进**：`funq_target.alias` 里给遮罩与气泡按钮留了别名
`tour_overlay / guide_bubble / guide_next / guide_prev / guide_skip`，
`funq_guide` 用例靠它们走完三步。

**2. 桥接层 `TourBridge`**（`pages/guide/tour_bridge.*`）：页面构造时挂在
主窗口上的 0 尺寸普通子控件，暴露两个 `Q_INVOKABLE` 槽：

```cpp
QVariant showHighlight(const QVariant& params);  // {"path"|"name","title","text"}
QVariant hideHighlight(const QVariant& params);
```

- `path` 用 funq 那种完整路径（`MainWindow::...::toolbox-primary`），
  `name` 是 objectName（窗口内递归 `findChild`）
- 返回 `{"ok","message","rect","overlay"}`，`rect` 是目标全局矩形（整数键）
- 目标必须可见且尺寸非空，否则返回 `ok=false` 并给原因
- 被动模式：气泡只留标题/说明，不显示步骤号与按钮；点空白仍然退出
- 别名：`guide_bridge` / `guide_bridge_overlay`；`funq_guide_bridge`
  用例不点页面按钮，直接用 `call_slot` 高亮工具箱页的控件

坑：

1. **槽名必须与脚本调用完全一致。** funq 用 `QMetaObject::invokeMethod`
   按名字找，`ShowHighlight` 与 `showHighlight` 是两个名字；对外契约统一用
   小驼峰。
2. **返回值里别直接放 `QRect` 等自定义类型。** funq 的 JSON 编码不认识，
   服务端会直接关掉这条连接，客户端表现为「NoResponseFromApplication，
   疑似崩溃」。矩形拆成 `x/y/width/height` 四个整数再返回。
3. 桥接控件必须**可见**，funq 的 `client.widget()` 会等到 `visible=True` 才返回。
   0 尺寸普通子控件满足这一条（父窗口可见它就可见），而 `Tool` 窗口一旦
   `hide()` 就再也不可见——脚本会卡在等属性直到超时。早先的写法是 Tool 窗口
   加 `hide()`，`funq_guide_bridge` 因此一直红；改成普通子控件后通过。
