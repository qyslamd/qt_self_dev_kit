# 主窗口基类与业务扩展

## 结论

原来的 `MainWindow` 拆成两层：

- `MainWindowBase`（`src/app/shell/mainwindow_base.h/.cpp`）：无边框窗口代理、
  标题栏、标签条、左侧可收起抽屉、重启提示条。
- `MainWindow`（`src/app/shell/mainwindow.h/.cpp`）：本应用只做一件事——用
  `AddPage` 登记首页、关于、设置三页。

写实际业务时派生 `MainWindowBase`，把页面换成自己的即可，不用碰窗口框架。

验证过的内容：

- `funq_smoke` 通过：页面临时增加/切换、标签拖动重排、顶部/左侧位置切换、
  重启提示条都正常
- 切换标签位置后页面对象不重建：设置页里改位置，再改回来，设置页状态还在

## 职责划分

| 能力 | 放哪 | 说明 |
| --- | --- | --- |
| 无边框拖动/缩放、双击最大化 | 基类 | QWindowKit 的窗口代理 |
| 系统按钮、应用图标、原生系统菜单 | 基类 | 图标左键弹 Windows 菜单 |
| 标签条与页面栈 | 基类 | 位置（顶部/左侧）读配置，随时重建布局 |
| 标签溢出滚动 | 基类 | 外层 `TabScrollFrame` 提供两端箭头，见 [tabs-overflow.md](tabs-overflow.md) |
| 侧栏抽屉的收起/悬停展开 | 基类 | 顶部模式不出现 |
| 重启提示条 | 基类 | 监听 `kConfigRestartRequiredKeys`（只剩 funq 两个键） |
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

## 页面外面套了滚动区

`AddPage` 会给每个页面套一层 `QScrollArea`（`widgetResizable`、无边框、
滚动条按需出现），页面放进栈里的是这层容器而不是页面本身。

为什么：页面的最小高度会撑住整个窗口的最小高度，内容一多窗口就再也拖不小。
套上滚动区之后，页面的最小尺寸只影响滚动内容，窗口本身的最小值降到
254×129 这种量级，用户想拖多小都行，装不下就滚动。

两个副作用值得知道：

1. **funq 路径多一层**：页面成了滚动区 viewport 的子控件，路径从
   `content-stack::settings-page` 变成
   `content-stack::settings-page-scroll::qt_scrollarea_viewport::settings-page`。
   滚动区的 objectName 取 `<页面名>-scroll`，别名表按这个规则同步改过了。
2. **边框要靠动态属性关掉**：底座给 `QScrollArea` 配了 1px 边框和圆角，
   套在页面外面会在选中标签下方多出一条横线。`setFrameShape(NoFrame)` 不管
   用——QSS 的 `border` 优先级高于 frame 形状。做法是给容器加
   `setProperty("pageScroll", true)`，项目层 QSS 用
   `QScrollArea[pageScroll="true"]` 覆盖成无边框、无圆角、透明底；业务自己
   用的 QScrollArea 不受影响。
3. **容器不上底色**：滚动区设了 `QPalette::NoRole` + viewport 不自动填充，
   让页面自己的背景（或内容区背景）透出来，避免出现一条不同的底色。

## 首页与按需页面

第 0 页是首页，**常驻且不可关闭**；其余页面由业务按需创建：

- 首页是一排卡片（`pages/home/home_page.*`），点卡片只发 `PageRequested(id)`，
  建不建、建哪个由窗口决定——首页不需要知道别的页面怎么构造
- `MainWindow` 里维护一张 `PageSpec` 清单（id / 标题 / 说明 / 图标 / 工厂），
  打开时查重：已开着就切过去，没开就用工厂造一个再 `AddPage`
- 标签右侧的叉是自绘的 `TabCloseButton`（16×16，悬停描一圈淡色圆），
  点击调基类的 `RemovePage(page)`：摘标签、出页面栈、`deleteLater`，
  并发出 `PageRemoved(page)` 让业务把账本里的记录删掉
- 关的是当前页时先回到首页，宁可跳一下也不留空栈

`TourBridge` 也因此从引导页搬到主窗口：外部脚本要能高亮任意控件，
和引导页开没开无关。

测试侧：页面按需创建意味着探针不能假设标签存在。`funq_common.ensure_page()`
先看标签条，没有就回首页点卡片；`close_page()` 按页面名点叉。
