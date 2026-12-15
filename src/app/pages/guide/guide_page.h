#ifndef QWIDGET_NEW_UI_GUIDE_PAGE_H_
#define QWIDGET_NEW_UI_GUIDE_PAGE_H_

#include <QWidget>

class QLineEdit;
class QPushButton;
class TourController;
class TourTopic;

// 引导演示页：只提供示例靶控件与一个示例主题，引导流程交给 tour 库的
// TourController 驱动；遮罩与气泡由库负责，页面不再自己算几何、接事件。
class GuidePage : public QWidget {
    Q_OBJECT
public:
    explicit GuidePage(TourController* controller, QWidget* parent = nullptr);
    ~GuidePage() override;

protected:
    void hideEvent(QHideEvent* event) override;

private:
    void InitUi();
    void InitSignals();

    void StartTour();
    void StopTour();

    TourController* controller_ = nullptr;
    TourTopic* topic_ = nullptr;

    QPushButton* start_button_ = nullptr;
    QWidget* target_button_ = nullptr;
    QWidget* target_input_ = nullptr;
    QWidget* target_card_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_GUIDE_PAGE_H_
