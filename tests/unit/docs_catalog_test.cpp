#include "pages/help_doc/docs_catalog.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <gtest/gtest.h>

namespace {

void WriteTextFile(const QString& path, const QString& text) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    ASSERT_TRUE(file.open(QIODevice::WriteOnly | QIODevice::Text));
    file.write(text.toUtf8());
}

TEST(DocsCatalog, LoadsManifestEntriesAndRejectsOutsidePaths) {
    QTemporaryDir temp;
    ASSERT_TRUE(temp.isValid());
    const QDir root(temp.path());
    WriteTextFile(root.filePath(QStringLiteral("guide/intro.md")), QStringLiteral("# 介绍\n"));
    QString outside_path;
    {
        QTemporaryDir outside;
        ASSERT_TRUE(outside.isValid());
        outside_path = QDir(outside.path()).filePath(QStringLiteral("outside.md"));
        WriteTextFile(outside_path, QStringLiteral("# 外部\n"));
    }
    WriteTextFile(root.filePath(QStringLiteral("manifest.json")), QStringLiteral(R"({"documents":[
                      {"title":"介绍","file":"guide/intro.md","category":"指南"},
                      {"title":"越界1","file":"../escape.md","category":"坏"},
                      {"title":"越界2","file":"%1","category":"坏"}
                  ]})")
                                                                      .arg(QDir::cleanPath(outside_path)));

    DocsCatalog catalog;
    ASSERT_TRUE(catalog.Load(temp.path()));
    ASSERT_EQ(catalog.entries().size(), 1);
    EXPECT_EQ(catalog.entries().first().title, QStringLiteral("介绍"));
    EXPECT_EQ(catalog.entries().first().category, QStringLiteral("指南"));
    EXPECT_EQ(catalog.entries().first().relative_path, QStringLiteral("guide/intro.md"));
    EXPECT_TRUE(catalog.Contains(catalog.entries().first().absolute_path));
    EXPECT_FALSE(catalog.Contains(outside_path));
}

TEST(DocsCatalog, FallsBackToRecursiveMarkdownScan) {
    QTemporaryDir temp;
    ASSERT_TRUE(temp.isValid());
    const QDir root(temp.path());
    WriteTextFile(root.filePath(QStringLiteral("a.md")), QStringLiteral("# 第一篇\n"));
    WriteTextFile(root.filePath(QStringLiteral("sub/b.markdown")), QStringLiteral("# 第二篇\n"));

    DocsCatalog catalog;
    ASSERT_TRUE(catalog.Load(temp.path()));
    ASSERT_EQ(catalog.entries().size(), 2);
    bool found_a = false;
    bool found_b = false;
    for (const DocEntry& entry : catalog.entries()) {
        if (entry.relative_path == QLatin1String("a.md")) {
            found_a = true;
            EXPECT_EQ(entry.title, QStringLiteral("第一篇"));
        }
        if (entry.relative_path == QLatin1String("sub/b.markdown")) {
            found_b = true;
            EXPECT_EQ(entry.title, QStringLiteral("第二篇"));
            EXPECT_EQ(entry.category, QStringLiteral("sub"));
        }
    }
    EXPECT_TRUE(found_a);
    EXPECT_TRUE(found_b);
}

TEST(DocsCatalog, ReportsMissingRootAndEmptyDirectory) {
    QTemporaryDir temp;
    ASSERT_TRUE(temp.isValid());
    DocsCatalog catalog;
    EXPECT_FALSE(catalog.Load(QDir(temp.path()).filePath(QStringLiteral("missing"))));
    EXPECT_FALSE(catalog.error().isEmpty());
    EXPECT_FALSE(catalog.Load(temp.path()));
    EXPECT_FALSE(catalog.error().isEmpty());
}

}  // namespace
