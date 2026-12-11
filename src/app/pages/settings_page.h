#ifndef QWIDGET_NEW_UI_PAGES_SETTINGS_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_SETTINGS_PAGE_H_

#include <QWidget>

class QLabel;
class QSpinBox;

// 设置页：外观（主题 / 强调色）、内嵌 funq 调试服务、配置来源。
// 所有项直接写 ConfigManager；主题、强调色与 funq 开关重启后生效。
class SettingsPage : public QWidget {
    Q_OBJECT
public:
    explicit SettingsPage(QWidget* parent = nullptr);

private:
    QWidget* BuildAppearanceCard();
    QWidget* BuildDebugCard();
    QWidget* BuildConfigCard();
    void ShowSaved();

    QLabel* saved_label_ = nullptr;
    QSpinBox* funq_port_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_PAGES_SETTINGS_PAGE_H_
