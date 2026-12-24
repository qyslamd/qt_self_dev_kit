#ifndef RIBBON_GALLERY_SETTINGS_PAGE_H_
#define RIBBON_GALLERY_SETTINGS_PAGE_H_

#include <QVector>
#include <QWidget>

class AccentColorGrid;
class QComboBox;
class QShowEvent;
class QSize;
class QSpinBox;
class QStackedWidget;
class QToolButton;
class QVBoxLayout;
class Md3SegmentedButton;

// Ribbon 壳的设置页：左侧分类导航，右侧分页内容（外观 / 配置）。
// 从 qsdk_gallery 的设置页裁剪而来：只保留 Ribbon 壳能配置的主题、主题色、
// 横幅位置/增长、提示气泡、自定义鼠标指针与窗口大小，去掉标签条/材质/缩放/
// 调试服务与日志相关项。
class SettingsPage : public QWidget {
    Q_OBJECT
public:
    explicit SettingsPage(QWidget* parent = nullptr);

protected:
    void showEvent(QShowEvent* event) override;

private:
    void InitUi();
    void InitSignals();
    QWidget* BuildNavPane();
    QWidget* BuildCategoryStack();
    QWidget* BuildAppearanceCard();
    QWidget* BuildConfigCard();
    void AddCategoryPage(const QString& title, const QString& object_name, QWidget* card);
    void WireAppearanceCard();
    void SyncThemeControls();
    void UpdateThemeControls();
    void SyncWindowSize(const QSize& size);

    QVBoxLayout* nav_layout_ = nullptr;
    QStackedWidget* page_stack_ = nullptr;
    QVector<QToolButton*> nav_buttons_;
    QComboBox* window_size_combo_ = nullptr;
    Md3SegmentedButton* theme_button_ = nullptr;
    AccentColorGrid* accent_grid_ = nullptr;
};

#endif  // RIBBON_GALLERY_SETTINGS_PAGE_H_
