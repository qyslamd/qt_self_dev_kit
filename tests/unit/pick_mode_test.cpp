#include "funq_embed/funq_embed.h"

#include <QApplication>
#include <QCoreApplication>
#include <QMouseEvent>
#include <QStringList>
#include <QWidget>
#include <gtest/gtest.h>

namespace {

QStringList g_messages;

void CaptureMessages(QtMsgType type, const QMessageLogContext& context, const QString& message) {
    Q_UNUSED(type);
    Q_UNUSED(context);
    g_messages.append(message);
}

}  // namespace

TEST(PickModeTest, PrintsWidgetPathAndPropertiesOnShiftCtrlClick) {
    QWidget host;
    host.setObjectName(QStringLiteral("pick-host"));
    auto* child = new QWidget(&host);
    child->setObjectName(QStringLiteral("pick-target"));

    funq_embed::PickMode& mode = funq_embed::PickMode::Instance();
    mode.Stop();
    ASSERT_FALSE(mode.IsActive());
    ASSERT_TRUE(mode.Start());
    EXPECT_TRUE(mode.IsActive());
    EXPECT_TRUE(mode.Start());
    EXPECT_TRUE(mode.IsActive());

    const QPoint local(6, 7);
    const QPoint global = child->mapToGlobal(local);

    g_messages.clear();
    QMouseEvent plain(QEvent::MouseButtonPress, local, global, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(child, &plain);
    EXPECT_TRUE(g_messages.isEmpty());

    QMouseEvent shift_only(QEvent::MouseButtonPress, local, global, Qt::LeftButton, Qt::LeftButton, Qt::ShiftModifier);
    QCoreApplication::sendEvent(child, &shift_only);
    EXPECT_TRUE(g_messages.isEmpty());

    QMouseEvent pick_event(QEvent::MouseButtonPress, local, global, Qt::LeftButton, Qt::LeftButton,
                           Qt::ShiftModifier | Qt::ControlModifier);
    QCoreApplication::sendEvent(child, &pick_event);
    const QString output = g_messages.join(QLatin1Char('\n'));
    EXPECT_TRUE(output.contains(QStringLiteral("WIDGET: `pick-host::pick-target`"))) << output.toStdString();
    EXPECT_TRUE(output.contains(QStringLiteral("(pos: 6, 7)"))) << output.toStdString();
    EXPECT_TRUE(output.contains(QStringLiteral("objectName: pick-target"))) << output.toStdString();

    mode.Stop();
    EXPECT_FALSE(mode.IsActive());
    g_messages.clear();
    QCoreApplication::sendEvent(child, &pick_event);
    EXPECT_TRUE(g_messages.isEmpty());
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    qInstallMessageHandler(CaptureMessages);
    const int result = RUN_ALL_TESTS();
    qInstallMessageHandler(nullptr);
    return result;
}
