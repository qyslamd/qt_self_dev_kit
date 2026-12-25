#ifndef QWIDGET_NEW_UI_PAGES_COMMON_CATALOG_BUTTON_H_
#define QWIDGET_NEW_UI_PAGES_COMMON_CATALOG_BUTTON_H_

#include "theme/theme_style.h"

#include <QAbstractButton>
#include <QFontMetrics>
#include <QPainter>
#include <QSize>

// 页面左侧目录项：自带选中态、hover 状态层与右上角类型徽标，
// 控件库与仪表盘页共用，保持与 MD3 导航列表一致。
class CatalogButton : public QAbstractButton {
public:
    CatalogButton(const QString& name, const QString& badge, QWidget* parent = nullptr)
        : QAbstractButton(parent), badge_(badge) {
        setText(name);
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_Hover, true);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setFixedHeight(34);
    }

    QSize sizeHint() const override { return QSize(220, 34); }
    QSize minimumSizeHint() const override { return QSize(150, 34); }

protected:
    void enterEvent(QEvent* event) override {
        QAbstractButton::enterEvent(event);
        update();
    }
    void leaveEvent(QEvent* event) override {
        QAbstractButton::leaveEvent(event);
        update();
    }
    void paintEvent(QPaintEvent* event) override {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const theme_style::Md3Palette& md3 = theme_style::CurrentThemePalette().md3;
        const QRectF r = QRectF(rect()).adjusted(0.0, 1.0, 0.0, -1.0);
        const qreal radius = 8.0;
        if (isChecked()) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(md3.secondary_container);
            painter.drawRoundedRect(r, radius, radius);
        } else if (underMouse()) {
            QColor hover = md3.on_surface;
            hover.setAlphaF(0.08);
            painter.setPen(Qt::NoPen);
            painter.setBrush(hover);
            painter.drawRoundedRect(r, radius, radius);
        }

        painter.setPen(Qt::NoPen);
        painter.setBrush(isChecked() ? md3.primary : md3.outline);
        painter.drawEllipse(QPointF(14.0, height() / 2.0), 3.0, 3.0);

        QFont name_font = font();
        name_font.setPixelSize(12);
        name_font.setWeight(isChecked() ? QFont::DemiBold : QFont::Normal);
        painter.setFont(name_font);
        painter.setPen(isChecked() ? md3.on_secondary_container : md3.on_surface);
        const QFontMetrics metrics(name_font);
        const QRectF text_rect(24.0, 0.0, width() - 24.0 - 58.0, height());
        painter.drawText(text_rect, Qt::AlignLeft | Qt::AlignVCenter,
                         metrics.elidedText(text(), Qt::ElideRight, int(text_rect.width())));

        QFont badge_font = font();
        badge_font.setPixelSize(10);
        painter.setFont(badge_font);
        const QFontMetrics badge_metrics(badge_font);
        const int badge_width = badge_metrics.horizontalAdvance(badge_) + 10;
        const QRectF badge_rect(width() - 8.0 - badge_width, (height() - 18.0) / 2.0, badge_width, 18.0);
        const bool is_md3 = badge_ == QLatin1String("MD3");
        const QColor badge_color = is_md3 ? md3.primary : md3.outline;
        painter.setPen(QPen(badge_color, 1.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(badge_rect, 5.0, 5.0);
        painter.setPen(is_md3 ? md3.primary : md3.on_surface_variant);
        painter.drawText(badge_rect, Qt::AlignCenter, badge_);
    }

private:
    QString badge_;
};

#endif  // QWIDGET_NEW_UI_PAGES_COMMON_CATALOG_BUTTON_H_
