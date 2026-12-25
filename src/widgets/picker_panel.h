#ifndef QWIDGET_NEW_UI_SHARED_PICKER_PANEL_H_
#define QWIDGET_NEW_UI_SHARED_PICKER_PANEL_H_

#include "qt_self_dev_kit_export.h"

#include <QPointer>
#include <QStringList>
#include <QWidget>

class QFrame;
class QHBoxLayout;
class Md3IconButton;
class PickerColumn;

// 选择器弹层：若干滚轮列 + 分隔线 + 确定/重置/取消按钮。
// 以 Qt::Popup 顶层窗口出现，点外面自动关闭；位置按锚点夹在屏幕可用区内。
class QT_SELF_DEV_KIT_API PickerPanel : public QWidget {
    Q_OBJECT
    Q_PROPERTY(bool resetEnabled READ IsResetEnabled WRITE SetResetEnabled)
public:
    explicit PickerPanel(QWidget* parent = nullptr);

    void AddColumn(const QStringList& items, int width);
    void SetColumnItems(int index, const QStringList& items);
    void SetColumnValue(int index, const QString& value);
    QString ColumnValue(int index) const;
    int ColumnCount() const;
    PickerColumn* Column(int index) const;
    QStringList Values() const;

    bool IsResetEnabled() const;
    void SetResetEnabled(bool enabled);

    void Exec(const QPoint& global_anchor);
    Q_INVOKABLE void Confirm();
    Q_INVOKABLE void ResetSelection();
    Q_INVOKABLE void Cancel();

signals:
    void Confirmed(const QStringList& values);
    void Resetted();
    void ColumnValueChanged(int index, const QString& value);

protected:
    void changeEvent(QEvent* event) override;

private:
    void InitUi();
    void InitSignals();
    void RefreshButtonIcons();
    QPoint ClampedPosition(const QPoint& anchor) const;

    QFrame* frame_ = nullptr;
    QHBoxLayout* columns_layout_ = nullptr;
    Md3IconButton* confirm_button_ = nullptr;
    Md3IconButton* reset_button_ = nullptr;
    Md3IconButton* cancel_button_ = nullptr;
    struct ColumnEntry {
        PickerColumn* column = nullptr;
        QWidget* separator = nullptr;
    };
    QVector<ColumnEntry> columns_;
};

#endif  // QWIDGET_NEW_UI_SHARED_PICKER_PANEL_H_
