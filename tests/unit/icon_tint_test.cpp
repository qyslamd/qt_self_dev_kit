#include "theme/icon_tint.h"

#include <QApplication>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QPixmap>
#include <QScreen>
#include <gtest/gtest.h>

int main(int argc, char** argv) {
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    // 复现应用里 125% 界面缩放：开启高 DPI 属性后 QIcon::pixmap 会按主屏倍率自动放大
    qputenv("QT_SCALE_FACTOR", QByteArrayLiteral("1.25"));
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#endif
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif
    QApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

namespace {

QPixmap MakeSourcePixmap(int size = 8) {
    QPixmap source(size, size);
    source.fill(Qt::transparent);
    QPainter painter(&source);
    painter.fillRect(QRect(0, 0, size / 2, size), Qt::white);
    painter.end();
    return source;
}

}  // namespace

TEST(IconTint, TintPixmapReplacesOpaquePixelsAndKeepsDevicePixelRatio) {
    QPixmap source = MakeSourcePixmap();
    source.setDevicePixelRatio(2.0);
    const QColor tint(0x11, 0x22, 0x33);
    const QPixmap tinted = TintPixmap(source, tint);
    ASSERT_FALSE(tinted.isNull());
    EXPECT_EQ(tinted.size(), source.size());
    EXPECT_DOUBLE_EQ(tinted.devicePixelRatio(), 2.0);
    const QImage image = tinted.toImage();
    EXPECT_EQ(QColor::fromRgba(image.pixel(1, 4)), tint);
    EXPECT_EQ(qAlpha(image.pixel(6, 4)), 0);
}

TEST(IconTint, TintPixmapLeavesNullOrInvalidTintUntouched) {
    EXPECT_TRUE(TintPixmap(QPixmap(), Qt::red).isNull());
    const QPixmap source = MakeSourcePixmap();
    const QPixmap untinted = TintPixmap(source, QColor());
    ASSERT_FALSE(untinted.isNull());
    EXPECT_EQ(QColor::fromRgba(untinted.toImage().pixel(1, 4)), QColor(Qt::white));
}

TEST(IconTint, TintedIconPixmapDoesNotDoubleScaleWithHighDpiScreen) {
    const qreal screen_dpr = QGuiApplication::primaryScreen()->devicePixelRatio();
    ASSERT_GT(screen_dpr, 1.0);
    const QPixmap source = MakeSourcePixmap(64);
    const QColor tint(0xaa, 0xbb, 0xcc);
    const QSize logical(20, 20);
    const QPixmap tinted = TintedIconPixmap(QIcon(source), tint, logical, screen_dpr);
    ASSERT_FALSE(tinted.isNull());
    const int expected_side = qRound(logical.width() * screen_dpr);
    EXPECT_EQ(tinted.size(), QSize(expected_side, expected_side));
    EXPECT_DOUBLE_EQ(tinted.devicePixelRatio(), screen_dpr);
    const QImage image = tinted.toImage();
    EXPECT_EQ(QColor::fromRgba(image.pixel(4, 12)), tint);
    EXPECT_EQ(qAlpha(image.pixel(expected_side - 4, 12)), 0);
}

TEST(IconTint, TintedIconPixmapRendersAtLogicalSizeTimesDpr) {
    const QPixmap source = MakeSourcePixmap(64);
    const QColor tint(0xaa, 0xbb, 0xcc);
    const QPixmap tinted = TintedIconPixmap(QIcon(source), tint, QSize(12, 12), 2.0);
    ASSERT_FALSE(tinted.isNull());
    EXPECT_EQ(tinted.size(), QSize(24, 24));
    EXPECT_DOUBLE_EQ(tinted.devicePixelRatio(), 2.0);
    const QImage image = tinted.toImage();
    EXPECT_EQ(QColor::fromRgba(image.pixel(6, 12)), tint);
}

TEST(IconTint, TintedIconPixmapRejectsInvalidInput) {
    EXPECT_TRUE(TintedIconPixmap(QIcon(), Qt::red, QSize(12, 12)).isNull());
    const QIcon icon(MakeSourcePixmap(64));
    EXPECT_TRUE(TintedIconPixmap(icon, Qt::red, QSize()).isNull());
}
