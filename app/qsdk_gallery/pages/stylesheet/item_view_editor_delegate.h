#ifndef QWIDGET_NEW_UI_PAGES_STYLESHEET_ITEM_VIEW_EDITOR_DELEGATE_H_
#define QWIDGET_NEW_UI_PAGES_STYLESHEET_ITEM_VIEW_EDITOR_DELEGATE_H_

#include "theme/theme_style.h"

#include <QLineEdit>
#include <QMetaType>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QVariant>

// 项视图内嵌编辑器：QAbstractItemView 默认委托创建的 QLineEdit 走不到 QSS 背景色，
// 编辑态会透出下面的条目文字形成重影；这里自绘不透明底并固定选区配色。
class ItemViewEditorLineEdit : public QLineEdit {
public:
    explicit ItemViewEditorLineEdit(QWidget* parent = nullptr) : QLineEdit(parent) {
        setFrame(false);
        setAttribute(Qt::WA_MacShowFocusRect, false);
        setTextMargins(2, 0, 2, 0);
    }

protected:
    void paintEvent(QPaintEvent* event) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const theme_style::Md3Palette& md3 = theme_style::CurrentThemePalette().md3;
        painter.setPen(QPen(md3.primary, 1.0));
        painter.setBrush(md3.surface);
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 4.0, 4.0);
        painter.end();
        QLineEdit::paintEvent(event);
    }
};

class ItemViewEditorDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QWidget* createEditor(QWidget* parent, const QStyleOptionViewItem& option,
                          const QModelIndex& index) const override {
        const QVariant value = index.data(Qt::EditRole);
        if (value.userType() == QMetaType::QString || !value.isValid()) {
            auto* editor = new ItemViewEditorLineEdit(parent);
            editor->setObjectName(QStringLiteral("item-view-editor"));
            return editor;
        }
        return QStyledItemDelegate::createEditor(parent, option, index);
    }

    void updateEditorGeometry(QWidget* editor, const QStyleOptionViewItem& option,
                              const QModelIndex& index) const override {
        if (editor != nullptr && editor->objectName() == QLatin1String("item-view-editor")) {
            editor->setGeometry(option.rect);
            return;
        }
        QStyledItemDelegate::updateEditorGeometry(editor, option, index);
    }
};

#endif  // QWIDGET_NEW_UI_PAGES_STYLESHEET_ITEM_VIEW_EDITOR_DELEGATE_H_
