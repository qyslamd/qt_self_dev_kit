#ifndef QWIDGET_NEW_UI_PAGES_STYLESHEET_STYLESHEET_GALLERY_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_STYLESHEET_STYLESHEET_GALLERY_PAGE_H_

#include <QWidget>

class QListView;
class QStackedWidget;
class QStringListModel;

// 样式表外观入口：左侧 QListView 列出分类，右侧 QStackedWidget 切换展示页
class StyleSheetGalleryPage : public QWidget {
public:
    explicit StyleSheetGalleryPage(QWidget* parent = nullptr);

private:
    void InitUi();
    void InitSignals();

    QListView* nav_list_ = nullptr;
    QStringListModel* nav_model_ = nullptr;
    QStackedWidget* stack_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_PAGES_STYLESHEET_STYLESHEET_GALLERY_PAGE_H_
