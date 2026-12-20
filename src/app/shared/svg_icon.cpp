#include "shared/svg_icon.h"

#include "shared/theme_style.h"

#include <QFile>
#include <QGuiApplication>
#include <QIconEngine>
#include <QImage>
#include <QPainter>
#include <QPixmapCache>
#include <QScreen>
#include <QSvgRenderer>
#include <QtMath>

namespace {

qreal NormalizeDpr(qreal dpr) {
    return qIsFinite(dpr) && dpr > 0.0 ? dpr : 1.0;
}

qreal ScreenDpr() {
    if (QGuiApplication::instance() == nullptr) {
        return 1.0;
    }
    const QScreen* screen = QGuiApplication::primaryScreen();
    return NormalizeDpr(screen != nullptr ? screen->devicePixelRatio() : 1.0);
}

// 把内容可见范围居中，抵消 SVG viewBox 留白造成的光学偏移
QImage CenterVisibleBounds(const QImage& source) {
    QRect bounds;
    for (int y = 0; y < source.height(); ++y) {
        const QRgb* line = reinterpret_cast<const QRgb*>(source.constScanLine(y));
        for (int x = 0; x < source.width(); ++x) {
            if (qAlpha(line[x]) > 8) {
                bounds |= QRect(x, y, 1, 1);
            }
        }
    }
    if (!bounds.isValid() || bounds == source.rect()) {
        return source;
    }
    const int desired_x = qRound((source.width() - 1 - bounds.left() - bounds.right()) / 2.0);
    const int desired_y = qRound((source.height() - 1 - bounds.top() - bounds.bottom()) / 2.0);
    const int offset_x = qBound(-bounds.left(), desired_x, source.width() - 1 - bounds.right());
    const int offset_y = qBound(-bounds.top(), desired_y, source.height() - 1 - bounds.bottom());
    QImage aligned(source.size(), QImage::Format_ARGB32_Premultiplied);
    aligned.fill(Qt::transparent);
    QPainter painter(&aligned);
    painter.drawImage(QPoint(offset_x, offset_y), source);
    return aligned;
}

QPixmap RenderPixmap(const QString& path, const QSize& logical_size, qreal dpr, const QColor& tint) {
    if (path.isEmpty() || !logical_size.isValid() || logical_size.isEmpty() || !QFile::exists(path)) {
        return QPixmap();
    }
    const qreal ratio = NormalizeDpr(dpr);
    const QSize device_size(qMax(1, qCeil(logical_size.width() * ratio)),
                            qMax(1, qCeil(logical_size.height() * ratio)));
    const QString cache_key = QStringLiteral("qwidget_new_ui.svg/%1/%2x%3/%4/%5")
                                  .arg(path)
                                  .arg(device_size.width())
                                  .arg(device_size.height())
                                  .arg(qRound64(ratio * 1000.0))
                                  .arg(tint.isValid() ? QString::number(tint.rgba(), 16) : QStringLiteral("orig"));
    QPixmap cached;
    if (QPixmapCache::find(cache_key, &cached)) {
        return cached;
    }

    QImage image(device_size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    QSvgRenderer renderer(path);
    renderer.render(&painter, QRectF(QPointF(0, 0), QSizeF(device_size)));
    if (tint.isValid()) {
        painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        painter.fillRect(image.rect(), tint);
    }
    painter.end();

    QPixmap result = QPixmap::fromImage(CenterVisibleBounds(image));
    result.setDevicePixelRatio(ratio);
    QPixmapCache::insert(cache_key, result);
    return result;
}

class SvgIconEngine final : public QIconEngine {
public:
    SvgIconEngine(const QString& light_path, const QString& dark_path, const QColor& tint)
        : light_path_(light_path), dark_path_(dark_path), tint_(tint) {}

    QIconEngine* clone() const override { return new SvgIconEngine(light_path_, dark_path_, tint_); }

    QString key() const override {
        return QStringLiteral("qwidget_new_ui.svg/") + light_path_ + QLatin1Char('|') + dark_path_ + QLatin1Char('|') +
               (tint_.isValid() ? QString::number(tint_.rgba(), 16) : QStringLiteral("orig"));
    }

    void paint(QPainter* painter, const QRect& rect, QIcon::Mode mode, QIcon::State state) override {
        Q_UNUSED(mode)
        Q_UNUSED(state)
        if (painter == nullptr || !rect.isValid()) {
            return;
        }
        const qreal dpr = painter->device() != nullptr ? painter->device()->devicePixelRatioF() : ScreenDpr();
        const QPixmap pixmap = RenderPixmap(ResolvePath(), rect.size(), dpr, tint_);
        if (!pixmap.isNull()) {
            painter->drawPixmap(rect, pixmap);
        }
    }

    QPixmap pixmap(const QSize& size, QIcon::Mode mode, QIcon::State state) override {
        Q_UNUSED(mode)
        Q_UNUSED(state)
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        return RenderPixmap(ResolvePath(), size, ScreenDpr(), tint_);
#else
        // Qt5 的 QIcon 会先按屏幕缩放比放大尺寸再交给引擎，返回后自行补上 DPR
        return RenderPixmap(ResolvePath(), size, 1.0, tint_);
#endif
    }

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QPixmap scaledPixmap(const QSize& size, QIcon::Mode mode, QIcon::State state, qreal scale) override {
        Q_UNUSED(mode)
        Q_UNUSED(state)
        return RenderPixmap(ResolvePath(), size, scale, tint_);
    }
#endif

private:
    QString ResolvePath() const {
        if (dark_path_.isEmpty()) {
            return light_path_;
        }
        return theme_style::CurrentThemePalette().dark ? dark_path_ : light_path_;
    }

    QString light_path_;
    QString dark_path_;
    QColor tint_;
};

}  // namespace

QPixmap RenderSvgIcon(const QString& resource_path, const QSize& logical_size, qreal device_pixel_ratio,
                      const QColor& tint) {
    return RenderPixmap(resource_path, logical_size, device_pixel_ratio, tint);
}

QIcon MakeSvgIcon(const QString& resource_path, const QColor& tint) {
    return QIcon(new SvgIconEngine(resource_path, QString(), tint));
}

QIcon MakeThemedSvgIcon(const QString& light_path, const QString& dark_path, const QColor& tint) {
    return QIcon(new SvgIconEngine(light_path, dark_path, tint));
}
