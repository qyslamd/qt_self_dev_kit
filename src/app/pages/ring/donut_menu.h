#ifndef QWIDGET_NEW_UI_DONUT_MENU_H_
#define QWIDGET_NEW_UI_DONUT_MENU_H_

// 环形菜单 DonutMenu：Avalonia 环形菜单的 QWidget 复刻，全部内容在 paintEvent 里手绘。
//
// 刻意做成自包含的一对 .h/.cpp：切片数据（DonutItem）、命中结果（DonutHit）、
// 几何、弹簧、文字排版都在本文件里，外部只看到 donut::DonutMenu 及其 Q_PROPERTY。
// 属性、信号与常量表沿用规格书 8.1~8.5 的划分。

#include <QColor>
#include <QFont>
#include <QFontMetricsF>
#include <QMetaType>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPoint>
#include <QPointF>
#include <QSize>
#include <QString>
#include <QTextLayout>
#include <QVector>
#include <QWidget>
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <optional>
#include <utility>

namespace donut {

// 命中检测结果：什么在某个点下面。
// 纯数据，无依赖。

enum class DonutHitKind {
    Outside,         // 圆环之外
    center,          // 中心洞（取消 / 关闭）
    Segment,         // 一个切片，index 有效
    EmptyRing,       // 没有切片的空环（第一个预设的 drop 目标）
    EditButton,      // 编辑模式下 hover 切片的 ✎ 按钮，index = 所属切片
    ProgressRing,    // 拖放后显示的进度环
    ProgressCancel,  // 进度环上的 ×（取消）按钮
    SubSegment,      // group 扇出的小环切片：index = group，sub = 第几片
};

struct DonutHit {
    DonutHitKind kind = DonutHitKind::Outside;
    int index = -1;  // Segment / SubSegment / EditButton
    int sub = -1;    // SubSegment

    DonutHit() = default;
    DonutHit(DonutHitKind k) : kind(k) {}
    DonutHit(DonutHitKind k, int i, int s = -1) : kind(k), index(i), sub(s) {}

    bool operator==(const DonutHit& o) const { return kind == o.kind && index == o.index && sub == o.sub; }
    bool operator!=(const DonutHit& o) const { return !(*this == o); }
};

// 圆环菜单的一个切片：纯数据，不需要 QObject。

struct DonutItem {
    QString id;
    QString label;

    std::optional<QString> caption;  // 小字第二行；为 nullopt 或 == label 时不显示

    bool is_enabled = true;

    std::optional<QString> disabled_reason;  // 禁用切片的 tooltip

    // group 切片的子项：has_value 即「是 group」，即使里面已经空了
    std::optional<QVector<DonutItem>> children;

    bool IsGroup() const { return children.has_value(); }
    bool CanExpand() const { return children && !children->isEmpty(); }
};

// 圆环的纯数学：切片角度、命中检测、扇区几何。全部可单测（DonutGeometryTests）。
//
// 角度从 12 点（正上方）起顺时针计量，单位弧度，范围 [0, 2π)。
// 第 i 个切片中心在 i·span，所以第一个预设在正上方，其余顺时针排开。

namespace DonutGeometry {

// group 扇出时每侧多占邻居多少（占一个切片的比例）
constexpr double kSubOverhang = 0.25;
// group 环上每片沿中线的最小弧宽（像素，保证标签放得下）
constexpr double kMinSubWidth = 44.0;

// count <= 0 → 2π；否则 2π / count
double Span(int count);

// 切片 index 的中心角：index * Span(count)
double MidAngle(int index, int count);

// 角度/半径 → 点：(cx + r*sin(a), cy - r*cos(a))，Y 向下与 Qt 一致
QPointF PointAt(QPointF center, double radius, double angle);

// 点 → 12 点起顺时针角度，归一化到 [0, 2π)
double AngleOf(QPointF center, QPointF p);

// 该角度落在哪个切片；count <= 0 → -1，结果保证 [0, count-1]
int IndexAt(double angle, int count);

// group 环每片宽度：parent_span * (1+2*kSubOverhang) / count，
// 中线半径给定时保证 >= kMinSubWidth/mid_radius，且不超过一整圈
double SubSpan(double parent_span, int count, double mid_radius = 0.0);

// 扇区中第 sub 片的中心角
double SubMidAngle(double parent_mid, int sub, int count, double sub_span);

// 点落在扇区的第几片；不落在扇区（含内外半径之外）→ -1
int SubIndexAt(QPointF center, QPointF p, double inner_radius, double outer_radius, double parent_mid, int count,
               double sub_span);

// 分类一个点；slack 把外半径向外扩（容纳弹出的切片）
DonutHit HitTest(QPointF center, QPointF p, double inner_radius, double outer_radius, int count, double slack = 0.0);

}  // namespace DonutGeometry

// 弹簧动画（独立可单测）。数值积分逐行对齐 C# 原版 Spring.step。

struct Spring {
    double value = 0.0;
    double velocity = 0.0;

    // 单个积分步覆盖的最长时间。一帧 dt 可能很大（50ms），一步积分会发散，
    // 必须子步化——kMaxStep 的存在就是为了这个。
    static constexpr double kMaxStep = 1.0 / 120.0;

    // 返回 true 表示仍在运动，需要下一帧
    bool Step(double target, double dt, double stiffness = 320.0, double damping = 20.0) {
        const int steps = std::max(1, static_cast<int>(std::ceil(dt / kMaxStep)));
        const double h = dt / steps;
        for (int i = 0; i < steps; ++i) {
            const double force = stiffness * (target - value) - damping * velocity;
            velocity += force * h;
            value += velocity * h;
        }
        const bool settled = std::fabs(target - value) < 0.001 && std::fabs(velocity) < 0.01;
        if (settled) {
            value = target;
            velocity = 0.0;
        }
        return !settled;
    }
};

// 打开动画的回弹曲线：t=0 → 0，t=1 → 1，中途冲过头
inline double EaseOutBack(double t) {
    const double c1 = 1.55;
    const double c3 = c1 + 1;
    return 1 + c3 * std::pow(t - 1, 3) + c1 * std::pow(t - 1, 2);
}

// 关闭动画 / 收缩用的加速曲线
inline double EaseInCubic(double t) {
    return t * t * t;
}

// 全局「减少动画」开关。样式通过窗口上的 reduced-motion 属性响应；
// 手绘控件（DonutMenu）直接读 Motion::Enabled()。

class Motion {
public:
    // false = 用户（或系统）要求减少动效
    static bool Enabled();

    // 用户的选择（nullopt = 跟随系统）与读取系统设置的方式
    static void Configure(std::optional<bool> reduce_motion, std::function<bool()> system_prefers_reduced);

    // 跟随系统时重新读一次系统设置（显示窗口前调用）
    static void Refresh();

    static void SetEnabled(bool enabled);

    // 每个窗口调一次，样式随之生效
    static void Track(QWidget* window);

    // 用回调列表代替信号（全局静态持有 QObject 不方便）
    using Handler = std::function<void(bool enabled)>;
    static int Subscribe(Handler h);  // 返回 token
    static void Unsubscribe(int token);

    Motion() = delete;
};

// Avalonia FormattedText 的等价物：一次构造、多次读取宽高和绘制。
//
// 换行按词边界（放不下就拆词），水平居中对齐，超过 max_lines 时把余下文本
// 用字符省略（…）压进最后一行。

struct FormattedTextLiteTestPeer;  // 单测同伴（tests/ 里定义）

class FormattedTextLite {
public:
    FormattedTextLite(const QString& text, const QFont& font, const QColor& Color, double max_width, int max_lines = 1);

    double width() const { return max_width_; }  // == max_width：居中基准是 box 不是文字
    double height() const { return height_; }    // 实际文本高（按行数累加）
    bool isEmpty() const { return text_.isEmpty(); }
    const QColor& Color() const { return color_; }
    double MaxWidth() const { return max_width_; }

    void draw(QPainter* p, QPointF top_left) const;

private:
    friend struct FormattedTextLiteTestPeer;

    QTextLayout layout_;  // 已排版完成
    QFontMetricsF fm_;
    double max_width_ = 0.0;
    double height_ = 0.0;
    QColor color_;
    QString text_;  // 实际排版文本（可能被省略过）
};

// DonutMenu —— Avalonia 环形菜单的手绘 QWidget 复刻（规格书第八节）。
// 切片、中心、标签全部 paintEvent 手绘，无子控件。

struct DonutMenuTestPeer;  // 单测同伴（tests/donut_menu_test_peer.h）

class DonutMenu : public QWidget {
    Q_OBJECT

    // 8.1 属性
    Q_PROPERTY(QVector<DonutItem> Items READ Items WRITE SetItems)
    Q_PROPERTY(double OuterRadius READ OuterRadius WRITE SetOuterRadius)
    Q_PROPERTY(double HoleRatio READ HoleRatio WRITE SetHoleRatio)
    Q_PROPERTY(double SliceOpacity READ SliceOpacity WRITE SetSliceOpacity)
    Q_PROPERTY(QString CenterTitle READ CenterTitle WRITE SetCenterTitle)
    Q_PROPERTY(QString CenterSubtitle READ CenterSubtitle WRITE SetCenterSubtitle)
    Q_PROPERTY(bool IsEditMode READ IsEditMode WRITE SetIsEditMode)
    Q_PROPERTY(bool AllowContextEdit READ AllowContextEdit WRITE SetAllowContextEdit)
    Q_PROPERTY(bool ReserveSubRing READ ReserveSubRing WRITE SetReserveSubRing)
    Q_PROPERTY(QColor SliceBrush READ SliceBrush WRITE SetSliceBrush)
    Q_PROPERTY(QColor SliceBorderBrush READ SliceBorderBrush WRITE SetSliceBorderBrush)
    Q_PROPERTY(QColor CenterBrush READ CenterBrush WRITE SetCenterBrush)
    Q_PROPERTY(QColor AccentBrush READ AccentBrush WRITE SetAccentBrush)
    Q_PROPERTY(QColor OnAccentBrush READ OnAccentBrush WRITE SetOnAccentBrush)
    Q_PROPERTY(QColor Foreground READ Foreground WRITE SetForeground)
    Q_PROPERTY(QColor SecondaryForeground READ SecondaryForeground WRITE SetSecondaryForeground)
    Q_PROPERTY(QColor DangerBrush READ DangerBrush WRITE SetDangerBrush)
    Q_PROPERTY(QColor SuccessBrush READ SuccessBrush WRITE SetSuccessBrush)

public:
    enum class DonutProgressOutcome { Succeeded, Failed, Cancelled };

    explicit DonutMenu(QWidget* parent = nullptr);
    ~DonutMenu() override = default;

    // --- 8.1 属性访问 ---
    const QVector<DonutItem>& Items() const { return items_; }
    void SetItems(const QVector<DonutItem>& items);

    double OuterRadius() const { return outer_radius_; }
    void SetOuterRadius(double r);

    double HoleRatio() const { return hole_ratio_; }
    void SetHoleRatio(double ratio);

    double SliceOpacity() const { return slice_opacity_; }
    void SetSliceOpacity(double opacity);

    QString CenterTitle() const { return center_title_; }
    void SetCenterTitle(const QString& title);

    QString CenterSubtitle() const { return center_subtitle_; }
    void SetCenterSubtitle(const QString& subtitle);

    bool IsEditMode() const { return is_edit_mode_; }
    void SetIsEditMode(bool on);

    bool AllowContextEdit() const { return allow_context_edit_; }
    void SetAllowContextEdit(bool on);

    bool ReserveSubRing() const { return reserve_sub_ring_; }
    void SetReserveSubRing(bool on);

    QColor SliceBrush() const { return slice_brush_; }
    void SetSliceBrush(const QColor& c);

    QColor SliceBorderBrush() const { return slice_border_brush_; }
    void SetSliceBorderBrush(const QColor& c);

    QColor CenterBrush() const { return center_brush_; }
    void SetCenterBrush(const QColor& c);

    QColor AccentBrush() const { return accent_brush_; }
    void SetAccentBrush(const QColor& c);

    QColor OnAccentBrush() const { return on_accent_brush_; }
    void SetOnAccentBrush(const QColor& c);

    QColor Foreground() const { return foreground_; }
    void SetForeground(const QColor& c);

    QColor SecondaryForeground() const { return secondary_foreground_; }
    void SetSecondaryForeground(const QColor& c);

    QColor DangerBrush() const { return danger_brush_; }
    void SetDangerBrush(const QColor& c);

    QColor SuccessBrush() const { return success_brush_; }
    void SetSuccessBrush(const QColor& c);

    // --- 8.3 公开方法 ---
    void PlayOpenAnimation();
    void PlayCloseAnimation(std::function<void()> done);
    void PulseCenter();
    void SetExternalHighlight(int index, bool center_hot = false);
    double LitAmount(int index) const;
    void SetDimmedIndex(int index);
    void SetDropTarget(int index);
    void SetDropPreview(int slot, std::optional<QString> label = std::nullopt, int removed = -1);
    int SlotAt(QPoint p, int slot_count) const;
    DonutHit HitTest(QPoint p) const;
    bool Converts(const DonutHit& hit) const;
    void SetExternalHit(const DonutHit& hit, std::optional<QPoint> at = std::nullopt);
    void ExternalDragLeft(std::optional<QPoint> last_at);
    void CollapseGroup();
    bool HandleKey(int key, Qt::KeyboardModifiers mods = Qt::NoModifier);

    // 进度模式
    bool IsInProgressMode() const { return progress_mode_; }
    bool IsFinishingProgress() const;
    void LeaveProgressMode();
    void BeginProgress();
    void SetProgress(double value);
    void CompleteProgress(DonutProgressOutcome outcome, std::function<void()> done);
    void HandOffProgress(std::function<void()> done);

    int ActiveIndex() const;  // external_highlight >= 0 ? 它 : hover_index
    int ActiveSubIndex() const { return sub_hover_; }
    bool IsCenterHot() const { return external_center_hot_; }

    // 尺寸（8.5）
    static double SideFor(double outer_radius, bool sub_ring);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    // 8.2
    void SegmentInvoked(int index);
    void SubSegmentInvoked(int group, int sub);
    void SegmentContextRequested(int index);
    void SubSegmentContextRequested(int group, int sub);
    void CenterInvoked();
    void SegmentDragStarted(int index, QPoint globalPos);
    void ActiveIndexChanged(int active_index);
    void ProgressCancelRequested();
    void ProgressClicked();

protected:
    void paintEvent(QPaintEvent* e) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void leaveEvent(QEvent* e) override;

private:
    friend struct DonutMenuTestPeer;

    // --- 常量总表（第十节） ---
    static constexpr double kGapPixels = 3.0;
    static constexpr double kPopOut = 7.0;
    static constexpr double kOpenDuration = 0.42;
    static constexpr double kOpenStagger = 0.028;
    static constexpr double kCloseDuration = 0.16;
    static constexpr double kCloseStagger = 0.01;
    static constexpr double kDragStartDistance = 5.0;
    static constexpr double kCriticalDamping = 36.0;
    static constexpr int kStalledLoopMs = 250;
    static constexpr int kFrameRetries = 2;
    static constexpr double kSubGap = 6.0;
    static constexpr double kSubBand = 46.0;
    static constexpr double kSubRingSpace = 62.0;  // = kSubGap + kSubBand + 10
    static constexpr double kBackdropMargin = 8.0;
    static constexpr int kExpandDelayMs = 160;
    static constexpr double kOutwardPixels = 10.0;
    static constexpr double kKeyboardJitter = 6.0;
    static constexpr double kLeaveEdge = 12.0;
    static constexpr double kRingRadius = 36.0;
    static constexpr double kRingStroke = 6.0;
    static constexpr double kCollapseSeconds = 0.28;
    static constexpr double kCollapseStagger = 0.02;
    static constexpr double kMinRingSeconds = 0.6;
    static constexpr double kHoldSuccessSeconds = 0.9;
    static constexpr double kHoldFailureSeconds = 1.4;
    static constexpr double kFadeSeconds = 0.25;
    static constexpr double kHandOffSeconds = 0.22;

    // --- 属性 backing ---
    QVector<DonutItem> items_;
    double outer_radius_ = 150.0;
    double hole_ratio_ = 0.42;
    double slice_opacity_ = 0.96;
    QString center_title_;
    QString center_subtitle_;
    bool is_edit_mode_ = false;
    bool allow_context_edit_ = false;
    bool reserve_sub_ring_ = false;
    QColor slice_brush_ = Qt::white;
    QColor slice_border_brush_ = QColor(0, 0, 0, 0);
    QColor center_brush_ = Qt::white;
    QColor accent_brush_ = QColor(0x93, 0x70, 0xDB);  // MediumPurple
    QColor on_accent_brush_ = Qt::white;
    QColor foreground_ = Qt::black;
    QColor secondary_foreground_ = Qt::gray;
    QColor danger_brush_ = QColor(0xCD, 0x5C, 0x5C);   // IndianRed
    QColor success_brush_ = QColor(0x2E, 0x8B, 0x57);  // SeaGreen

    // --- 8.4 私有状态变量 ---
    // 动画弹簧
    QVector<Spring> hover_;  // 每切片高亮
    QVector<double> open_;   // 每切片打开进度（时钟驱动，非 Spring）
    Spring center_pulse_;
    double open_clock_ = std::numeric_limits<double>::infinity();
    std::optional<double> last_frame_seconds_;
    bool animating_ = false;
    std::function<void()> close_callback_;
    bool closing_ = false;

    // 交互
    int hover_index_ = -1;
    int external_highlight_ = -1;
    bool external_center_hot_ = false;
    int dimmed_index_ = -1;
    int drop_target_index_ = -1;

    // 编辑模式
    QVector<Spring> mid_;
    QVector<Spring> span_;
    Spring preview_mid_;
    Spring preview_span_;
    int preview_slot_ = -1;
    int preview_removed_ = -1;
    std::optional<QString> preview_label_;
    struct Press {
        int index;
        QPoint start;
    };
    std::optional<Press> press_;

    // Group
    int expanded_ = -1;
    int shown_expanded_ = -1;
    int sub_hover_ = -1;
    Spring expand_;
    int pending_group_ = -1;
    QTimer* expand_timer_ = nullptr;
    double pending_distance_ = 0;

    // 键盘
    bool keyboard_hold_ = false;
    bool ring_from_keys_ = false;
    std::optional<QPoint> key_anchor_;
    std::optional<QPoint> last_pointer_;

    // 帧循环
    int loop_id_ = 0;
    qint64 last_tick_ms_ = 0;
    int stalls_ = 0;
    QTimer* frame_timer_ = nullptr;
    QTimer* watchdog_timer_ = nullptr;

    // 进度模式
    bool progress_mode_ = false;
    double collapse_clock_ = 0;
    double ring_clock_ = -1;
    Spring ring_;
    double shown_progress_ = 0;
    double target_progress_ = 0;
    std::optional<DonutProgressOutcome> pending_outcome_;
    std::optional<DonutProgressOutcome> outcome_;
    Spring badge_;
    double hold_clock_ = -1;
    double fade_clock_ = -1;
    double hand_off_clock_ = -1;
    std::function<void()> progress_done_;
    bool ring_hover_ = false;

    // --- 布局（8.5） ---
    double InnerRadius() const;
    QPointF Center() const;

    // --- 渲染（8.7~8.11） ---
    void OnItemsChanged();
    void SetHover(int index);

    // 按 Avalonia FontSize（96DPI 下的像素）取字体：Qt 用点数，px = pt * dpi / 72
    QFont FontAt(double avalonia_px, bool semibold) const;

    QPainterPath WedgePath(const QPointF& c, double r1, double r2, double mid, double span) const;
    QPainterPath RingPath(const QPointF& c, double r1, double r2) const;
    void DrawSoftShadow(QPainter& p, const QPointF& c, double r2);
    static void DrawGeometry(QPainter& p, const QPainterPath& path, const QColor& brush, const QPen& pen);
    void DrawLabel(QPainter& p, const DonutItem& item, const QPointF& center, double radius, double angle,
                   double max_width, double max_height, bool hot, double opacity = 1.0) const;
    void DrawCentered(QPainter& p, const FormattedTextLite& text, double center_x, double top) const;
    void DrawCenter(QPainter& p, const QPointF& c, double r1);
    void DrawEditButton(QPainter& p, const QPointF& at);
    QPointF EditButtonCenter(int index) const;
    static QPainterPath PencilPath();

    // --- 阶段 3+（帧循环/动画） ---
    bool Advance(double dt);
    void StartAnimation();
    void StartLoop();
    void FinishAnimations(bool snap);
    void FinishClose();

    // --- 阶段 4（group fan-out / 键盘） ---
    void Expand(int index);
    void ExpandPendingGroup();
    void ClearPending();
    void SetSub(int sub);
    void TrackGroups(const DonutHit& hit, std::optional<QPointF> at);
    bool LeftThroughSeam(QPointF p);
    bool OnWayToRing(QPointF p) const;
    std::pair<double, double> SubRadii() const;
    double SubSpanOf(int count) const;
    bool InFan(QPointF p, int group) const;
    void DrawSubRing(QPainter& p, const QPointF& c);
    void DrawHitBackdrop(QPainter& p, const QPointF& c, int group, int count);
    bool HandleKeyCore(int key, Qt::KeyboardModifiers mods);

    // --- 阶段 5（编辑预览） ---
    void DrawPreview(QPainter& p, const QPointF& c, double r1, double r2);
    int SlotCount(int removed) const;
    std::pair<double, double> LayoutTarget(int index) const;

    // --- 阶段 6（进度模式） ---
    void RenderProgress(QPainter& p, const QPointF& c, double r1, double r2);
    DonutHit HitTestProgress(QPoint p) const;
    void OnProgressPointerMoved(QPointF pos);
    void OnProgressPointerReleased(QPointF pos);
    void ResetProgress();
    bool StepProgress(double dt);
    double CollapseEnd() const;
    void FinishProgress();
    QPointF CancelButtonCenter(const QPointF& c) const;
    void DrawArc(QPainter& p, const QPointF& c, double radius, double fraction, const QPen& pen);
    void DrawOutcomeBadge(QPainter& p, const QPointF& center, DonutProgressOutcome outcome, double scale);
    void DrawCancelButton(QPainter& p, const QPointF& at);
    void DrawPlateShadow(QPainter& p, const QPointF& c, double r);

    // --- 阶段 5（编辑预览布局步进） ---
    bool StepLayout(double dt, bool snap = false);
};

}  // namespace donut

// Q_PROPERTY 的 QVariant 转换只在调试面板里用到，注册放在命名空间外
Q_DECLARE_METATYPE(donut::DonutItem)
Q_DECLARE_METATYPE(QVector<donut::DonutItem>)

#endif  // QWIDGET_NEW_UI_DONUT_MENU_H_
