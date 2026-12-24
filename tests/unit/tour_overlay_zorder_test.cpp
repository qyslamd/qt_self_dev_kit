#include "tour_catalog.h"
#include "tour_controller.h"
#include "tour_overlay.h"

#include <QAbstractButton>
#include <QApplication>
#include <QTest>
#include <QWidget>
#include <gtest/gtest.h>

#ifdef Q_OS_WIN
// clang-format off
#include <windows.h>
// clang-format on
#endif

namespace {

QWidget* FindBubble() {
    for (QWidget* widget : QApplication::topLevelWidgets()) {
        if (widget->objectName() == QLatin1String("bubble_self")) {
            return widget;
        }
    }
    return nullptr;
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

}  // namespace

TEST(TourOverlayZOrder, BubbleStaysAboveOverlayAfterCrossTopicTransition) {
    QWidget host;
    host.resize(800, 600);
    host.move(100, 100);

    auto* first_target = new QWidget(&host);
    first_target->setGeometry(80, 80, 120, 36);
    first_target->show();
    auto* second_target = new QWidget(&host);
    second_target->setGeometry(80, 160, 120, 36);
    second_target->show();

    TourController controller;
    controller.setViewport(&host);

    const auto add_topic = [&controller](const QString& name, QWidget* target) {
        auto* step = new TourStep(StepContent{WidgetTarget{target}});
        step->withDescription(QStringLiteral("step"));
        auto* topic = new TourTopic(name, name);
        topic->setInteractive(true);
        topic->addStep(step);
        controller.addTopic(topic);
    };
    add_topic(QStringLiteral("topic1"), first_target);
    add_topic(QStringLiteral("topic2"), second_target);

    host.show();
    QTest::qWait(150);
    controller.startAll(false);
    QTest::qWait(150);

    QWidget* bubble = FindBubble();
    ASSERT_NE(bubble, nullptr);
    ASSERT_TRUE(bubble->isVisible());

    auto* next = bubble->findChild<QAbstractButton*>(QStringLiteral("bubble_next"));
    ASSERT_NE(next, nullptr);
    next->click();
    QTest::qWait(150);

    ASSERT_TRUE(controller.isRunning());
    ASSERT_TRUE(controller.overlay()->isVisible());
    EXPECT_TRUE(IsWindowAbove(bubble, controller.overlay()));
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
