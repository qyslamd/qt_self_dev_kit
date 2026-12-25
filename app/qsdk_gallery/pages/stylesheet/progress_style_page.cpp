#include "pages/stylesheet/progress_style_page.h"

#include "pages/stylesheet/stylesheet_section.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QSlider>
#include <QVBoxLayout>

ProgressStylePage::ProgressStylePage(QWidget* parent) : QWidget(parent) {
    InitUi();
}

void ProgressStylePage::InitUi() {
    setObjectName(QStringLiteral("progress-style-page"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(16);

    QWidget* bar_body = nullptr;
    auto* bar_card = MakeStyleSheetSection(
        QStringLiteral("QProgressBar"),
        QStringLiteral("进度条圆角轨道与主题色滑块，百分比居中；禁用态使用弱化的轨道与滑块颜色。"), this, &bar_body);
    auto* bar_layout = new QVBoxLayout(bar_body);
    bar_layout->setContentsMargins(0, 0, 0, 0);
    bar_layout->setSpacing(12);
    auto* bar_35 = new QProgressBar(bar_body);
    bar_35->setObjectName(QStringLiteral("stylesheet-progress-bar"));
    bar_35->setRange(0, 100);
    bar_35->setValue(35);
    auto* bar_70 = new QProgressBar(bar_body);
    bar_70->setObjectName(QStringLiteral("stylesheet-progress-bar-70"));
    bar_70->setRange(0, 100);
    bar_70->setValue(70);
    auto* bar_disabled = new QProgressBar(bar_body);
    bar_disabled->setObjectName(QStringLiteral("stylesheet-progress-bar-disabled"));
    bar_disabled->setRange(0, 100);
    bar_disabled->setValue(50);
    bar_disabled->setEnabled(false);
    bar_layout->addWidget(bar_35);
    bar_layout->addWidget(bar_70);
    bar_layout->addWidget(bar_disabled);
    bar_layout->addStretch(1);

    QWidget* slider_body = nullptr;
    auto* slider_card = MakeStyleSheetSection(
        QStringLiteral("QSlider"),
        QStringLiteral("水平与垂直滑块：4px 轨道、主色已进度段、圆形描边把手，悬停时把手描边加深。"), this,
        &slider_body);
    auto* slider_layout = new QHBoxLayout(slider_body);
    slider_layout->setContentsMargins(0, 0, 0, 0);
    slider_layout->setSpacing(24);

    auto* horizontal_column = new QVBoxLayout();
    horizontal_column->setContentsMargins(0, 0, 0, 0);
    horizontal_column->setSpacing(8);
    horizontal_column->addWidget(new QLabel(QStringLiteral("水平滑块"), slider_body));
    auto* horizontal_slider = new QSlider(Qt::Horizontal, slider_body);
    horizontal_slider->setObjectName(QStringLiteral("stylesheet-slider-horizontal"));
    horizontal_slider->setRange(0, 100);
    horizontal_slider->setValue(35);
    horizontal_column->addWidget(horizontal_slider);
    horizontal_column->addStretch(1);
    slider_layout->addLayout(horizontal_column, 1);

    auto* vertical_column = new QVBoxLayout();
    vertical_column->setContentsMargins(0, 0, 0, 0);
    vertical_column->setSpacing(8);
    vertical_column->addWidget(new QLabel(QStringLiteral("垂直滑块"), slider_body));
    auto* vertical_slider = new QSlider(Qt::Vertical, slider_body);
    vertical_slider->setObjectName(QStringLiteral("stylesheet-slider-vertical"));
    vertical_slider->setRange(0, 100);
    vertical_slider->setValue(60);
    vertical_slider->setFixedHeight(140);
    vertical_column->addWidget(vertical_slider, 0, Qt::AlignHCenter);
    vertical_column->addStretch(1);
    slider_layout->addLayout(vertical_column);

    root->addWidget(bar_card, 1);
    root->addWidget(slider_card, 1);
}
