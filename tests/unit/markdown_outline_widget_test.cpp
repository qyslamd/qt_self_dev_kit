#include "pages/help_doc/markdown_outline_widget.h"

#include <QApplication>
#include <QTreeWidgetItem>
#include <gtest/gtest.h>

int main(int argc, char** argv) {
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    QApplication app(argc, argv);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

TEST(MarkdownOutlineWidget, BuildsHierarchyAndSelectsAnchor) {
    MarkdownOutlineWidget outline;
    QVector<MarkdownHeading> headings;
    headings.append(MarkdownHeading{1, QStringLiteral("顶"), QStringLiteral("top")});
    headings.append(MarkdownHeading{2, QStringLiteral("子"), QStringLiteral("child")});
    headings.append(MarkdownHeading{2, QStringLiteral("次子"), QStringLiteral("child-2")});
    headings.append(MarkdownHeading{1, QStringLiteral("第二章"), QStringLiteral("second")});
    outline.SetHeadings(headings);

    ASSERT_EQ(outline.topLevelItemCount(), 2);
    QTreeWidgetItem* first = outline.topLevelItem(0);
    ASSERT_NE(first, nullptr);
    EXPECT_EQ(first->text(0), QStringLiteral("顶"));
    ASSERT_EQ(first->childCount(), 2);
    EXPECT_EQ(first->child(0)->text(0), QStringLiteral("子"));
    EXPECT_EQ(first->child(1)->text(0), QStringLiteral("次子"));
    EXPECT_EQ(outline.topLevelItem(1)->text(0), QStringLiteral("第二章"));

    outline.SetCurrentAnchor(QStringLiteral("child"));
    ASSERT_NE(outline.currentItem(), nullptr);
    EXPECT_EQ(outline.currentItem()->text(0), QStringLiteral("子"));
    outline.SetCurrentAnchor(QStringLiteral("missing"));
    EXPECT_EQ(outline.currentItem(), nullptr);
}
