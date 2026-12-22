#include "pages/help_doc/docs_navigation_history.h"

#include <gtest/gtest.h>

TEST(DocsNavigationHistory, PushBackForwardAndDuplicateSuppression) {
    DocsNavigationHistory history;
    EXPECT_FALSE(history.CanGoBack());
    EXPECT_FALSE(history.CanGoForward());
    history.Push(QStringLiteral("a.md"), QString());
    history.Push(QStringLiteral("a.md"), QString());
    history.Push(QStringLiteral("b.md"), QStringLiteral("h1"));
    EXPECT_TRUE(history.CanGoBack());
    const DocsNavigationHistory::Entry* back = history.GoBack();
    ASSERT_NE(back, nullptr);
    EXPECT_EQ(back->path, QStringLiteral("a.md"));
    EXPECT_TRUE(history.CanGoForward());
    const DocsNavigationHistory::Entry* forward = history.GoForward();
    ASSERT_NE(forward, nullptr);
    EXPECT_EQ(forward->path, QStringLiteral("b.md"));
    EXPECT_EQ(forward->anchor, QStringLiteral("h1"));
}

TEST(DocsNavigationHistory, NewNavigationTruncatesForwardBranch) {
    DocsNavigationHistory history;
    history.Push(QStringLiteral("a.md"), QString());
    history.Push(QStringLiteral("b.md"), QString());
    history.Push(QStringLiteral("c.md"), QString());
    ASSERT_NE(history.GoBack(), nullptr);
    ASSERT_NE(history.GoBack(), nullptr);
    history.Push(QStringLiteral("d.md"), QString());
    EXPECT_FALSE(history.CanGoForward());
    const DocsNavigationHistory::Entry* back = history.GoBack();
    ASSERT_NE(back, nullptr);
    EXPECT_EQ(back->path, QStringLiteral("a.md"));
}
