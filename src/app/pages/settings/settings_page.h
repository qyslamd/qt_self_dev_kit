#ifndef QWIDGET_NEW_UI_PAGES_SETTINGS_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_SETTINGS_PAGE_H_

#include <QWidget>

class QComboBox;
class QShowEvent;
class QSpinBox;
class ThemeSwitchButton;

// 设置页：外观（主题 / 强调色 / 标签位置）、内嵌 funq 调试服务、配置来源。
// 所有项直接写 ConfigManager；重启生效的项挂「重启生效」徽章，
// 改动后由主窗口弹底部的重启提示条。
class SettingsPage : public QWidget {
    Q_OBJECT
public:
    explicit SettingsPage(QWidget* parent = nullptr);

protected:
    // 配置可能被命令行等外部来源改动，页面重新可见时把主题三态控件对齐
    void showEvent(QShowEvent* event) override;

private:
    QWidget* BuildAppearanceCard();
    QWidget* BuildDebugCard();
    QWidget* BuildConfigCard();
    void SyncThemeControls();
    void UpdateThemeControls();

    QSpinBox* funq_port_ = nullptr;
    ThemeSwitchButton* theme_button_ = nullptr;
    QComboBox* scheme_combo_ = nullptr;
    QComboBox* accent_combo_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_PAGES_SETTINGS_PAGE_H_
