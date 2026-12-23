#ifndef QWIDGET_NEW_UI_TOOLBOX_PAGE_H_
#define QWIDGET_NEW_UI_TOOLBOX_PAGE_H_

#include <QWidget>

class QLabel;
class QuickSwitch;

// 控件工具箱：把可复用的自绘控件集中在一页，方便对照与复制
class ToolboxPage : public QWidget {
    Q_OBJECT
public:
    explicit ToolboxPage(QWidget* parent = nullptr);

private:
    QWidget* MakeSwitchCard();
    QWidget* MakeButtonCard();
    QWidget* MakeMd3ButtonCard();
    QWidget* MakeComboCard();
    QWidget* MakeToastCard();
    QWidget* MakeNoteCard();

    QuickSwitch* switch_ = nullptr;
    QLabel* switch_state_ = nullptr;
    QLabel* click_count_ = nullptr;
    QLabel* md3_click_count_ = nullptr;
    QLabel* combo_state_ = nullptr;
    int clicks_ = 0;
    int md3_clicks_ = 0;
};

#endif  // QWIDGET_NEW_UI_TOOLBOX_PAGE_H_
