#ifndef QWIDGET_NEW_UI_SHARED_PICKER_COLUMN_H_
#define QWIDGET_NEW_UI_SHARED_PICKER_COLUMN_H_

#include "qt_self_dev_kit_export.h"

#include <QStringList>
#include <QWidget>

// 滚轮选择列：固定显示若干行，居中一行是当前值，滚轮/方向键/点击都能改值。
// 不依赖 QListWidget 的滚动与选中模型，自己画中心高亮，行为可预测也更好测。
class QT_SELF_DEV_KIT_API PickerColumn : public QWidget {
    Q_OBJECT
    Q_PROPERTY(QString currentText READ CurrentText WRITE SetCurrentText NOTIFY CurrentTextChanged)
    Q_PROPERTY(int itemCount READ ItemCount)
    Q_PROPERTY(int visibleCount READ VisibleCount WRITE SetVisibleCount)
public:
    explicit PickerColumn(QWidget* parent = nullptr);

    void SetItems(const QStringList& items);
    QStringList Items() const;
    QString CurrentText() const;
    void SetCurrentText(const QString& text);
    int CurrentIndex() const;
    void SetCurrentIndex(int index);
    int ItemCount() const;
    int VisibleCount() const;
    void SetVisibleCount(int count);
    void SetItemHeight(int height);
    int ItemHeight() const;
    Q_INVOKABLE void Step(int delta);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void CurrentTextChanged(const QString& text);

protected:
    void paintEvent(QPaintEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void NormalizeIndex();
    int WrappedIndex(int offset) const;

    QStringList items_;
    int current_index_ = 0;
    int visible_count_ = 5;
    int item_height_ = 34;
};

#endif  // QWIDGET_NEW_UI_SHARED_PICKER_COLUMN_H_
