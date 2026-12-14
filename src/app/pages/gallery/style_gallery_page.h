#ifndef QWIDGET_NEW_UI_PAGES_GALLERY_STYLE_GALLERY_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_GALLERY_STYLE_GALLERY_PAGE_H_

#include <QStringList>
#include <QWidget>

class QStackedWidget;
class QTabBar;
class QLabel;
class QSyntaxHighlighter;
class QTextEdit;

// 样式墙：把底座样式表覆盖到的控件按类别摆一遍，右侧同时显示这一类对应的
// QSS 源文件，左边用垂直标签条切类。
//
// 页面本身不做业务，只做"活文档"：想看某个控件的样式长什么样、由哪几条规则
// 决定，在这里一眼能看到。
class StyleGalleryPage : public QWidget {
    Q_OBJECT
    Q_PROPERTY(QString sourceText READ sourceText)
public:
    explicit StyleGalleryPage(QWidget* parent = nullptr);

    // 当前显示的 QSS 原文：外部工具（funq）用它断言面板内容
    QString sourceText() const;

protected:
    void changeEvent(QEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    struct Category {
        QString title;
        QString qss_file;  // 底座层文件名，如 button.qss
        QWidget* page = nullptr;
    };

    void AddCategory(const QString& title, const QString& qss_file, QWidget* page);
    // 标签条的配色：靠轨道底色 + 选中块形成"卡片"，不然白底上全是隐形块
    void ApplyTabPalette();
    // 底色和文字走 QSS；只有语法高亮的颜色需要按主题在这里设
    void ApplySourceTheme();
    void ShowCategory(int index);
    void ReloadSource();

    QTabBar* tabs_ = nullptr;
    QStackedWidget* stack_ = nullptr;
    QTextEdit* source_ = nullptr;
    QSyntaxHighlighter* highlighter_ = nullptr;
    QLabel* source_title_ = nullptr;
    QList<Category> categories_;
};

#endif  // QWIDGET_NEW_UI_PAGES_GALLERY_STYLE_GALLERY_PAGE_H_
