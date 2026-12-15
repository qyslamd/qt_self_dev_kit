#include "pages/guide/guide_page.h"

#include "tour/tour_catalog.h"
#include "tour/tour_controller.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

QLabel* MakeLabel(const QString& text, const QString& object_name, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName(object_name);
    return label;
}

}  // namespace

GuidePage::GuidePage(TourController* controller, QWidget* parent) : QWidget(parent), controller_(controller) {
    InitUi();
    InitSignals();
}

GuidePage::~GuidePage() {
    if (controller_ != nullptr) {
        controller_->stop();
        controller_->clearTopics();
    }
}

void GuidePage::InitUi() {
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

    if (controller_ != nullptr) {
        auto* topic = new TourTopic(QStringLiteral("引导演示"), QStringLiteral("聚光灯遮罩与气泡提示"));
        auto add_step = [topic](QWidget* target, const QString& title, const QString& desc) {
            auto* step = new TourStep(StepContent{WidgetTarget{target}});
            step->withTitle(title)->withDescription(desc);
            topic->addStep(step);
        };
        add_step(target_button_, QStringLiteral("第一步 · 示例按钮"),
                 QStringLiteral("遮罩挖出的洞就是目标控件；点空白可以随时退出引导。"));
        add_step(target_input_, QStringLiteral("第二步 · 输入框"),
                 QStringLiteral("气泡按四向剩余空间挑一侧摆放，空间不够时会被钳回遮罩内。"));
        add_step(target_card_, QStringLiteral("第三步 · 示例卡片"),
                 QStringLiteral("最后一步：点“完成”结束。遮罩是独立顶层窗口，不会裁剪在页面里。"));
        topic_ = controller_->addTopic(topic);
    }
}

void GuidePage::InitSignals() {
    connect(start_button_, &QPushButton::clicked, this, &GuidePage::StartTour);
}

void GuidePage::StartTour() {
    if (controller_ == nullptr || topic_ == nullptr) {
        return;
    }
    controller_->startOne(topic_, false);
}

void GuidePage::StopTour() {
    if (controller_ != nullptr) {
        controller_->stop();
    }
}

void GuidePage::hideEvent(QHideEvent* event) {
    QWidget::hideEvent(event);
    StopTour();
}
