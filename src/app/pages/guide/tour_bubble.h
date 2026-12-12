#ifndef QWIDGET_NEW_UI_TOUR_BUBBLE_H_
#define QWIDGET_NEW_UI_TOUR_BUBBLE_H_

#include <QFrame>

class QLabel;
class QPushButton;

// 引导气泡：标题、说明、步骤号与三个按钮；圆角底由 QSS 负责
class TourBubble : public QFrame {
    Q_OBJECT
public:
    explicit TourBubble(QWidget* parent = nullptr);

    // 更新一屏文案；can_prev=false 时隐藏“上一步”，is_last 时下一步变“完成”
    void SetContent(const QString& title, const QString& text, int index, int total, bool can_prev, bool is_last);

    // 被动模式：隐藏步骤号与三个按钮，只留标题/说明（外部高亮用）
    void SetPassive(bool passive);

signals:
    void PrevRequested();
    void NextRequested();
    void SkipRequested();

private:
    QLabel* title_ = nullptr;
    QLabel* text_ = nullptr;
    QLabel* step_ = nullptr;
    QPushButton* prev_ = nullptr;
    QPushButton* next_ = nullptr;
    QPushButton* skip_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_TOUR_BUBBLE_H_
