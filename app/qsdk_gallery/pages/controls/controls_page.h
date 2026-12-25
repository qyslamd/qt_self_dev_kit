#ifndef QWIDGET_NEW_UI_PAGES_CONTROLS_CONTROLS_PAGE_H_
#define QWIDGET_NEW_UI_PAGES_CONTROLS_CONTROLS_PAGE_H_

#include <QHash>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVector>
#include <QWidget>
#include <functional>

class CalendarPicker;
class DatePicker;
class QButtonGroup;
class QLabel;
class QScrollArea;
class QStackedWidget;
class QTimer;
class QVBoxLayout;
class SmoothScrollDelegate;
class TimePicker;

// 控件库演示页：左侧目录、中间交互预览、右侧属性面板。
// 汇总 src/widgets 中有演示价值的控件；仪表盘族保留独立页，只提供入口。
class ControlsPage : public QWidget {
    Q_OBJECT
    // 平滑滚动委托不是 QWidget，funq 走不到；页面代理它的参数方便探针读写
    Q_PROPERTY(
        int smoothScrollMode READ SmoothScrollModeIndex WRITE SetSmoothScrollModeIndex NOTIFY SmoothScrollChanged)
    Q_PROPERTY(int smoothScrollDurationMs READ SmoothScrollDurationMs WRITE SetSmoothScrollDurationMs NOTIFY
                   SmoothScrollChanged)
public:
    explicit ControlsPage(QWidget* parent = nullptr);

    int SmoothScrollModeIndex() const;
    void SetSmoothScrollModeIndex(int mode);
    int SmoothScrollDurationMs() const;
    void SetSmoothScrollDurationMs(int duration_ms);

signals:
    void SmoothScrollChanged();
    // 仪表盘族入口：由 MainWindow 接到 OpenPage
    void PageRequested(const QString& page_id);

protected:
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    struct PropertyDef {
        enum class Type { Bool, Text, Int, Range, Choice };
        QString key;
        QString label;
        QString section;
        Type type = Type::Text;
        std::function<QVariant()> get;
        std::function<void(const QVariant&)> set;
        QVariant default_value;
        int min = 0;
        int max = 100;
        int step = 1;
        QStringList choices;
        QString unit;
    };

    struct ControlEntry {
        QString id;
        QString name;
        QString badge;
        QString group;
        QString path;
        QString description;
        QWidget* page = nullptr;
        QVector<PropertyDef> props;
        std::function<void()> reset;
    };

    void InitUi();
    void InitSignals();
    void BuildEntries();
    void BuildMd3InputEntries();
    void BuildProgressEntries();
    void BuildDateTimeEntries();
    void BuildDataEntries();
    void BuildFeedbackEntries();
    void BuildScrollEntry();
    void BuildGaugeEntry();
    QWidget* CreatePreviewPage(const QString& id, QVBoxLayout** content_layout);
    void AddEntry(const QString& id, const QString& name, const QString& badge, const QString& group,
                  const QString& path, const QString& description, QWidget* page, QVector<PropertyDef> props,
                  std::function<void()> reset = {});
    void BuildCatalog();
    void ShowEntry(int index);
    void RebuildInspector();
    void RefreshInspector();
    void ResetInspector();
    void FilterCatalog(const QString& query);
    void UpdateDateTimeLabel();
    void OnRealtimeTick();

    static PropertyDef BoolProp(const QString& key, const QString& label, std::function<bool()> get,
                                std::function<void(bool)> set, bool default_value, const QString& section = QString());
    static PropertyDef TextProp(const QString& key, const QString& label, std::function<QString()> get,
                                std::function<void(const QString&)> set, const QString& default_value,
                                const QString& section = QString());
    static PropertyDef ChoiceProp(const QString& key, const QString& label, const QStringList& choices,
                                  std::function<int()> get, std::function<void(int)> set, int default_value,
                                  const QString& section = QString());
    static PropertyDef IntProp(const QString& key, const QString& label, int minimum, int maximum, int step,
                               const QString& unit, std::function<int()> get, std::function<void(int)> set,
                               int default_value, const QString& section = QString());
    static PropertyDef RangeProp(const QString& key, const QString& label, int minimum, int maximum, int step,
                                 const QString& unit, std::function<int()> get, std::function<void(int)> set,
                                 int default_value, const QString& section = QString());

    QVector<ControlEntry> entries_;
    QHash<QString, QWidget*> catalog_buttons_;
    QVector<QPair<QString, QLabel*>> catalog_group_labels_;
    QButtonGroup* catalog_group_ = nullptr;
    QVBoxLayout* catalog_content_layout_ = nullptr;
    QStackedWidget* preview_stack_ = nullptr;
    QLabel* stage_name_ = nullptr;
    QLabel* stage_badge_ = nullptr;
    QLabel* stage_path_ = nullptr;
    QLabel* stage_desc_ = nullptr;
    QLabel* inspector_title_ = nullptr;
    QScrollArea* inspector_scroll_ = nullptr;
    QWidget* inspector_content_ = nullptr;
    QVBoxLayout* inspector_layout_ = nullptr;
    QHash<QString, QWidget*> prop_editors_;
    QHash<QString, QLabel*> prop_value_labels_;
    int current_entry_ = -1;

    SmoothScrollDelegate* smooth_scroll_ = nullptr;
    QTimer* realtime_timer_ = nullptr;
    DatePicker* date_picker_ = nullptr;
    DatePicker* ymd_picker_ = nullptr;
    TimePicker* time_picker_ = nullptr;
    TimePicker* extended_time_ = nullptr;
    CalendarPicker* calendar_picker_ = nullptr;
    QLabel* datetime_label_ = nullptr;
    qreal sample_phase_ = 0.0;
};

#endif  // QWIDGET_NEW_UI_PAGES_CONTROLS_CONTROLS_PAGE_H_
