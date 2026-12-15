#include "pages/guide/tour_topics.h"

#include "shell/mainwindow.h"
#include "tour/tour_catalog.h"
#include "tour/tour_controller.h"

#include <QList>
#include <QString>
#include <QTimer>
#include <QWidget>

namespace {

// 一步：进入时切到 page_id 对应页面（空串表示不切页），按 objectName 找真实控件，
// 再把结果写给步骤；页面是懒创建的，所以每次进入都重新解析
TourStep* MakeStep(MainWindow* window, TourController* controller, const QString& page_id, const QString& object_name,
                   const QString& description) {
    auto* step = new TourStep(StepContent{WidgetTarget{nullptr}});
    step->withDescription(description);
    step->setEnterFunc([window, controller, step, page_id, object_name]() {
        if (!page_id.isEmpty()) {
            window->EnsurePageForTour(page_id);
        }
        QWidget* target = window->findChild<QWidget*>(object_name);
        step->setContent(StepContent{WidgetTarget{target}});
        // 布局/滚动区可能要到下一轮事件循环才稳定，再刷新一次
        QTimer::singleShot(0, controller, [controller]() { controller->refreshCurrentStepHighlight(); });
    });
    return step;
}

TourTopic* MakeTopic(const QString& name, const QString& desc, bool interactive, QList<TourStep*> steps) {
    auto* topic = new TourTopic(name, desc);
    topic->setInteractive(interactive);
    for (TourStep* step : steps) {
        topic->addStep(step);
    }
    return topic;
}

}  // namespace

void RegisterAppTourTopics(MainWindow* window, TourController* controller) {
    if (window == nullptr || controller == nullptr) {
        return;
    }

    controller->addTopic(MakeTopic(
        QStringLiteral("窗口导航"), QStringLiteral("首页卡片、标签条与标题栏布局按钮"), true,
        {
            MakeStep(window, controller, QStringLiteral("home"), QStringLiteral("home-card-settings"),
                     QStringLiteral("首页卡片：点哪张就按需创建并打开对应页面，页面关闭后再次点卡片会重新构造。")),
            MakeStep(window, controller, QString(), QStringLiteral("main-tabs"),
                     QStringLiteral("标签条：列出已打开的页面，可以拖动重排，点标签上的小叉关闭页面。")),
            MakeStep(window, controller, QString(), QStringLiteral("layout-button"),
                     QStringLiteral("标题栏布局按钮：点一下在顶部标签和左侧标签之间切换，布局立即重建。")),
        }));

    controller->addTopic(
        MakeTopic(QStringLiteral("控件工具箱"), QStringLiteral("自绘开关、按钮与下拉框的实际操作"), true,
                  {
                      MakeStep(window, controller, QStringLiteral("toolbox"), QStringLiteral("toolbox-switch"),
                               QStringLiteral("自绘开关：点一下即可切换，开/关状态和配色跟随当前主题与调色板。")),
                      MakeStep(window, controller, QStringLiteral("toolbox"), QStringLiteral("toolbox-primary"),
                               QStringLiteral("主要操作按钮：点一下，右侧的点击次数会加一。")),
                      MakeStep(window, controller, QStringLiteral("toolbox"), QStringLiteral("toolbox-combo"),
                               QStringLiteral("无阴影下拉框：点开可以选择条目，下拉列表样式取自底座 QSS。")),
                  }));

    controller->addTopic(
        MakeTopic(QStringLiteral("设置与主题"), QStringLiteral("配色方案、主题三态、强调色与标签位置"), true,
                  {
                      MakeStep(window, controller, QStringLiteral("settings"), QStringLiteral("settings-color-scheme"),
                               QStringLiteral("配色方案：内置方案会接管整套颜色；选“自动”时跟随主题和强调色。")),
                      MakeStep(window, controller, QStringLiteral("settings"), QStringLiteral("settings-theme"),
                               QStringLiteral("主题三态：系统/亮色/暗色即时切换；配色方案不是自动时这个控件会置灰。")),
                      MakeStep(window, controller, QStringLiteral("settings"), QStringLiteral("settings-accent"),
                               QStringLiteral("强调色：选一个预设，悬停、按下、选中态等都由它推导。")),
                      MakeStep(window, controller, QStringLiteral("settings"), QStringLiteral("settings-tab-position"),
                               QStringLiteral("标签位置：切到左侧竖排后，侧栏和标题栏会一起重新布局。")),
                  }));

    controller->addTopic(
        MakeTopic(QStringLiteral("环形菜单"), QStringLiteral("环形菜单、状态回显与预设切换"), true,
                  {
                      MakeStep(window, controller, QStringLiteral("donut"), QStringLiteral("donut-menu"),
                               QStringLiteral("环形菜单本体：点中心圆、点外环切片，事件都会回显到下方状态栏。")),
                      MakeStep(window, controller, QStringLiteral("donut"), QStringLiteral("donut-status"),
                               QStringLiteral("状态栏：显示 CenterInvoked / SegmentInvoked 等信号回显。")),
                      MakeStep(window, controller, QStringLiteral("donut"), QStringLiteral("donut-preset-combo"),
                               QStringLiteral("切片预设：切换 Items 后菜单立即重排，右侧面板能调全部可设置属性。")),
                  }));
}
