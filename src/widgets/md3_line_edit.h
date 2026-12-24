#ifndef QWIDGET_NEW_UI_WIDGETS_MD3_LINE_EDIT_H_
#define QWIDGET_NEW_UI_WIDGETS_MD3_LINE_EDIT_H_

#include "qt_self_dev_kit_export.h"

#include <QLineEdit>

class QEvent;
class QFocusEvent;
class QPainter;
class QVariantAnimation;

// Material Design 3 Outlined 单行文本字段：
// 字段容器/描边/状态层由本类自绘，文本、选区、光标、清除按钮仍交给 QLineEdit；
// 支持动态属性 error（true 时描边用 error 色）。
class QT_SELF_DEV_KIT_API Md3LineEdit : public QLineEdit {
    Q_OBJECT
public:
    explicit Md3LineEdit(QWidget* parent = nullptr);
    explicit Md3LineEdit(const QString& contents, QWidget* parent = nullptr);
    ~Md3LineEdit() override;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void UpdateStateLayer();
    void SyncPalette();
    void PaintField(QPainter& painter) const;
    bool FocusVisible() const;

    QVariantAnimation* state_animation_ = nullptr;
    qreal state_opacity_ = 0.0;
    qreal state_target_ = 0.0;
    bool hovered_ = false;
    Qt::FocusReason last_focus_reason_ = Qt::OtherFocusReason;
};

#endif  // QWIDGET_NEW_UI_WIDGETS_MD3_LINE_EDIT_H_
