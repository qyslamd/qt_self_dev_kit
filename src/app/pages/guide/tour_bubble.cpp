#include "tour_bubble.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

TourBubble::TourBubble(QWidget* parent) : QFrame(parent) {
    setObjectName(QStringLiteral("guide-bubble"));
    setFixedWidth(320);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 16, 18, 14);
    layout->setSpacing(8);

    auto* header = new QHBoxLayout();
    header->setContentsMargins(0, 0, 0, 0);
    header->setSpacing(8);
    title_ = new QLabel(this);
    title_->setObjectName(QStringLiteral("guide-bubble-title"));
    step_ = new QLabel(this);
    step_->setObjectName(QStringLiteral("guide-bubble-step"));
    header->addWidget(title_);
    header->addStretch(1);
    header->addWidget(step_);
    layout->addLayout(header);

    text_ = new QLabel(this);
    text_->setObjectName(QStringLiteral("guide-bubble-text"));
    text_->setWordWrap(true);
    layout->addWidget(text_);

    auto* buttons = new QHBoxLayout();
    buttons->setContentsMargins(0, 0, 0, 0);
    buttons->setSpacing(8);
    skip_ = new QPushButton(QStringLiteral("跳过"), this);
    skip_->setObjectName(QStringLiteral("guide-skip-button"));
    prev_ = new QPushButton(QStringLiteral("上一步"), this);
    prev_->setObjectName(QStringLiteral("guide-prev-button"));
    next_ = new QPushButton(QStringLiteral("下一步"), this);
    next_->setObjectName(QStringLiteral("guide-next-button"));
    for (QPushButton* button : {skip_, prev_, next_}) {
        button->setCursor(Qt::PointingHandCursor);
    }
    buttons->addWidget(skip_);
    buttons->addStretch(1);
    buttons->addWidget(prev_);
    buttons->addWidget(next_);
    layout->addLayout(buttons);

    connect(skip_, &QPushButton::clicked, this, &TourBubble::SkipRequested);
    connect(prev_, &QPushButton::clicked, this, &TourBubble::PrevRequested);
    connect(next_, &QPushButton::clicked, this, &TourBubble::NextRequested);
}

void TourBubble::SetPassive(bool passive) {
    step_->setVisible(!passive);
    skip_->setVisible(!passive);
    prev_->setVisible(!passive);
    next_->setVisible(!passive);
    adjustSize();
}

void TourBubble::SetContent(const QString& title, const QString& text, int index, int total, bool can_prev,
                            bool is_last) {
    title_->setText(title);
    text_->setText(text);
    step_->setText(QStringLiteral("%1/%2").arg(index + 1).arg(total));
    prev_->setVisible(can_prev);
    next_->setText(is_last ? QStringLiteral("完成") : QStringLiteral("下一步"));
    adjustSize();
}
