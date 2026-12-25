#include "pages/gauges/gauges_page.h"

#include "pages/common/catalog_button.h"
#include "widgets/arc_gauge.h"
#include "widgets/attitude_indicator.h"
#include "widgets/circle_progress.h"
#include "widgets/dot_circle_progress.h"
#include "widgets/gauge_base.h"
#include "widgets/half_gauge.h"
#include "widgets/hourglass_progress.h"
#include "widgets/md3_button.h"
#include "widgets/md3_combobox.h"
#include "widgets/md3_line_edit.h"
#include "widgets/md3_slider.h"
#include "widgets/needle_gauge.h"
#include "widgets/progress_base.h"
#include "widgets/md3_switch.h"
#include "widgets/ring_gauge.h"
#include "widgets/water_progress.h"
#include "widgets/win10_progress.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QColorDialog>
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPixmap>
#include <QScrollArea>
#include <QScrollBar>
#include <QSlider>
#include <QStackedWidget>
#include <QStyle>
#include <QVBoxLayout>
#include <QVariant>
#include <QVector>
#include <functional>
#include <utility>

namespace {

constexpr int kGaugeSize = 210;
constexpr int kHalfWidth = 240;
constexpr int kHalfHeight = 120;
constexpr int kProgressSize = 150;
constexpr int kProgressValue = 100;
constexpr int kCatalogWidth = 260;
constexpr int kInspectorWidth = 304;

const QStringList& GaugePresetNames() {
    static const QStringList names = {
        QStringLiteral("Default（跟随主题）"), QStringLiteral("SoftLight"),     QStringLiteral("DarkSlate"),
        QStringLiteral("NeonNight"),           QStringLiteral("FlameOrange"),   QStringLiteral("ElectricBlue"),
        QStringLiteral("CyberPink"),           QStringLiteral("WarningYellow"), QStringLiteral("VenomGreen"),
    };
    return names;
}

QString HexText(const QColor& color) {
    return color.name(QColor::HexArgb).toUpper();
}

QIcon SwatchIcon(const QColor& color) {
    QPixmap pixmap(16, 16);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor(0, 0, 0, 70), 1));
    painter.setBrush(color);
    painter.drawRoundedRect(QRectF(0.5, 0.5, 15.0, 15.0), 3.0, 3.0);
    return QIcon(pixmap);
}

void RefreshColorButton(Md3Button* button, const QColor& color) {
    button->setText(HexText(color));
    button->setIcon(SwatchIcon(color));
}

QLabel* MakeLabel(const QString& text, const QString& object_name, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName(object_name);
    return label;
}

QLabel* MakeSectionTitle(const QString& text, QWidget* parent) {
    return MakeLabel(text, QStringLiteral("gauges-section-title"), parent);
}

QLabel* MakeFieldLabel(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setProperty("gaugeRole", QStringLiteral("field"));
    return label;
}

QLabel* MakeValueLabel(QWidget* parent) {
    auto* label = new QLabel(parent);
    label->setProperty("gaugeRole", QStringLiteral("value"));
    label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    return label;
}

QWidget* MakeFormPage(QWidget* parent, const QString& object_name, QVBoxLayout** form) {
    auto* page = new QWidget(parent);
    page->setObjectName(object_name);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);
    *form = layout;
    return page;
}

QWidget* SliderField(QWidget* parent, const QString& title, int minimum, int maximum, int value,
                     const QString& value_text, const QString& object_name, int step = 1) {
    auto* field = new QWidget(parent);
    field->setObjectName(object_name + QStringLiteral("-field"));
    auto* layout = new QVBoxLayout(field);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    auto* head = new QWidget(field);
    auto* head_layout = new QHBoxLayout(head);
    head_layout->setContentsMargins(0, 0, 0, 0);
    head_layout->setSpacing(8);
    head_layout->addWidget(MakeFieldLabel(title, head));
    head_layout->addStretch(1);
    auto* value_label = MakeValueLabel(head);
    value_label->setObjectName(object_name + QStringLiteral("-label"));
    value_label->setText(value_text);
    head_layout->addWidget(value_label);
    layout->addWidget(head);

    auto* slider = new Md3Slider(Qt::Horizontal, field);
    slider->setObjectName(object_name);
    slider->setRange(minimum, maximum);
    slider->setSingleStep(step);
    slider->setPageStep(qMax(step, (maximum - minimum) / 10));
    slider->setValue(value);
    layout->addWidget(slider);
    return field;
}

QWidget* TextField(QWidget* parent, const QString& title, const QString& text, const QString& object_name) {
    auto* field = new QWidget(parent);
    field->setObjectName(object_name + QStringLiteral("-field"));
    auto* layout = new QVBoxLayout(field);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);
    layout->addWidget(MakeFieldLabel(title, field));
    auto* edit = new Md3LineEdit(field);
    edit->setObjectName(object_name);
    edit->setClearButtonEnabled(true);
    edit->setText(text);
    layout->addWidget(edit);
    return field;
}

QWidget* SwitchRow(QWidget* parent, const QString& title, bool checked, const QString& object_name) {
    auto* row = new QWidget(parent);
    row->setObjectName(object_name + QStringLiteral("-field"));
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    layout->addWidget(MakeFieldLabel(title, row));
    layout->addStretch(1);
    auto* toggle = new Md3Switch(row);
    toggle->setObjectName(object_name);
    toggle->setChecked(checked);
    layout->addWidget(toggle);
    return row;
}

QWidget* ComboField(QWidget* parent, const QString& title, const QStringList& items, int current_index,
                    const QString& object_name) {
    auto* field = new QWidget(parent);
    field->setObjectName(object_name + QStringLiteral("-field"));
    auto* layout = new QVBoxLayout(field);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);
    layout->addWidget(MakeFieldLabel(title, field));
    auto* combo = new Md3ComboBox(field);
    combo->setObjectName(object_name);
    combo->addItems(items);
    combo->setCurrentIndex(qBound(0, current_index, qMax(0, items.size() - 1)));
    layout->addWidget(combo);
    return field;
}

QWidget* ColorField(QWidget* parent, const QString& title, const QColor& color, const QString& object_name) {
    auto* row = new QWidget(parent);
    row->setObjectName(object_name + QStringLiteral("-field"));
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    layout->addWidget(MakeFieldLabel(title, row));
    layout->addStretch(1);
    auto* button = new Md3Button(row);
    button->setObjectName(object_name);
    button->setProperty("gaugeRole", QStringLiteral("color"));
    button->SetVariant(Md3Button::Variant::Text);
    button->setFixedHeight(30);
    button->setIconSize(QSize(16, 16));
    RefreshColorButton(button, color);
    layout->addWidget(button);
    return row;
}

Md3Button* ResetColorsButton(QWidget* parent, const QString& object_name) {
    auto* button = new Md3Button(QStringLiteral("恢复主题色"), parent);
    button->setObjectName(object_name);
    button->SetVariant(Md3Button::Variant::Outlined);
    return button;
}

void AddGaugeCommonFields(QVBoxLayout* form, QWidget* page, const QString& prefix, GaugeBase* gauge) {
    if (gauge == nullptr) {
        return;
    }
    form->addWidget(MakeSectionTitle(QStringLiteral("基础与动画"), page));
    const int value = qRound(gauge->Value());
    form->addWidget(SliderField(page, QStringLiteral("数值 Value"), 0, 100, value, QString::number(value),
                                prefix + QStringLiteral("-value")));
    form->addWidget(ComboField(page, QStringLiteral("预设 Preset"), GaugePresetNames(),
                               static_cast<int>(gauge->GetPreset()), prefix + QStringLiteral("-preset")));
    form->addWidget(SwitchRow(page, QStringLiteral("动画 AnimationEnabled"), gauge->IsAnimationEnabled(),
                              prefix + QStringLiteral("-animation-enabled")));
    form->addWidget(SliderField(page, QStringLiteral("动画时长 Duration"), 0, 2000, gauge->AnimationDuration(),
                                QStringLiteral("%1 ms").arg(gauge->AnimationDuration()),
                                prefix + QStringLiteral("-animation-duration"), 50));
    form->addWidget(SliderField(page, QStringLiteral("小数位 Precision"), 0, 3, gauge->Precision(),
                                QString::number(gauge->Precision()), prefix + QStringLiteral("-precision")));
    form->addWidget(
        TextField(page, QStringLiteral("后缀 Suffix"), gauge->Suffix(), prefix + QStringLiteral("-suffix")));
}

void AddProgressCommonFields(QVBoxLayout* form, QWidget* page, const QString& prefix, ProgressBase* progress) {
    if (progress == nullptr) {
        return;
    }
    form->addWidget(MakeSectionTitle(QStringLiteral("基础"), page));
    const int value = progress->Value();
    form->addWidget(SliderField(page, QStringLiteral("数值 Value"), 0, kProgressValue, value, QString::number(value),
                                prefix + QStringLiteral("-value")));
    form->addWidget(SwitchRow(page, QStringLiteral("显示文字 TextVisible"), progress->TextVisible(),
                              prefix + QStringLiteral("-text-visible")));
}

struct ColorBinding {
    QString button_name;
    std::function<QColor()> get;
    std::function<void(const QColor&)> set;
};

void RefreshColorButtons(QWidget* context, const QVector<ColorBinding>& bindings) {
    for (const ColorBinding& binding : bindings) {
        auto* button = context->findChild<Md3Button*>(binding.button_name);
        if (button != nullptr) {
            RefreshColorButton(button, binding.get());
        }
    }
}

void WireSlider(QWidget* context, const QString& name, std::function<void(int)> setter,
                std::function<QString(int)> formatter = {}) {
    auto* slider = context->findChild<QSlider*>(name);
    if (slider == nullptr) {
        return;
    }
    auto* label = context->findChild<QLabel*>(name + QStringLiteral("-label"));
    const auto format = [formatter](int value) { return formatter ? formatter(value) : QString::number(value); };
    if (label != nullptr) {
        label->setText(format(slider->value()));
    }
    QObject::connect(slider, &QSlider::valueChanged, context, [setter, label, format](int value) {
        setter(value);
        if (label != nullptr) {
            label->setText(format(value));
        }
    });
}

void WireSwitch(QWidget* context, const QString& name, std::function<void(bool)> setter) {
    auto* button = context->findChild<QAbstractButton*>(name);
    if (button == nullptr) {
        return;
    }
    QObject::connect(button, &QAbstractButton::clicked, context, [setter](bool checked) { setter(checked); });
}

void WireText(QWidget* context, const QString& name, std::function<void(const QString&)> setter) {
    auto* edit = context->findChild<QLineEdit*>(name);
    if (edit == nullptr) {
        return;
    }
    QObject::connect(edit, &QLineEdit::textEdited, context, [setter](const QString& text) { setter(text); });
}

void WireCombo(QWidget* context, const QString& name, std::function<void(int)> setter) {
    auto* combo = context->findChild<QComboBox*>(name);
    if (combo == nullptr) {
        return;
    }
    QObject::connect(combo, QOverload<int>::of(&QComboBox::currentIndexChanged), context,
                     [setter](int index) { setter(index); });
}

void WireColorButtons(QWidget* context, const QString& reset_name, const QVector<ColorBinding>& bindings,
                      std::function<void()> reset_action = {}) {
    for (const ColorBinding& binding : bindings) {
        auto* button = context->findChild<Md3Button*>(binding.button_name);
        if (button == nullptr) {
            continue;
        }
        RefreshColorButton(button, binding.get());
        QObject::connect(button, &QAbstractButton::clicked, context, [context, button, binding]() {
            const QColor picked =
                QColorDialog::getColor(binding.get(), context, button->objectName(), QColorDialog::ShowAlphaChannel);
            if (!picked.isValid()) {
                return;
            }
            binding.set(picked);
            RefreshColorButton(button, binding.get());
        });
    }
    auto* reset = context->findChild<Md3Button*>(reset_name);
    if (reset == nullptr) {
        return;
    }
    QObject::connect(reset, &QAbstractButton::clicked, context, [context, bindings, reset_action]() {
        if (reset_action) {
            reset_action();
        } else {
            for (const ColorBinding& binding : bindings) {
                binding.set(QColor());
            }
        }
        RefreshColorButtons(context, bindings);
    });
}

void WireGaugeCommon(QWidget* context, const QString& prefix, GaugeBase* gauge) {
    if (gauge == nullptr) {
        return;
    }
    WireSlider(context, prefix + QStringLiteral("-value"), [gauge](int value) { gauge->SetValue(value); });
    WireCombo(context, prefix + QStringLiteral("-preset"),
              [gauge](int index) { gauge->SetPreset(static_cast<GaugeBase::Preset>(index)); });
    WireSwitch(context, prefix + QStringLiteral("-animation-enabled"),
               [gauge](bool enabled) { gauge->SetAnimationEnabled(enabled); });
    WireSlider(
        context, prefix + QStringLiteral("-animation-duration"),
        [gauge](int value) { gauge->SetAnimationDuration(value); },
        [](int value) { return QStringLiteral("%1 ms").arg(value); });
    WireSlider(context, prefix + QStringLiteral("-precision"), [gauge](int value) { gauge->SetPrecision(value); });
    WireText(context, prefix + QStringLiteral("-suffix"), [gauge](const QString& text) { gauge->SetSuffix(text); });
}

void WireProgressCommon(QWidget* context, const QString& prefix, ProgressBase* progress) {
    if (progress == nullptr) {
        return;
    }
    WireSlider(context, prefix + QStringLiteral("-value"), [progress](int value) { progress->SetValue(value); });
    WireSwitch(context, prefix + QStringLiteral("-text-visible"),
               [progress](bool visible) { progress->SetTextVisible(visible); });
}

}  // namespace

GaugesPage::GaugesPage(QWidget* parent) : QWidget(parent) {
    InitUi();
    InitSignals();
}

void GaugesPage::InitUi() {
    setObjectName(QStringLiteral("gauges-page"));
    setAttribute(Qt::WA_StyledBackground, true);
    setMinimumHeight(640);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 16, 20, 18);
    root->setSpacing(12);

    auto* header = new QHBoxLayout();
    header->setContentsMargins(0, 0, 0, 0);
    header->setSpacing(12);
    auto* title = MakeLabel(QStringLiteral("仪表盘"), QStringLiteral("gauges-title"), this);
    header->addWidget(title);
    auto* desc = MakeLabel(
        QStringLiteral("仪表盘族与自绘进度条：左侧选择控件，中间预览，右侧实时调整属性。"
                       "圆弧、圆环、半圆、指针、姿态仪，以及圆环、圆点、沙漏、水波与 Win10 加载环。"),
        QStringLiteral("gauges-desc"), this);
    desc->setWordWrap(true);
    header->addWidget(desc, 1);
    auto* hint = MakeLabel(QStringLiteral("属性仅作用于演示实例"), QStringLiteral("gauges-hint"), this);
    header->addWidget(hint, 0, Qt::AlignTop);
    root->addLayout(header);

    auto* workspace = new QHBoxLayout();
    workspace->setContentsMargins(0, 0, 0, 0);
    workspace->setSpacing(12);

    auto* catalog_panel = new QFrame(this);
    catalog_panel->setObjectName(QStringLiteral("gauges-catalog-panel"));
    catalog_panel->setFixedWidth(kCatalogWidth);
    auto* catalog_panel_layout = new QVBoxLayout(catalog_panel);
    catalog_panel_layout->setContentsMargins(10, 10, 10, 10);
    catalog_panel_layout->setSpacing(8);
    auto* catalog_scroll = new QScrollArea(catalog_panel);
    catalog_scroll->setObjectName(QStringLiteral("gauges-catalog-scroll"));
    catalog_scroll->setWidgetResizable(true);
    catalog_scroll->setFrameShape(QFrame::NoFrame);
    catalog_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto* catalog_content = new QWidget(catalog_scroll);
    catalog_content->setObjectName(QStringLiteral("gauges-catalog-content"));
    catalog_content_layout_ = new QVBoxLayout(catalog_content);
    catalog_content_layout_->setContentsMargins(0, 0, 0, 8);
    catalog_content_layout_->setSpacing(2);
    catalog_scroll->setWidget(catalog_content);
    catalog_panel_layout->addWidget(catalog_scroll, 1);

    auto* busy_row = new QWidget(catalog_panel);
    busy_row->setObjectName(QStringLiteral("gauges-catalog-busy"));
    busy_row->setAttribute(Qt::WA_StyledBackground, true);
    auto* busy_layout = new QHBoxLayout(busy_row);
    busy_layout->setContentsMargins(4, 8, 4, 4);
    busy_layout->setSpacing(8);
    busy_layout->addWidget(MakeLabel(QStringLiteral("忙碌态"), QStringLiteral("gauges-row-label"), busy_row));
    busy_layout->addStretch(1);
    auto* busy = new Md3Switch(busy_row);
    busy->setObjectName(QStringLiteral("gauges-busy-switch"));
    busy->setToolTip(QStringLiteral("切到不确定进度：SetRange(0, 0)"));
    busy_layout->addWidget(busy);
    catalog_panel_layout->addWidget(busy_row);
    workspace->addWidget(catalog_panel);

    auto* stage = new QFrame(this);
    stage->setObjectName(QStringLiteral("gauges-stage-panel"));
    auto* stage_layout = new QVBoxLayout(stage);
    stage_layout->setContentsMargins(0, 0, 0, 0);
    stage_layout->setSpacing(0);
    auto* stage_head = new QWidget(stage);
    stage_head->setObjectName(QStringLiteral("gauges-stage-head"));
    auto* stage_head_layout = new QVBoxLayout(stage_head);
    stage_head_layout->setContentsMargins(16, 12, 16, 10);
    stage_head_layout->setSpacing(4);
    auto* name_row = new QHBoxLayout();
    name_row->setContentsMargins(0, 0, 0, 0);
    name_row->setSpacing(8);
    stage_name_ = MakeLabel(QString(), QStringLiteral("gauges-stage-name"), stage_head);
    stage_badge_ = MakeLabel(QString(), QStringLiteral("gauges-stage-badge"), stage_head);
    stage_path_ = MakeLabel(QString(), QStringLiteral("gauges-stage-path"), stage_head);
    name_row->addWidget(stage_name_);
    name_row->addWidget(stage_badge_);
    name_row->addWidget(stage_path_);
    name_row->addStretch(1);
    stage_head_layout->addLayout(name_row);
    stage_desc_ = MakeLabel(QString(), QStringLiteral("gauges-stage-desc"), stage_head);
    stage_desc_->setWordWrap(true);
    stage_head_layout->addWidget(stage_desc_);
    stage_layout->addWidget(stage_head);

    auto* stage_body = new QWidget(stage);
    stage_body->setObjectName(QStringLiteral("gauges-stage-body"));
    auto* stage_body_layout = new QVBoxLayout(stage_body);
    stage_body_layout->setContentsMargins(14, 14, 14, 14);
    stage_body_layout->setSpacing(0);
    preview_stack_ = new QStackedWidget(stage_body);
    preview_stack_->setObjectName(QStringLiteral("gauges-preview-stack"));
    stage_body_layout->addWidget(preview_stack_);
    stage_layout->addWidget(stage_body, 1);
    workspace->addWidget(stage, 1);

    auto* inspector_panel = new QFrame(this);
    inspector_panel->setObjectName(QStringLiteral("gauges-inspector-panel"));
    inspector_panel->setFixedWidth(kInspectorWidth);
    auto* inspector_panel_layout = new QVBoxLayout(inspector_panel);
    inspector_panel_layout->setContentsMargins(0, 0, 0, 0);
    inspector_panel_layout->setSpacing(0);
    auto* inspector_head = new QWidget(inspector_panel);
    inspector_head->setObjectName(QStringLiteral("gauges-inspector-head"));
    auto* inspector_head_layout = new QVBoxLayout(inspector_head);
    inspector_head_layout->setContentsMargins(14, 12, 12, 10);
    inspector_head_layout->setSpacing(0);
    inspector_head_layout->addWidget(
        MakeLabel(QStringLiteral("属性"), QStringLiteral("gauges-inspector-title"), inspector_head));
    inspector_head_layout->addWidget(
        MakeLabel(QStringLiteral("实时应用到预览"), QStringLiteral("gauges-inspector-sub"), inspector_head));
    inspector_panel_layout->addWidget(inspector_head);

    inspector_scroll_ = new QScrollArea(inspector_panel);
    inspector_scroll_->setObjectName(QStringLiteral("gauges-inspector-scroll"));
    inspector_scroll_->setWidgetResizable(true);
    inspector_scroll_->setFrameShape(QFrame::NoFrame);
    inspector_scroll_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto* inspector_content = new QWidget(inspector_scroll_);
    inspector_content->setObjectName(QStringLiteral("gauges-inspector-content"));
    auto* inspector_layout = new QVBoxLayout(inspector_content);
    inspector_layout->setContentsMargins(14, 10, 14, 16);
    inspector_layout->setSpacing(10);
    inspector_stack_ = new QStackedWidget(inspector_content);
    inspector_stack_->setObjectName(QStringLiteral("gauges-inspector-stack"));
    inspector_layout->addWidget(inspector_stack_);
    inspector_scroll_->setWidget(inspector_content);
    inspector_panel_layout->addWidget(inspector_scroll_, 1);
    workspace->addWidget(inspector_panel);

    root->addLayout(workspace, 1);

    BuildEntries();
    BuildCatalog();
    BuildPreviewPages();
    BuildInspectorPages();
    ShowEntry(0);
}

void GaugesPage::InitSignals() {
    auto* busy = findChild<Md3Switch*>(QStringLiteral("gauges-busy-switch"));
    if (busy != nullptr) {
        connect(busy, &QAbstractButton::toggled, this, &GaugesPage::OnBusyToggled);
    }
    WireGaugeInspector();
    WireProgressInspector();
}

void GaugesPage::BuildEntries() {
    entries_ = {
        {QStringLiteral("arc"), QStringLiteral("ArcGauge"), QStringLiteral("仪表"), QStringLiteral("仪表盘族"),
         QStringLiteral("widgets/arc_gauge.h"),
         QStringLiteral("圆弧表盘：刻度大/小格、起止角、指针样式与弧带配色。")},
        {QStringLiteral("ring"), QStringLiteral("RingGauge"), QStringLiteral("仪表"), QStringLiteral("仪表盘族"),
         QStringLiteral("widgets/ring_gauge.h"),
         QStringLiteral("圆环仪表：环半径、线宽、数值字号与说明文字。")},
        {QStringLiteral("half"), QStringLiteral("HalfGauge"), QStringLiteral("仪表"), QStringLiteral("仪表盘族"),
         QStringLiteral("widgets/half_gauge.h"),
         QStringLiteral("半圆仪表：弧半径、刻度密度、发光与指示点。")},
        {QStringLiteral("needle"), QStringLiteral("NeedleGauge"), QStringLiteral("仪表"),
         QStringLiteral("仪表盘族"), QStringLiteral("widgets/needle_gauge.h"),
         QStringLiteral("指针仪表：刻度、扫掠角与警戒区。")},
        {QStringLiteral("attitude"), QStringLiteral("AttitudeIndicator"), QStringLiteral("仪表"),
         QStringLiteral("仪表盘族"), QStringLiteral("widgets/attitude_indicator.h"),
         QStringLiteral("姿态仪：俯仰与横滚，天空/地面配色。")},
        {QStringLiteral("circle"), QStringLiteral("CircleProgress"), QStringLiteral("进度"),
         QStringLiteral("自绘进度"), QStringLiteral("widgets/circle_progress.h"),
         QStringLiteral("圆环进度：线宽与配色。")},
        {QStringLiteral("dot"), QStringLiteral("DotCircleProgress"), QStringLiteral("进度"),
         QStringLiteral("自绘进度"), QStringLiteral("widgets/dot_circle_progress.h"),
         QStringLiteral("圆点进度：圆点半径与拖尾数量。")},
        {QStringLiteral("hourglass"), QStringLiteral("HourglassProgress"), QStringLiteral("进度"),
         QStringLiteral("自绘进度"), QStringLiteral("widgets/hourglass_progress.h"),
         QStringLiteral("沙漏进度：外框宽度与沙子配色。")},
        {QStringLiteral("water"), QStringLiteral("WaterProgress"), QStringLiteral("进度"),
         QStringLiteral("自绘进度"), QStringLiteral("widgets/water_progress.h"),
         QStringLiteral("水波进度：波浪高度与边框。")},
        {QStringLiteral("win10"), QStringLiteral("Win10Progress"), QStringLiteral("进度"),
         QStringLiteral("自绘进度"), QStringLiteral("widgets/win10_progress.h"),
         QStringLiteral("Win10 加载环：线宽与拖尾数量。")},
    };
}

void GaugesPage::BuildCatalog() {
    auto* group = new QButtonGroup(this);
    group->setExclusive(true);
    QString last_group;
    for (int i = 0; i < entries_.size(); ++i) {
        const GaugeEntry& entry = entries_.at(i);
        if (entry.group != last_group) {
            last_group = entry.group;
            auto* label = MakeLabel(entry.group, QStringLiteral("gauges-catalog-group"),
                                    catalog_content_layout_->parentWidget());
            catalog_content_layout_->addSpacing(6);
            catalog_content_layout_->addWidget(label);
        }
        auto* button = new CatalogButton(entry.name, entry.badge, catalog_content_layout_->parentWidget());
        button->setObjectName(QStringLiteral("gauges-catalog-") + entry.id);
        button->setToolTip(entry.path);
        group->addButton(button, i);
        catalog_content_layout_->addWidget(button);
        catalog_buttons_.insert(entry.id, button);
        connect(button, &QAbstractButton::clicked, this, [this, i]() { ShowEntry(i); });
    }
    catalog_content_layout_->addStretch(1);
}

QWidget* GaugesPage::CreatePreviewPage(const QString& id) {
    auto* page = new QWidget;
    page->setObjectName(QStringLiteral("gauges-preview-") + id);
    page->setProperty("gaugesPreview", true);
    page->setAttribute(Qt::WA_StyledBackground, true);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 28, 28, 28);
    layout->setSpacing(14);
    layout->setAlignment(Qt::AlignCenter);
    preview_stack_->addWidget(page);
    return page;
}

void GaugesPage::BuildPreviewPages() {
    for (const GaugeEntry& entry : entries_) {
        QWidget* page = CreatePreviewPage(entry.id);
        auto* layout = qobject_cast<QVBoxLayout*>(page->layout());
        if (layout == nullptr) {
            continue;
        }
        if (entry.id == QLatin1String("arc")) {
            auto* arc = new ArcGauge(page);
            arc->setObjectName(QStringLiteral("gauges-arc"));
            arc->setFixedSize(kGaugeSize, kGaugeSize);
            arc->SetScaleMajor(5);
            arc->SetScaleMinor(10);
            arc->SetValue(72);
            arc->SetSuffix(QStringLiteral("%"));
            layout->addWidget(arc, 0, Qt::AlignCenter);
        } else if (entry.id == QLatin1String("ring")) {
            auto* ring = new RingGauge(page);
            ring->setObjectName(QStringLiteral("gauges-ring"));
            ring->setFixedSize(kGaugeSize, kGaugeSize);
            ring->SetCaption(QStringLiteral("LOAD"));
            ring->SetValue(68);
            ring->SetSuffix(QStringLiteral("%"));
            layout->addWidget(ring, 0, Qt::AlignCenter);
        } else if (entry.id == QLatin1String("half")) {
            auto* half = new HalfGauge(page);
            half->setObjectName(QStringLiteral("gauges-half"));
            half->setFixedSize(kHalfWidth, kHalfHeight);
            half->SetValue(58);
            half->SetSuffix(QStringLiteral("%"));
            layout->addWidget(half, 0, Qt::AlignCenter);
        } else if (entry.id == QLatin1String("needle")) {
            auto* needle = new NeedleGauge(page);
            needle->setObjectName(QStringLiteral("gauges-needle"));
            needle->setFixedSize(kGaugeSize, kGaugeSize);
            needle->SetValue(62);
            needle->SetSuffix(QStringLiteral("%"));
            needle->SetWarnFrom(80.0);
            layout->addWidget(needle, 0, Qt::AlignCenter);
        } else if (entry.id == QLatin1String("attitude")) {
            auto* attitude = new AttitudeIndicator(page);
            attitude->setObjectName(QStringLiteral("gauges-attitude"));
            attitude->setFixedSize(kGaugeSize, kGaugeSize);
            attitude->SetAttitude(8.0, -18.0);
            layout->addWidget(attitude, 0, Qt::AlignCenter);
            auto* note = MakeLabel(QStringLiteral("俯仰 8°，横滚 -18°。默认预设跟随主题令牌。"),
                                   QStringLiteral("gauges-note"), page);
            note->setAlignment(Qt::AlignCenter);
            layout->addWidget(note, 0, Qt::AlignCenter);
        } else if (entry.id == QLatin1String("circle")) {
            auto* circle = new CircleProgress(page);
            circle->setObjectName(QStringLiteral("gauges-progress-circle"));
            circle->setFixedSize(kProgressSize, kProgressSize);
            circle->SetRange(0, kProgressValue);
            circle->SetValue(68);
            layout->addWidget(circle, 0, Qt::AlignCenter);
        } else if (entry.id == QLatin1String("dot")) {
            auto* dot = new DotCircleProgress(page);
            dot->setObjectName(QStringLiteral("gauges-progress-dot"));
            dot->setFixedSize(kProgressSize, kProgressSize);
            dot->SetRange(0, kProgressValue);
            dot->SetValue(55);
            layout->addWidget(dot, 0, Qt::AlignCenter);
        } else if (entry.id == QLatin1String("hourglass")) {
            auto* hourglass = new HourglassProgress(page);
            hourglass->setObjectName(QStringLiteral("gauges-progress-hourglass"));
            hourglass->setFixedSize(kProgressSize, kProgressSize);
            hourglass->SetRange(0, kProgressValue);
            hourglass->SetValue(42);
            layout->addWidget(hourglass, 0, Qt::AlignCenter);
        } else if (entry.id == QLatin1String("water")) {
            auto* water = new WaterProgress(page);
            water->setObjectName(QStringLiteral("gauges-progress-water"));
            water->setFixedSize(kProgressSize, kProgressSize);
            water->SetRange(0, kProgressValue);
            water->SetValue(72);
            layout->addWidget(water, 0, Qt::AlignCenter);
        } else if (entry.id == QLatin1String("win10")) {
            auto* win10 = new Win10Progress(page);
            win10->setObjectName(QStringLiteral("gauges-progress-win10"));
            win10->setFixedSize(kProgressSize, kProgressSize);
            win10->SetRange(0, kProgressValue);
            win10->SetValue(80);
            layout->addWidget(win10, 0, Qt::AlignCenter);
        }
    }
}

void GaugesPage::BuildInspectorPages() {
    BuildGaugeInspectorPages(inspector_stack_);
    BuildProgressInspectorPages(inspector_stack_);
}

void GaugesPage::ShowEntry(int index) {
    if (index < 0 || index >= entries_.size()) {
        return;
    }
    current_entry_ = index;
    const GaugeEntry& entry = entries_.at(index);
    preview_stack_->setCurrentIndex(index);
    if (inspector_stack_ != nullptr) {
        inspector_stack_->setCurrentIndex(index);
    }
    stage_name_->setText(entry.name);
    stage_badge_->setText(entry.badge);
    stage_badge_->setProperty("badgeKind", entry.badge == QLatin1String("仪表") ? QStringLiteral("gauge")
                                                                                   : QStringLiteral("progress"));
    stage_badge_->style()->unpolish(stage_badge_);
    stage_badge_->style()->polish(stage_badge_);
    stage_path_->setText(entry.path);
    stage_desc_->setText(entry.description);
    if (auto* button = catalog_buttons_.value(entry.id, nullptr)) {
        button->setChecked(true);
    }
    if (inspector_scroll_ != nullptr) {
        inspector_scroll_->verticalScrollBar()->setValue(0);
    }
}

void GaugesPage::BuildGaugeInspectorPages(QStackedWidget* stack) {
    auto* arc = findChild<ArcGauge*>(QStringLiteral("gauges-arc"));
    auto* ring = findChild<RingGauge*>(QStringLiteral("gauges-ring"));
    auto* half = findChild<HalfGauge*>(QStringLiteral("gauges-half"));
    auto* needle = findChild<NeedleGauge*>(QStringLiteral("gauges-needle"));
    auto* attitude = findChild<AttitudeIndicator*>(QStringLiteral("gauges-attitude"));

    // ArcGauge
    {
        QVBoxLayout* form = nullptr;
        QWidget* page = MakeFormPage(stack, QStringLiteral("gauges-arc-panel"), &form);
        AddGaugeCommonFields(form, page, QStringLiteral("gauges-arc"), arc);
        form->addWidget(MakeSectionTitle(QStringLiteral("圆弧表盘"), page));
        if (arc != nullptr) {
            form->addWidget(SliderField(page, QStringLiteral("刻度大格 ScaleMajor"), 2, 12, arc->ScaleMajor(),
                                        QString::number(arc->ScaleMajor()), QStringLiteral("gauges-arc-scale-major")));
            form->addWidget(SliderField(page, QStringLiteral("刻度小格 ScaleMinor"), 2, 20, arc->ScaleMinor(),
                                        QString::number(arc->ScaleMinor()), QStringLiteral("gauges-arc-scale-minor")));
            form->addWidget(SliderField(page, QStringLiteral("起始角 StartAngle"), 0, 180, arc->StartAngle(),
                                        QStringLiteral("%1°").arg(arc->StartAngle()),
                                        QStringLiteral("gauges-arc-start-angle")));
            form->addWidget(SliderField(page, QStringLiteral("结束角 EndAngle"), 0, 180, arc->EndAngle(),
                                        QStringLiteral("%1°").arg(arc->EndAngle()),
                                        QStringLiteral("gauges-arc-end-angle")));
            form->addWidget(ComboField(page, QStringLiteral("指针样式 PointerStyle"),
                                       {QStringLiteral("Circle"), QStringLiteral("Indicator"),
                                        QStringLiteral("IndicatorR"), QStringLiteral("Triangle")},
                                       static_cast<int>(arc->GetPointerStyle()),
                                       QStringLiteral("gauges-arc-pointer-style")));
            form->addWidget(ComboField(page, QStringLiteral("扇形样式 PieStyle"),
                                       {QStringLiteral("Three"), QStringLiteral("Current")},
                                       static_cast<int>(arc->GetPieStyle()), QStringLiteral("gauges-arc-pie-style")));
            form->addWidget(MakeSectionTitle(QStringLiteral("配色（点击取色）"), page));
            form->addWidget(ColorField(page, QStringLiteral("外圈 RingColor"), arc->RingColor(),
                                       QStringLiteral("gauges-arc-color-ring")));
            form->addWidget(ColorField(page, QStringLiteral("盘面 FaceColor"), arc->FaceColor(),
                                       QStringLiteral("gauges-arc-color-face")));
            form->addWidget(ColorField(page, QStringLiteral("刻度 ScaleColor"), arc->ScaleColor(),
                                       QStringLiteral("gauges-arc-color-scale")));
            form->addWidget(ColorField(page, QStringLiteral("指针 PointerColor"), arc->PointerColor(),
                                       QStringLiteral("gauges-arc-color-pointer")));
            form->addWidget(ColorField(page, QStringLiteral("文字 TextColor"), arc->TextColor(),
                                       QStringLiteral("gauges-arc-color-text")));
            form->addWidget(ColorField(page, QStringLiteral("弧带起色 BandStart"), arc->BandStartColor(),
                                       QStringLiteral("gauges-arc-color-band-start")));
            form->addWidget(ColorField(page, QStringLiteral("弧带中色 BandMid"), arc->BandMidColor(),
                                       QStringLiteral("gauges-arc-color-band-mid")));
            form->addWidget(ColorField(page, QStringLiteral("弧带止色 BandEnd"), arc->BandEndColor(),
                                       QStringLiteral("gauges-arc-color-band-end")));
            form->addWidget(ResetColorsButton(page, QStringLiteral("gauges-arc-colors-reset")));
        }
        form->addStretch(1);
        stack->addWidget(page);
    }

    // RingGauge
    {
        QVBoxLayout* form = nullptr;
        QWidget* page = MakeFormPage(stack, QStringLiteral("gauges-ring-panel"), &form);
        AddGaugeCommonFields(form, page, QStringLiteral("gauges-ring"), ring);
        form->addWidget(MakeSectionTitle(QStringLiteral("圆环仪表"), page));
        if (ring != nullptr) {
            form->addWidget(SliderField(page, QStringLiteral("环半径 RingRadius"), 30, 98, qRound(ring->RingRadius()),
                                        QString::number(qRound(ring->RingRadius())),
                                        QStringLiteral("gauges-ring-ring-radius")));
            form->addWidget(SliderField(page, QStringLiteral("环线宽 RingWidth"), 2, 30, qRound(ring->RingWidth()),
                                        QString::number(qRound(ring->RingWidth())),
                                        QStringLiteral("gauges-ring-ring-width")));
            form->addWidget(SliderField(page, QStringLiteral("数值字号 ValueFontSize"), 8, 72, ring->ValueFontSize(),
                                        QString::number(ring->ValueFontSize()),
                                        QStringLiteral("gauges-ring-value-font-size")));
            form->addWidget(SliderField(page, QStringLiteral("说明字号 CaptionFontSize"), 6, 32,
                                        ring->CaptionFontSize(), QString::number(ring->CaptionFontSize()),
                                        QStringLiteral("gauges-ring-caption-font-size")));
            form->addWidget(TextField(page, QStringLiteral("说明文字 Caption"), ring->Caption(),
                                      QStringLiteral("gauges-ring-caption")));
            form->addWidget(MakeSectionTitle(QStringLiteral("配色（点击取色）"), page));
            form->addWidget(ColorField(page, QStringLiteral("轨道 TrackColor"), ring->TrackColor(),
                                       QStringLiteral("gauges-ring-color-track")));
            form->addWidget(ColorField(page, QStringLiteral("进度起色 ProgressFrom"), ring->ProgressFromColor(),
                                       QStringLiteral("gauges-ring-color-progress-from")));
            form->addWidget(ColorField(page, QStringLiteral("进度止色 ProgressTo"), ring->ProgressToColor(),
                                       QStringLiteral("gauges-ring-color-progress-to")));
            form->addWidget(ColorField(page, QStringLiteral("文字 TextColor"), ring->TextColor(),
                                       QStringLiteral("gauges-ring-color-text")));
            form->addWidget(ColorField(page, QStringLiteral("说明 CaptionColor"), ring->CaptionColor(),
                                       QStringLiteral("gauges-ring-color-caption")));
            form->addWidget(ResetColorsButton(page, QStringLiteral("gauges-ring-colors-reset")));
        }
        form->addStretch(1);
        stack->addWidget(page);
    }

    // HalfGauge
    {
        QVBoxLayout* form = nullptr;
        QWidget* page = MakeFormPage(stack, QStringLiteral("gauges-half-panel"), &form);
        AddGaugeCommonFields(form, page, QStringLiteral("gauges-half"), half);
        form->addWidget(MakeSectionTitle(QStringLiteral("半圆仪表"), page));
        if (half != nullptr) {
            form->addWidget(SliderField(page, QStringLiteral("弧半径 RingRadius"), 30, 98, qRound(half->RingRadius()),
                                        QString::number(qRound(half->RingRadius())),
                                        QStringLiteral("gauges-half-ring-radius")));
            form->addWidget(SliderField(page, QStringLiteral("弧线宽 RingWidth"), 2, 30, qRound(half->RingWidth()),
                                        QString::number(qRound(half->RingWidth())),
                                        QStringLiteral("gauges-half-ring-width")));
            form->addWidget(SliderField(page, QStringLiteral("刻度数量 TickCount"), 2, 24, half->TickCount(),
                                        QString::number(half->TickCount()), QStringLiteral("gauges-half-tick-count")));
            form->addWidget(SliderField(
                page, QStringLiteral("刻度内径 TickInnerRadius"), 50, 140, qRound(half->TickInnerRadius()),
                QString::number(qRound(half->TickInnerRadius())), QStringLiteral("gauges-half-tick-inner-radius")));
            form->addWidget(SliderField(
                page, QStringLiteral("刻度外径 TickOuterRadius"), 60, 150, qRound(half->TickOuterRadius()),
                QString::number(qRound(half->TickOuterRadius())), QStringLiteral("gauges-half-tick-outer-radius")));
            form->addWidget(SliderField(page, QStringLiteral("指示点半径 DotRadius"), 1, 20, qRound(half->DotRadius()),
                                        QString::number(qRound(half->DotRadius())),
                                        QStringLiteral("gauges-half-dot-radius")));
            form->addWidget(SliderField(page, QStringLiteral("数值字号 ValueFontSize"), 8, 64, half->ValueFontSize(),
                                        QString::number(half->ValueFontSize()),
                                        QStringLiteral("gauges-half-value-font-size")));
            form->addWidget(SwitchRow(page, QStringLiteral("发光 GlowEnabled"), half->IsGlowEnabled(),
                                      QStringLiteral("gauges-half-glow-enabled")));
            form->addWidget(MakeSectionTitle(QStringLiteral("配色（点击取色）"), page));
            form->addWidget(ColorField(page, QStringLiteral("轨道 TrackColor"), half->TrackColor(),
                                       QStringLiteral("gauges-half-color-track")));
            form->addWidget(ColorField(page, QStringLiteral("进度起色 ProgressFrom"), half->ProgressFromColor(),
                                       QStringLiteral("gauges-half-color-progress-from")));
            form->addWidget(ColorField(page, QStringLiteral("进度止色 ProgressTo"), half->ProgressToColor(),
                                       QStringLiteral("gauges-half-color-progress-to")));
            form->addWidget(ColorField(page, QStringLiteral("刻度 TickColor"), half->TickColor(),
                                       QStringLiteral("gauges-half-color-tick")));
            form->addWidget(ColorField(page, QStringLiteral("指示点填充 DotFill"), half->DotFillColor(),
                                       QStringLiteral("gauges-half-color-dot-fill")));
            form->addWidget(ColorField(page, QStringLiteral("指示点描边 DotOutline"), half->DotOutlineColor(),
                                       QStringLiteral("gauges-half-color-dot-outline")));
            form->addWidget(ColorField(page, QStringLiteral("文字 TextColor"), half->TextColor(),
                                       QStringLiteral("gauges-half-color-text")));
            form->addWidget(ResetColorsButton(page, QStringLiteral("gauges-half-colors-reset")));
        }
        form->addStretch(1);
        stack->addWidget(page);
    }

    // NeedleGauge
    {
        QVBoxLayout* form = nullptr;
        QWidget* page = MakeFormPage(stack, QStringLiteral("gauges-needle-panel"), &form);
        AddGaugeCommonFields(form, page, QStringLiteral("gauges-needle"), needle);
        form->addWidget(MakeSectionTitle(QStringLiteral("指针仪表"), page));
        if (needle != nullptr) {
            form->addWidget(SliderField(page, QStringLiteral("刻度大格 ScaleMajor"), 2, 12, needle->ScaleMajor(),
                                        QString::number(needle->ScaleMajor()),
                                        QStringLiteral("gauges-needle-scale-major")));
            form->addWidget(SliderField(page, QStringLiteral("刻度小格 ScaleMinor"), 2, 20, needle->ScaleMinor(),
                                        QString::number(needle->ScaleMinor()),
                                        QStringLiteral("gauges-needle-scale-minor")));
            form->addWidget(SliderField(page, QStringLiteral("起始角 StartAngle"), 0, 360, needle->StartAngle(),
                                        QStringLiteral("%1°").arg(needle->StartAngle()),
                                        QStringLiteral("gauges-needle-start-angle")));
            form->addWidget(SliderField(page, QStringLiteral("扫掠角 SweepAngle"), 30, 360, needle->SweepAngle(),
                                        QStringLiteral("%1°").arg(needle->SweepAngle()),
                                        QStringLiteral("gauges-needle-sweep-angle")));
            form->addWidget(SliderField(page, QStringLiteral("警戒起点 WarnFrom"), 0, 100, qRound(needle->WarnFrom()),
                                        QString::number(qRound(needle->WarnFrom())),
                                        QStringLiteral("gauges-needle-warn-from")));
            form->addWidget(MakeSectionTitle(QStringLiteral("配色（点击取色）"), page));
            form->addWidget(ColorField(page, QStringLiteral("轨道 TrackColor"), needle->TrackColor(),
                                       QStringLiteral("gauges-needle-color-track")));
            form->addWidget(ColorField(page, QStringLiteral("进度起色 ProgressFrom"), needle->ProgressFromColor(),
                                       QStringLiteral("gauges-needle-color-progress-from")));
            form->addWidget(ColorField(page, QStringLiteral("进度止色 ProgressTo"), needle->ProgressToColor(),
                                       QStringLiteral("gauges-needle-color-progress-to")));
            form->addWidget(ColorField(page, QStringLiteral("刻度 ScaleColor"), needle->ScaleColor(),
                                       QStringLiteral("gauges-needle-color-scale")));
            form->addWidget(ColorField(page, QStringLiteral("警戒 WarnColor"), needle->WarnColor(),
                                       QStringLiteral("gauges-needle-color-warn")));
            form->addWidget(ColorField(page, QStringLiteral("指针 NeedleColor"), needle->NeedleColor(),
                                       QStringLiteral("gauges-needle-color-needle")));
            form->addWidget(ColorField(page, QStringLiteral("中心毂 HubColor"), needle->HubColor(),
                                       QStringLiteral("gauges-needle-color-hub")));
            form->addWidget(ColorField(page, QStringLiteral("文字 TextColor"), needle->TextColor(),
                                       QStringLiteral("gauges-needle-color-text")));
            form->addWidget(ResetColorsButton(page, QStringLiteral("gauges-needle-colors-reset")));
        }
        form->addStretch(1);
        stack->addWidget(page);
    }

    // AttitudeIndicator
    {
        QVBoxLayout* form = nullptr;
        QWidget* page = MakeFormPage(stack, QStringLiteral("gauges-attitude-panel"), &form);
        form->addWidget(MakeSectionTitle(QStringLiteral("姿态"), page));
        if (attitude != nullptr) {
            form->addWidget(SliderField(page, QStringLiteral("俯仰 Pitch"), -90, 90, qRound(attitude->Pitch()),
                                        QStringLiteral("%1°").arg(qRound(attitude->Pitch())),
                                        QStringLiteral("gauges-attitude-pitch")));
            form->addWidget(SliderField(page, QStringLiteral("横滚 Roll"), -180, 180, qRound(attitude->Roll()),
                                        QStringLiteral("%1°").arg(qRound(attitude->Roll())),
                                        QStringLiteral("gauges-attitude-roll")));
            form->addWidget(MakeSectionTitle(QStringLiteral("配色（点击取色）"), page));
            form->addWidget(ColorField(page, QStringLiteral("天空顶 SkyTop"), attitude->SkyTopColor(),
                                       QStringLiteral("gauges-attitude-color-sky-top")));
            form->addWidget(ColorField(page, QStringLiteral("天空底 SkyBottom"), attitude->SkyBottomColor(),
                                       QStringLiteral("gauges-attitude-color-sky-bottom")));
            form->addWidget(ColorField(page, QStringLiteral("地面顶 GroundTop"), attitude->GroundTopColor(),
                                       QStringLiteral("gauges-attitude-color-ground-top")));
            form->addWidget(ColorField(page, QStringLiteral("地面底 GroundBottom"), attitude->GroundBottomColor(),
                                       QStringLiteral("gauges-attitude-color-ground-bottom")));
            form->addWidget(ColorField(page, QStringLiteral("强调 Accent"), attitude->AccentColor(),
                                       QStringLiteral("gauges-attitude-color-accent")));
            form->addWidget(ResetColorsButton(page, QStringLiteral("gauges-attitude-colors-reset")));
        }
        form->addStretch(1);
        stack->addWidget(page);
    }
}

void GaugesPage::BuildProgressInspectorPages(QStackedWidget* stack) {
    auto* circle = findChild<CircleProgress*>(QStringLiteral("gauges-progress-circle"));
    auto* dot = findChild<DotCircleProgress*>(QStringLiteral("gauges-progress-dot"));
    auto* hourglass = findChild<HourglassProgress*>(QStringLiteral("gauges-progress-hourglass"));
    auto* water = findChild<WaterProgress*>(QStringLiteral("gauges-progress-water"));
    auto* win10 = findChild<Win10Progress*>(QStringLiteral("gauges-progress-win10"));

    // CircleProgress
    {
        QVBoxLayout* form = nullptr;
        QWidget* page = MakeFormPage(stack, QStringLiteral("gauges-circle-panel"), &form);
        AddProgressCommonFields(form, page, QStringLiteral("gauges-circle"), circle);
        form->addWidget(MakeSectionTitle(QStringLiteral("圆环进度"), page));
        if (circle != nullptr) {
            form->addWidget(SliderField(page, QStringLiteral("线宽 LineWidth"), 2, 30, circle->LineWidth(),
                                        QString::number(circle->LineWidth()),
                                        QStringLiteral("gauges-circle-line-width")));
            form->addWidget(MakeSectionTitle(QStringLiteral("配色（点击取色）"), page));
            form->addWidget(ColorField(page, QStringLiteral("进度色 Color"), circle->Color(),
                                       QStringLiteral("gauges-circle-color")));
            form->addWidget(ColorField(page, QStringLiteral("底轨 BackgroundColor"), circle->BackgroundColor(),
                                       QStringLiteral("gauges-circle-color-background")));
            form->addWidget(ColorField(page, QStringLiteral("文字 TextColor"), circle->TextColor(),
                                       QStringLiteral("gauges-circle-color-text")));
            form->addWidget(ResetColorsButton(page, QStringLiteral("gauges-circle-colors-reset")));
        }
        form->addStretch(1);
        stack->addWidget(page);
    }

    // DotCircleProgress
    {
        QVBoxLayout* form = nullptr;
        QWidget* page = MakeFormPage(stack, QStringLiteral("gauges-dot-panel"), &form);
        AddProgressCommonFields(form, page, QStringLiteral("gauges-dot"), dot);
        form->addWidget(MakeSectionTitle(QStringLiteral("圆点进度"), page));
        if (dot != nullptr) {
            form->addWidget(SliderField(page, QStringLiteral("圆点半径 DotRadius"), 1, 20, dot->DotRadius(),
                                        QString::number(dot->DotRadius()), QStringLiteral("gauges-dot-dot-radius")));
            form->addWidget(SliderField(page, QStringLiteral("拖尾数量 TailCount"), 0, 30, dot->TailCount(),
                                        QString::number(dot->TailCount()), QStringLiteral("gauges-dot-tail-count")));
            form->addWidget(MakeSectionTitle(QStringLiteral("配色（点击取色）"), page));
            form->addWidget(
                ColorField(page, QStringLiteral("进度色 Color"), dot->Color(), QStringLiteral("gauges-dot-color")));
            form->addWidget(ColorField(page, QStringLiteral("底轨 TrackColor"), dot->TrackColor(),
                                       QStringLiteral("gauges-dot-color-track")));
            form->addWidget(ResetColorsButton(page, QStringLiteral("gauges-dot-colors-reset")));
        }
        form->addStretch(1);
        stack->addWidget(page);
    }

    // HourglassProgress
    {
        QVBoxLayout* form = nullptr;
        QWidget* page = MakeFormPage(stack, QStringLiteral("gauges-hourglass-panel"), &form);
        AddProgressCommonFields(form, page, QStringLiteral("gauges-hourglass"), hourglass);
        form->addWidget(MakeSectionTitle(QStringLiteral("沙漏进度"), page));
        if (hourglass != nullptr) {
            form->addWidget(SliderField(page, QStringLiteral("外框线宽 FrameWidth"), 1, 20, hourglass->FrameWidth(),
                                        QString::number(hourglass->FrameWidth()),
                                        QStringLiteral("gauges-hourglass-frame-width")));
            form->addWidget(MakeSectionTitle(QStringLiteral("配色（点击取色）"), page));
            form->addWidget(ColorField(page, QStringLiteral("外框 FrameColor"), hourglass->FrameColor(),
                                       QStringLiteral("gauges-hourglass-color-frame")));
            form->addWidget(ColorField(page, QStringLiteral("沙子 SandColor"), hourglass->SandColor(),
                                       QStringLiteral("gauges-hourglass-color-sand")));
            form->addWidget(ResetColorsButton(page, QStringLiteral("gauges-hourglass-colors-reset")));
        }
        form->addStretch(1);
        stack->addWidget(page);
    }

    // WaterProgress
    {
        QVBoxLayout* form = nullptr;
        QWidget* page = MakeFormPage(stack, QStringLiteral("gauges-water-panel"), &form);
        AddProgressCommonFields(form, page, QStringLiteral("gauges-water"), water);
        form->addWidget(MakeSectionTitle(QStringLiteral("水波进度"), page));
        if (water != nullptr) {
            form->addWidget(SliderField(page, QStringLiteral("边框宽度 BorderWidth"), 0, 20, water->BorderWidth(),
                                        QString::number(water->BorderWidth()),
                                        QStringLiteral("gauges-water-border-width")));
            form->addWidget(SliderField(page, QStringLiteral("波浪高度 WaveHeight"), 0, 30, qRound(water->WaveHeight()),
                                        QString::number(qRound(water->WaveHeight())),
                                        QStringLiteral("gauges-water-wave-height")));
            form->addWidget(MakeSectionTitle(QStringLiteral("配色（点击取色）"), page));
            form->addWidget(ColorField(page, QStringLiteral("水色 WaterColor"), water->WaterColor(),
                                       QStringLiteral("gauges-water-color-water")));
            form->addWidget(ColorField(page, QStringLiteral("边框 BorderColor"), water->BorderColor(),
                                       QStringLiteral("gauges-water-color-border")));
            form->addWidget(ResetColorsButton(page, QStringLiteral("gauges-water-colors-reset")));
        }
        form->addStretch(1);
        stack->addWidget(page);
    }

    // Win10Progress
    {
        QVBoxLayout* form = nullptr;
        QWidget* page = MakeFormPage(stack, QStringLiteral("gauges-win10-panel"), &form);
        AddProgressCommonFields(form, page, QStringLiteral("gauges-win10"), win10);
        form->addWidget(MakeSectionTitle(QStringLiteral("Win10 加载环"), page));
        if (win10 != nullptr) {
            form->addWidget(SliderField(page, QStringLiteral("线宽 LineWidth"), 2, 30, win10->LineWidth(),
                                        QString::number(win10->LineWidth()),
                                        QStringLiteral("gauges-win10-line-width")));
            form->addWidget(SliderField(page, QStringLiteral("拖尾数量 TailCount"), 0, 12, win10->TailCount(),
                                        QString::number(win10->TailCount()),
                                        QStringLiteral("gauges-win10-tail-count")));
            form->addWidget(MakeSectionTitle(QStringLiteral("配色（点击取色）"), page));
            form->addWidget(
                ColorField(page, QStringLiteral("颜色 Color"), win10->Color(), QStringLiteral("gauges-win10-color")));
            form->addWidget(ResetColorsButton(page, QStringLiteral("gauges-win10-colors-reset")));
        }
        form->addStretch(1);
        stack->addWidget(page);
    }
}

void GaugesPage::WireGaugeInspector() {
    auto wire_panel_colors = [this](const QString& prefix, GaugeBase* gauge, const QVector<ColorBinding>& colors) {
        auto* preset = findChild<QComboBox*>(prefix + QStringLiteral("-preset"));
        if (preset != nullptr) {
            connect(preset, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                    [this, colors](int) { RefreshColorButtons(this, colors); });
        }
        WireColorButtons(this, prefix + QStringLiteral("-colors-reset"), colors, [gauge, preset]() {
            if (preset != nullptr) {
                preset->setCurrentIndex(0);
            }
            if (gauge != nullptr) {
                gauge->SetPreset(GaugeBase::Preset::Default);
            }
        });
    };

    auto bind_color = [](const QString& prefix, const QString& suffix, std::function<QColor()> get,
                         std::function<void(const QColor&)> set) {
        const QString name =
            suffix.isEmpty() ? prefix + QStringLiteral("-color") : prefix + QStringLiteral("-color-") + suffix;
        return ColorBinding{name, std::move(get), std::move(set)};
    };

    if (auto* arc = findChild<ArcGauge*>(QStringLiteral("gauges-arc"))) {
        const QString prefix = QStringLiteral("gauges-arc");
        WireGaugeCommon(this, prefix, arc);
        WireSlider(this, prefix + QStringLiteral("-scale-major"), [arc](int value) { arc->SetScaleMajor(value); });
        WireSlider(this, prefix + QStringLiteral("-scale-minor"), [arc](int value) { arc->SetScaleMinor(value); });
        WireSlider(
            this, prefix + QStringLiteral("-start-angle"), [arc](int value) { arc->SetStartAngle(value); },
            [](int value) { return QStringLiteral("%1°").arg(value); });
        WireSlider(
            this, prefix + QStringLiteral("-end-angle"), [arc](int value) { arc->SetEndAngle(value); },
            [](int value) { return QStringLiteral("%1°").arg(value); });
        WireCombo(this, prefix + QStringLiteral("-pointer-style"),
                  [arc](int index) { arc->SetPointerStyle(static_cast<ArcGauge::PointerStyle>(index)); });
        WireCombo(this, prefix + QStringLiteral("-pie-style"),
                  [arc](int index) { arc->SetPieStyle(static_cast<ArcGauge::PieStyle>(index)); });
        const QVector<ColorBinding> colors = {
            bind_color(
                prefix, QStringLiteral("ring"), [arc]() { return arc->RingColor(); },
                [arc](const QColor& color) { arc->SetRingColor(color); }),
            bind_color(
                prefix, QStringLiteral("face"), [arc]() { return arc->FaceColor(); },
                [arc](const QColor& color) { arc->SetFaceColor(color); }),
            bind_color(
                prefix, QStringLiteral("scale"), [arc]() { return arc->ScaleColor(); },
                [arc](const QColor& color) { arc->SetScaleColor(color); }),
            bind_color(
                prefix, QStringLiteral("pointer"), [arc]() { return arc->PointerColor(); },
                [arc](const QColor& color) { arc->SetPointerColor(color); }),
            bind_color(
                prefix, QStringLiteral("text"), [arc]() { return arc->TextColor(); },
                [arc](const QColor& color) { arc->SetTextColor(color); }),
            bind_color(
                prefix, QStringLiteral("band-start"), [arc]() { return arc->BandStartColor(); },
                [arc](const QColor& color) {
                    if (color.isValid()) {
                        arc->SetBandColors(color, arc->BandMidColor(), arc->BandEndColor());
                    }
                }),
            bind_color(
                prefix, QStringLiteral("band-mid"), [arc]() { return arc->BandMidColor(); },
                [arc](const QColor& color) {
                    if (color.isValid()) {
                        arc->SetBandColors(arc->BandStartColor(), color, arc->BandEndColor());
                    }
                }),
            bind_color(
                prefix, QStringLiteral("band-end"), [arc]() { return arc->BandEndColor(); },
                [arc](const QColor& color) {
                    if (color.isValid()) {
                        arc->SetBandColors(arc->BandStartColor(), arc->BandMidColor(), color);
                    }
                }),
        };
        wire_panel_colors(prefix, arc, colors);
    }

    if (auto* ring = findChild<RingGauge*>(QStringLiteral("gauges-ring"))) {
        const QString prefix = QStringLiteral("gauges-ring");
        WireGaugeCommon(this, prefix, ring);
        WireSlider(this, prefix + QStringLiteral("-ring-radius"), [ring](int value) { ring->SetRingRadius(value); });
        WireSlider(this, prefix + QStringLiteral("-ring-width"), [ring](int value) { ring->SetRingWidth(value); });
        WireSlider(this, prefix + QStringLiteral("-value-font-size"),
                   [ring](int value) { ring->SetValueFontSize(value); });
        WireSlider(this, prefix + QStringLiteral("-caption-font-size"),
                   [ring](int value) { ring->SetCaptionFontSize(value); });
        WireText(this, prefix + QStringLiteral("-caption"), [ring](const QString& text) { ring->SetCaption(text); });
        const QVector<ColorBinding> colors = {
            bind_color(
                prefix, QStringLiteral("track"), [ring]() { return ring->TrackColor(); },
                [ring](const QColor& color) { ring->SetTrackColor(color); }),
            bind_color(
                prefix, QStringLiteral("progress-from"), [ring]() { return ring->ProgressFromColor(); },
                [ring](const QColor& color) { ring->SetProgressColors(color, ring->ProgressToColor()); }),
            bind_color(
                prefix, QStringLiteral("progress-to"), [ring]() { return ring->ProgressToColor(); },
                [ring](const QColor& color) { ring->SetProgressColors(ring->ProgressFromColor(), color); }),
            bind_color(
                prefix, QStringLiteral("text"), [ring]() { return ring->TextColor(); },
                [ring](const QColor& color) { ring->SetTextColor(color); }),
            bind_color(
                prefix, QStringLiteral("caption"), [ring]() { return ring->CaptionColor(); },
                [ring](const QColor& color) { ring->SetCaptionColor(color); }),
        };
        wire_panel_colors(prefix, ring, colors);
    }

    if (auto* half = findChild<HalfGauge*>(QStringLiteral("gauges-half"))) {
        const QString prefix = QStringLiteral("gauges-half");
        WireGaugeCommon(this, prefix, half);
        WireSlider(this, prefix + QStringLiteral("-ring-radius"), [half](int value) { half->SetRingRadius(value); });
        WireSlider(this, prefix + QStringLiteral("-ring-width"), [half](int value) { half->SetRingWidth(value); });
        WireSlider(this, prefix + QStringLiteral("-tick-count"), [half](int value) { half->SetTickCount(value); });
        WireSlider(this, prefix + QStringLiteral("-tick-inner-radius"),
                   [half](int value) { half->SetTickInnerRadius(value); });
        WireSlider(this, prefix + QStringLiteral("-tick-outer-radius"),
                   [half](int value) { half->SetTickOuterRadius(value); });
        WireSlider(this, prefix + QStringLiteral("-dot-radius"), [half](int value) { half->SetDotRadius(value); });
        WireSlider(this, prefix + QStringLiteral("-value-font-size"),
                   [half](int value) { half->SetValueFontSize(value); });
        WireSwitch(this, prefix + QStringLiteral("-glow-enabled"),
                   [half](bool enabled) { half->SetGlowEnabled(enabled); });
        const QVector<ColorBinding> colors = {
            bind_color(
                prefix, QStringLiteral("track"), [half]() { return half->TrackColor(); },
                [half](const QColor& color) { half->SetTrackColor(color); }),
            bind_color(
                prefix, QStringLiteral("progress-from"), [half]() { return half->ProgressFromColor(); },
                [half](const QColor& color) { half->SetProgressColors(color, half->ProgressToColor()); }),
            bind_color(
                prefix, QStringLiteral("progress-to"), [half]() { return half->ProgressToColor(); },
                [half](const QColor& color) { half->SetProgressColors(half->ProgressFromColor(), color); }),
            bind_color(
                prefix, QStringLiteral("tick"), [half]() { return half->TickColor(); },
                [half](const QColor& color) { half->SetTickColor(color); }),
            bind_color(
                prefix, QStringLiteral("dot-fill"), [half]() { return half->DotFillColor(); },
                [half](const QColor& color) { half->SetDotFillColor(color); }),
            bind_color(
                prefix, QStringLiteral("dot-outline"), [half]() { return half->DotOutlineColor(); },
                [half](const QColor& color) { half->SetDotOutlineColor(color); }),
            bind_color(
                prefix, QStringLiteral("text"), [half]() { return half->TextColor(); },
                [half](const QColor& color) { half->SetTextColor(color); }),
        };
        wire_panel_colors(prefix, half, colors);
    }

    if (auto* needle = findChild<NeedleGauge*>(QStringLiteral("gauges-needle"))) {
        const QString prefix = QStringLiteral("gauges-needle");
        WireGaugeCommon(this, prefix, needle);
        WireSlider(this, prefix + QStringLiteral("-scale-major"),
                   [needle](int value) { needle->SetScaleMajor(value); });
        WireSlider(this, prefix + QStringLiteral("-scale-minor"),
                   [needle](int value) { needle->SetScaleMinor(value); });
        WireSlider(
            this, prefix + QStringLiteral("-start-angle"), [needle](int value) { needle->SetStartAngle(value); },
            [](int value) { return QStringLiteral("%1°").arg(value); });
        WireSlider(
            this, prefix + QStringLiteral("-sweep-angle"), [needle](int value) { needle->SetSweepAngle(value); },
            [](int value) { return QStringLiteral("%1°").arg(value); });
        WireSlider(this, prefix + QStringLiteral("-warn-from"), [needle](int value) { needle->SetWarnFrom(value); });
        const QVector<ColorBinding> colors = {
            bind_color(
                prefix, QStringLiteral("track"), [needle]() { return needle->TrackColor(); },
                [needle](const QColor& color) { needle->SetTrackColor(color); }),
            bind_color(
                prefix, QStringLiteral("progress-from"), [needle]() { return needle->ProgressFromColor(); },
                [needle](const QColor& color) { needle->SetProgressColors(color, needle->ProgressToColor()); }),
            bind_color(
                prefix, QStringLiteral("progress-to"), [needle]() { return needle->ProgressToColor(); },
                [needle](const QColor& color) { needle->SetProgressColors(needle->ProgressFromColor(), color); }),
            bind_color(
                prefix, QStringLiteral("scale"), [needle]() { return needle->ScaleColor(); },
                [needle](const QColor& color) { needle->SetScaleColor(color); }),
            bind_color(
                prefix, QStringLiteral("warn"), [needle]() { return needle->WarnColor(); },
                [needle](const QColor& color) { needle->SetWarnColor(color); }),
            bind_color(
                prefix, QStringLiteral("needle"), [needle]() { return needle->NeedleColor(); },
                [needle](const QColor& color) { needle->SetNeedleColor(color); }),
            bind_color(
                prefix, QStringLiteral("hub"), [needle]() { return needle->HubColor(); },
                [needle](const QColor& color) { needle->SetHubColor(color); }),
            bind_color(
                prefix, QStringLiteral("text"), [needle]() { return needle->TextColor(); },
                [needle](const QColor& color) { needle->SetTextColor(color); }),
        };
        wire_panel_colors(prefix, needle, colors);
    }

    if (auto* attitude = findChild<AttitudeIndicator*>(QStringLiteral("gauges-attitude"))) {
        const QString prefix = QStringLiteral("gauges-attitude");
        WireSlider(
            this, prefix + QStringLiteral("-pitch"), [attitude](int value) { attitude->SetPitch(value); },
            [](int value) { return QStringLiteral("%1°").arg(value); });
        WireSlider(
            this, prefix + QStringLiteral("-roll"), [attitude](int value) { attitude->SetRoll(value); },
            [](int value) { return QStringLiteral("%1°").arg(value); });
        const QVector<ColorBinding> colors = {
            bind_color(
                prefix, QStringLiteral("sky-top"), [attitude]() { return attitude->SkyTopColor(); },
                [attitude](const QColor& color) { attitude->SetSkyColors(color, attitude->SkyBottomColor()); }),
            bind_color(
                prefix, QStringLiteral("sky-bottom"), [attitude]() { return attitude->SkyBottomColor(); },
                [attitude](const QColor& color) { attitude->SetSkyColors(attitude->SkyTopColor(), color); }),
            bind_color(
                prefix, QStringLiteral("ground-top"), [attitude]() { return attitude->GroundTopColor(); },
                [attitude](const QColor& color) { attitude->SetGroundColors(color, attitude->GroundBottomColor()); }),
            bind_color(
                prefix, QStringLiteral("ground-bottom"), [attitude]() { return attitude->GroundBottomColor(); },
                [attitude](const QColor& color) { attitude->SetGroundColors(attitude->GroundTopColor(), color); }),
            bind_color(
                prefix, QStringLiteral("accent"), [attitude]() { return attitude->AccentColor(); },
                [attitude](const QColor& color) { attitude->SetAccentColor(color); }),
        };
        WireColorButtons(this, prefix + QStringLiteral("-colors-reset"), colors);
    }
}

void GaugesPage::WireProgressInspector() {
    auto bind_color = [](const QString& prefix, const QString& suffix, std::function<QColor()> get,
                         std::function<void(const QColor&)> set) {
        const QString name =
            suffix.isEmpty() ? prefix + QStringLiteral("-color") : prefix + QStringLiteral("-color-") + suffix;
        return ColorBinding{name, std::move(get), std::move(set)};
    };

    if (auto* circle = findChild<CircleProgress*>(QStringLiteral("gauges-progress-circle"))) {
        const QString prefix = QStringLiteral("gauges-circle");
        WireProgressCommon(this, prefix, circle);
        WireSlider(this, prefix + QStringLiteral("-line-width"), [circle](int value) { circle->SetLineWidth(value); });
        const QVector<ColorBinding> colors = {
            bind_color(
                prefix, QString(), [circle]() { return circle->Color(); },
                [circle](const QColor& color) { circle->SetColor(color); }),
            bind_color(
                prefix, QStringLiteral("background"), [circle]() { return circle->BackgroundColor(); },
                [circle](const QColor& color) { circle->SetBackgroundColor(color); }),
            bind_color(
                prefix, QStringLiteral("text"), [circle]() { return circle->TextColor(); },
                [circle](const QColor& color) { circle->SetTextColor(color); }),
        };
        WireColorButtons(this, prefix + QStringLiteral("-colors-reset"), colors);
    }

    if (auto* dot = findChild<DotCircleProgress*>(QStringLiteral("gauges-progress-dot"))) {
        const QString prefix = QStringLiteral("gauges-dot");
        WireProgressCommon(this, prefix, dot);
        WireSlider(this, prefix + QStringLiteral("-dot-radius"), [dot](int value) { dot->SetDotRadius(value); });
        WireSlider(this, prefix + QStringLiteral("-tail-count"), [dot](int value) { dot->SetTailCount(value); });
        const QVector<ColorBinding> colors = {
            bind_color(
                prefix, QString(), [dot]() { return dot->Color(); },
                [dot](const QColor& color) { dot->SetColor(color); }),
            bind_color(
                prefix, QStringLiteral("track"), [dot]() { return dot->TrackColor(); },
                [dot](const QColor& color) { dot->SetTrackColor(color); }),
        };
        WireColorButtons(this, prefix + QStringLiteral("-colors-reset"), colors);
    }

    if (auto* hourglass = findChild<HourglassProgress*>(QStringLiteral("gauges-progress-hourglass"))) {
        const QString prefix = QStringLiteral("gauges-hourglass");
        WireProgressCommon(this, prefix, hourglass);
        WireSlider(this, prefix + QStringLiteral("-frame-width"),
                   [hourglass](int value) { hourglass->SetFrameWidth(value); });
        const QVector<ColorBinding> colors = {
            bind_color(
                prefix, QStringLiteral("frame"), [hourglass]() { return hourglass->FrameColor(); },
                [hourglass](const QColor& color) { hourglass->SetFrameColor(color); }),
            bind_color(
                prefix, QStringLiteral("sand"), [hourglass]() { return hourglass->SandColor(); },
                [hourglass](const QColor& color) { hourglass->SetSandColor(color); }),
        };
        WireColorButtons(this, prefix + QStringLiteral("-colors-reset"), colors);
    }

    if (auto* water = findChild<WaterProgress*>(QStringLiteral("gauges-progress-water"))) {
        const QString prefix = QStringLiteral("gauges-water");
        WireProgressCommon(this, prefix, water);
        WireSlider(this, prefix + QStringLiteral("-border-width"),
                   [water](int value) { water->SetBorderWidth(value); });
        WireSlider(this, prefix + QStringLiteral("-wave-height"), [water](int value) { water->SetWaveHeight(value); });
        const QVector<ColorBinding> colors = {
            bind_color(
                prefix, QStringLiteral("water"), [water]() { return water->WaterColor(); },
                [water](const QColor& color) { water->SetWaterColor(color); }),
            bind_color(
                prefix, QStringLiteral("border"), [water]() { return water->BorderColor(); },
                [water](const QColor& color) { water->SetBorderColor(color); }),
        };
        WireColorButtons(this, prefix + QStringLiteral("-colors-reset"), colors);
    }

    if (auto* win10 = findChild<Win10Progress*>(QStringLiteral("gauges-progress-win10"))) {
        const QString prefix = QStringLiteral("gauges-win10");
        WireProgressCommon(this, prefix, win10);
        WireSlider(this, prefix + QStringLiteral("-line-width"), [win10](int value) { win10->SetLineWidth(value); });
        WireSlider(this, prefix + QStringLiteral("-tail-count"), [win10](int value) { win10->SetTailCount(value); });
        const QVector<ColorBinding> colors = {
            bind_color(
                prefix, QString(), [win10]() { return win10->Color(); },
                [win10](const QColor& color) { win10->SetColor(color); }),
        };
        WireColorButtons(this, prefix + QStringLiteral("-colors-reset"), colors);
    }
}

void GaugesPage::OnBusyToggled(bool busy) {
    const QList<ProgressBase*> progresses = findChildren<ProgressBase*>();
    for (ProgressBase* progress : progresses) {
        if (busy) {
            progress->setProperty("savedValue", progress->Value());
            progress->SetRange(0, 0);
        } else {
            progress->SetRange(0, kProgressValue);
            progress->SetValue(progress->property("savedValue").toInt());
        }
    }
}
