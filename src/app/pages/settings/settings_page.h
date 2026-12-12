#ifndef QWIDGET_NEW_UI_PAGES_SETTINGS_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_SETTINGS_PAGE_H_

#include <QWidget>

class QSpinBox;

// 设置页：外观（主题 / 强调色 / 标签位置）、内嵌 funq 调试服务、配置来源。
// 所有项直接写 ConfigManager；重启生效的项挂「重启生效」徽章，
// 改动后由主窗口弹底部的重启提示条。
class SettingsPage : public QWidget {
    Q_OBJECT
public:
    explicit SettingsPage(QWidget* parent = nullptr);

private:
    QWidget* BuildAppearanceCard();
    QWidget* BuildDebugCard();
    QWidget* BuildConfigCard();

    QSpinBox* funq_port_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_PAGES_SETTINGS_PAGE_H_
