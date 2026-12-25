# 主窗口基类与业务扩展

## 结论

原来的 `MainWindow` 拆成两层：

- `MainWindowBase`（`src/shell/mainwindow_base.h/.cpp`）：无边框窗口代理、
  标题栏、标签条、左/右侧可收起抽屉、重启提示条。
- `MainWindow`（`app/qsdk_gallery/mainwindow.h/.cpp`）：本应用只做一件事——用
  `AddPage` 登记首页、关于、设置三页。

写实际业务时派生 `MainWindowBase`，把页面换成自己的即可，不用碰窗口框架。

> 库还提供第二种独立的窗口壳 `RibbonMainWindowBase`（基于 SARibbon 功能区），
> 由应用层选择；两套壳不互相继承。见 [ribbon-shell.md](ribbon-shell.md)。

验证过的内容：

- `funq_smoke` 通过：页面临时增加/切换、标签拖动重排、顶部/左侧/右侧位置切换、
  重启提示条都正常
- 切换标签位置后页面对象不重建：设置页里改位置，再改回来，设置页状态还在

## 职责划分

| 能力 | 放哪 | 说明 |
| --- | --- | --- |
| 无边框拖动/缩放、双击最大化 | 基类 | QWindowKit 的窗口代理 |
| 系统按钮、应用图标、原生系统菜单 | 基类 | 图标左键弹 Windows 菜单 |
| 标签条与页面栈 | 基类 | 位置（顶部/左侧/右侧）读配置，随时重建布局 |
| 标签溢出滚动 | 基类 | 外层 `TabScrollFrame` 提供两端箭头，见 [tabs-overflow.md](tabs-overflow.md) |
| 侧栏抽屉的收起/悬停展开 | 基类 | 顶部模式不出现；面板顶部有 pin/un_pin 固定按钮，图标按主色反色染 |
| 重启提示条 | 基类 | 监听 `kConfigRestartRequiredKeys`（只剩界面缩放与 funq 两个键） |
| 主题即时生效与系统跟随 | 基类 | 订阅 `configChanged` 重套样式表；持有常驻 `QWK::StyleAgent` 跟随系统深浅色 |
| 有哪些页面、页面内容 | 业务 | `AddPage` 登记 |

## 公开接口

```cpp
void AddPage(const QString& title, QWidget* page, const QIcon& icon = QIcon());
int PageCount() const;
QWidget* PageAt(int index) const;
int CurrentPage() const;
void SetCurrentPage(int index);

void AddTitleBarWidget(QWidget* widget);  // 扩展区，鼠标事件不会被标题栏拖动吞掉
void SetTitleVisible(bool visible);

QTabBar* TabBar() const;            // 确需深度定制时再用
QStackedWidget* PageStack() const;
```

页面对象交给窗口管理：`AddPage` 会把它放进页面栈并建标签，标签顺序就是
登记顺序。`RebuildUi()` 是 protected，只有确实要重建框架时才调用；切换标签
位置已经自动触发。

## 派生示例

```cpp
class TicketWindow : public MainWindowBase {
    Q_OBJECT
public:
    explicit TicketWindow(QWidget* parent = nullptr) : MainWindowBase(parent) {
        setWindowTitle(QStringLiteral("工单系统"));
        resize(1280, 800);

        AddPage(QStringLiteral("工单"), new TicketPage(this),
                QIcon(QStringLiteral(":/icons/ticket.svg")));
        AddPage(QStringLiteral("设置"), new SettingsPage(this),
                QIcon(QStringLiteral(":/icons/settings.svg")));
        SetCurrentPage(0);

        // 标题栏里放业务控件（刷新按钮之类）
        AddTitleBarWidget(new RefreshButton(this));
    }
};
```

## 为什么页面栈不跟着布局重建

切换标签位置会重建中央区，旧做法连页面一起删掉再 new 一遍，页面里的状态
（滚动位置、表单内容）全丢。现在页面栈在基类构造时创建一次，重建时先摘出来
再挂到新布局上：

```mermaid
flowchart LR
    A[配置变化 tab_position] --> B[记下当前页索引]
    B --> C[页面栈脱离旧中央区]
    C --> D[重建标签条与布局]
    D --> E[页面栈挂到新布局]
    E --> F[恢复到原索引]
```

## 坑

1. **重建前必须先 `stack_->setParent(nullptr)`。** `setCentralWidget` 会删掉
   旧的中央区，页面栈若还挂在里面会一起被删。
2. **新控件默认隐藏。** 重建后 `tabs_`、侧栏面板要显式 `show()`，否则切到
   垂直标签时标签条不见。
3. **配置信号只连一次。** 重启提示条在每次重建时换新，监听
   `configChanged` 的连接放在构造函数里；放在建提示条的地方会随重建越连越多。
4. **重建期间成员指针是滞后的。** `BuildUi` 末尾才给 `tabs_` 赋值，之前调用
   `UpdateTabIcons()` 会因成员为空直接返回。表现是切换标签位置后标签先没有
   图标、竖排行高偏小，点一下标签才恢复。图标这类更新函数显式接收标签条指针，
   不要依赖成员赋值顺序。
5. **悬停动画会打断固定收起的动画。** 收起固定侧栏时如果鼠标移进面板，
   `Enter` 会把 `side_reserving_` 关掉并把面板当作悬停抽屉展开再缩回；此时
   布局占位就停在中断时的中间宽度，面板与内容之间露出一条默认底色的竖条
   （浅色下像 `#f7f7f9` 的缝）。现在 `Enter`/`Leave` 都会先把占位钉回窄栏宽度。

## 页面要不要滚动容器由业务决定

`AddPage` 只负责把传入的控件放进页面栈并建标签，不默认套 `QScrollArea`。
需要可滚动时由业务自己包一层再登记；示例应用在
`app/qsdk_gallery/mainwindow.cpp` 的 `WrapPageScroll()` 里做这件事：
`widgetResizable`、无边框、滚动条按需出现，`objectName` 取 `<页面名>-scroll`，
并设 `pageScroll = true`。自带滚动或需要铺满内容区的页面（例如文档中心）
直接把页面传给 `AddPage`，不再包。

为什么：页面的最小高度会撑住整个窗口的最小高度，内容一多窗口就再也拖不小。
套上滚动区之后，页面的最小尺寸只影响滚动内容，窗口本身的最小值降到
254×129 这种量级，用户想拖多小都行，装不下就滚动。

三个副作用值得知道：

1. **funq 路径多一层**：页面成了滚动区 viewport 的子控件，路径从
   `content-stack::settings-page` 变成
   `content-stack::settings-page-scroll::qt_scrollarea_viewport::settings-page`。
   滚动区的 objectName 取 `<页面名>-scroll`，别名表按这个规则同步改过了。
2. **边框与卡片由动态属性声明**：底座 `QScrollArea` 默认透明、无边框，
   不会给所有滚动区套卡片。页面滚动容器加 `setProperty("pageScroll", true)`，
   项目层 QSS 用 `QScrollArea[pageScroll="true"]` 单独控制它的底色和圆角；
   业务自己用的 QScrollArea 要卡片外观时按自己的 objectName 显式声明。
3. **卡片底色落在这一层**：滚动区设了 `QPalette::NoRole` + viewport 不自动
   填充，卡片底色和圆角由滚动容器自己画，页面保持透明。为什么不能画在内容栈
   上，见下一节。

## 画布与内容卡片

窗口底色是 MD3 `surface-container-lowest`，内容区是一张浮在上面的圆角卡片。
标题栏、左侧栏使用 `surface-container`，与画布形成 MD3 表面层级。

```mermaid
flowchart TB
    A["QMainWindow<br/>background-color: @md-surface-container-lowest"] --> B["central-area<br/>透明"]
    B --> C["content-area<br/>透明，留边由 UpdateContentMargins 设"]
    C --> D["content-stack / banner-host<br/>透明"]
    D --> E["页面滚动容器<br/>卡片底色 + 圆角 10"]
    E --> F["页面<br/>透明"]
```

四个落点，前三处改 QSS（`styles/app.qss`），留边在 C++，都不碰
`QPalette`：

1. **画布**：`QMainWindow { background-color: @md-surface-container-lowest; }`。
   调色板的 `Window` 已由 MD3 `surface` 接管——它管的是"默认控件长什么样"，
   菜单、输入框都靠它，改它会波及所有没声明背景的控件。
2. **留边**：内容列 `content-area` 的布局 `content_layout_` 统一设
   `contentsMargins`，同时管侧栏占位和画布边框：普通窗口四边留 1px，贴标题栏
   或侧栏的那一边留 0；最大化与全屏时边框全部为 0，只保留侧栏占位。横幅和
   页面栈共用这层留白，不再分别维护边框边距。QSS 的 `margin` 也会落在内容栈
   的内边距上，和 `contentsMargins` 只能留一处，否则哪一处生效取决于赋值
   顺序，很难查。
3. **卡片**：`QScrollArea[pageScroll="true"] { background-color: 卡片色;
   border-radius: @radius-md; }`。底色和圆角必须画在**滚动容器**上：
   画在内容栈上会被方形的滚动容器连同页面整个盖住，看起来像没生效。
4. **页面去底**：`#home-page`、`#guide-page` 等 8 个页面不再声明背景（默认
   透明），否则页面的方角同样会盖住圆角。

滚动条要另算：底座 `QScrollBar` 的轨道是实色，贴着卡片右边缘会把圆角压成
一条灰边。项目层用 `QScrollArea[pageScroll="true"] QScrollBar:vertical/horizontal`
把轨道改透明，并给把手留 2 像素内缩。

留边和圆角要一起看：留边为 0 时，圆角会在窗口四角切出画布色的三角；
留边等于圆角时，圆角正好切在卡片边上，看起来最干净。

## 横幅与侧栏内边距

窗口级提示统一走 `BannerHost`（`widgets/banner.h`）：调用方只给一句 `BannerSpec`，
摆放、排序和页面留白都由壳层负责。

```cpp
BannerSpec spec;
spec.id = QStringLiteral("funq-notice");   // upsert 键，同时是 objectName
spec.text = ...;
spec.kind = BannerKind::kWarning;          // info / warning / action
AddBanner(spec);                           // 同 id 再调就是更新
RemoveBanner(QStringLiteral("funq-notice"));
```

外观默认由项目层 QSS 的 `BannerBar` 类规则按 `bannerKind` 给出：任何新 id 加进来
都有底色和字色，要特殊配色再按 id 覆盖（id 选择器比类选择器更具体）。
类选择器依赖 `Q_OBJECT`，`BannerBar` 有；自定义控件没有它时类型选择器不生效。

两个现成的横幅都只是调用方：

| 横幅 | 谁加的 | 什么时候出现 |
| --- | --- | --- |
| 调试提示（`funq-notice`） | `MainWindow` 订阅 `funq_embed` 回调 | 服务端开着 / 被外部控制 |
| 重启提示（`restartHintBar`） | `MainWindowBase` 的配置监听 | 改了需要重启的键 |

壳层不认识 funq：`MainWindow` 拿到回调后自己决定文案和种类，调 `AddBanner`。

摆放由两个配置决定，设置页可改、即时生效：

- `appearance/banner_anchor`：`top` / `bottom`，横幅组贴在内容列顶部还是底部
- `appearance/banner_growth`：`down` / `up`，新横幅加在组内的下方还是上方

`BannerHost` 空的时候整体隐藏，页面栈不会因为一个空容器多出 4 像素间距。
容器在构造函数里创建、`BuildUi` 里只重新挂到内容列两头，所以切标签位置不会
丢横幅，也不再需要"重建后按状态再显示一次"的补丁。

竖标签模式下侧栏是浮层，内容列用左内边距给它让位：

```cpp
content_layout_->setContentsMargins(
    side_pinned_ ? design_tokens::kSideExpandedWidth : kSideRailWidth, 0, 0, 0);
```

固定展开/收起时内边距跟着动画走（`UpdateContentInset`）；悬停抽屉只动面板，
内边距钉在窄栏宽度，内容不跟着跳。

这里以前是一个宽度跟着侧栏变的空控件（`side_spacer_`）。它只给页面栈那一行
占位，横幅不在它后面，左半边就被面板盖住，提示文字从中间开始显示。现在留白
由内容列统一给，横幅和页面栈一起躲开侧栏。

横幅和页面栈都在同一列里，外圈 1px 画布边框由 `UpdateContentMargins` 统一
加在内容列布局上；横幅出现时只靠内容列自身的间距 `design_tokens::kSpaceXs`
与下方卡片隔开，不再需要单独计算页面栈上下留白。

## 首页与按需页面

第一个 `AddPage` 的页面是首页，**常驻且不可关闭**；其余页面由业务按需创建。
标签可以拖动，所以首页按对象识别，不依赖下标 0：关闭当前页回到的是首页的
实际位置，关闭按钮也只挂给非首页。

- 首页是一排卡片（`pages/home/home_page.*`），点卡片只发 `PageRequested(id)`，
  建不建、建哪个由窗口决定——首页不需要知道别的页面怎么构造
- `MainWindow` 里维护一张 `PageSpec` 清单（id / 标题 / 说明 / 图标 / 工厂），
  打开时查重：已开着就切过去，没开就用工厂造一个再 `AddPage`
- 标签右侧的叉是自绘的 `TabCloseButton`（16×16，悬停描一圈淡色圆），
  点击调基类的 `RemovePage(page)`：摘标签、出页面栈、`deleteLater`，
  并发出 `PageRemoved(page)` 让业务把账本里的记录删掉
- 删完必须重挂关闭按钮（`UpdateCloseButtons`）：后面标签的下标都前移了，
  旧按钮留在原位会压住下一个标签，点到它只是重复提交已经删掉的页
- 关的是当前页时先回到首页，宁可跳一下也不留空栈
- 标签拖动后要重挂关闭按钮（`tabMoved` 里调 `UpdateCloseButtons`），
  否则下标全变了，叉还按旧位置挂

funq 侧的页面接口：

| 方法 | 位置 | 说明 |
| --- | --- | --- |
| `OpenPage(id 或标题)` | `MainWindow`（`Q_INVOKABLE`） | 页面只能由应用层工厂构造，所以"添加"入口在派生类 |
| `RemovePage(objectName / 标题 / 下标)` | `MainWindowBase`（`Q_INVOKABLE`） | 返回是否真的关掉，首页返回 false |
| `AddTestPages(count)` | `MainWindow`（`Q_INVOKABLE`） | 自动化测试用：批量造普通页面，最多 200 |

`tests/ui/probe_pages.py`（`funq_pages`）一次加 50 个标签再逐个关掉：
检查关闭按钮数量、首页没有叉也关不掉、按下标和按 objectName 两种关法。
`MainWindow::OpenPage` 与 C++ 的 `OpenPage(QString)` 是重载关系，首页卡片的
信号连接用 lambda 转一层，避免取函数指针时歧义。

`TourBridge` 也因此从引导页搬到主窗口：外部脚本要能高亮任意控件，
和引导页开没开无关。

测试侧：页面按需创建意味着探针不能假设标签存在。`funq_common.ensure_page()`
先看标签条，没有就回首页点卡片；`close_page()` 按页面名点叉。
