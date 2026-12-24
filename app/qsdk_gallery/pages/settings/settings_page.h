#ifndef QWIDGET_NEW_UI_PAGES_SETTINGS_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_SETTINGS_PAGE_H_

#include <QVector>
#include <QWidget>

class QComboBox;
class AccentColorGrid;
class QShowEvent;
class QSpinBox;
class QSize;
class QStackedWidget;
class QToolButton;
class QVBoxLayout;
class Md3SegmentedButton;

// 设置页：左侧分类导航，右侧分页内容（外观 / 调试 / 配置）。
// 设置项只会越加越多，一条长滚动条不好找，分类翻页更稳；
// 每页内容最大 810 宽并居中，宽屏下不会被拉散。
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
    void InitUi();
    void InitSignals();
    QWidget* BuildNavPane();
    QWidget* BuildCategoryStack();
    QWidget* BuildAppearanceCard();
    QWidget* BuildDebugCard();
    QWidget* BuildLogCard();
    QWidget* BuildConfigCard();
    // 一个分类 = 左侧按钮 + 滚动区里居中的 810 宽内容
    void AddCategoryPage(const QString& title, const QString& object_name, QWidget* card);
    void WireAppearanceCard();
    void WireDebugCard();
    void WireLogCard();
    void SyncThemeControls();
    void SyncTabPositionControl();
    void UpdateThemeControls();
    // 「窗口大小」下拉同步当前窗口尺寸：匹配预设就选中，否则第 0 项显示「自定义 WxH」
    void SyncWindowSize(const QSize& size);

    QVBoxLayout* nav_layout_ = nullptr;
    QStackedWidget* page_stack_ = nullptr;
    QVector<QToolButton*> nav_buttons_;
    QComboBox* window_size_combo_ = nullptr;
    QSpinBox* funq_port_ = nullptr;
    Md3SegmentedButton* theme_button_ = nullptr;
    Md3SegmentedButton* position_switch_ = nullptr;
    AccentColorGrid* accent_grid_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_PAGES_SETTINGS_PAGE_H_
