#ifndef QWIDGET_NEW_UI_PAGES_GUIDE_TOUR_TOPICS_H_
#define QWIDGET_NEW_UI_PAGES_GUIDE_TOUR_TOPICS_H_

class MainWindow;
class TourController;

// 把本仓真实界面的引导主题注册到 TourController：步骤目标在进入该步时
// 按页面 id + objectName 动态解析，配合懒创建页面使用
void RegisterAppTourTopics(MainWindow* window, TourController* controller);

#endif  // QWIDGET_NEW_UI_PAGES_GUIDE_TOUR_TOPICS_H_
