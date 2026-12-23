#ifndef RIBBON_GALLERY_MAINWINDOW_H_
#define RIBBON_GALLERY_MAINWINDOW_H_

#include "shell/ribbon_main_window_base.h"

#include <QSize>
#include <QVariant>
#include <QWidget>

class BannerHost;
class QCloseEvent;
class QLabel;
class QResizeEvent;
class QStackedWidget;
class QVBoxLayout;

// 第二种窗口壳（SARibbon）示例：应用层自行建立功能区分类/面板/动作与中央内容
class MainWindow : public RibbonMainWindowBase {
    Q_OBJECT
    Q_PROPERTY(QString ribbonStyle READ RibbonStyleName)
    Q_PROPERTY(int categoryCount READ CategoryCount)
    Q_PROPERTY(int clickCount READ ClickCount)
    Q_PROPERTY(QString currentPage READ CurrentPageName)
    Q_PROPERTY(bool darkTheme READ DarkTheme)
public:
    explicit MainWindow(QWidget* parent = nullptr);

    QString RibbonStyleName() const;
    int CategoryCount() const;
    int ClickCount() const { return click_count_; }
    bool DarkTheme() const;
    QString CurrentPageName() const;

    // 设置页的窗口大小预设：写配置并立即调整窗口
    void SetWindowSize(const QSize& size);

    // funq / 应用内用：切换主题（light / dark / system）与主题色 hex
    Q_INVOKABLE QVariant SwitchTheme(const QVariant& theme);
    Q_INVOKABLE QVariant SwitchAccent(const QVariant& accent);
    // funq / 应用内用：切到示例页（0）或设置页（1）
    Q_INVOKABLE QVariant ShowPage(const QVariant& page);

Q_SIGNALS:
    void WindowSizeChanged(const QSize& size);

protected:
    void resizeEvent(QResizeEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private:
    void BuildRibbon();
    QWidget* BuildDemoPage();
    void BuildCentral();
    void ApplyBannerPlacement();
    void BumpClickCount();

    QVBoxLayout* root_layout_ = nullptr;
    BannerHost* banner_host_ = nullptr;
    QStackedWidget* content_stack_ = nullptr;
    QLabel* click_count_label_ = nullptr;
    QSize normal_size_;
    int click_count_ = 0;
};

#endif  // RIBBON_GALLERY_MAINWINDOW_H_
