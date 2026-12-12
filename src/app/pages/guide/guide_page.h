#ifndef QWIDGET_NEW_UI_GUIDE_PAGE_H_
#define QWIDGET_NEW_UI_GUIDE_PAGE_H_

#include <QList>
#include <QRect>
#include <QString>
#include <QWidget>

class QLineEdit;
class QPushButton;
class TourBridge;
class TourOverlay;

// 引导演示页：三个靶控件 + 一个“开始引导”按钮。
// 遮罩与气泡挂在窗口级顶层浮层上，页面只负责算矩形、推进步骤。
class GuidePage : public QWidget {
    Q_OBJECT
public:
    explicit GuidePage(QWidget* parent = nullptr);
    ~GuidePage() override;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    struct Step {
        QWidget* target = nullptr;
        QString title;
        QString text;
    };

    void StartTour();
    void FinishTour();
    void ShowStep();
    QList<QRect> LocalAnchors() const;
    void SyncOverlayGeometry();

    TourOverlay* overlay_ = nullptr;
    TourBridge* bridge_ = nullptr;
    QWidget* host_ = nullptr;
    QList<Step> steps_;
    int index_ = 0;

    QPushButton* start_button_ = nullptr;
    QWidget* target_button_ = nullptr;
    QWidget* target_input_ = nullptr;
    QWidget* target_card_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_GUIDE_PAGE_H_
