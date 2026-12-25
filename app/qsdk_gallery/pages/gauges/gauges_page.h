#ifndef QWIDGET_NEW_UI_PAGES_GAUGES_GAUGES_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_GAUGES_GAUGES_PAGE_H_

#include <QHash>
#include <QString>
#include <QVector>
#include <QWidget>

class QAbstractButton;
class QLabel;
class QScrollArea;
class QStackedWidget;
class QVBoxLayout;

// 仪表盘与自绘进度条展示页：左侧目录、中间预览、右侧属性面板。
// 全部控件默认配色跟随当前主题与主题色；忙碌态开关作用于所有进度控件。
class GaugesPage : public QWidget {
    Q_OBJECT
public:
    explicit GaugesPage(QWidget* parent = nullptr);

private:
    struct GaugeEntry {
        QString id;
        QString name;
        QString badge;
        QString group;
        QString path;
        QString description;
    };

    void InitUi();
    void InitSignals();
    void BuildEntries();
    void BuildCatalog();
    void BuildPreviewPages();
    void BuildInspectorPages();
    QWidget* CreatePreviewPage(const QString& id);
    void ShowEntry(int index);

    void BuildGaugeInspectorPages(QStackedWidget* stack);
    void BuildProgressInspectorPages(QStackedWidget* stack);
    void WireGaugeInspector();
    void WireProgressInspector();
    void OnBusyToggled(bool busy);

    QVector<GaugeEntry> entries_;
    QHash<QString, QAbstractButton*> catalog_buttons_;
    QVBoxLayout* catalog_content_layout_ = nullptr;
    QStackedWidget* preview_stack_ = nullptr;
    QStackedWidget* inspector_stack_ = nullptr;
    QScrollArea* inspector_scroll_ = nullptr;
    QLabel* stage_name_ = nullptr;
    QLabel* stage_badge_ = nullptr;
    QLabel* stage_path_ = nullptr;
    QLabel* stage_desc_ = nullptr;
    int current_entry_ = -1;
};

#endif  // QWIDGET_NEW_UI_PAGES_GAUGES_GAUGES_PAGE_H_
