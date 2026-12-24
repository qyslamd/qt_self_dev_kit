#include "widgets/md3_color_dialog.h"

#include <QAbstractButton>
#include <QApplication>
#include <QLineEdit>
#include <QSpinBox>
#include <gtest/gtest.h>

int main(int argc, char** argv) {
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    QApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

TEST(Md3ColorDialog, StartsFromOpaqueInitialColor) {
    const Md3ColorDialog dialog(QColor(0x12, 0x34, 0x56, 0x80));
    EXPECT_EQ(dialog.SelectedColor(), QColor(0x12, 0x34, 0x56));
}

TEST(Md3ColorDialog, HexAndRgbInputsStayInSync) {
    Md3ColorDialog dialog(QColor(QStringLiteral("#0078D4")));
    auto* hex = dialog.findChild<QLineEdit*>(QStringLiteral("md3-color-hex"));
    auto* red = dialog.findChild<QSpinBox*>(QStringLiteral("md3-color-red"));
    auto* green = dialog.findChild<QSpinBox*>(QStringLiteral("md3-color-green"));
    auto* blue = dialog.findChild<QSpinBox*>(QStringLiteral("md3-color-blue"));
    ASSERT_NE(hex, nullptr);
    ASSERT_NE(red, nullptr);
    ASSERT_NE(green, nullptr);
    ASSERT_NE(blue, nullptr);
    EXPECT_EQ(hex->text(), QStringLiteral("#0078d4"));

    hex->setText(QStringLiteral("#123456"));
    EXPECT_EQ(dialog.SelectedColor(), QColor(QStringLiteral("#123456")));
    EXPECT_EQ(red->value(), 0x12);
    EXPECT_EQ(green->value(), 0x34);
    EXPECT_EQ(blue->value(), 0x56);

    red->setValue(0xAB);
    EXPECT_EQ(dialog.SelectedColor(), QColor(QStringLiteral("#ab3456")));
    EXPECT_EQ(hex->text(), QStringLiteral("#ab3456"));
}

TEST(Md3ColorDialog, InvalidHexRevertsOnEditingFinished) {
    Md3ColorDialog dialog(QColor(QStringLiteral("#0078D4")));
    auto* hex = dialog.findChild<QLineEdit*>(QStringLiteral("md3-color-hex"));
    ASSERT_NE(hex, nullptr);

    hex->setText(QStringLiteral("#12"));
    EXPECT_EQ(dialog.SelectedColor(), QColor(QStringLiteral("#0078D4")));
    QMetaObject::invokeMethod(hex, "editingFinished");
    EXPECT_EQ(hex->text(), QStringLiteral("#0078d4"));
}

TEST(Md3ColorDialog, ConfirmButtonExposesSelectedColor) {
    Md3ColorDialog dialog(QColor(QStringLiteral("#0078D4")));
    auto* hex = dialog.findChild<QLineEdit*>(QStringLiteral("md3-color-hex"));
    auto* ok = dialog.findChild<QAbstractButton*>(QStringLiteral("md3-color-ok"));
    ASSERT_NE(hex, nullptr);
    ASSERT_NE(ok, nullptr);
    hex->setText(QStringLiteral("#abcdef"));
    ok->click();
    EXPECT_EQ(dialog.result(), static_cast<int>(QDialog::Accepted));
    EXPECT_EQ(dialog.SelectedColor(), QColor(QStringLiteral("#abcdef")));
}
