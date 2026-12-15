#include "pages/donut/donut_menu.h"

#include <QApplication>
#include <QCursor>
#include <QLineF>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QRadialGradient>
#include <QStyle>
#include <QTextLine>
#include <QTextOption>
#include <QTimer>
#include <QTransform>
#include <QVariant>
#include <QVector>
#include <QWidget>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <new>
#include <utility>
#include <vector>

namespace donut {

namespace DonutGeometry {

namespace {
constexpr double kTwoPi = 6.283185307179586476925286766559;

double DistanceOf(QPointF center, QPointF p) {
    const double dx = p.x() - center.x();
    const double dy = p.y() - center.y();
    return std::sqrt(dx * dx + dy * dy);
}
}  // namespace

double Span(int count) {
    return count <= 0 ? kTwoPi : kTwoPi / count;
}

double MidAngle(int index, int count) {
    return index * Span(count);
}

QPointF PointAt(QPointF center, double radius, double angle) {
    return QPointF(center.x() + radius * std::sin(angle), center.y() - radius * std::cos(angle));
}

double AngleOf(QPointF center, QPointF p) {
    const double a = std::atan2(p.x() - center.x(), center.y() - p.y());
    return a < 0 ? a + kTwoPi : a;
}

int IndexAt(double angle, int count) {
    if (count <= 0)
        return -1;
    const double s = Span(count);
    int idx = static_cast<int>(std::floor((angle + s / 2) / s)) % count;
    if (idx < 0)
        idx += count;
    return idx;
}

double SubSpan(double parent_span, int count, double mid_radius) {
    if (count <= 0)
        return 0.0;
    double s = parent_span * (1 + 2 * kSubOverhang) / count;
    if (mid_radius > 0)
        s = std::max(s, kMinSubWidth / mid_radius);
    return std::min(s, kTwoPi / count);
}

double SubMidAngle(double parent_mid, int sub, int count, double sub_span) {
    return parent_mid + (sub - (count - 1) / 2.0) * sub_span;
}

int SubIndexAt(QPointF center, QPointF p, double inner_radius, double outer_radius, double parent_mid, int count,
               double sub_span) {
    const double distance = DistanceOf(center, p);
    if (count <= 0 || sub_span <= 0.0 || distance < inner_radius || distance > outer_radius)
        return -1;
    // 相对扇区中心的带符号角，回绕到 -π..π，12 点跨越 0/2π 也正确
    const double delta = std::remainder(AngleOf(center, p) - parent_mid, kTwoPi);
    const int sub = static_cast<int>(std::floor(delta / sub_span + count / 2.0));
    return (sub >= 0 && sub < count) ? sub : -1;
}

DonutHit HitTest(QPointF center, QPointF p, double inner_radius, double outer_radius, int count, double slack) {
    const double distance = DistanceOf(center, p);
    if (distance < inner_radius)
        return {DonutHitKind::center};
    if (distance > outer_radius + slack)
        return {DonutHitKind::Outside};
    if (count == 0)
        return {DonutHitKind::EmptyRing};
    return {DonutHitKind::Segment, IndexAt(AngleOf(center, p), count)};
}

}  // namespace DonutGeometry

namespace {

struct MotionState {
    bool enabled = true;
    std::optional<bool> reduce_motion;  // 用户选择；nullopt = 跟随系统
    std::function<bool()> system_prefers_reduced;
    QVector<QPointer<QWidget>> windows;
    std::vector<std::pair<int, Motion::Handler>> subscribers;
    int next_token = 1;
};

MotionState& state() {
    static MotionState s;
    return s;
}

// 用户选择优先，否则问系统，都没有 → false。系统回调抛异常时按 false 处理
// （但内存耗尽不能吞）。
bool CurrentReduced() {
    try {
        MotionState& s = state();
        if (s.reduce_motion.has_value())
            return *s.reduce_motion;
        if (s.system_prefers_reduced)
            return s.system_prefers_reduced();
        return false;
    } catch (const std::bad_alloc&) {
        throw;
    } catch (...) {
        return false;
    }
}

void ApplyToWindows(MotionState& s) {
    for (int i = s.windows.size() - 1; i >= 0; --i) {
        QWidget* w = s.windows.at(i).data();
        if (!w) {  // 窗口已销毁 → 清理弱引用
            s.windows.removeAt(i);
            continue;
        }
        w->setProperty("reduced-motion", QVariant(!s.enabled));
        // 让 QSS 的 [reduced-motion="true"] 选择器立即生效
        w->style()->unpolish(w);
        w->style()->polish(w);
    }
}

}  // namespace

bool Motion::Enabled() {
    return state().enabled;
}

void Motion::Configure(std::optional<bool> reduce_motion, std::function<bool()> system_prefers_reduced) {
    MotionState& s = state();
    s.reduce_motion = reduce_motion;
    s.system_prefers_reduced = std::move(system_prefers_reduced);
    SetEnabled(!CurrentReduced());
}

void Motion::Refresh() {
    MotionState& s = state();
    // 仅当「跟随系统」且「当前值 == 系统值」（因为 enabled 恒等于 !current()，
    // enabled == current() 就说明系统变了）时重新应用一次。
    if (!s.reduce_motion && s.system_prefers_reduced && s.enabled == CurrentReduced())
        SetEnabled(!CurrentReduced());
}

void Motion::SetEnabled(bool enabled) {
    MotionState& s = state();
    s.enabled = enabled;
    ApplyToWindows(s);
    for (auto& sub : s.subscribers)
        if (sub.second)
            sub.second(enabled);
}

void Motion::Track(QWidget* window) {
    if (!window)
        return;
    MotionState& s = state();
    for (int i = s.windows.size() - 1; i >= 0; --i)  // 顺手清理失效弱引用
        if (!s.windows.at(i))
            s.windows.removeAt(i);
    s.windows.append(QPointer<QWidget>(window));
    ApplyToWindows(s);
}

int Motion::Subscribe(Handler h) {
    MotionState& s = state();
    const int token = s.next_token++;
    s.subscribers.emplace_back(token, std::move(h));
    return token;
}

void Motion::Unsubscribe(int token) {
    MotionState& s = state();
    s.subscribers.erase(std::remove_if(s.subscribers.begin(), s.subscribers.end(),
                                       [token](const std::pair<int, Motion::Handler>& p) { return p.first == token; }),
                        s.subscribers.end());
}

FormattedTextLite::FormattedTextLite(const QString& text, const QFont& font, const QColor& Color, double max_width,
                                     int max_lines)
    : layout_(text, font), fm_(font), max_width_(max_width), color_(Color), text_(text) {
    if (max_lines < 1)
        max_lines = 1;

    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    option.setAlignment(Qt::AlignHCenter);
    layout_.setTextOption(option);

    if (text.isEmpty()) {
        height_ = 0.0;
        return;
    }

    // 1) 需要省略时：先在探针上排一遍，拿到前 max_lines 行的断点，
    //    把余下文本字符省略成最后一行。
    if (max_lines > 0) {
        QTextLayout probe(text, font);
        probe.setTextOption(option);
        QVector<qint64> line_starts;
        probe.beginLayout();
        while (true) {
            QTextLine line = probe.createLine();
            if (!line.isValid())
                break;
            line.setLineWidth(max_width_);
            line_starts.append(line.textStart());
        }
        probe.endLayout();

        if (line_starts.size() > max_lines) {
            // 保留前 max_lines-1 行，其余省略成第 max_lines 行：
            // 断点 = 第 max_lines 行（下标 max_lines-1）的起点
            const qint64 head_end = line_starts[max_lines - 1];
            const QString remainder = text.mid(head_end);
            text_ = text.left(head_end) + fm_.elidedText(remainder, Qt::ElideRight, max_width_);
            layout_.setText(text_);
        }
    }

    // 2) 正式排版：手动建行、限宽、按行累加高度
    double y = 0.0;
    layout_.beginLayout();
    while (true) {
        QTextLine line = layout_.createLine();
        if (!line.isValid())
            break;
        line.setLineWidth(max_width_);
        line.setPosition(QPointF(0.0, y));
        y += line.height();
    }
    layout_.endLayout();

    height_ = y;
}

void FormattedTextLite::draw(QPainter* p, QPointF top_left) const {
    if (!p || text_.isEmpty())
        return;
    // 对齐已由 QTextOption 完成：不要再减 (max_width - text_width) / 2
    p->setPen(color_);
    layout_.draw(p, top_left);
}

// DonutMenu —— 阶段 2：静态渲染（8.7~8.11）+ hit_test（8.12）+ 鼠标输入（8.13~8.14）。
// 阶段 3+ 的方法为最小/stub 实现，后续阶段替换。

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2 * kPi;
constexpr double kInf = std::numeric_limits<double>::infinity();

qint64 NowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch())
        .count();
}
}  // namespace

DonutMenu::DonutMenu(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setFocusPolicy(Qt::NoFocus);
    setCursor(Qt::PointingHandCursor);
}

// ---------------------------------------------------------------------------
// 8.1 属性
// ---------------------------------------------------------------------------

void DonutMenu::SetItems(const QVector<DonutItem>& items) {
    items_ = items;
    OnItemsChanged();
}

void DonutMenu::SetOuterRadius(double r) {
    if (qFuzzyCompare(1.0 + outer_radius_, 1.0 + r))
        return;
    outer_radius_ = r;
    updateGeometry();
    update();
}

void DonutMenu::SetHoleRatio(double ratio) {
    const double clamped = std::clamp(ratio, 0.2, 0.75);
    if (qFuzzyCompare(1.0 + hole_ratio_, 1.0 + clamped))
        return;
    hole_ratio_ = clamped;
    update();
}

void DonutMenu::SetSliceOpacity(double opacity) {
    if (qFuzzyCompare(1.0 + slice_opacity_, 1.0 + opacity))
        return;
    slice_opacity_ = opacity;
    update();
}

void DonutMenu::SetCenterTitle(const QString& title) {
    if (center_title_ == title)
        return;
    center_title_ = title;
    update();
}

void DonutMenu::SetCenterSubtitle(const QString& subtitle) {
    if (center_subtitle_ == subtitle)
        return;
    center_subtitle_ = subtitle;
    update();
}

void DonutMenu::SetIsEditMode(bool on) {
    if (is_edit_mode_ == on)
        return;
    is_edit_mode_ = on;
    updateGeometry();
    update();
}

void DonutMenu::SetAllowContextEdit(bool on) {
    if (allow_context_edit_ == on)
        return;
    allow_context_edit_ = on;
    update();
}

void DonutMenu::SetReserveSubRing(bool on) {
    if (reserve_sub_ring_ == on)
        return;
    reserve_sub_ring_ = on;
    updateGeometry();
    update();
}

void DonutMenu::SetSliceBrush(const QColor& c) {
    if (slice_brush_ == c)
        return;
    slice_brush_ = c;
    update();
}

void DonutMenu::SetSliceBorderBrush(const QColor& c) {
    if (slice_border_brush_ == c)
        return;
    slice_border_brush_ = c;
    update();
}

void DonutMenu::SetCenterBrush(const QColor& c) {
    if (center_brush_ == c)
        return;
    center_brush_ = c;
    update();
}

void DonutMenu::SetAccentBrush(const QColor& c) {
    if (accent_brush_ == c)
        return;
    accent_brush_ = c;
    update();
}

void DonutMenu::SetOnAccentBrush(const QColor& c) {
    if (on_accent_brush_ == c)
        return;
    on_accent_brush_ = c;
    update();
}

void DonutMenu::SetForeground(const QColor& c) {
    if (foreground_ == c)
        return;
    foreground_ = c;
    update();
}

void DonutMenu::SetSecondaryForeground(const QColor& c) {
    if (secondary_foreground_ == c)
        return;
    secondary_foreground_ = c;
    update();
}

void DonutMenu::SetDangerBrush(const QColor& c) {
    if (danger_brush_ == c)
        return;
    danger_brush_ = c;
    update();
}

void DonutMenu::SetSuccessBrush(const QColor& c) {
    if (success_brush_ == c)
        return;
    success_brush_ = c;
    update();
}

// ---------------------------------------------------------------------------
// 8.5 布局尺寸
// ---------------------------------------------------------------------------

double DonutMenu::InnerRadius() const {
    return outer_radius_ * std::clamp(hole_ratio_, 0.2, 0.75);
}

QPointF DonutMenu::Center() const {
    // 浮点除法：QRect::Center() 整数除法会把 344/2 算成 171（陷阱清单）
    return QPointF(width() / 2.0, height() / 2.0);
}

double DonutMenu::SideFor(double outer_radius, bool sub_ring) {
    return 2 * (outer_radius + kPopOut + 14 + (sub_ring ? kSubRingSpace : 0));
}

QSize DonutMenu::sizeHint() const {
    bool sub_ring = reserve_sub_ring_;
    if (!is_edit_mode_)
        for (const DonutItem& it : items_)
            if (it.IsGroup()) {
                sub_ring = true;
                break;
            }
    const int side = qRound(SideFor(outer_radius_, sub_ring));
    return QSize(side, side);
}

QSize DonutMenu::minimumSizeHint() const {
    return sizeHint();
}

// ---------------------------------------------------------------------------
// 8.6 on_items_changed
// ---------------------------------------------------------------------------

void DonutMenu::OnItemsChanged() {
    const int n = items_.size();
    hover_ = QVector<Spring>(n);
    open_ = QVector<double>(n, 1.0);
    hover_index_ = external_highlight_ = dimmed_index_ = drop_target_index_ = -1;
    preview_slot_ = preview_removed_ = -1;
    preview_span_ = Spring{};
    mid_.resize(n);
    span_.resize(n);
    for (int i = 0; i < n; ++i) {
        mid_[i] = Spring{DonutGeometry::MidAngle(i, n), 0.0};
        span_[i] = Spring{DonutGeometry::Span(n), 0.0};
    }
    expanded_ = shown_expanded_ = sub_hover_ = -1;
    pending_group_ = -1;  // ClearPending()
    expand_ = Spring{};
    keyboard_hold_ = ring_from_keys_ = false;
    key_anchor_ = last_pointer_ = std::nullopt;
    // 注意：open_clock_ 不重置（规格书 8.6——打开动画中途换 items，下一帧 clock 覆盖 open_）
    updateGeometry();
    update();
}

// ---------------------------------------------------------------------------
// 访问器
// ---------------------------------------------------------------------------

int DonutMenu::ActiveIndex() const {
    return external_highlight_ >= 0 ? external_highlight_ : hover_index_;
}

double DonutMenu::LitAmount(int index) const {
    return (index >= 0 && index < hover_.size()) ? hover_[index].value : 0.0;
}

void DonutMenu::SetDimmedIndex(int index) {
    dimmed_index_ = index;
    update();  // 编辑模式：被拖走的切片画淡
}

void DonutMenu::SetDropTarget(int index) {
    if (drop_target_index_ == index)
        return;
    drop_target_index_ = index;
    update();  // -1=无，Count=空环（第一个预设）
}

int DonutMenu::SlotAt(QPoint p, int slot_count) const {
    const int count = (slot_count > 1) ? slot_count : 1;
    const DonutHit hit = DonutGeometry::HitTest(Center(), QPointF(p), InnerRadius(), outer_radius_, count, kPopOut);
    return hit.kind == DonutHitKind::Segment ? hit.index : -1;
}

void DonutMenu::SetDropPreview(int slot, std::optional<QString> label, int removed) {
    if (preview_slot_ == slot && preview_removed_ == removed && preview_label_ == label)
        return;
    if (preview_slot_ < 0 && slot >= 0) {
        // 从无到有：落点就位、span 从 0 长出（否则先闪一整圈）
        preview_mid_ = Spring{DonutGeometry::MidAngle(slot, SlotCount(removed)), 0.0};
        preview_span_ = Spring{};
    }
    preview_slot_ = slot;
    preview_removed_ = removed;
    preview_label_ = label;
    StartAnimation();
}

int DonutMenu::SlotCount(int removed) const {
    return items_.size() + 1 - (removed >= 0 ? 1 : 0);
}

std::pair<double, double> DonutMenu::LayoutTarget(int index) const {
    const int n = items_.size();
    if (preview_slot_ < 0)
        return {DonutGeometry::MidAngle(index, n), DonutGeometry::Span(n)};
    if (index == preview_removed_) {
        const double mid = (index < mid_.size()) ? mid_[index].value : DonutGeometry::MidAngle(index, n);
        return {mid, 0.0};
    }
    int slot = (preview_removed_ >= 0 && index > preview_removed_) ? index - 1 : index;
    if (slot >= preview_slot_)
        slot++;
    const int m = SlotCount(preview_removed_);
    return {DonutGeometry::MidAngle(slot, m), DonutGeometry::Span(m)};
}

// ---------------------------------------------------------------------------
// 8.7 渲染
// ---------------------------------------------------------------------------

QFont DonutMenu::FontAt(double avalonia_px, bool semibold) const {
    // Avalonia 的 FontSize 是 96DPI 下的 CSS 像素（label 13 / title 14 / subtitle 11.5 /
    // caption 10.5 / percent 15 / badge 22），Qt 用点数：px = pt * dpi / 72 → pt = px * 72/96。
    // 用点数而非 setPixelSize：DPI 缩放时与 Avalonia 一样按比例放大。
    QFont f = font();
    f.setPointSizeF(avalonia_px * 72.0 / 96.0);
    f.setWeight(semibold ? QFont::DemiBold : QFont::Normal);  // FontWeight.SemiBold == 600
    return f;
}

QPainterPath DonutMenu::RingPath(const QPointF& c, double r1, double r2) const {
    QPainterPath path;
    path.setFillRule(Qt::OddEvenFill);
    path.addEllipse(c, r2, r2);
    path.addEllipse(c, r1, r1);
    return path;
}

QPainterPath DonutMenu::WedgePath(const QPointF& c, double r1, double r2, double mid, double span) const {
    if (span >= kTwoPi - 0.001)
        return RingPath(c, r1, r2);

    const double outer_half = std::max(0.001, span / 2 - kGapPixels / 2 / r2);
    const double inner_half = std::max(0.001, span / 2 - kGapPixels / 2 / r1);

    const QPointF p0 = DonutGeometry::PointAt(c, r2, mid - outer_half);
    const QPointF p2 = DonutGeometry::PointAt(c, r1, mid + inner_half);

    // Qt arcTo 实测约定（TempArcProbe2 三组锚定）：P(θ)=(cx+r·cosθ, cy−r·sinθ)，
    // 0°=3 点、θ 正=屏幕逆时针、sweep 正=逆时针。我们的角 a：0=12 点、顺时针正
    // → Qt θ = 90−Deg(a)；顺时针扫过（a 增大）→ sweep 取负。
    const auto qt_deg = [](double rad) { return rad * 180.0 / kPi; };

    QPainterPath path;
    path.moveTo(p0);
    path.arcTo(QRectF(c.x() - r2, c.y() - r2, 2 * r2, 2 * r2), 90.0 - qt_deg(mid - outer_half),
               -qt_deg(2 * outer_half));
    path.lineTo(p2);
    path.arcTo(QRectF(c.x() - r1, c.y() - r1, 2 * r1, 2 * r1), 90.0 - qt_deg(mid + inner_half), qt_deg(2 * inner_half));
    path.closeSubpath();
    return path;
}

void DonutMenu::DrawSoftShadow(QPainter& p, const QPointF& c, double r2) {
    const double shadow_r = r2 + 14;
    QRadialGradient g(c + QPointF(0, 4), shadow_r);
    // 停止点相对 shadow_r（陷阱清单）
    g.setColorAt(0, Qt::transparent);
    g.setColorAt((r2 - 18) / shadow_r, Qt::transparent);
    g.setColorAt((r2 - 2) / shadow_r, QColor(0, 0, 0, 46));
    g.setColorAt(1, Qt::transparent);

    double opening = 1.0;
    if (!open_.isEmpty()) {
        double sum = 0.0;
        for (double o : open_) sum += o;
        opening = sum / open_.size();
    }
    // C# PushOpacity(opening) 只作用于阴影本身；Qt 的 setOpacity 是持续状态，
    // 不圈起来会把 opening 泄漏给后面的中心盘/背板/子环（打开动画期间它们会被一起淡入）
    p.save();
    p.setOpacity(opening);
    p.setPen(Qt::NoPen);
    p.setBrush(g);
    p.drawEllipse(c + QPointF(0, 4), shadow_r, shadow_r);
    p.restore();
}

void DonutMenu::DrawGeometry(QPainter& p, const QPainterPath& path, const QColor& brush, const QPen& pen) {
    p.setPen(pen);
    p.setBrush(brush);
    p.drawPath(path);
}

void DonutMenu::DrawCentered(QPainter& p, const FormattedTextLite& text, double center_x, double top) const {
    p.setPen(text.Color());
    // 居中基准是 box 宽（max_width），不是文字宽（陷阱清单）
    text.draw(&p, QPointF(center_x - text.MaxWidth() / 2, top));
}

void DonutMenu::DrawLabel(QPainter& p, const DonutItem& item, const QPointF& center, double radius, double angle,
                          double max_width, double max_height, bool hot, double opacity) const {
    if (opacity <= 0.0)
        return;
    const QColor fg = hot ? on_accent_brush_ : (item.is_enabled ? foreground_ : secondary_foreground_);
    const double width = std::clamp(max_width, 30.0, 120.0);

    const FormattedTextLite label(item.label, FontAt(13, true), fg, width, 2);
    const bool show_caption = item.caption && *item.caption != item.label && label.height() + 14 < max_height;

    std::optional<FormattedTextLite> caption;
    if (show_caption)
        caption.emplace(*item.caption, FontAt(10.5, false), hot ? on_accent_brush_ : secondary_foreground_, width);

    const double total = label.height() + (caption ? caption->height() : 0.0);
    const QPointF anchor = DonutGeometry::PointAt(center, radius, angle);
    const double y = anchor.y() - total / 2;

    p.save();
    p.setOpacity(p.opacity() * opacity);
    DrawCentered(p, label, anchor.x(), y);
    if (caption)
        DrawCentered(p, *caption, anchor.x(), y + label.height());
    p.restore();
}

void DonutMenu::DrawCenter(QPainter& p, const QPointF& c, double r1) {
    const double pulse = 1 + center_pulse_.value * 0.06;
    const double radius = (r1 - 6) * pulse;

    p.setBrush(center_brush_);
    p.setPen(QPen(slice_border_brush_));
    p.drawEllipse(c, radius, radius);

    if (external_center_hot_) {
        QColor danger = danger_brush_;
        danger.setAlphaF(danger.alphaF() * 0.18);
        p.setBrush(danger);
        p.drawEllipse(c, radius, radius);
    }

    const double max_w = radius * 1.6;
    const FormattedTextLite title(center_title_, FontAt(14, true), foreground_, max_w, 2);
    const FormattedTextLite subtitle(center_subtitle_, FontAt(11.5, false),
                                     external_center_hot_ ? danger_brush_ : secondary_foreground_, max_w, 2);
    const double total = title.height() + (subtitle.isEmpty() ? 0.0 : subtitle.height() + 2);
    double y = c.y() - total / 2;
    DrawCentered(p, title, c.x(), y);
    if (!subtitle.isEmpty())
        DrawCentered(p, subtitle, c.x(), y + title.height() + 2);
}

QPainterPath DonutMenu::PencilPath() {
    // Material "edit" 图标（24x24 viewBox）的手写等价路径
    QPainterPath path;
    path.moveTo(3, 17.25);
    path.lineTo(3, 21);
    path.lineTo(6.75, 21);
    path.lineTo(17.81, 9.94);
    path.lineTo(14.06, 6.19);
    path.closeSubpath();

    QPainterPath tip;
    tip.moveTo(20.71, 7.04);
    tip.cubicTo(21.10, 6.65, 21.10, 6.02, 20.71, 5.63);
    tip.lineTo(18.37, 3.29);
    tip.cubicTo(17.98, 2.90, 17.35, 2.90, 16.96, 3.29);
    tip.lineTo(15.13, 5.12);
    tip.lineTo(18.88, 8.87);
    tip.closeSubpath();

    path.addPath(tip);
    return path;
}

QPointF DonutMenu::EditButtonCenter(int index) const {
    return DonutGeometry::PointAt(Center(), outer_radius_ - 14 + kPopOut,
                                  DonutGeometry::MidAngle(index, items_.size()));
}

void DonutMenu::DrawEditButton(QPainter& p, const QPointF& at) {
    p.setPen(QPen(center_brush_, 2));
    p.setBrush(accent_brush_);
    p.drawEllipse(at, 12, 12);

    static const QPainterPath pencil = PencilPath();
    const QRectF bounds = pencil.boundingRect();
    const double s = 13.0 / std::max(bounds.width(), bounds.height());

    QTransform t;
    t.translate(at.x(), at.y());
    t.scale(s, s);
    t.translate(-bounds.center().x(), -bounds.center().y());

    p.save();
    p.setTransform(t, true);  // combine=true
    p.setPen(Qt::NoPen);
    p.setBrush(on_accent_brush_);
    p.drawPath(pencil);
    p.restore();  // 每 push 必 restore
}

void DonutMenu::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const QPointF c = Center();
    const double r2 = outer_radius_;
    const double r1 = InnerRadius();
    const int n = items_.size();

    if (progress_mode_) {
        RenderProgress(p, c, r1, r2);
        return;
    }

    DrawSoftShadow(p, c, r2);

    if (n == 0) {
        DrawGeometry(p, RingPath(c, r1, r2), slice_brush_, QPen(slice_border_brush_));
        if (drop_target_index_ >= 0) {
            QColor tint = accent_brush_;
            tint.setAlphaF(tint.alphaF() * 0.35);
            DrawGeometry(p, RingPath(c, r1, r2), tint, QPen(Qt::NoPen));
        }
    }

    for (int i = 0; i < n; ++i) {
        const double open = open_.value(i);
        if (open <= 0.001)
            continue;

        // 编辑模式用弹簧中的 mid/span；普通模式用固定几何（previewing 字面语义）
        const bool previewing = is_edit_mode_ && i < mid_.size();
        // C#：hover 只在有拖放预览时才让位（_previewSlot < 0），与编辑模式无关——
        // 编辑模式 hover 同样要弹出 + 强调色
        const double hover = (preview_slot_ < 0 && i < hover_.size()) ? hover_[i].value : 0.0;
        const double mid = previewing ? mid_[i].value : DonutGeometry::MidAngle(i, n);
        const double span = previewing ? span_[i].value : DonutGeometry::Span(n);
        if (span < 0.01)
            continue;

        const QPointF offset = DonutGeometry::PointAt(QPointF(0, 0), hover * kPopOut, mid);
        const double scale = 0.55 + 0.45 * open;
        const double rotate = (1 - std::min(open, 1.0)) * -0.35;  // 弧度

        // pre-multiply：translate → scale → rotate → translate(-c)
        QTransform t;
        t.translate(c.x() + offset.x(), c.y() + offset.y());
        const double s = scale * (1 + hover * 0.025);
        t.scale(s, s);
        t.rotateRadians(rotate);
        t.translate(-c.x(), -c.y());

        p.save();
        p.setTransform(t, true);  // combine=true
        p.setOpacity(std::clamp(open, 0.0, 1.0) * (i == dimmed_index_ ? 0.3 : 1.0));

        const double item_opacity = slice_opacity_ * (items_[i].is_enabled ? 1.0 : 0.55);
        QColor brush = slice_brush_;
        brush.setAlphaF(brush.alphaF() * item_opacity);  // WithOpacity
        const QPainterPath wedge = WedgePath(c, r1, r2, mid, span);
        DrawGeometry(p, wedge, brush, QPen(slice_border_brush_));

        const double emphasis = (i == drop_target_index_) ? 1.0 : hover;
        if (emphasis > 0.01 && items_[i].is_enabled) {
            QColor accent = accent_brush_;
            accent.setAlphaF(accent.alphaF() * 0.82 * std::clamp(emphasis, 0.0, 1.0));
            DrawGeometry(p, wedge, accent, QPen(Qt::NoPen));
        }

        const bool hot = (i == ActiveIndex() || i == drop_target_index_) && items_[i].is_enabled;
        DrawLabel(p, items_[i], c, (r1 + r2) / 2, mid, span * (r1 + r2) / 2 - 10, r2 - r1 - 16, hot);

        p.restore();
    }

    if (is_edit_mode_ && preview_span_.value > 0.01)
        DrawPreview(p, c, r1, r2);

    const int reaching = expanded_ >= 0 ? expanded_ : pending_group_;
    if (!is_edit_mode_ && reaching >= 0 && reaching < n && items_[reaching].CanExpand())
        DrawHitBackdrop(p, c, reaching, items_[reaching].children->size());

    if (!is_edit_mode_ && shown_expanded_ >= 0 && expand_.value > 0.01)
        DrawSubRing(p, c);

    DrawCenter(p, c, r1);

    if (is_edit_mode_ && hover_index_ >= 0 && hover_index_ < n && dimmed_index_ < 0)
        DrawEditButton(p, EditButtonCenter(hover_index_));
}

// ---------------------------------------------------------------------------
// 8.12 hit_test
// ---------------------------------------------------------------------------

DonutHit DonutMenu::HitTest(QPoint p) const {
    if (progress_mode_)
        return HitTestProgress(p);

    const int n = items_.size();

    // 编辑模式的 ✎ 按钮
    if (is_edit_mode_ && hover_index_ >= 0 && hover_index_ < n) {
        const QPointF btn = EditButtonCenter(hover_index_);
        const double dx = p.x() - btn.x();
        const double dy = p.y() - btn.y();
        if (std::sqrt(dx * dx + dy * dy) <= 13.0)
            return DonutHit(DonutHitKind::EditButton, hover_index_);
    }

    DonutHit hit = DonutGeometry::HitTest(Center(), QPointF(p), InnerRadius(), outer_radius_, n, kPopOut);

    // group 扇出环
    if (expanded_ >= 0 && expanded_ < n && items_[expanded_].children) {
        const auto radii = SubRadii();
        const double parent_mid = DonutGeometry::MidAngle(expanded_, n);
        const double sub_span = SubSpanOf(items_[expanded_].children->size());
        const int sub = DonutGeometry::SubIndexAt(Center(), QPointF(p), radii.first, radii.second, parent_mid,
                                                  items_[expanded_].children->size(), sub_span);
        if (sub >= 0)
            return DonutHit(DonutHitKind::SubSegment, expanded_, sub);

        // 从切片到 ring 的"路上"仍算 group（防 hover 闪烁）
        if (hit.kind == DonutHitKind::Outside && QLineF(QPointF(p), Center()).length() < radii.first &&
            InFan(QPointF(p), expanded_))
            hit = DonutHit(DonutHitKind::Segment, expanded_);
    }
    return hit;
}

// ---------------------------------------------------------------------------
// 8.13~8.14 鼠标事件 / set_hover
// ---------------------------------------------------------------------------

void DonutMenu::SetHover(int index) {
    if (hover_index_ == index)
        return;
    hover_index_ = index;
    // 与 C# 一致：只记下索引，高亮弹簧在 Advance 里步进
    // （活跃 320/20 有回弹，退场 320/36 无回弹）——不在这儿 snap，
    // 否则 hover 弹出变成瞬间跳变、没有"boing"
    emit ActiveIndexChanged(ActiveIndex());
    StartAnimation();
}

void DonutMenu::mousePressEvent(QMouseEvent* e) {
    const QPointF point = e->localPos();

    if (progress_mode_) {
        if (e->button() == Qt::LeftButton) {
            press_ = Press{-1, point.toPoint()};
            e->accept();
            return;
        }
        return;
    }

    if (e->button() == Qt::RightButton) {
        const DonutHit hit = HitTest(point.toPoint());
        if ((hit.kind == DonutHitKind::Segment || hit.kind == DonutHitKind::EditButton) &&
            (is_edit_mode_ || allow_context_edit_)) {
            emit SegmentContextRequested(hit.index);
            e->accept();
            return;
        }
        if (hit.kind == DonutHitKind::SubSegment && allow_context_edit_) {
            emit SubSegmentContextRequested(hit.index, hit.sub);
            e->accept();
            return;
        }
        return;
    }

    if (e->button() == Qt::LeftButton) {
        const DonutHit hit = HitTest(point.toPoint());
        press_ = Press{hit.kind == DonutHitKind::Segment ? hit.index : -1, point.toPoint()};
        e->accept();
    }
}

void DonutMenu::mouseReleaseEvent(QMouseEvent* e) {
    if (!press_)
        return;
    press_.reset();

    if (progress_mode_) {
        OnProgressPointerReleased(e->localPos());
        e->accept();
        return;
    }

    const DonutHit hit = HitTest(e->localPos().toPoint());
    switch (hit.kind) {
    case DonutHitKind::EditButton:
        emit SegmentContextRequested(hit.index);
        break;
    case DonutHitKind::Segment:
        if (!is_edit_mode_ && items_[hit.index].is_enabled && !items_[hit.index].IsGroup())
            emit SegmentInvoked(hit.index);
        else if (!is_edit_mode_ && items_[hit.index].children && !items_[hit.index].children->isEmpty())
            Expand(hit.index);
        break;
    case DonutHitKind::Outside:
        if (!is_edit_mode_ && expanded_ >= 0)
            CollapseGroup();
        break;
    case DonutHitKind::SubSegment:
        if (!is_edit_mode_ && items_[hit.index].children->at(hit.sub).is_enabled)
            emit SubSegmentInvoked(hit.index, hit.sub);
        break;
    case DonutHitKind::center:
        if (!is_edit_mode_)
            emit CenterInvoked();
        break;
    default:
        break;
    }
    e->accept();
}

void DonutMenu::mouseMoveEvent(QMouseEvent* e) {
    const QPointF pos = e->localPos();

    if (progress_mode_) {
        OnProgressPointerMoved(pos);
        return;
    }

    if (press_ && is_edit_mode_ && QLineF(pos, QPointF(press_->start)).length() > kDragStartDistance &&
        press_->index >= 0) {
        const int idx = press_->index;
        press_.reset();
        emit SegmentDragStarted(idx, mapToGlobal(pos.toPoint()));
        return;
    }

    if (keyboard_hold_) {
        if (!key_anchor_)
            key_anchor_ = pos.toPoint();
        if (QLineF(pos, QPointF(*key_anchor_)).length() < kKeyboardJitter)
            return;  // <6px 抖动不夺回控制权
        keyboard_hold_ = false;
    }
    last_pointer_ = pos.toPoint();

    const DonutHit hit = HitTest(pos.toPoint());
    TrackGroups(hit, pos);
    SetHover(hit.kind == DonutHitKind::Segment || hit.kind == DonutHitKind::EditButton ||
                     hit.kind == DonutHitKind::SubSegment
                 ? hit.index
                 : -1);

    // 禁用切片的 tooltip
    const DonutItem* hovered = nullptr;
    if (hit.kind == DonutHitKind::SubSegment)
        hovered = &items_[hit.index].children->at(hit.sub);
    else if (hover_index_ >= 0)
        hovered = &items_[hover_index_];
    setToolTip(hovered && !hovered->is_enabled && hovered->disabled_reason ? *hovered->disabled_reason : QString());
}

void DonutMenu::leaveEvent(QEvent*) {
    if (progress_mode_) {
        OnProgressPointerMoved(QPointF(1e9, 0));
        return;
    }
    if (!press_ && !LeftThroughSeam(mapFromGlobal(QCursor::pos()))) {
        CollapseGroup();
        SetHover(-1);
    }
}

// ---------------------------------------------------------------------------
// 阶段 3+ / 4 / 5 / 6 的 stub（后续阶段实现；当前被引用处仅需符号存在）
// ---------------------------------------------------------------------------
// 8.15 帧循环 + 开/关动画
// ---------------------------------------------------------------------------

bool DonutMenu::Advance(double dt) {
    dt = std::min(dt, 0.05);  // dt clamp：超过 50ms 对 Spring 数值不稳（陷阱清单）
    const int n = items_.size();

    if (!Motion::Enabled()) {
        // reduced motion：全部 snap 到目标（规格 8.15）
        for (int i = 0; i < hover_.size(); ++i) {
            hover_[i].value = (i == ActiveIndex()) ? 1.0 : 0.0;
            hover_[i].velocity = 0.0;
        }
        for (double& o : open_) o = closing_ ? 0.0 : 1.0;
        center_pulse_ = Spring{};
        expand_ = Spring{(expanded_ >= 0) ? 1.0 : 0.0, 0.0};
        if (expanded_ < 0)
            shown_expanded_ = -1;
        StepLayout(dt);
        if (closing_)
            FinishClose();
        return StepProgress(dt);
    }

    const int idx = ActiveIndex();
    bool still_active = false;
    for (int i = 0; i < hover_.size(); ++i) {
        if (i == idx)
            still_active |= hover_[i].Step(1.0, dt);  // 默认 320/20（有回弹）
        else
            still_active |= hover_[i].Step(0.0, dt, 320, 36);  // 无回弹
    }
    still_active |= center_pulse_.Step(0.0, dt, 260, 12);
    still_active |= (expanded_ >= 0) ? expand_.Step(1.0, dt, 320, 24) : expand_.Step(0.0, dt, 320, 36);
    if (expanded_ < 0 && expand_.value <= 0.001)
        shown_expanded_ = -1;
    still_active |= StepProgress(dt);
    still_active |= StepLayout(dt);

    if (open_clock_ < kInf) {
        open_clock_ += dt;
        bool done = true;
        const int count = std::min(n, int(open_.size()));
        for (int i = 0; i < count; ++i) {
            const double stagger = closing_ ? kCloseStagger : kOpenStagger;
            const double duration = closing_ ? kCloseDuration : kOpenDuration;
            const double t = std::clamp((open_clock_ - i * stagger) / duration, 0.0, 1.0);
            open_[i] = closing_ ? 1.0 - EaseInCubic(t) : EaseOutBack(t);
            done &= (t >= 1.0);
        }
        if (done) {
            open_clock_ = kInf;
            if (closing_)
                FinishClose();
        } else {
            still_active = true;
        }
    }
    return still_active;
}

void DonutMenu::PlayOpenAnimation() {
    ResetProgress();
    closing_ = false;
    close_callback_ = nullptr;
    if (!Motion::Enabled()) {
        for (double& o : open_) o = 1.0;
        update();
        return;
    }
    for (double& o : open_) o = 0.0;
    open_clock_ = 0.0;
    StartAnimation();
}

void DonutMenu::PlayCloseAnimation(std::function<void()> done) {
    if (!Motion::Enabled() || items_.isEmpty()) {
        if (done)
            done();
        return;
    }
    closing_ = true;
    close_callback_ = std::move(done);
    open_clock_ = 0.0;
    StartAnimation();
}

void DonutMenu::PulseCenter() {
    if (!Motion::Enabled())
        return;
    center_pulse_.velocity = 6.0;
    StartAnimation();
}

void DonutMenu::FinishClose() {
    closing_ = false;
    auto cb = std::move(close_callback_);
    close_callback_ = nullptr;
    if (cb)
        cb();
}

void DonutMenu::StartAnimation() {
    if (animating_ && (NowMs() - last_tick_ms_ < kStalledLoopMs))
        return;
    animating_ = true;
    StartLoop();
}

void DonutMenu::StartLoop() {
    ++loop_id_;
    last_tick_ms_ = NowMs();
    last_frame_seconds_.reset();  // 首帧用 1/60（陷阱清单）
    stalls_ = 0;

    if (!frame_timer_) {
        frame_timer_ = new QTimer(this);
        frame_timer_->setTimerType(Qt::PreciseTimer);
        watchdog_timer_ = new QTimer(this);

        connect(frame_timer_, &QTimer::timeout, this, [this] {
            if (!animating_)
                return;
            const qint64 now = NowMs();
            last_tick_ms_ = now;
            const double dt =
                last_frame_seconds_ ? std::clamp(now / 1000.0 - *last_frame_seconds_, 0.0, 0.05) : 1.0 / 60.0;
            last_frame_seconds_ = now / 1000.0;

            const bool active = Advance(dt);
            update();
            if (!active) {
                frame_timer_->stop();
                watchdog_timer_->stop();
                animating_ = false;
            }
        });

        connect(watchdog_timer_, &QTimer::timeout, this, [this] {
            if (!animating_)
                return;
            if (NowMs() - last_tick_ms_ >= kStalledLoopMs) {
                // 帧卡住：先重试起循环，超过 kFrameRetries 就强制收尾
                if (++stalls_ <= kFrameRetries)
                    StartLoop();
                else {
                    animating_ = false;
                    ++loop_id_;
                    FinishAnimations(true);
                }
            } else {
                watchdog_timer_->start(kStalledLoopMs);  // 帧还在来，继续看
            }
        });
    }
    frame_timer_->start(16);
    watchdog_timer_->start(kStalledLoopMs);
}

void DonutMenu::FinishAnimations(bool) {
    for (int i = 0; i < hover_.size(); ++i) hover_[i] = Spring{(i == ActiveIndex()) ? 1.0 : 0.0, 0.0};
    center_pulse_ = Spring{};
    expand_ = Spring{(expanded_ >= 0) ? 1.0 : 0.0, 0.0};
    if (expanded_ < 0)
        shown_expanded_ = -1;
    StepLayout(0.0, /*snap=*/true);
    if (open_clock_ < kInf) {
        open_clock_ = kInf;
        for (double& o : open_) o = closing_ ? 0.0 : 1.0;
        if (closing_)
            FinishClose();
    }
    update();
}

bool DonutMenu::StepLayout(double dt, bool snap) {
    snap |= !Motion::Enabled();
    bool active = false;
    for (int i = 0; i < mid_.size(); ++i) {
        const auto [mid, span] = LayoutTarget(i);
        if (snap) {
            mid_[i] = Spring{mid, 0.0};
            span_[i] = Spring{span, 0.0};
            continue;
        }
        active |= mid_[i].Step(mid, dt, 420, 36);
        active |= span_[i].Step(span, dt, 420, 36);
    }
    const int m = SlotCount(preview_removed_);
    const double preview_mid = (preview_slot_ >= 0) ? DonutGeometry::MidAngle(preview_slot_, m) : preview_mid_.value;
    const double preview_span = (preview_slot_ >= 0) ? DonutGeometry::Span(m) : 0.0;
    if (snap) {
        preview_mid_ = Spring{preview_mid, 0.0};
        preview_span_ = Spring{preview_span, 0.0};
        return false;
    }
    active |= preview_mid_.Step(preview_mid, dt, 420, 36);
    active |= preview_span_.Step(preview_span, dt, 420, 36);
    return active;
}

void DonutMenu::ResetProgress() {
    progress_mode_ = false;
    collapse_clock_ = 0.0;
    ring_clock_ = -1.0;
    ring_ = Spring{};
    shown_progress_ = 0.0;
    target_progress_ = 0.0;
    pending_outcome_.reset();
    outcome_.reset();
    badge_ = Spring{};
    hold_clock_ = -1.0;
    fade_clock_ = -1.0;
    hand_off_clock_ = -1.0;
    progress_done_ = nullptr;
    ring_hover_ = false;
}

double DonutMenu::CollapseEnd() const {
    return kCollapseSeconds + kCollapseStagger * std::max(0, items_.size() - 1);
}

void DonutMenu::BeginProgress() {
    ResetProgress();
    progress_mode_ = true;
    closing_ = false;
    close_callback_ = nullptr;
    open_clock_ = kInf;
    if (!Motion::Enabled()) {
        collapse_clock_ = CollapseEnd();
        ring_.value = 1.0;
        ring_clock_ = 0.0;
    }
    StartAnimation();
}

void DonutMenu::SetProgress(double value) {
    target_progress_ = std::clamp(value, 0.0, 1.0);
    StartAnimation();
}

void DonutMenu::CompleteProgress(DonutProgressOutcome outcome, std::function<void()> done) {
    if (!progress_mode_) {
        if (done)
            done();
        return;
    }
    if (outcome == DonutProgressOutcome::Succeeded)
        target_progress_ = 1.0;
    pending_outcome_ = outcome;
    progress_done_ = std::move(done);
    StartAnimation();
}

void DonutMenu::HandOffProgress(std::function<void()> done) {
    if (!progress_mode_) {
        if (done)
            done();
        return;
    }
    progress_done_ = std::move(done);
    pending_outcome_.reset();
    if (!Motion::Enabled()) {
        FinishProgress();
        return;
    }
    hand_off_clock_ = 0.0;
    StartAnimation();
}

void DonutMenu::FinishProgress() {
    auto cb = std::move(progress_done_);
    progress_done_ = nullptr;
    if (cb)
        cb();
}

bool DonutMenu::IsFinishingProgress() const {
    return progress_mode_ && progress_done_ != nullptr;
}

void DonutMenu::LeaveProgressMode() {
    ResetProgress();
}

bool DonutMenu::StepProgress(double dt) {
    if (!progress_mode_)
        return false;
    const bool animate = Motion::Enabled();
    bool active = false;

    if (collapse_clock_ < CollapseEnd()) {
        collapse_clock_ = animate ? collapse_clock_ + dt : CollapseEnd();
        active = true;
    } else if (ring_clock_ < 0) {
        ring_clock_ = 0.0;
        ring_.velocity = animate ? 2.0 : 0.0;
        if (!animate)
            ring_.value = 1.0;
    }
    if (ring_clock_ >= 0) {
        ring_clock_ += dt;
        active |= animate ? ring_.Step(1.0, dt, 300, 16) : false;
    }

    const double gap = target_progress_ - shown_progress_;
    shown_progress_ = animate ? shown_progress_ + gap * std::min(1.0, dt * 9) : target_progress_;
    if (std::fabs(target_progress_ - shown_progress_) < 0.002)
        shown_progress_ = target_progress_;
    else
        active = true;

    if (pending_outcome_ && !outcome_ && ring_clock_ >= kMinRingSeconds &&
        (*pending_outcome_ != DonutProgressOutcome::Succeeded || shown_progress_ >= 0.999)) {
        outcome_ = pending_outcome_;
        hold_clock_ = 0.0;
        if (animate)
            badge_.velocity = 9.0;
        else
            badge_.value = 1.0;
    }
    if (pending_outcome_)
        active = true;

    if (outcome_) {
        active |= animate && badge_.Step(1.0, dt, 420, 14);
        if (fade_clock_ < 0) {
            hold_clock_ += dt;
            const double hold = (*outcome_ == DonutProgressOutcome::Failed)      ? kHoldFailureSeconds
                                : (*outcome_ == DonutProgressOutcome::Cancelled) ? 0.2
                                                                                 : kHoldSuccessSeconds;
            if (hold_clock_ >= hold)
                fade_clock_ = 0.0;
            active = true;
        } else {
            fade_clock_ = animate ? fade_clock_ + dt : kFadeSeconds;
            if (fade_clock_ >= kFadeSeconds) {
                FinishProgress();
                return false;
            }
            active = true;
        }
    }

    if (hand_off_clock_ >= 0) {
        hand_off_clock_ += dt;
        if (hand_off_clock_ >= kHandOffSeconds) {
            FinishProgress();
            return false;
        }
        active = true;
    }
    return active;
}

void DonutMenu::Expand(int group) {
    ring_from_keys_ = false;
    // 另一个 group 的环还在收拢：新环从自己的切片重新长出，不从半开状态过渡
    if (shown_expanded_ != group)
        expand_ = Spring{};
    expanded_ = shown_expanded_ = group;
    ClearPending();
    emit ActiveIndexChanged(ActiveIndex());
    StartAnimation();
}

void DonutMenu::CollapseGroup() {
    expanded_ = -1;
    ring_from_keys_ = false;
    ClearPending();
    SetSub(-1);
    StartAnimation();
}

void DonutMenu::ExpandPendingGroup() {
    if (pending_group_ < 0 || pending_group_ >= items_.size())
        return;
    Expand(pending_group_);
}

void DonutMenu::ClearPending() {
    pending_group_ = -1;
    if (expand_timer_)
        expand_timer_->stop();
}

void DonutMenu::SetSub(int sub) {
    if (sub_hover_ == sub)
        return;
    sub_hover_ = sub;
    emit ActiveIndexChanged(ActiveIndex());
    StartAnimation();
}

void DonutMenu::TrackGroups(const DonutHit& hit, std::optional<QPointF> at) {
    if (is_edit_mode_)
        return;
    const auto before = std::make_pair(expanded_, pending_group_);
    int sub = -1;
    const int n = items_.size();

    switch (hit.kind) {
    case DonutHitKind::Segment:
        if (hit.index == expanded_) {
            ring_from_keys_ = false;  // 鼠标够到了它：从此它说了算
            break;
        }
        if (at && OnWayToRing(*at)) {
            // 开着的环底下邻居的外半区，正穿过它去够外圈：环保持开着
            ClearPending();
            break;
        }
        if (hit.index >= 0 && hit.index < n && items_[hit.index].CanExpand()) {
            expanded_ = -1;
            const double dist = at ? QLineF(*at, Center()).length() : 0.0;
            if (pending_group_ != hit.index) {
                ClearPending();  // 连定时器一起：延迟内回到这片，重新等满
                pending_group_ = hit.index;
                pending_distance_ = dist;
                if (!expand_timer_) {
                    expand_timer_ = new QTimer(this);
                    expand_timer_->setSingleShot(true);
                    connect(expand_timer_, &QTimer::timeout, this, &DonutMenu::ExpandPendingGroup);
                }
                expand_timer_->start(kExpandDelayMs);
            } else if (at && dist - pending_distance_ >= kOutwardPixels) {
                ExpandPendingGroup();  // 在切片上向外甩 → 立即开
            } else if (at) {
                pending_distance_ = std::min(pending_distance_, dist);  // 锚最内点
            }
        } else {
            // C# `case when` 不匹配落到 default：别的普通切片 → 折叠
            expanded_ = -1;
            ring_from_keys_ = false;
            ClearPending();
        }
        break;
    case DonutHitKind::SubSegment:
        ring_from_keys_ = false;
        sub = hit.sub;
        break;
    case DonutHitKind::Outside:
        if (pending_group_ >= 0 && at && InFan(*at, pending_group_) &&
            QLineF(*at, Center()).length() <= SubRadii().second + kBackdropMargin) {
            ExpandPendingGroup();  // 一路甩到环该开的位置：不用等
        } else {
            ClearPending();
            if (expanded_ >= 0 && at && !InFan(*at, expanded_))
                expanded_ = -1;  // 绕到环的背侧，远离它
        }
        break;
    case DonutHitKind::center:
        if (ring_from_keys_) {
            sub = sub_hover_;  // 从洞里出来回环上的路上
        } else {
            expanded_ = -1;
            ring_from_keys_ = false;
            ClearPending();
        }
        break;
    default:
        expanded_ = -1;
        ring_from_keys_ = false;
        ClearPending();
        break;
    }
    SetSub(sub);
    if (std::make_pair(expanded_, pending_group_) != before)
        StartAnimation();
}

bool DonutMenu::LeftThroughSeam(QPointF p) {
    const int n = items_.size();
    const int group = (expanded_ >= 0) ? expanded_ : pending_group_;
    if (group < 0 || group >= n || is_edit_mode_)
        return false;
    const double dist = QLineF(p, Center()).length();
    if (dist <= outer_radius_ + kPopOut - kLeaveEdge)
        return true;
    const int count = items_[group].children ? items_[group].children->size() : 0;
    const double reach = SubRadii().second + kBackdropMargin;
    if (count == 0 || dist > reach - kLeaveEdge)
        return false;
    const double half_span = std::min(kTwoPi, SubSpanOf(count) * count + 2 * kBackdropMargin / reach) / 2;
    const double inside =
        half_span -
        std::fabs(std::remainder(DonutGeometry::AngleOf(Center(), p) - DonutGeometry::MidAngle(group, n), kTwoPi));
    return inside > 0 && (inside >= kPi / 2 || dist * std::sin(inside) >= kLeaveEdge);
}

bool DonutMenu::OnWayToRing(QPointF p) const {
    return expanded_ >= 0 && QLineF(p, Center()).length() > (InnerRadius() + outer_radius_) / 2 && InFan(p, expanded_);
}

bool DonutMenu::InFan(QPointF p, int group) const {
    const int n = items_.size();
    const int count = (group >= 0 && group < n && items_[group].children) ? items_[group].children->size() : 0;
    return count > 0 && DonutGeometry::SubIndexAt(Center(), p, 0.0, 1e18, DonutGeometry::MidAngle(group, n), count,
                                                  SubSpanOf(count)) >= 0;
}

bool DonutMenu::Converts(const DonutHit& hit) const {
    const int n = items_.size();
    switch (hit.kind) {
    case DonutHitKind::Segment:
        return hit.index >= 0 && hit.index < n && items_[hit.index].is_enabled && !items_[hit.index].IsGroup();
    case DonutHitKind::SubSegment:
        return hit.index >= 0 && hit.index < n && items_[hit.index].children && hit.sub >= 0 &&
               hit.sub < items_[hit.index].children->size() && items_[hit.index].children->at(hit.sub).is_enabled;
    default:
        return false;
    }
}

bool DonutMenu::HandleKey(int key, Qt::KeyboardModifiers mods) {
    if (!HandleKeyCore(key, mods))
        return false;
    keyboard_hold_ = true;
    key_anchor_ = last_pointer_;
    return true;
}

bool DonutMenu::HandleKeyCore(int key, Qt::KeyboardModifiers mods) {
    const int n = items_.size();
    if (is_edit_mode_ || progress_mode_ || n == 0)
        return false;
    int step = 0;
    if (key == Qt::Key_Right || key == Qt::Key_Down)
        step = 1;
    else if (key == Qt::Key_Left || key == Qt::Key_Up)
        step = -1;
    else if (key == Qt::Key_Tab)
        step = mods.testFlag(Qt::ShiftModifier) ? -1 : 1;

    if (expanded_ >= 0 && items_[expanded_].children && (key == Qt::Key_Escape || key == Qt::Key_Backspace)) {
        const int group = expanded_;
        CollapseGroup();
        SetHover(group);
        return true;
    }

    if (expanded_ >= 0 && items_[expanded_].children && sub_hover_ >= 0) {
        auto& ch = *items_[expanded_].children;
        if (key == Qt::Key_Return || key == Qt::Key_Space) {
            if (ch[sub_hover_].is_enabled)
                emit SubSegmentInvoked(expanded_, sub_hover_);
            return true;
        }
        if (step == 0)
            return false;
        SetSub((sub_hover_ + step + ch.size()) % ch.size());
        return true;
    }

    const int current = ActiveIndex();
    if ((key == Qt::Key_Return || key == Qt::Key_Space) && current >= 0) {
        if (items_[current].CanExpand()) {
            Expand(current);
            SetSub(0);
            ring_from_keys_ = true;
        } else if (items_[current].is_enabled) {
            emit SegmentInvoked(current);
        }
        return true;
    }

    if (step == 0)
        return false;
    CollapseGroup();
    SetHover(current < 0 ? (step > 0 ? 0 : n - 1) : (current + step + n) % n);
    return true;
}

void DonutMenu::SetExternalHighlight(int index, bool center_hot) {
    if (external_highlight_ == index && external_center_hot_ == center_hot)
        return;
    external_highlight_ = index;
    external_center_hot_ = center_hot;
    emit ActiveIndexChanged(ActiveIndex());
    StartAnimation();
}

void DonutMenu::SetExternalHit(const DonutHit& hit, std::optional<QPoint> at) {
    TrackGroups(hit, at ? std::optional<QPointF>(QPointF(*at)) : std::nullopt);
    SetExternalHighlight((hit.kind == DonutHitKind::Segment || hit.kind == DonutHitKind::SubSegment) ? hit.index : -1,
                         hit.kind == DonutHitKind::center);
}

void DonutMenu::ExternalDragLeft(std::optional<QPoint> last_at) {
    if (last_at && LeftThroughSeam(QPointF(*last_at)))
        return;
    CollapseGroup();
    SetExternalHighlight(-1);
}

std::pair<double, double> DonutMenu::SubRadii() const {
    return {outer_radius_ + kPopOut + kSubGap, outer_radius_ + kPopOut + kSubGap + kSubBand};
}

double DonutMenu::SubSpanOf(int count) const {
    const auto radii = SubRadii();
    const double mid_radius = (radii.first + radii.second) / 2;
    return DonutGeometry::SubSpan(DonutGeometry::Span(items_.size()), count, mid_radius);
}

void DonutMenu::DrawSubRing(QPainter& p, const QPointF& c) {
    const int group = shown_expanded_;
    if (group < 0 || group >= items_.size() || !items_[group].children)
        return;
    const auto& children = *items_[group].children;
    const int n = items_.size();
    const double parent_mid = DonutGeometry::MidAngle(group, n);
    const double s_span = SubSpanOf(children.size());
    const auto [inner, outer] = SubRadii();
    const double t = std::max(0.0, expand_.value);
    double opening = 1.0;
    if (!open_.isEmpty()) {
        double sum = 0.0;
        for (double o : open_) sum += o;
        opening = std::clamp(sum / open_.size(), 0.0, 1.0);
    }
    const QPointF anchor = DonutGeometry::PointAt(c, inner, parent_mid);
    const double scl = 0.8 + 0.2 * t;
    QTransform xform;
    xform.translate(anchor.x(), anchor.y());
    xform.scale(scl, scl);
    xform.translate(-anchor.x(), -anchor.y());

    p.save();
    p.setTransform(xform, true);
    p.setOpacity(std::clamp(t, 0.0, 1.0) * opening);

    for (int k = 0; k < children.size(); ++k) {
        const DonutItem& item = children[k];
        const double mid = DonutGeometry::SubMidAngle(parent_mid, k, children.size(), s_span);
        const QPainterPath wedge = WedgePath(c, inner, outer, mid, s_span);
        QColor brush = slice_brush_;
        brush.setAlphaF(brush.alphaF() * (item.is_enabled ? 1.0 : 0.55) * slice_opacity_);
        DrawGeometry(p, wedge, brush, QPen(slice_border_brush_));
        const bool hot = (k == sub_hover_ && group == expanded_ && item.is_enabled);
        if (hot) {
            QColor accent = accent_brush_;
            accent.setAlphaF(accent.alphaF() * 0.82);
            DrawGeometry(p, wedge, accent, QPen(Qt::NoPen));
        }
        DrawLabel(p, item, c, (inner + outer) / 2, mid, s_span * (inner + outer) / 2 - 8, kSubBand - 8, hot);
    }
    p.restore();
}

void DonutMenu::DrawHitBackdrop(QPainter& p, const QPointF& c, int group, int count) {
    const double reach = SubRadii().second + kBackdropMargin;
    const double span = std::min(kTwoPi, SubSpanOf(count) * count + 2 * kBackdropMargin / reach);
    const QBrush backdrop(QColor(0, 0, 0, 1));  // alpha = 1/255：纯命中背板
    p.setPen(Qt::NoPen);
    p.setBrush(backdrop);
    p.drawEllipse(c, outer_radius_ + kPopOut, outer_radius_ + kPopOut);
    p.drawPath(WedgePath(c, outer_radius_, reach, DonutGeometry::MidAngle(group, items_.size()), span));
}

void DonutMenu::DrawPreview(QPainter& p, const QPointF& c, double r1, double r2) {
    const double mid = preview_mid_.value;
    const double span = preview_span_.value;
    const QPainterPath wedge = WedgePath(c, r1, r2, mid, span);

    QColor outline_color = accent_brush_;
    outline_color.setAlphaF(outline_color.alphaF() * 0.9);
    QPen outline(outline_color, 1.5, Qt::DashLine);
    outline.setDashPattern({4.0, 3.0});
    QColor fill = accent_brush_;
    fill.setAlphaF(fill.alphaF() * 0.22);
    DrawGeometry(p, wedge, fill, outline);

    if (!preview_label_ || span < 0.25)
        return;
    const double opacity = std::clamp((span - 0.25) / 0.3, 0.0, 1.0) * 0.9;
    DonutItem temp;
    temp.label = *preview_label_;
    DrawLabel(p, temp, c, (r1 + r2) / 2, mid, span * (r1 + r2) / 2 - 10, r2 - r1 - 16, false, opacity);
}

void DonutMenu::RenderProgress(QPainter& p, const QPointF& c, double r1, double r2) {
    const int n = items_.size();
    const double collapse_all = (CollapseEnd() <= 0) ? 1.0 : std::clamp(collapse_clock_ / CollapseEnd(), 0.0, 1.0);

    if (collapse_all < 1.0) {
        // 收拢阶段：切片缩没、洞扩大成进度盘
        p.save();
        p.setOpacity(1.0 - collapse_all);
        DrawSoftShadow(p, c, r2);
        p.restore();

        for (int i = 0; i < n; ++i) {
            const double t = std::clamp((collapse_clock_ - i * kCollapseStagger) / kCollapseSeconds, 0.0, 1.0);
            const double cq = EaseInCubic(t);
            if (cq >= 0.999)
                continue;
            const double scale = 1.0 - 0.8 * cq;
            QTransform xform;
            xform.translate(c.x(), c.y());
            xform.scale(scale, scale);
            xform.rotateRadians(cq * 0.25);
            xform.translate(-c.x(), -c.y());

            p.save();
            p.setTransform(xform, true);
            p.setOpacity(1.0 - cq);
            QColor brush = slice_brush_;
            brush.setAlphaF(brush.alphaF() * slice_opacity_);
            const double mid = DonutGeometry::MidAngle(i, n);
            const double span = DonutGeometry::Span(n);
            const QPainterPath wedge = WedgePath(c, r1, r2, mid, span);
            DrawGeometry(p, wedge, brush, QPen(slice_border_brush_));
            const bool hot = (i == ActiveIndex());
            if (hot) {
                QColor accent = accent_brush_;
                accent.setAlphaF(accent.alphaF() * 0.8);
                DrawGeometry(p, wedge, accent, QPen(Qt::NoPen));
            }
            DrawLabel(p, items_[i], c, (r1 + r2) / 2, mid, span * (r1 + r2) / 2 - 10, r2 - r1 - 16, hot);
            p.restore();
        }
        const double plate = kRingRadius + kRingStroke + 2.0;
        const auto lerp = [](double a, double b, double t) { return a + (b - a) * t; };
        const double hole_radius = lerp(r1 - 6.0, plate, EaseInCubic(collapse_all));
        p.setBrush(center_brush_);
        p.setPen(QPen(slice_border_brush_));
        p.drawEllipse(c, hole_radius, hole_radius);
        return;
    }

    const double fade = fade_clock_ >= 0 ? std::clamp(fade_clock_ / kFadeSeconds, 0.0, 1.0) : 0.0;
    const double hand_off = hand_off_clock_ >= 0 ? std::clamp(hand_off_clock_ / kHandOffSeconds, 0.0, 1.0) : 0.0;
    const double ring_scale = std::max(0.0, ring_.value) * (1.0 - 0.15 * fade) * (1.0 - 0.7 * EaseInCubic(hand_off));
    const double opacity = (1.0 - fade) * (1.0 - hand_off);
    if (ring_scale <= 0.01 || opacity <= 0.01)
        return;

    QTransform xform;
    xform.translate(c.x(), c.y());
    xform.scale(ring_scale, ring_scale);
    xform.translate(-c.x(), -c.y());
    p.save();
    p.setTransform(xform, true);
    p.setOpacity(opacity);

    const double plate_radius = kRingRadius + kRingStroke + 2.0;
    DrawPlateShadow(p, c, plate_radius);
    p.setBrush(center_brush_);
    p.setPen(QPen(slice_border_brush_));
    p.drawEllipse(c, plate_radius, plate_radius);

    p.setBrush(Qt::NoBrush);
    QColor track = secondary_foreground_;
    track.setAlphaF(0.22);  // WithAlphaF = 替换 alpha（陷阱清单）
    p.setPen(QPen(track, kRingStroke));
    p.drawEllipse(c, kRingRadius, kRingRadius);

    QColor arc_color = (outcome_ && *outcome_ == DonutProgressOutcome::Succeeded) ? success_brush_
                       : (outcome_ && *outcome_ == DonutProgressOutcome::Failed)  ? danger_brush_
                                                                                  : accent_brush_;
    const double sweep =
        (outcome_ && *outcome_ == DonutProgressOutcome::Failed) ? std::max(shown_progress_, 0.02) : shown_progress_;
    DrawArc(p, c, kRingRadius, sweep, QPen(arc_color, kRingStroke, Qt::SolidLine, Qt::RoundCap));

    const double badge = outcome_ ? std::max(0.0, badge_.value) : 0.0;
    if (badge < 0.98) {
        p.save();
        p.setOpacity(1.0 - std::clamp(badge, 0.0, 1.0));
        const FormattedTextLite percent(QStringLiteral("%1%").arg(std::lround(shown_progress_ * 100)), FontAt(15, true),
                                        foreground_, kRingRadius * 1.6);
        DrawCentered(p, percent, c.x(), c.y() - percent.height() / 2.0);
        p.restore();
    }

    if (outcome_ && *outcome_ != DonutProgressOutcome::Cancelled && badge > 0.01)
        DrawOutcomeBadge(p, c, *outcome_, badge);

    if (ring_hover_ && !outcome_ && hand_off_clock_ < 0)
        DrawCancelButton(p, CancelButtonCenter(c));

    p.restore();
}

DonutHit DonutMenu::HitTestProgress(QPoint p) const {
    const QPointF pt(p);
    if (ring_hover_ && !outcome_ && QLineF(pt, CancelButtonCenter(Center())).length() <= 11.0)
        return DonutHit(DonutHitKind::ProgressCancel);
    if (QLineF(pt, Center()).length() <= kRingRadius + kRingStroke + 2.0)
        return DonutHit(DonutHitKind::ProgressRing);
    return DonutHit(DonutHitKind::Outside);
}

void DonutMenu::OnProgressPointerMoved(QPointF pos) {
    const bool over = QLineF(pos, Center()).length() <= kRingRadius + kRingStroke + 14.0;
    if (over == ring_hover_)
        return;
    ring_hover_ = over;
    StartAnimation();
}

void DonutMenu::OnProgressPointerReleased(QPointF pos) {
    switch (HitTestProgress(pos.toPoint()).kind) {
    case DonutHitKind::ProgressCancel:
        emit ProgressCancelRequested();
        break;
    case DonutHitKind::ProgressRing:
        emit ProgressClicked();
        break;
    default:
        break;
    }
}

QPointF DonutMenu::CancelButtonCenter(const QPointF& c) const {
    return DonutGeometry::PointAt(c, kRingRadius + kRingStroke, kPi / 4);
}

void DonutMenu::DrawPlateShadow(QPainter& p, const QPointF& c, double r) {
    const double outer = r + 10.0;
    const QPointF gc(c.x(), c.y() + 3.0);
    QRadialGradient g(gc, outer);
    g.setColorAt(0.0, QColor(0, 0, 0, 0));
    g.setColorAt((r - 8.0) / outer, QColor(0, 0, 0, 0));
    g.setColorAt(r / outer, QColor(0, 0, 0, 52));
    g.setColorAt(1.0, QColor(0, 0, 0, 0));
    p.setPen(Qt::NoPen);
    p.setBrush(g);
    p.drawEllipse(gc, outer, outer);
}

void DonutMenu::DrawArc(QPainter& p, const QPointF& c, double radius, double fraction, const QPen& pen) {
    if (fraction <= 0.001)
        return;
    if (fraction >= 0.999) {
        p.setBrush(Qt::NoBrush);
        p.setPen(pen);
        p.drawEllipse(c, radius, radius);
        return;
    }
    QPainterPath path;
    const QRectF rect(c.x() - radius, c.y() - radius, 2 * radius, 2 * radius);
    path.arcMoveTo(rect, 90.0);                 // 90° = 12 点
    path.arcTo(rect, 90.0, -fraction * 360.0);  // 负 sweep = 顺时针（陷阱清单锚定）
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    p.drawPath(path);
}

void DonutMenu::DrawOutcomeBadge(QPainter& p, const QPointF& center, DonutProgressOutcome outcome, double scale) {
    const double radius = 22.0 * scale;
    QColor fill = (outcome == DonutProgressOutcome::Succeeded) ? success_brush_ : danger_brush_;
    p.setBrush(fill);
    p.setPen(Qt::NoPen);
    p.drawEllipse(center, radius, radius);

    QTransform xform;
    xform.translate(center.x(), center.y());
    xform.scale(scale, scale);
    xform.translate(-center.x(), -center.y());
    p.save();
    p.setTransform(xform, true);

    if (outcome == DonutProgressOutcome::Succeeded) {
        QPainterPath check;
        check.moveTo(center.x() - 9.0, center.y() + 0.5);
        check.lineTo(center.x() - 2.5, center.y() + 7.0);
        check.lineTo(center.x() + 10.0, center.y() - 6.5);
        p.setPen(QPen(on_accent_brush_, 3.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawPath(check);
    } else {
        const FormattedTextLite mark(QStringLiteral("!"), FontAt(22, true), on_accent_brush_, 30.0);
        DrawCentered(p, mark, center.x(), center.y() - mark.height() / 2.0);
    }
    p.restore();
}

void DonutMenu::DrawCancelButton(QPainter& p, const QPointF& at) {
    p.setPen(QPen(center_brush_, 2.0));
    p.setBrush(foreground_);
    p.drawEllipse(at, 10.0, 10.0);
    // CloseIcon（10x10 居中）：两条对角线
    p.save();
    p.setPen(QPen(center_brush_, 1.8, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(at.x() - 3.2, at.y() - 3.2), QPointF(at.x() + 3.2, at.y() + 3.2));
    p.drawLine(QPointF(at.x() + 3.2, at.y() - 3.2), QPointF(at.x() - 3.2, at.y() + 3.2));
    p.restore();
}

}  // namespace donut
