#include "widgets/click_feedback.h"

#include "core/config/config_defs.h"
#include "core/config/config_manager.h"

#include <QApplication>
#include <QDialog>
#include <QElapsedTimer>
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

bool IsWindowAbove(QWidget* upper, QWidget* lower);
bool IsClickThrough(QWidget* overlay, const QPoint& global);

// 测试进程不一定能抢到系统前台焦点，直接指定活动窗口让 isActiveWindow 可预测
void ActivateTestWindow(QWidget* window) {
    window->raise();
    window->activateWindow();
    QApplication::setActiveWindow(window);
    QTest::qWait(120);
}

struct FeedbackObservation {
    bool first_painted = false;
    bool visible_at_paint = false;
    QRect geometry_at_paint;
    QRect host_frame_at_paint;
    bool above_host_at_paint = false;
    bool click_through_at_paint = false;
    qint64 elapsed_ms = 0;
};

FeedbackObservation ShowAndObserve(ClickFeedback* feedback, QWidget* target, const QPoint& local,
                                   QWidget* expected_host) {
    FeedbackObservation obs;
    const QPoint global = target->mapToGlobal(local);
    const QMetaObject::Connection conn = QObject::connect(feedback, &ClickFeedback::firstFramePainted, [&]() {
        obs.first_painted = true;
        obs.visible_at_paint = feedback->isVisible();
        obs.geometry_at_paint = feedback->geometry();
        obs.host_frame_at_paint = expected_host->frameGeometry();
        obs.above_host_at_paint = IsWindowAbove(feedback, expected_host);
        obs.click_through_at_paint = IsClickThrough(feedback, global);
    });
    QElapsedTimer timer;
    timer.start();
    ClickFeedback::Show(target, global);
    obs.elapsed_ms = timer.elapsed();
    QObject::disconnect(conn);
    return obs;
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

TEST(ClickFeedbackTest, OverlayIsTopLevelAndWaitsUntilFinished) {
    ConfigManager::instance().setOverride(QString::fromLatin1(kConfigClickFeedback), true);
    ClickFeedback* feedback = ClickFeedback::Install();
    ASSERT_NE(feedback, nullptr);
    EXPECT_TRUE(feedback->isWindow());
    EXPECT_EQ(feedback->parentWidget(), nullptr);
    EXPECT_TRUE(feedback->windowFlags().testFlag(Qt::FramelessWindowHint));
    EXPECT_TRUE(feedback->windowFlags().testFlag(Qt::WindowTransparentForInput));
    EXPECT_TRUE(feedback->testAttribute(Qt::WA_TranslucentBackground));
    EXPECT_TRUE(feedback->testAttribute(Qt::WA_TransparentForMouseEvents));

    QWidget host;
    host.setGeometry(160, 140, 480, 360);
    auto* host_btn = new QPushButton(QStringLiteral("host"), &host);
    host_btn->setGeometry(40, 40, 120, 32);
    host.show();
    EXPECT_TRUE(QTest::qWaitForWindowExposed(&host, 15000));
    ActivateTestWindow(&host);

    const FeedbackObservation host_obs = ShowAndObserve(feedback, host_btn, QPoint(20, 16), &host);
    EXPECT_TRUE(host_obs.first_painted);
    EXPECT_TRUE(host_obs.visible_at_paint);
    EXPECT_EQ(host_obs.geometry_at_paint, host_obs.host_frame_at_paint);
#ifdef Q_OS_WIN
    EXPECT_EQ(host_obs.geometry_at_paint, host.frameGeometry());
#endif
    EXPECT_TRUE(host_obs.above_host_at_paint);
    EXPECT_TRUE(host_obs.click_through_at_paint);
    EXPECT_GE(host_obs.elapsed_ms, 80);
    EXPECT_LT(host_obs.elapsed_ms, 500);
    EXPECT_EQ(feedback->ActiveCount(), 0);
    EXPECT_FALSE(feedback->isVisible());

    QDialog dialog(&host);
    dialog.setModal(false);
    dialog.setGeometry(360, 260, 320, 200);
    auto* dialog_btn = new QPushButton(QStringLiteral("dialog"), &dialog);
    dialog_btn->setGeometry(30, 30, 120, 32);
    dialog.show();
    EXPECT_TRUE(QTest::qWaitForWindowExposed(&dialog, 15000));
    ActivateTestWindow(&dialog);

    const FeedbackObservation dialog_obs = ShowAndObserve(feedback, dialog_btn, QPoint(20, 16), &dialog);
    EXPECT_TRUE(dialog_obs.first_painted);
    EXPECT_TRUE(dialog_obs.visible_at_paint);
    EXPECT_EQ(dialog_obs.geometry_at_paint, dialog_obs.host_frame_at_paint);
#ifdef Q_OS_WIN
    EXPECT_EQ(dialog_obs.geometry_at_paint, dialog.frameGeometry());
#endif
    EXPECT_TRUE(dialog_obs.above_host_at_paint);
    EXPECT_TRUE(dialog_obs.click_through_at_paint);
    EXPECT_GE(dialog_obs.elapsed_ms, 80);
    EXPECT_LT(dialog_obs.elapsed_ms, 500);
    EXPECT_EQ(feedback->ActiveCount(), 0);
    EXPECT_FALSE(feedback->isVisible());

    dialog.hide();
    host.hide();
}

TEST(ClickFeedbackTest, HiddenWhenHostInactive) {
    ConfigManager::instance().setOverride(QString::fromLatin1(kConfigClickFeedback), true);
    ClickFeedback* feedback = ClickFeedback::Install();
    ASSERT_NE(feedback, nullptr);

    QWidget host;
    host.setGeometry(140, 120, 420, 280);
    auto* host_btn = new QPushButton(QStringLiteral("host"), &host);
    host_btn->setGeometry(40, 40, 120, 32);
    host.show();
    EXPECT_TRUE(QTest::qWaitForWindowExposed(&host, 15000));
    ActivateTestWindow(&host);
    ASSERT_TRUE(host.isActiveWindow());

    QWidget other;
    other.setGeometry(680, 160, 240, 140);
    other.show();
    EXPECT_TRUE(QTest::qWaitForWindowExposed(&other, 15000));
    ActivateTestWindow(&other);
    ASSERT_FALSE(host.isActiveWindow());

    bool painted = false;
    const QMetaObject::Connection conn =
        QObject::connect(feedback, &ClickFeedback::firstFramePainted, [&painted]() { painted = true; });
    QElapsedTimer timer;
    timer.start();
    ClickFeedback::Show(host_btn, host_btn->mapToGlobal(QPoint(20, 16)));
    const qint64 elapsed_ms = timer.elapsed();
    QObject::disconnect(conn);
    EXPECT_FALSE(painted);
    EXPECT_EQ(feedback->ActiveCount(), 0);
    EXPECT_FALSE(feedback->isVisible());
    EXPECT_LT(elapsed_ms, 50);

    ActivateTestWindow(&host);
    ASSERT_TRUE(host.isActiveWindow());
    const FeedbackObservation reactivated = ShowAndObserve(feedback, host_btn, QPoint(20, 16), &host);
    EXPECT_TRUE(reactivated.first_painted);
    EXPECT_TRUE(reactivated.visible_at_paint);
    EXPECT_EQ(feedback->ActiveCount(), 0);
    EXPECT_FALSE(feedback->isVisible());

    other.hide();
    host.hide();
}

TEST(ClickFeedbackTest, OverlayCoversModalDialog) {
    ConfigManager::instance().setOverride(QString::fromLatin1(kConfigClickFeedback), true);
    ClickFeedback* feedback = ClickFeedback::Install();
    ASSERT_NE(feedback, nullptr);

    QWidget host;
    host.setGeometry(120, 100, 420, 300);
    host.show();
    EXPECT_TRUE(QTest::qWaitForWindowExposed(&host, 15000));
    QTest::qWait(100);

    QDialog modal(&host);
    modal.setModal(true);
    modal.setGeometry(240, 180, 340, 220);
    auto* modal_btn = new QPushButton(QStringLiteral("modal"), &modal);
    modal_btn->setGeometry(30, 30, 120, 32);
    modal.show();
    EXPECT_TRUE(QTest::qWaitForWindowExposed(&modal, 15000));
    ActivateTestWindow(&modal);

    EXPECT_TRUE(host.isVisible());
    EXPECT_TRUE(modal.isVisible());
    EXPECT_TRUE(modal_btn->isVisible());
    EXPECT_EQ(modal_btn->window(), &modal);
    EXPECT_TRUE(ClickFeedback::IsEnabled());

    const FeedbackObservation obs = ShowAndObserve(feedback, modal_btn, QPoint(20, 16), &modal);
    EXPECT_TRUE(obs.first_painted);
    EXPECT_TRUE(obs.visible_at_paint);
    EXPECT_EQ(obs.geometry_at_paint, obs.host_frame_at_paint);
#ifdef Q_OS_WIN
    EXPECT_EQ(obs.geometry_at_paint, modal.frameGeometry());
#endif
    EXPECT_TRUE(obs.above_host_at_paint);
    EXPECT_TRUE(obs.click_through_at_paint);
    EXPECT_GE(obs.elapsed_ms, 80);
    EXPECT_LT(obs.elapsed_ms, 500);
    EXPECT_EQ(feedback->ActiveCount(), 0);
    EXPECT_FALSE(feedback->isVisible());

    modal.hide();
    host.hide();
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
