#ifndef QWIDGET_NEW_UI_LOGGING_LOG_PANEL_H_
#define QWIDGET_NEW_UI_LOGGING_LOG_PANEL_H_

#include "qt_self_dev_kit_export.h"

#include <QWidget>

class LogListModel;
class LogStore;
class QComboBox;
class QLabel;
class QLineEdit;
class QListView;
class QTimer;
class QToolButton;

// 可选日志面板：普通 QWidget，不假设宿主是页面、dock 还是独立窗口。
// 数据来自 LogStore（快照 + 追加通知），事件循环由宿主提供。
class QT_SELF_DEV_KIT_API LogPanel : public QWidget {
    Q_OBJECT
public:
    explicit LogPanel(QWidget* parent = nullptr);
    ~LogPanel() override;

    void SetStore(LogStore* store);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void BuildUi();
    void RefreshLogFont();
    void RebuildModules();
    void ApplyFilter();
    void UpdateCount();
    void OnEntryAppended(int level, const QString& module, const QString& text, quint64 sequence);
    void CopyVisible();

    LogStore* store_ = nullptr;
    LogListModel* model_ = nullptr;
    QListView* list_view_ = nullptr;
    QLineEdit* search_edit_ = nullptr;
    QComboBox* module_combo_ = nullptr;
    QToolButton* regex_btn_ = nullptr;
    QToolButton* case_btn_ = nullptr;
    QToolButton* follow_btn_ = nullptr;
    QLabel* count_label_ = nullptr;
    QTimer* filter_timer_ = nullptr;
};

#endif  // QWIDGET_NEW_UI_LOGGING_LOG_PANEL_H_
