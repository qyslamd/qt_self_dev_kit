#include "shared/click_ripple.h"

#include "core/config/config_defs.h"
#include "core/config/config_manager.h"

#include <QApplication>
#include <QDialog>
#include <QPushButton>
#include <QTest>
#include <QWidget>
#include <gtest/gtest.h>

#ifdef Q_OS_WIN
// clang-format off
#include <windows.h>
// clang-format on
#endif

namespace {

void SendPress(QWidget* widget, const QPoint& local) {
    const QPoint global = widget->mapToGlobal(local);
    QMouseEvent event(QEvent::MouseButtonPress, local, global, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QCoreApplication::sendEvent(widget, &event);
}

bool IsWindowAbove(QWidget* upper, QWidget* lower) {
#ifdef Q_OS_WIN
    const HWND upper_hwnd = reinterpret_cast<HWND>(upper->winId());
    const HWND lower_hwnd = reinterpret_cast<HWND>(lower->winId());
    for (HWND current = ::GetWindow(lower_hwnd, GW_HWNDPREV); current != nullptr;
         current = ::GetWindow(current, GW_HWNDPREV)) {
        if (current == upper_hwnd) {
            return true;
        }
    }
    return false;
#else
    Q_UNUSED(upper);
    Q_UNUSED(lower);
    return true;
#endif
}

bool IsClickThrough(QWidget* overlay, const QPoint& global) {
#ifdef Q_OS_WIN
    const POINT point{global.x(), global.y()};
    const HWND hit = ::WindowFromPoint(point);
    if (hit == nullptr) {
        return false;
    }
    const HWND overlay_hwnd = reinterpret_cast<HWND>(overlay->winId());
    return ::GetAncestor(hit, GA_ROOT) != ::GetAncestor(overlay_hwnd, GA_ROOT);
#else
    Q_UNUSED(overlay);
    Q_UNUSED(global);
    return true;
#endif
}

}  // namespace

TEST(ClickRippleTest, OverlayIsTopLevelAndFollowsHostAndDialog) {
    ConfigManager::instance().setOverride(QString::fromLatin1(kConfigClickRipple), true);
    ClickRipple* ripple = ClickRipple::Install();
    ASSERT_NE(ripple, nullptr);
    EXPECT_TRUE(ripple->isWindow());
    EXPECT_EQ(ripple->parentWidget(), nullptr);
    EXPECT_TRUE(ripple->windowFlags().testFlag(Qt::FramelessWindowHint));
    EXPECT_TRUE(ripple->windowFlags().testFlag(Qt::WindowTransparentForInput));
    EXPECT_TRUE(ripple->testAttribute(Qt::WA_TranslucentBackground));
    EXPECT_TRUE(ripple->testAttribute(Qt::WA_TransparentForMouseEvents));

    QWidget host;
    host.setGeometry(160, 140, 480, 360);
    auto* host_btn = new QPushButton(QStringLiteral("host"), &host);
    host_btn->setGeometry(40, 40, 120, 32);
    host.show();
    QTest::qWait(120);

    SendPress(host_btn, QPoint(20, 16));
    QCoreApplication::processEvents();
    EXPECT_TRUE(ripple->isVisible());
    EXPECT_EQ(ripple->ActiveCount(), 1);
    EXPECT_EQ(ripple->geometry(), host.frameGeometry());
    EXPECT_TRUE(IsWindowAbove(ripple, &host));
    EXPECT_TRUE(IsClickThrough(ripple, host_btn->mapToGlobal(QPoint(20, 16))));

    host.hide();
    QTest::qWait(50);
    EXPECT_FALSE(ripple->isVisible());
    EXPECT_EQ(ripple->ActiveCount(), 0);
    host.show();
    QTest::qWait(80);
    SendPress(host_btn, QPoint(20, 16));
    QCoreApplication::processEvents();
    EXPECT_TRUE(ripple->isVisible());

    QDialog dialog(&host);
    dialog.setModal(false);
    dialog.setGeometry(360, 260, 320, 200);
    auto* dialog_btn = new QPushButton(QStringLiteral("dialog"), &dialog);
    dialog_btn->setGeometry(30, 30, 120, 32);
    dialog.show();
    QTest::qWait(120);

    SendPress(dialog_btn, QPoint(20, 16));
    QCoreApplication::processEvents();
    EXPECT_TRUE(ripple->isVisible());
    EXPECT_EQ(ripple->ActiveCount(), 1);
    EXPECT_EQ(ripple->geometry(), dialog.frameGeometry());
    EXPECT_TRUE(IsWindowAbove(ripple, &dialog));
    EXPECT_TRUE(IsClickThrough(ripple, dialog_btn->mapToGlobal(QPoint(20, 16))));

    dialog.hide();
    QTest::qWait(50);
    EXPECT_FALSE(ripple->isVisible());
    EXPECT_EQ(ripple->ActiveCount(), 0);
    host.hide();
}

TEST(ClickRippleTest, OverlayCoversModalDialog) {
    ConfigManager::instance().setOverride(QString::fromLatin1(kConfigClickRipple), true);
    ClickRipple* ripple = ClickRipple::Install();
    ASSERT_NE(ripple, nullptr);

    QWidget host;
    host.setGeometry(120, 100, 420, 300);
    host.show();
    QTest::qWait(100);

    QDialog modal(&host);
    modal.setModal(true);
    modal.setGeometry(240, 180, 340, 220);
    auto* modal_btn = new QPushButton(QStringLiteral("modal"), &modal);
    modal_btn->setGeometry(30, 30, 120, 32);
    modal.show();
    QTest::qWait(120);

    EXPECT_TRUE(host.isVisible());
    EXPECT_TRUE(modal.isVisible());
    EXPECT_TRUE(modal_btn->isVisible());
    EXPECT_EQ(modal_btn->window(), &modal);
    EXPECT_TRUE(ClickRipple::IsEnabled());
    SendPress(modal_btn, QPoint(20, 16));
    QCoreApplication::processEvents();
    EXPECT_TRUE(ripple->isVisible());
    EXPECT_EQ(ripple->ActiveCount(), 1);
    EXPECT_EQ(ripple->geometry(), modal.frameGeometry());
    EXPECT_TRUE(IsWindowAbove(ripple, &modal));
    EXPECT_TRUE(IsClickThrough(ripple, modal_btn->mapToGlobal(QPoint(20, 16))));

    modal.hide();
    QTest::qWait(50);
    EXPECT_FALSE(ripple->isVisible());
    EXPECT_EQ(ripple->ActiveCount(), 0);
    host.hide();
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
