# 自绘提示气泡

## 要解决的问题

Qt 自带的 `QToolTip` 改得了圆角和底色，改不了两件事：**没有指向锚点的尾巴**、
**没有动画**。图标按钮（标签上的叉、标题栏那几个）没有文字，读者需要的是"这是
哪个"，一条尾巴比一个底色更有用。

## 怎么接进来的

文案来源不变：控件照旧 `setToolTip(text)`。区别只在显示环节：

```mermaid
flowchart LR
    A[鼠标悬停] --> B[Qt 发出 QEvent::ToolTip]
    B --> C{应用级事件过滤器}
    C -- 开关打开 --> D[读 widget->toolTip<br/>自绘气泡并吃掉事件]
    C -- 关掉 --> E[交给 Qt，弹默认 QToolTip]
```

- `TooltipBubble::Install()` 在 `qApp` 上装一次事件过滤器，由两种窗口壳
  （`MainWindowBase` / `RibbonMainWindowBase`）构造时自动调用
- 拦到 `QEvent::ToolTip` 就读被悬停控件的 `toolTip()`，有文字就自己显示、
  返回 `true` 把事件吃掉——原生提示就不会再弹
- 配置 `appearance/custom_tooltip`（设置页「自绘提示气泡」）关掉时直接返回
  `false`，什么都不拦，回退到系统默认

## 气泡本身

- 形状：圆角矩形 + 一枚带肩部的尾巴，整条轮廓用一条 `QPainterPath` 画完。
  尾巴两侧是三次贝塞尔曲线，根部与主体边线水平相切；不用三角拼接，避免
  接缝和尖角折痕
- 投影：顶层窗口四周留 16 像素透明边距，在 `paintEvent` 里把气泡轮廓填成
  alpha 位图，用三次方框模糊近似高斯，向下偏移后画在气泡下面。不用
  `QGraphicsDropShadowEffect`，原因见下文「坑」；定位时把边距扣掉，尾巴尖
  仍然贴着锚点
- 位置：优先放锚点**下方**，下面不够才翻到上方；水平居中后再钳进屏幕可用区；
  尾巴尖对着锚点中心，但不跑出圆角与尾巴肩部
- 配色：中性底色，不跟强调色走。深色主题 `#24262B`、浅色主题白色，配
  11% 左右透明度的细边框（深色白边、浅色黑边）和对应前景色。强调色气泡落到
  大块强调色（选中标签、主按钮）上会融成一片，换成中性底色从根上避开
- 尺寸：字号取 `design_tokens::kFontCaption`，左右内边距 14、上下 9，
  圆角 10，尾巴高 14、根部半宽 13，最长 187 像素；正文按 `QTextLayout` 在整词
  边界换行，单个词比行宽还宽时允许任意位置断开，不省略文案；气泡高度随行数增加，
  每行居中

## 行为细节

气泡是 `Qt::ToolTip | FramelessWindowHint` 的顶层窗口，带
`WA_TranslucentBackground`、`WA_TransparentForMouseEvents`、
`WA_ShowWithoutActivating`。三条缺一不可：透明底才画得出圆角；不接鼠标否则
鼠标一进气泡就触发 Leave、开始闪烁；不抢焦点否则会把当前控件弄丢。

显示期间的事件处理：

- `Leave` → 120 毫秒后检查指针落点。**落在另一个带提示的控件上就继续留着**，
  等它的 `ToolTip` 事件到来，气泡直接滑过去；落到别处才收起
- 换锚点时气泡不重建，用 `QPropertyAnimation` 在 180 毫秒内从旧位置滑到新位置
- `MouseButtonPress` / `Wheel` / `KeyPress` / `WindowDeactivate` → 立刻收起

第二条是这段逻辑里唯一不显然的地方。Qt 的提示延迟（约 700 毫秒，实测有时更久）
比"离开就收起"的直觉慢得多：如果 `Leave` 后立刻隐藏，等新提示事件来时气泡早没了，
只能重新弹出，看起来是跳一下而不是滑过去。所以收起要"看落点"，而不是"看时间"。

## 坑

1. **窗口必须是前台，Qt 才发 `QEvent::ToolTip`。** 用脚本验证时先
   `SetForegroundWindow`，否则鼠标移过去什么都不会发生——这不是气泡的问题。
2. **`setToolTip` 不能省。** 它是可访问性的一部分，屏幕阅读器读的就是它；
   自绘气泡只是换了个画法。
3. **单实例。** 同一时刻只该有一个气泡；`Instance()` 里建一个常驻对象，
   换锚点原地更新，比每次 new 一个窗口省事，也不会出现两个气泡叠着。
4. **顶层透明窗口别挂 `QGraphicsDropShadowEffect`。** 效果把脏区往外扩了
   一圈模糊半径，宽高都大于窗口本身，Windows 的 `UpdateLayeredWindowIndirect`
   收到越界矩形会报「参数错误」，控制台反复刷
   `UpdateLayeredWindowIndirect failed ...`。阴影改成在 `paintEvent` 里自己
   填 alpha 位图再方框模糊，既没有越界脏区，绘制结果也和原来一致。

## 验证

- 悬停标签上的叉：气泡出现，文字「关闭」，尾巴指向叉
- `--set appearance/custom_tooltip=false` 再悬停：自绘气泡不出现，回退到系统提示
- `TooltipBubble` 暴露只读属性 `text`，funq 可以直接断言气泡内容
- `tests/ui/probe_tooltip.py`（`funq_tooltip`）：开启自绘提示后向设置页开关
  投递真实 `ToolTip` 事件，断言气泡可见、文案正确、尺寸非零，点击后收起；
  再对顶层标签投递事件，断言气泡文案等于标签标题；关闭配置后断言不再显示
- 外观验证：在深色、浅色主题与强调色下各悬停一次，确认尾巴平滑、阴影不
  被窗口边界裁切、文字居中；长中文提示按字换行成多行、长英文提示按词换行，
  单个超长单词也能断开，气泡高度随行数增加且不出现省略号
- 开启窗口材质（云母/亚克力）后反复显示气泡，用
  `QT_FORCE_STDERR_LOGGING=1` 启动程序并重定向 stderr，确认日志里不再出现
  `UpdateLayeredWindowIndirect failed`
