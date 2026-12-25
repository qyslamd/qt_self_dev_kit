#ifndef QWIDGET_NEW_UI_PAGES_STYLESHEET_PROGRESS_STYLE_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_STYLESHEET_PROGRESS_STYLE_PAGE_H_

#include <QWidget>

// 展示 progress.qss 中进度条与滑块的外观
class ProgressStylePage : public QWidget {
public:
    explicit ProgressStylePage(QWidget* parent = nullptr);

private:
    void InitUi();
};

#endif  // QWIDGET_NEW_UI_PAGES_STYLESHEET_PROGRESS_STYLE_PAGE_H_
