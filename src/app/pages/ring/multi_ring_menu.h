#ifndef QWIDGET_NEW_UI_PAGES_RING_MULTI_RING_MENU_H_
#define QWIDGET_NEW_UI_PAGES_RING_MULTI_RING_MENU_H_

#include <QPainterPath>
#include <QPixmap>
#include <QPoint>
#include <QPointF>
#include <QSize>
#include <QString>
#include <QVariant>
#include <QVector>
#include <QWidget>

class QMouseEvent;
class QPainter;
class QParallelAnimationGroup;
class QResizeEvent;
class QVariantAnimation;

namespace theme_style {
struct ThemePalette;
}

// 三层同心环菜单：中心开关控制展开/收起，内环 4 个控制键，中环 6 项，外环 8 项。
// 颜色跟随当前主题；旋转只作用于中环与外环，内环控制键保持固定。
class MultiRingMenu : public QWidget {
    Q_OBJECT
    Q_PROPERTY(bool open READ IsOpen)
    Q_PROPERTY(qreal rotationDegrees READ RotationDegrees)
    Q_DISABLE_COPY(MultiRingMenu)

public:
    enum class ControlButton {
        Close,
        Settings,
        RotateLeft,
        RotateRight,
    };
    Q_ENUM(ControlButton)

    explicit MultiRingMenu(QWidget* parent = nullptr);
    ~MultiRingMenu() override;

    QSize sizeHint() const override;

    // 按顺序添加到中环（最多 6 项）再外环（8 项）；超出容量返回 -1。
    int AddButton(const QPixmap& icon, const QString& title, const QString& tooltip = QString(),
                  const QVariant& data = QVariant());
    int ButtonCount() const;
    QString ButtonTitle(int index) const;
    QVariant ButtonData(int index) const;

    void SetButtonCheckable(int index, bool checkable);
    bool IsButtonCheckable(int index) const;
    void SetButtonChecked(int index, bool checked);
    bool IsButtonChecked(int index) const;

    bool IsOpen() const;
    void SetOpen(bool open, bool animated = true);
    qreal RotationDegrees() const;
    void RotateBy(qreal degrees);
    qreal RotationStep() const;
    void SetRotationStep(qreal degrees);

signals:
    void ButtonClicked(int index);
    void ButtonToggled(int index, bool checked);
    void ControlClicked(ControlButton button);
    void OpenChanged(bool open);

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    struct Button {
        QPixmap icon;
        QString title;
        QString tooltip;
        QVariant data;
        bool checkable = false;
        bool checked = false;
    };
    struct SectorGeometry {
        QPainterPath paint_path;
        QPainterPath hover_path;
        QPointF anchor;
        qreal inner_radius = 0.0;
        qreal outer_radius = 0.0;
        qreal text_width = 0.0;
    };

    void InitAnimation();
    void RebuildGeometry();
    void UpdateHover(const QPoint& pos);
    void ClearHover();
    void ToggleOpen();
    void HandleControl(ControlButton button);
    int HitTestControl(const QPoint& pos) const;
    int HitTestButton(const QPoint& pos) const;
    QString ToolTipAt(const QPoint& pos) const;

    void DrawTrack(QPainter& painter, const theme_style::ThemePalette& theme) const;
    void DrawButtons(QPainter& painter, const theme_style::ThemePalette& theme) const;
    void DrawControls(QPainter& painter, const theme_style::ThemePalette& theme) const;
    void DrawSwitch(QPainter& painter, const theme_style::ThemePalette& theme) const;

    QVector<Button> buttons_;
    QVector<SectorGeometry> button_geometry_;
    QVector<SectorGeometry> control_geometry_;
    QVector<QPainterPath> ring_paths_;
    QPainterPath switch_path_;
    QPointF center_;
    qreal radius_ = 0.0;

    bool open_ = true;
    qreal progress_ = 1.0;
    qreal spin_deg_ = 0.0;
    qreal rotation_deg_ = 0.0;
    qreal rotation_step_ = 15.0;
    int hover_control_ = -1;
    int hover_button_ = -1;
    bool hover_switch_ = false;

    QParallelAnimationGroup* anim_group_ = nullptr;
    QVariantAnimation* progress_anim_ = nullptr;
    QVariantAnimation* spin_anim_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_PAGES_RING_MULTI_RING_MENU_H_
