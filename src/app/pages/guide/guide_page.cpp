#include "guide_page.h"

#include "tour_bridge.h"
#include "tour_geometry.h"
#include "tour_overlay.h"

#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScreen>
#include <QShowEvent>
#include <QVBoxLayout>
#include <QWindow>

namespace {

constexpr int kMaskMinWidth = 760;
constexpr int kMaskMinHeight = 520;

QLabel* MakeLabel(const QString& text, const QString& object_name, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName(object_name);
    return label;
}

}  // namespace

GuidePage::GuidePage(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("guide-page"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 24);
    root->setSpacing(14);

    root->addWidget(MakeLabel(QStringLiteral("引导演示"), QStringLiteral("guide-title"), this));
    auto* desc = MakeLabel(QStringLiteral("聚光灯遮罩 + 气泡提示的最小实现：几何是纯函数（可单测），"
                                          "遮罩是窗口级顶层浮层，靶控件与步骤由页面提供。"),
                           QStringLiteral("guide-desc"), this);
    desc->setWordWrap(true);
    root->addWidget(desc);

    start_button_ = new QPushButton(QStringLiteral("开始引导"), this);
    start_button_->setObjectName(QStringLiteral("guide-start-button"));
    start_button_->setCursor(Qt::PointingHandCursor);
    start_button_->setFixedWidth(120);
    root->addWidget(start_button_);

    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("guide-card"));
    auto* card_layout = new QHBoxLayout(card);
    card_layout->setContentsMargins(20, 20, 20, 20);
    card_layout->setSpacing(18);

    auto* button = new QPushButton(QStringLiteral("示例按钮"), card);
    button->setObjectName(QStringLiteral("guide-target-button"));
    button->setCursor(Qt::PointingHandCursor);
    target_button_ = button;

    auto* input = new QLineEdit(card);
    input->setObjectName(QStringLiteral("guide-target-input"));
    input->setPlaceholderText(QStringLiteral("在这里输入"));
    input->setFixedWidth(200);
    target_input_ = input;

    auto* target_card = new QFrame(card);
    target_card->setObjectName(QStringLiteral("guide-target-card"));
    target_card->setFixedSize(190, 84);
    auto* target_card_layout = new QVBoxLayout(target_card);
    target_card_layout->setContentsMargins(14, 12, 14, 12);
    target_card_layout->setSpacing(4);
    target_card_layout->addWidget(
        MakeLabel(QStringLiteral("示例卡片"), QStringLiteral("guide-target-card-title"), target_card));
    target_card_layout->addWidget(
        MakeLabel(QStringLiteral("这一步会框住整张卡片"), QStringLiteral("guide-target-card-text"), target_card));
    target_card_layout->addStretch(1);
    target_card_ = target_card;

    card_layout->addWidget(button);
    card_layout->addWidget(input);
    card_layout->addWidget(target_card);
    card_layout->addStretch(1);
    root->addWidget(card);
    root->addStretch(1);

    connect(start_button_, &QPushButton::clicked, this, &GuidePage::StartTour);

    // 外部驱动桥：浏览器/脚本通过 funq 调 showHighlight，不依赖页面按钮
    if (window() != nullptr) {
        bridge_ = new TourBridge(window());
        bridge_->hide();
    }
}

GuidePage::~GuidePage() {
    FinishTour();
    delete overlay_;
}

void GuidePage::StartTour() {
    host_ = window();
    if (host_ == nullptr) {
        return;
    }

    steps_ = {
        {target_button_, QStringLiteral("第一步 · 示例按钮"),
         QStringLiteral("遮罩挖出的洞就是目标控件；点空白可以随时退出引导。")},
        {target_input_, QStringLiteral("第二步 · 输入框"),
         QStringLiteral("气泡按四向剩余空间挑一侧摆放，空间不够时会被钳回遮罩内。")},
        {target_card_, QStringLiteral("第三步 · 示例卡片"),
         QStringLiteral("最后一步：点“完成”结束。遮罩是独立顶层窗口，不会裁剪在页面里。")},
    };
    index_ = 0;

    if (overlay_ == nullptr) {
        overlay_ = new TourOverlay(host_);
        connect(overlay_, &TourOverlay::NextRequested, this, [this]() {
            if (index_ + 1 >= steps_.size()) {
                FinishTour();
                return;
            }
            ++index_;
            ShowStep();
        });
        connect(overlay_, &TourOverlay::PrevRequested, this, [this]() {
            if (index_ > 0) {
                --index_;
                ShowStep();
            }
        });
        connect(overlay_, &TourOverlay::CloseRequested, this, &GuidePage::FinishTour);
    }

    host_->installEventFilter(this);
    ShowStep();
}

void GuidePage::FinishTour() {
    if (overlay_ != nullptr) {
        overlay_->Clear();
        overlay_->hide();
    }
    if (host_ != nullptr) {
        host_->removeEventFilter(this);
    }
}

QList<QRect> GuidePage::LocalAnchors() const {
    QList<QRect> anchors;
    if (overlay_ == nullptr || index_ < 0 || index_ >= steps_.size()) {
        return anchors;
    }
    QWidget* target = steps_.at(index_).target;
    if (target == nullptr || !target->isVisible()) {
        return anchors;
    }
    const QPoint offset = overlay_->geometry().topLeft();
    const QRect global_rect(target->mapToGlobal(QPoint(0, 0)), target->size());
    anchors.append(global_rect.translated(-offset));
    return anchors;
}

void GuidePage::SyncOverlayGeometry() {
    if (overlay_ == nullptr || host_ == nullptr) {
        return;
    }
    const QRect host_rect(host_->mapToGlobal(QPoint(0, 0)), host_->size());
    QRect screen_rect;
    if (host_->screen() != nullptr) {
        screen_rect = host_->screen()->availableGeometry();
    }
    overlay_->setGeometry(PlaceMask(host_rect, QSize(kMaskMinWidth, kMaskMinHeight), screen_rect));
}

void GuidePage::ShowStep() {
    if (overlay_ == nullptr || index_ < 0 || index_ >= steps_.size()) {
        return;
    }
    SyncOverlayGeometry();
    overlay_->show();
    overlay_->raise();

    const Step& step = steps_.at(index_);
    overlay_->SetAnchors(LocalAnchors());
    overlay_->SetContent(step.title, step.text, index_, steps_.size(), index_ > 0, index_ + 1 == steps_.size());
}

bool GuidePage::eventFilter(QObject* watched, QEvent* event) {
    if (overlay_ != nullptr && overlay_->isVisible() && watched == host_) {
        if (event->type() == QEvent::Move || event->type() == QEvent::Resize) {
            SyncOverlayGeometry();
            overlay_->SetAnchors(LocalAnchors());
        } else if (event->type() == QEvent::Hide) {
            FinishTour();
        }
    }
    return QWidget::eventFilter(watched, event);
}

void GuidePage::hideEvent(QHideEvent* event) {
    QWidget::hideEvent(event);
    FinishTour();
}
