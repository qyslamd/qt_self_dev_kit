#ifndef QWIDGET_NEW_UI_PAGES_STYLESHEET_STYLESHEET_SECTION_H_
#define QWIDGET_NEW_UI_PAGES_STYLESHEET_STYLESHEET_SECTION_H_

#include <QFrame>
#include <QLabel>
#include <QVBoxLayout>
#include <QWidget>

// 样式表展示页通用分区卡片：标题 + 说明，返回值即卡片，内容可直接加进 card->layout()
inline QFrame* MakeStyleSheetCard(const QString& title, const QString& note, QWidget* parent) {
    auto* card = new QFrame(parent);
    card->setObjectName(QStringLiteral("stylesheet-card"));
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(10);

    auto* title_label = new QLabel(title, card);
    title_label->setObjectName(QStringLiteral("stylesheet-section-title"));
    layout->addWidget(title_label);

    auto* note_label = new QLabel(note, card);
    note_label->setObjectName(QStringLiteral("stylesheet-note"));
    note_label->setWordWrap(true);
    layout->addWidget(note_label);
    return card;
}

// 带独立内容容器的分区卡片：适合需要单独布局的展示内容
inline QFrame* MakeStyleSheetSection(const QString& title, const QString& note, QWidget* parent, QWidget** body) {
    auto* card = MakeStyleSheetCard(title, note, parent);
    *body = new QWidget(card);
    static_cast<QVBoxLayout*>(card->layout())->addWidget(*body, 1);
    return card;
}

#endif  // QWIDGET_NEW_UI_PAGES_STYLESHEET_STYLESHEET_SECTION_H_
