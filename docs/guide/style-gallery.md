# 样式墙（控件样式总览）

## 它解决什么

底座样式表分十个部件文件（button / input / itemview / scrollbar / container /
menu / progress / label / tab / widget），但这些文件到底覆盖了哪些控件、每个
控件长什么样，只能靠读 QSS 去猜。

样式墙把这件事变成"看得见"：左侧用垂直标签条分类，中间摆该类控件，右侧同时
显示这一类对应的 QSS 原文。改完样式刷新就能对比，不用翻文件。

## 结构

```
pages/gallery/
  style_gallery_page.*   三栏：垂直标签条 + 分页 + QSS 源码面板
```

```mermaid
flowchart LR
    A[垂直标签条<br/>Firefox 外观] -->|currentChanged| B[QStackedWidget]
    A --> C[读 qss/&lt;theme&gt;/&lt;类&gt;.qss]
    C --> D[QTextEdit 只读显示]
    B --> E[控件示例页]
```

九个分类与底座文件一一对应：按钮 / 输入 / 视图 / 滚动条 / 容器 / 菜单 /
进度 / 文本 / 标签页。

版面是三栏可拖动的分割器（QSplitter）：左侧分类轨道、中间内容、右侧源码。
内容区按"卡"组织——每类底座文件一张或多张卡，卡里是若干「控件 + 状态说明」
的格子；标题、说明、状态标签三级文字用令牌里的字号，卡片用 `@radius-lg` 与
1px 描边。这层观感借的是 design-md 那类设计文档的写法：卡片承载分组、说明
压低一档、控件与状态标签成对出现。

两个实现细节：

- **每个分类页自己套一层 QScrollArea**（`pageScroll=true`）。页面本身大小固定，
  内容长了在内部滚，不去和外层"页面滚动容器"抢。
- **源码从运行时目录读**：`applicationDirPath()/qss/<theme>/<类>.qss`，和程序
  实际套用的是同一份文件，改样式不重编。切主题时 `PaletteChange` 里重新加载。
- **源码面板的纸色和字色走 QSS**（`@surface` / `@ink`），只有语法高亮的颜色
  在 `ApplySourceTheme()` 里按主题给两套，浅深各一——同一套颜色在另一种底色上会糊。
  主题切换走 `showEvent` 与 `PaletteChange` 两条路刷新。

## 页内标签条为什么是 Firefox 外观

顶层标签条的外观由配置决定（chrome / puzzle），是**进程级共享**的一份。
页内这条不能跟着配置变，所以 `CreateTabBarStyle` 加了一个重载：
可以传自己的 `TabAppearance`，样式接管所有权，其余绘制逻辑照用。

Firefox 外观就是"整块圆角 + 四周留白"——看起来像一排独立按钮，和顶部的连体
标签区分开，一眼能看出这是页面内部的导航。

## 源码面板

右侧源码面板是只读的 `QTextEdit`，等宽 Consolas、12px。底色、文字和选中色交给
QSS 令牌；语法高亮是 `CssHighlighter`（`QSyntaxHighlighter` 子类）：

- 先扫出注释范围（支持跨行），后面的规则跳过这些位置，避免把注释里的冒号、
  分号重新染色
- 选择器到 `{` 之前、属性名到 `:` 之前、值从 `:` 到 `;`、`@` 规则、标点各一色
- 颜色在 `ApplySourceTheme()` 里按主题给两套，`showEvent` / `PaletteChange` 刷新

早期这里用过 QScintilla 2.11.3（GPL v3，213 个编译单元，还带一个 2.9MB 归档）。
实际只用到"只读 + 行号 + CSS 高亮"，换成 Qt 自带控件后省掉了许可决策和首次
编译时间；代价是没有行号槽，长文件靠滚动条定位。

## 受限于 QSS 的部分

`:hover`、`:pressed`、`:focus` 这些伪状态**没法从外部强制**，所以页面里能
稳定展示的只有：正常态、`setEnabled(false)`、`setChecked(true)`。想看悬停和
按下，得真的用鼠标去指、去按。

这也意味着：如果以后拿它做视觉回归基线，静态三态可以自动截图比对，交互态
不行——要么人工看图，要么用 funq 真点一下再截。

## 外部驱动

别名：`style_gallery_page`、`gallery_tabs`、`gallery_source`。
页面暴露只读属性 `sourceText`，funq 可以直接断言"右侧当前显示的是哪份 QSS"。
