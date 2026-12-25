#include "theme/icon_tint.h"

#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QScreen>
#include <QtMath>

namespace {

qreal NormalizeDpr(qreal dpr) {
    return qIsFinite(dpr) && dpr > 0.0 ? dpr : 1.0;
}

// Qt5 开启 AA_UseHighDpiPixmaps 后，QIcon::pixmap() 会先按主屏倍率放大请求尺寸，
// 再把结果 DPR 设成该倍率；这里取同一个倍率，避免调用方再乘一次 DPR。
qreal IconAutoScaleDpr() {
    if (QGuiApplication::instance() == nullptr || !QGuiApplication::testAttribute(Qt::AA_UseHighDpiPixmaps)) {
        return 1.0;
    }
    const QScreen* screen = QGuiApplication::primaryScreen();
    return NormalizeDpr(screen != nullptr ? screen->devicePixelRatio() : 1.0);
}

}  // namespace

QPixmap TintPixmap(const QPixmap& source, const QColor& tint) {
    if (source.isNull() || !tint.isValid()) {
        return source;
    }
    const qreal dpr = NormalizeDpr(source.devicePixelRatio());
    QImage image = source.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(1.0);
    QPainter painter(&image);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(image.rect(), tint);
    painter.end();
    QPixmap result = QPixmap::fromImage(image);
    result.setDevicePixelRatio(dpr);
    return result;
}

QPixmap TintedIconPixmap(const QIcon& icon, const QColor& tint, const QSize& logical_size, qreal device_pixel_ratio) {
    if (icon.isNull() || !logical_size.isValid() || logical_size.isEmpty()) {
        return QPixmap();
    }
    const qreal dpr = NormalizeDpr(device_pixel_ratio);
    const QSize target_size(qMax(1, qRound(logical_size.width() * dpr)), qMax(1, qRound(logical_size.height() * dpr)));
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QPixmap source = icon.pixmap(logical_size, dpr);
#else
    // 把目标物理尺寸折算回 QIcon::pixmap() 实际会再乘一次的主屏倍率
    const qreal icon_scale = IconAutoScaleDpr();
    const QSize request_size(qMax(1, qRound(logical_size.width() * dpr / icon_scale)),
                             qMax(1, qRound(logical_size.height() * dpr / icon_scale)));
    QPixmap source = icon.pixmap(request_size);
#endif
    if (source.isNull()) {
        return QPixmap();
    }
    // 主屏倍率与请求倍率不同时，除两次取整可能差 1px，按目标物理尺寸校正
    if (source.size() != target_size) {
        source = source.scaled(target_size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }
    QPixmap result = TintPixmap(source, tint);
    result.setDevicePixelRatio(dpr);
    return result;
}
