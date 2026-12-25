#include "pages/controls/controls_page.h"

#include "pages/common/catalog_button.h"
#include "theme/design_tokens.h"
#include "theme/theme_style.h"
#include "widgets/banner.h"
#include "widgets/md3_badge.h"
#include "widgets/calendar_picker.h"
#include "widgets/chart_widget.h"
#include "widgets/date_picker.h"
#include "widgets/md3_button.h"
#include "widgets/md3_checkbox.h"
#include "widgets/md3_color_dialog.h"
#include "widgets/md3_combobox.h"
#include "widgets/md3_icon_button.h"
#include "widgets/md3_line_edit.h"
#include "widgets/md3_radio_button.h"
#include "widgets/md3_segmented_button.h"
#include "widgets/md3_slider.h"
#include "widgets/md3_switch.h"
#include "widgets/progress_bar.h"
#include "widgets/realtime_plot_widget.h"
#include "widgets/ring_gauge.h"
#include "widgets/smooth_scroll_delegate.h"
#include "widgets/time_picker.h"
#include "widgets/toast.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QDate>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStyle>
#include <QTime>
#include <QTimer>
#include <QVBoxLayout>
#include <QtMath>
#include <memory>

namespace {

constexpr int kCatalogWidth = 260;
constexpr int kInspectorWidth = 304;

const char* const kChartLineJson = R"JSON({
  "title": {"text": "月度趋势"},
  "xAxis": {"data": ["1月", "2月", "3月", "4月", "5月", "6月", "7月"]},
  "series": [
    {"name": "访问量", "type": "line", "areaStyle": {}, "data": [120, 200, 150, 280, 320, 260, 410]},
    {"name": "转化量", "type": "line", "data": [60, 90, 80, 140, 160, 150, 210]}
  ]
})JSON";

const char* const kChartBarJson = R"JSON({
  "xAxis": {"data": ["A", "B", "C"]},
  "series": [{"name": "数量", "type": "bar", "data": [12, 30, 18]}]
})JSON";

const char* const kChartPieJson = R"JSON({
  "series": [{"name": "占比", "type": "pie", "data": [{"name": "甲", "value": 40}, {"name": "乙", "value": 60}]}]
})JSON";

QString PctText(int value, const QString& unit) {
    return QStringLiteral("%1%2").arg(value).arg(unit);
}


class ColorSwatchWidget : public QWidget {
public:
    explicit ColorSwatchWidget(QWidget* parent = nullptr) : QWidget(parent) { setFixedSize(72, 48); }

    void SetColor(const QColor& color) {
        color_ = color;
        update();
    }
    QColor Color() const { return color_; }

protected:
    void paintEvent(QPaintEvent* event) override {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const theme_style::Md3Palette& md3 = theme_style::CurrentThemePalette().md3;
        painter.setPen(QPen(md3.outline_variant, 1.0));
        painter.setBrush(color_);
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 10.0, 10.0);
    }

private:
    QColor color_;
};

}  // namespace

ControlsPage::ControlsPage(QWidget* parent) : QWidget(parent) {
    InitUi();
    InitSignals();
}

void ControlsPage::InitUi() {
    setObjectName(QStringLiteral("controls-page"));
    setAttribute(Qt::WA_StyledBackground, true);
    setMinimumHeight(640);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 16, 20, 18);
    root->setSpacing(12);

    auto* header = new QHBoxLayout();
    header->setContentsMargins(0, 0, 0, 0);
    header->setSpacing(12);
    auto* title = new QLabel(QStringLiteral("控件库"), this);
    title->setObjectName(QStringLiteral("controls-title"));
    header->addWidget(title);
    auto* desc = new QLabel(
        QStringLiteral("集中演示 src/widgets 中有演示价值的控件：左侧选择控件，中间交互预览，右侧实时修改属性。"
                       "原「Fluent 控件」与「控件工具箱」合并到这里。"),
        this);
    desc->setObjectName(QStringLiteral("controls-desc"));
    desc->setWordWrap(true);
    header->addWidget(desc, 1);
    auto* hint = new QLabel(QStringLiteral("属性仅作用于演示实例"), this);
    hint->setObjectName(QStringLiteral("controls-hint"));
    header->addWidget(hint, 0, Qt::AlignTop);
    root->addLayout(header);

    auto* workspace = new QHBoxLayout();
    workspace->setContentsMargins(0, 0, 0, 0);
    workspace->setSpacing(12);

    auto* catalog_panel = new QFrame(this);
    catalog_panel->setObjectName(QStringLiteral("controls-catalog-panel"));
    catalog_panel->setFixedWidth(kCatalogWidth);
    auto* catalog_panel_layout = new QVBoxLayout(catalog_panel);
    catalog_panel_layout->setContentsMargins(10, 10, 10, 10);
    catalog_panel_layout->setSpacing(8);
    auto* search = new Md3LineEdit(catalog_panel);
    search->setObjectName(QStringLiteral("controls-search"));
    search->setPlaceholderText(QStringLiteral("搜索控件名称或类名"));
    search->setClearButtonEnabled(true);
    catalog_panel_layout->addWidget(search);
    auto* catalog_scroll = new QScrollArea(catalog_panel);
    catalog_scroll->setObjectName(QStringLiteral("controls-catalog-scroll"));
    catalog_scroll->setWidgetResizable(true);
    catalog_scroll->setFrameShape(QFrame::NoFrame);
    catalog_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto* catalog_content = new QWidget(catalog_scroll);
    catalog_content->setObjectName(QStringLiteral("controls-catalog-content"));
    catalog_content_layout_ = new QVBoxLayout(catalog_content);
    catalog_content_layout_->setContentsMargins(0, 0, 0, 8);
    catalog_content_layout_->setSpacing(2);
    catalog_scroll->setWidget(catalog_content);
    catalog_panel_layout->addWidget(catalog_scroll, 1);
    workspace->addWidget(catalog_panel);

    auto* stage = new QFrame(this);
    stage->setObjectName(QStringLiteral("controls-stage-panel"));
    auto* stage_layout = new QVBoxLayout(stage);
    stage_layout->setContentsMargins(0, 0, 0, 0);
    stage_layout->setSpacing(0);
    auto* stage_head = new QWidget(stage);
    stage_head->setObjectName(QStringLiteral("controls-stage-head"));
    auto* stage_head_layout = new QVBoxLayout(stage_head);
    stage_head_layout->setContentsMargins(16, 12, 16, 10);
    stage_head_layout->setSpacing(4);
    auto* name_row = new QHBoxLayout();
    name_row->setContentsMargins(0, 0, 0, 0);
    name_row->setSpacing(8);
    stage_name_ = new QLabel(stage_head);
    stage_name_->setObjectName(QStringLiteral("controls-stage-name"));
    stage_badge_ = new QLabel(stage_head);
    stage_badge_->setObjectName(QStringLiteral("controls-stage-badge"));
    stage_path_ = new QLabel(stage_head);
    stage_path_->setObjectName(QStringLiteral("controls-stage-path"));
    name_row->addWidget(stage_name_);
    name_row->addWidget(stage_badge_);
    name_row->addWidget(stage_path_);
    name_row->addStretch(1);
    stage_head_layout->addLayout(name_row);
    stage_desc_ = new QLabel(stage_head);
    stage_desc_->setObjectName(QStringLiteral("controls-stage-desc"));
    stage_desc_->setWordWrap(true);
    stage_head_layout->addWidget(stage_desc_);
    stage_layout->addWidget(stage_head);

    auto* stage_body = new QWidget(stage);
    stage_body->setObjectName(QStringLiteral("controls-stage-body"));
    auto* stage_body_layout = new QVBoxLayout(stage_body);
    stage_body_layout->setContentsMargins(14, 14, 14, 14);
    stage_body_layout->setSpacing(0);
    preview_stack_ = new QStackedWidget(stage_body);
    preview_stack_->setObjectName(QStringLiteral("controls-preview-stack"));
    stage_body_layout->addWidget(preview_stack_);
    stage_layout->addWidget(stage_body, 1);
    workspace->addWidget(stage, 1);

    auto* inspector_panel = new QFrame(this);
    inspector_panel->setObjectName(QStringLiteral("controls-inspector-panel"));
    inspector_panel->setFixedWidth(kInspectorWidth);
    auto* inspector_panel_layout = new QVBoxLayout(inspector_panel);
    inspector_panel_layout->setContentsMargins(0, 0, 0, 0);
    inspector_panel_layout->setSpacing(0);
    auto* inspector_head = new QWidget(inspector_panel);
    inspector_head->setObjectName(QStringLiteral("controls-inspector-head"));
    auto* inspector_head_layout = new QHBoxLayout(inspector_head);
    inspector_head_layout->setContentsMargins(14, 12, 12, 10);
    inspector_head_layout->setSpacing(8);
    auto* inspector_titles = new QVBoxLayout();
    inspector_titles->setContentsMargins(0, 0, 0, 0);
    inspector_titles->setSpacing(0);
    inspector_title_ = new QLabel(QStringLiteral("属性"), inspector_head);
    inspector_title_->setObjectName(QStringLiteral("controls-inspector-title"));
    auto* inspector_sub = new QLabel(QStringLiteral("实时应用到预览"), inspector_head);
    inspector_sub->setObjectName(QStringLiteral("controls-inspector-sub"));
    inspector_titles->addWidget(inspector_title_);
    inspector_titles->addWidget(inspector_sub);
    inspector_head_layout->addLayout(inspector_titles, 1);
    auto* reset = new Md3Button(QStringLiteral("恢复默认"), inspector_head);
    reset->setObjectName(QStringLiteral("controls-reset-properties"));
    reset->SetVariant(Md3Button::Variant::Text);
    reset->setFixedHeight(30);
    reset->setMinimumWidth(88);
    reset->SetCornerRadius(15);
    inspector_head_layout->addWidget(reset);
    inspector_panel_layout->addWidget(inspector_head);

    inspector_scroll_ = new QScrollArea(inspector_panel);
    inspector_scroll_->setObjectName(QStringLiteral("controls-inspector-scroll"));
    inspector_scroll_->setWidgetResizable(true);
    inspector_scroll_->setFrameShape(QFrame::NoFrame);
    inspector_scroll_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    inspector_content_ = new QWidget(inspector_scroll_);
    inspector_content_->setObjectName(QStringLiteral("controls-inspector-content"));
    inspector_layout_ = new QVBoxLayout(inspector_content_);
    inspector_layout_->setContentsMargins(14, 10, 14, 16);
    inspector_layout_->setSpacing(10);
    inspector_scroll_->setWidget(inspector_content_);
    inspector_panel_layout->addWidget(inspector_scroll_, 1);
    workspace->addWidget(inspector_panel);

    root->addLayout(workspace, 1);

    BuildEntries();
    BuildCatalog();
    UpdateDateTimeLabel();
    ShowEntry(0);
}

void ControlsPage::InitSignals() {
    if (auto* search = findChild<Md3LineEdit*>(QStringLiteral("controls-search"))) {
        connect(search, &QLineEdit::textChanged, this, [this](const QString& text) { FilterCatalog(text); });
    }
    if (auto* reset = findChild<Md3Button*>(QStringLiteral("controls-reset-properties"))) {
        connect(reset, &QAbstractButton::clicked, this, [this]() { ResetInspector(); });
    }
    realtime_timer_ = new QTimer(this);
    realtime_timer_->setInterval(60);
    connect(realtime_timer_, &QTimer::timeout, this, &ControlsPage::OnRealtimeTick);
}

void ControlsPage::BuildEntries() {
    BuildMd3InputEntries();
    BuildProgressEntries();
    BuildDateTimeEntries();
    BuildDataEntries();
    BuildFeedbackEntries();
    BuildScrollEntry();
    BuildGaugeEntry();
}

QWidget* ControlsPage::CreatePreviewPage(const QString& id, QVBoxLayout** content_layout) {
    auto* page = new QWidget;
    page->setObjectName(QStringLiteral("controls-preview-") + id);
    page->setProperty("controlsPreview", true);
    page->setAttribute(Qt::WA_StyledBackground, true);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 28, 28, 28);
    layout->setSpacing(14);
    layout->setAlignment(Qt::AlignCenter);
    preview_stack_->addWidget(page);
    if (content_layout != nullptr) {
        *content_layout = layout;
    }
    return page;
}

void ControlsPage::AddEntry(const QString& id, const QString& name, const QString& badge, const QString& group,
                            const QString& path, const QString& description, QWidget* page,
                            QVector<PropertyDef> props, std::function<void()> reset) {
    ControlEntry entry;
    entry.id = id;
    entry.name = name;
    entry.badge = badge;
    entry.group = group;
    entry.path = path;
    entry.description = description;
    entry.page = page;
    entry.props = std::move(props);
    entry.reset = std::move(reset);
    entries_.append(entry);
}

ControlsPage::PropertyDef ControlsPage::BoolProp(const QString& key, const QString& label, std::function<bool()> get,
                                                std::function<void(bool)> set, bool default_value,
                                                const QString& section) {
    PropertyDef p;
    p.key = key;
    p.label = label;
    p.section = section;
    p.type = PropertyDef::Type::Bool;
    p.get = [get]() { return QVariant(get()); };
    p.set = [set](const QVariant& value) { set(value.toBool()); };
    p.default_value = default_value;
    return p;
}

ControlsPage::PropertyDef ControlsPage::TextProp(const QString& key, const QString& label, std::function<QString()> get,
                                                std::function<void(const QString&)> set, const QString& default_value,
                                                const QString& section) {
    PropertyDef p;
    p.key = key;
    p.label = label;
    p.section = section;
    p.type = PropertyDef::Type::Text;
    p.get = [get]() { return QVariant(get()); };
    p.set = [set](const QVariant& value) { set(value.toString()); };
    p.default_value = default_value;
    return p;
}

ControlsPage::PropertyDef ControlsPage::ChoiceProp(const QString& key, const QString& label, const QStringList& choices,
                                                  std::function<int()> get, std::function<void(int)> set,
                                                  int default_value, const QString& section) {
    PropertyDef p;
    p.key = key;
    p.label = label;
    p.section = section;
    p.type = PropertyDef::Type::Choice;
    p.get = [get]() { return QVariant(get()); };
    p.set = [set](const QVariant& value) { set(value.toInt()); };
    p.choices = choices;
    p.default_value = default_value;
    return p;
}

ControlsPage::PropertyDef ControlsPage::IntProp(const QString& key, const QString& label, int minimum, int maximum,
                                                int step, const QString& unit, std::function<int()> get,
                                                std::function<void(int)> set, int default_value,
                                                const QString& section) {
    PropertyDef p;
    p.key = key;
    p.label = label;
    p.section = section;
    p.type = PropertyDef::Type::Int;
    p.get = [get]() { return QVariant(get()); };
    p.set = [set](const QVariant& value) { set(value.toInt()); };
    p.min = minimum;
    p.max = maximum;
    p.step = step;
    p.unit = unit;
    p.default_value = default_value;
    return p;
}

ControlsPage::PropertyDef ControlsPage::RangeProp(const QString& key, const QString& label, int minimum, int maximum,
                                                  int step, const QString& unit, std::function<int()> get,
                                                  std::function<void(int)> set, int default_value,
                                                  const QString& section) {
    PropertyDef p = IntProp(key, label, minimum, maximum, step, unit, std::move(get), std::move(set), default_value,
                            section);
    p.type = PropertyDef::Type::Range;
    return p;
}

void ControlsPage::BuildMd3InputEntries() {
    const QString group = QStringLiteral("输入与选择");
    const QString badge = QStringLiteral("MD3");

    // Md3Button
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("md3-button"), &layout);
        auto* button = new Md3Button(QStringLiteral("主要操作"), page);
        button->setObjectName(QStringLiteral("controls-md3-button-preview"));
        button->SetVariant(Md3Button::Variant::Filled);
        button->SetCornerRadius(20);
        auto* count = new QLabel(QStringLiteral("点击次数：0"), page);
        count->setObjectName(QStringLiteral("controls-md3-button-count"));
        count->setAlignment(Qt::AlignCenter);
        layout->addWidget(button, 0, Qt::AlignHCenter);
        layout->addWidget(count);
        auto clicks = std::make_shared<int>(0);
        connect(button, &QAbstractButton::clicked, this, [clicks, count]() {
            ++(*clicks);
            count->setText(QStringLiteral("点击次数：%1").arg(*clicks));
        });
        QVector<PropertyDef> props;
        props << TextProp(QStringLiteral("text"), QStringLiteral("按钮文字"), [button]() { return button->text(); },
                          [button](const QString& text) { button->setText(text); }, QStringLiteral("主要操作"),
                          QStringLiteral("内容"))
              << ChoiceProp(QStringLiteral("variant"), QStringLiteral("变体"),
                            {QStringLiteral("Filled"), QStringLiteral("FilledTonal"), QStringLiteral("Elevated"),
                             QStringLiteral("Outlined"), QStringLiteral("Text")},
                            [button]() { return static_cast<int>(button->GetVariant()); },
                            [button](int index) { button->SetVariant(static_cast<Md3Button::Variant>(index)); }, 0,
                            QStringLiteral("外观"))
              << RangeProp(QStringLiteral("radius"), QStringLiteral("圆角"), 0, 28, 1, QStringLiteral("px"),
                           [button]() { return qRound(button->GetCornerRadius()); },
                           [button](int radius) { button->SetCornerRadius(radius); }, 20, QStringLiteral("外观"))
              << BoolProp(QStringLiteral("disabled"), QStringLiteral("禁用"), [button]() { return !button->isEnabled(); },
                          [button](bool disabled) { button->setEnabled(!disabled); }, false, QStringLiteral("状态"));
        AddEntry(QStringLiteral("md3-button"), QStringLiteral("Md3Button"), badge, group,
                 QStringLiteral("widgets/md3_button.*"),
                 QStringLiteral("五种 Material 3 按钮变体；状态层、圆角与按压缩放都在控件内部完成。"), page, props,
                 [clicks, count]() {
                     *clicks = 0;
                     count->setText(QStringLiteral("点击次数：0"));
                 });
    }

    // Md3IconButton
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("md3-icon-button"), &layout);
        auto* row = new QWidget(page);
        auto* row_layout = new QHBoxLayout(row);
        row_layout->setContentsMargins(0, 0, 0, 0);
        row_layout->setSpacing(14);
        QVector<Md3IconButton*> buttons;
        const QStringList icons = {QStringLiteral(":/resources/icons/svg/search.svg"),
                                   QStringLiteral(":/resources/icons/svg/expand.svg"),
                                   QStringLiteral(":/resources/icons/svg/close.svg")};
        for (int i = 0; i < icons.size(); ++i) {
            auto* icon_button = new Md3IconButton(QIcon(icons.at(i)), row);
            icon_button->setObjectName(QStringLiteral("controls-md3-icon-button-%1").arg(i));
            icon_button->setFixedSize(40, 40);
            icon_button->setIconSize(QSize(20, 20));
            row_layout->addWidget(icon_button);
            buttons.append(icon_button);
        }
        layout->addWidget(row, 0, Qt::AlignHCenter);
        QVector<PropertyDef> props;
        props << ChoiceProp(QStringLiteral("variant"), QStringLiteral("变体"),
                            {QStringLiteral("Standard"), QStringLiteral("Filled"), QStringLiteral("FilledTonal"),
                             QStringLiteral("Outlined")},
                            [buttons]() { return static_cast<int>(buttons.first()->GetVariant()); },
                            [buttons](int index) {
                                for (Md3IconButton* button : buttons) {
                                    button->SetVariant(static_cast<Md3IconButton::Variant>(index));
                                }
                            },
                            0, QStringLiteral("外观"))
              << RangeProp(QStringLiteral("size"), QStringLiteral("尺寸"), 28, 56, 2, QStringLiteral("px"),
                           [buttons]() { return buttons.first()->width(); },
                           [buttons](int size) {
                               for (Md3IconButton* button : buttons) {
                                   button->setFixedSize(size, size);
                                   const int icon_size = qBound(14, size * 5 / 10, 26);
                                   button->setIconSize(QSize(icon_size, icon_size));
                               }
                           },
                           40, QStringLiteral("外观"))
              << BoolProp(QStringLiteral("disabled"), QStringLiteral("禁用"),
                          [buttons]() { return !buttons.first()->isEnabled(); },
                          [buttons](bool disabled) {
                              for (Md3IconButton* button : buttons) {
                                  button->setEnabled(!disabled);
                              }
                          },
                          false, QStringLiteral("状态"));
        AddEntry(QStringLiteral("md3-icon-button"), QStringLiteral("Md3IconButton"), badge, group,
                 QStringLiteral("widgets/md3_icon_button.*"),
                 QStringLiteral("四种图标按钮变体，图标在绘制时按当前主题内容色重新染色。"), page, props);
    }

    // Md3CheckBox
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("md3-checkbox"), &layout);
        auto* check = new Md3CheckBox(QStringLiteral("启用自动保存"), page);
        check->setObjectName(QStringLiteral("controls-md3-checkbox-preview"));
        check->setChecked(true);
        layout->addWidget(check, 0, Qt::AlignHCenter);
        connect(check, &QCheckBox::toggled, this, [this](bool) { RefreshInspector(); });
        QVector<PropertyDef> props;
        props << TextProp(QStringLiteral("text"), QStringLiteral("标签"), [check]() { return check->text(); },
                          [check](const QString& text) { check->setText(text); }, QStringLiteral("启用自动保存"))
              << BoolProp(QStringLiteral("checked"), QStringLiteral("选中"), [check]() { return check->isChecked(); },
                          [check](bool checked) { check->setChecked(checked); }, true)
              << BoolProp(QStringLiteral("disabled"), QStringLiteral("禁用"), [check]() { return !check->isEnabled(); },
                          [check](bool disabled) { check->setEnabled(!disabled); }, false);
        AddEntry(QStringLiteral("md3-checkbox"), QStringLiteral("Md3CheckBox"), badge, group,
                 QStringLiteral("widgets/md3_checkbox.*"),
                 QStringLiteral("18px 圆角方框加 2px 描边，支持半选态与圆形状态层。"), page, props);
    }

    // Md3RadioButton
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("md3-radio"), &layout);
        auto* row = new QWidget(page);
        auto* row_layout = new QHBoxLayout(row);
        row_layout->setContentsMargins(0, 0, 0, 0);
        row_layout->setSpacing(16);
        QVector<Md3RadioButton*> radios;
        const QStringList labels = {QStringLiteral("选项 A"), QStringLiteral("选项 B"), QStringLiteral("选项 C")};
        for (int i = 0; i < labels.size(); ++i) {
            auto* radio = new Md3RadioButton(labels.at(i), row);
            radio->setObjectName(QStringLiteral("controls-md3-radio-%1").arg(i));
            row_layout->addWidget(radio);
            radios.append(radio);
            connect(radio, &QRadioButton::toggled, this, [this](bool) { RefreshInspector(); });
        }
        radios.first()->setChecked(true);
        layout->addWidget(row, 0, Qt::AlignHCenter);
        QVector<PropertyDef> props;
        props << ChoiceProp(QStringLiteral("selected"), QStringLiteral("选中项"), labels,
                            [radios]() {
                                for (int i = 0; i < radios.size(); ++i) {
                                    if (radios.at(i)->isChecked()) {
                                        return i;
                                    }
                                }
                                return -1;
                            },
                            [radios](int index) {
                                if (index >= 0 && index < radios.size()) {
                                    radios.at(index)->setChecked(true);
                                }
                            },
                            0)
              << BoolProp(QStringLiteral("disabled"), QStringLiteral("禁用"),
                          [radios]() { return !radios.first()->isEnabled(); },
                          [radios](bool disabled) {
                              for (Md3RadioButton* radio : radios) {
                                  radio->setEnabled(!disabled);
                              }
                          },
                          false);
        AddEntry(QStringLiteral("md3-radio"), QStringLiteral("Md3RadioButton"), badge, group,
                 QStringLiteral("widgets/md3_radio_button.*"),
                 QStringLiteral("20px 圆环加 2px 描边，选中后显示 primary 内点。"), page, props);
    }

    // Md3Switch
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("md3-switch"), &layout);
        auto* row = new QWidget(page);
        auto* row_layout = new QHBoxLayout(row);
        row_layout->setContentsMargins(0, 0, 0, 0);
        row_layout->setSpacing(14);
        auto* label = new QLabel(QStringLiteral("启用示例功能"), row);
        label->setObjectName(QStringLiteral("controls-md3-switch-label"));
        auto* toggle = new Md3Switch(row);
        toggle->setObjectName(QStringLiteral("controls-md3-switch-preview"));
        toggle->setChecked(true);
        row_layout->addWidget(label);
        row_layout->addWidget(toggle);
        layout->addWidget(row, 0, Qt::AlignHCenter);
        connect(toggle, &QAbstractButton::toggled, this, [this](bool) { RefreshInspector(); });
        QVector<PropertyDef> props;
        props << TextProp(QStringLiteral("label"), QStringLiteral("标签"), [label]() { return label->text(); },
                          [label](const QString& text) { label->setText(text); }, QStringLiteral("启用示例功能"))
              << BoolProp(QStringLiteral("checked"), QStringLiteral("开启"), [toggle]() { return toggle->isChecked(); },
                          [toggle](bool checked) { toggle->setChecked(checked); }, true)
              << BoolProp(QStringLiteral("disabled"), QStringLiteral("禁用"),
                          [toggle]() { return !toggle->isEnabled(); },
                          [toggle](bool disabled) { toggle->setEnabled(!disabled); }, false);
        AddEntry(QStringLiteral("md3-switch"), QStringLiteral("Md3Switch"), badge, group,
                 QStringLiteral("widgets/md3_switch.*"),
                 QStringLiteral("52×32 轨道与 16/24px 随状态变化的手柄；状态层跟随手柄移动。"), page, props);
    }

    // Md3Slider
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("md3-slider"), &layout);
        auto* slider = new Md3Slider(Qt::Horizontal, page);
        slider->setObjectName(QStringLiteral("controls-md3-slider-preview"));
        slider->setMinimumWidth(320);
        slider->setRange(0, 100);
        slider->setValue(68);
        auto* value = new QLabel(QStringLiteral("当前值：68"), page);
        value->setObjectName(QStringLiteral("controls-md3-slider-value"));
        value->setAlignment(Qt::AlignCenter);
        layout->addWidget(slider, 0, Qt::AlignHCenter);
        layout->addWidget(value);
        connect(slider, &QSlider::valueChanged, this, [this, value](int v) {
            value->setText(QStringLiteral("当前值：%1").arg(v));
            RefreshInspector();
        });
        QVector<PropertyDef> props;
        props << RangeProp(QStringLiteral("value"), QStringLiteral("数值"), 0, 100, 1, QString(),
                           [slider]() { return slider->value(); }, [slider](int v) { slider->setValue(v); }, 68)
              << BoolProp(QStringLiteral("disabled"), QStringLiteral("禁用"),
                          [slider]() { return !slider->isEnabled(); },
                          [slider](bool disabled) { slider->setEnabled(!disabled); }, false);
        AddEntry(QStringLiteral("md3-slider"), QStringLiteral("Md3Slider"), badge, group,
                 QStringLiteral("widgets/md3_slider.*"),
                 QStringLiteral("16px 圆角轨道加 20px primary 手柄，活动段与轨道分别使用主题令牌。"), page, props);
    }

    // Md3LineEdit
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("md3-line-edit"), &layout);
        auto* edit = new Md3LineEdit(page);
        edit->setObjectName(QStringLiteral("controls-md3-line-edit-preview"));
        edit->setMinimumWidth(320);
        edit->setText(QStringLiteral("qsdk_gallery"));
        edit->setPlaceholderText(QStringLiteral("请输入名称"));
        layout->addWidget(edit, 0, Qt::AlignHCenter);
        connect(edit, &QLineEdit::textEdited, this, [this](const QString&) { RefreshInspector(); });
        QVector<PropertyDef> props;
        props << TextProp(QStringLiteral("text"), QStringLiteral("文本"), [edit]() { return edit->text(); },
                          [edit](const QString& text) { edit->setText(text); }, QStringLiteral("qsdk_gallery"))
              << TextProp(QStringLiteral("placeholder"), QStringLiteral("占位文字"),
                          [edit]() { return edit->placeholderText(); },
                          [edit](const QString& text) { edit->setPlaceholderText(text); },
                          QStringLiteral("请输入名称"))
              << BoolProp(QStringLiteral("error"), QStringLiteral("错误态"),
                          [edit]() { return edit->property("error").toBool(); },
                          [edit](bool error) {
                              edit->setProperty("error", error);
                              edit->update();
                          },
                          false)
              << BoolProp(QStringLiteral("disabled"), QStringLiteral("禁用"), [edit]() { return !edit->isEnabled(); },
                          [edit](bool disabled) { edit->setEnabled(!disabled); }, false);
        AddEntry(QStringLiteral("md3-line-edit"), QStringLiteral("Md3LineEdit"), badge, group,
                 QStringLiteral("widgets/md3_line_edit.*"),
                 QStringLiteral("Outlined 单行文本字段：1px outline，聚焦 2px primary，支持 error 动态属性。"), page,
                 props);
    }

    // Md3ComboBox
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("md3-combo"), &layout);
        auto* combo = new Md3ComboBox(page);
        combo->setObjectName(QStringLiteral("controls-md3-combo-preview"));
        combo->setFixedWidth(250);
        combo->addItems({QStringLiteral("浅色"), QStringLiteral("深色"), QStringLiteral("跟随系统")});
        combo->setCurrentIndex(1);
        layout->addWidget(combo, 0, Qt::AlignHCenter);
        connect(combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { RefreshInspector(); });
        QVector<PropertyDef> props;
        props << ChoiceProp(QStringLiteral("selected"), QStringLiteral("当前项"),
                            {QStringLiteral("浅色"), QStringLiteral("深色"), QStringLiteral("跟随系统")},
                            [combo]() { return combo->currentIndex(); },
                            [combo](int index) { combo->setCurrentIndex(index); }, 1)
              << BoolProp(QStringLiteral("disabled"), QStringLiteral("禁用"),
                          [combo]() { return !combo->isEnabled(); },
                          [combo](bool disabled) { combo->setEnabled(!disabled); }, false);
        AddEntry(QStringLiteral("md3-combo"), QStringLiteral("Md3ComboBox"), badge, group,
                 QStringLiteral("widgets/md3_combobox.*"),
                 QStringLiteral("Outlined 字段加自绘下拉菜单；尾部箭头旋转，菜单项使用 Md3MenuItemDelegate 绘制。"), page,
                 props);
    }

    // Md3SegmentedButton
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("md3-segmented"), &layout);
        auto* segmented = new Md3SegmentedButton(
            QStringList{QStringLiteral("顶部"), QStringLiteral("左侧"), QStringLiteral("右侧")},
            QStringList{QStringLiteral(":/icons/layout-top.svg"), QStringLiteral(":/icons/layout-left.svg"),
                        QStringLiteral(":/icons/layout-right.svg")},
            page);
        segmented->setObjectName(QStringLiteral("controls-md3-segmented-preview"));
        segmented->SetCurrentIndex(0, false);
        layout->addWidget(segmented, 0, Qt::AlignHCenter);
        connect(segmented, &Md3SegmentedButton::CurrentIndexChanged, this, [this](int) { RefreshInspector(); });
        QVector<PropertyDef> props;
        props << ChoiceProp(QStringLiteral("selected"), QStringLiteral("选中段"),
                            {QStringLiteral("顶部"), QStringLiteral("左侧"), QStringLiteral("右侧")},
                            [segmented]() { return segmented->CurrentIndex(); },
                            [segmented](int index) { segmented->SetCurrentIndex(index); }, 0)
              << ChoiceProp(
                     QStringLiteral("size"), QStringLiteral("尺寸"),
                     {QStringLiteral("正常（40px）"), QStringLiteral("紧凑（标题栏）")},
                     [segmented]() { return segmented->IsCompact() ? 1 : 0; },
                     [segmented](int index) {
                         segmented->SetSize(index == 1 ? Md3SegmentedButton::Size::Compact
                                                       : Md3SegmentedButton::Size::Normal);
                     },
                     0)
              << ChoiceProp(QStringLiteral("content"), QStringLiteral("内容"),
                            {QStringLiteral("图标和文字"), QStringLiteral("仅文字"), QStringLiteral("仅图标")},
                            [segmented]() { return segmented->ContentModeIndex(); },
                            [segmented](int index) { segmented->SetContentModeIndex(index); }, 0)
              << BoolProp(QStringLiteral("disabled"), QStringLiteral("禁用"),
                          [segmented]() { return !segmented->isEnabled(); },
                          [segmented](bool disabled) { segmented->setEnabled(!disabled); }, false);
        AddEntry(QStringLiteral("md3-segmented"), QStringLiteral("Md3SegmentedButton"), badge, group,
                 QStringLiteral("widgets/md3_segmented_button.*"),
                 QStringLiteral("透明容器加 outline 描边，选中段使用 secondary-container；支持正常 40px 轨道与紧凑尺寸，"
                                "内容可在图标和文字 / 仅文字 / 仅图标间切换。"),
                 page, props);
    }

    // Md3ColorDialog
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("md3-color-dialog"), &layout);
        auto* row = new QWidget(page);
        auto* row_layout = new QHBoxLayout(row);
        row_layout->setContentsMargins(0, 0, 0, 0);
        row_layout->setSpacing(14);
        auto* swatch = new ColorSwatchWidget(row);
        swatch->setObjectName(QStringLiteral("controls-color-swatch"));
        auto* text_column = new QVBoxLayout();
        text_column->setContentsMargins(0, 0, 0, 0);
        text_column->setSpacing(4);
        auto* hex = new QLabel(row);
        hex->setObjectName(QStringLiteral("controls-color-hex"));
        auto* open = new Md3Button(QStringLiteral("打开颜色选择"), row);
        open->setObjectName(QStringLiteral("controls-color-dialog-open"));
        open->SetVariant(Md3Button::Variant::Outlined);
        text_column->addWidget(hex);
        text_column->addWidget(open);
        row_layout->addWidget(swatch);
        row_layout->addLayout(text_column);
        layout->addWidget(row, 0, Qt::AlignHCenter);
        auto color = std::make_shared<QColor>(QColor(QStringLiteral("#0078d4")));
        auto apply_color = [color, swatch, hex]() {
            swatch->SetColor(*color);
            hex->setText(color->name().toUpper());
        };
        apply_color();
        connect(open, &QAbstractButton::clicked, this, [this, color, apply_color]() {
            QColor selected = *color;
            if (Md3ColorDialog::PickColor(*color, &selected, window())) {
                *color = selected;
                apply_color();
                RefreshInspector();
            }
        });
        QVector<PropertyDef> props;
        props << TextProp(QStringLiteral("color"), QStringLiteral("当前颜色"), [color]() { return color->name(); },
                          [color, apply_color](const QString& text) {
                              const QColor parsed(text.trimmed());
                              if (parsed.isValid()) {
                                  *color = parsed;
                                  apply_color();
                              }
                          },
                          QStringLiteral("#0078d4"));
        AddEntry(QStringLiteral("md3-color-dialog"), QStringLiteral("Md3ColorDialog"), badge, group,
                 QStringLiteral("widgets/md3_color_dialog.*"),
                 QStringLiteral("主题色选择器：色相/饱和度面板、明度滑条、Hex/RGB 输入与新旧色对比。"), page, props);
    }
}

void ControlsPage::BuildProgressEntries() {
    const QString group = QStringLiteral("进度指示");
    const QString badge = QStringLiteral("自绘");

    // ProgressBar
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("progress-bar"), &layout);
        auto* bar = new ProgressBar(page);
        bar->setObjectName(QStringLiteral("controls-progress-bar"));
        bar->setRange(0, 100);
        bar->setValue(45);
        bar->setFixedWidth(320);
        layout->addWidget(bar, 0, Qt::AlignHCenter);
        QVector<PropertyDef> props;
        props << RangeProp(QStringLiteral("value"), QStringLiteral("进度"), 0, 100, 1, QStringLiteral("%"),
                           [bar]() { return bar->value(); }, [bar](int v) { bar->setValue(v); }, 45)
              << BoolProp(QStringLiteral("error"), QStringLiteral("错误态"), [bar]() { return bar->IsError(); },
                          [bar](bool error) { bar->SetError(error); }, false)
              << BoolProp(QStringLiteral("paused"), QStringLiteral("暂停"), [bar]() { return bar->IsPaused(); },
                          [bar](bool paused) { bar->SetPaused(paused); }, false);
        AddEntry(QStringLiteral("progress-bar"), QStringLiteral("ProgressBar"), badge, group,
                 QStringLiteral("widgets/progress_bar.*"),
                 QStringLiteral("4px 圆角进度条：轨道 surface-container-highest，活动段 primary。"), page, props);
    }

    // IndeterminateProgressBar
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("indeterminate-progress-bar"), &layout);
        auto* bar = new IndeterminateProgressBar(page, true);
        bar->setObjectName(QStringLiteral("controls-progress-indeterminate"));
        bar->setFixedWidth(320);
        layout->addWidget(bar, 0, Qt::AlignHCenter);
        QVector<PropertyDef> props;
        props << BoolProp(QStringLiteral("running"), QStringLiteral("运行动画"), [bar]() { return bar->IsRunning(); },
                          [bar](bool running) { bar->SetRunning(running); }, true);
        AddEntry(QStringLiteral("indeterminate-progress-bar"), QStringLiteral("IndeterminateProgressBar"), badge,
                 group, QStringLiteral("widgets/progress_bar.*"),
                 QStringLiteral("不确定线性进度：两段圆角活动指示器循环滑过。"), page, props);
    }

    // ProgressRing
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("progress-ring"), &layout);
        auto* ring = new ProgressRing(page);
        ring->setObjectName(QStringLiteral("controls-progress-ring"));
        ring->setFixedSize(112, 112);
        ring->setRange(0, 100);
        ring->SetStrokeWidth(7);
        ring->SetShowText(true);
        ring->setValue(68);
        layout->addWidget(ring, 0, Qt::AlignHCenter);
        QVector<PropertyDef> props;
        props << RangeProp(QStringLiteral("value"), QStringLiteral("进度"), 0, 100, 1, QStringLiteral("%"),
                           [ring]() { return ring->value(); }, [ring](int v) { ring->setValue(v); }, 68)
              << RangeProp(QStringLiteral("stroke"), QStringLiteral("描边宽度"), 3, 12, 1, QStringLiteral("px"),
                           [ring]() { return ring->StrokeWidth(); },
                           [ring](int width) { ring->SetStrokeWidth(width); }, 7)
              << BoolProp(QStringLiteral("showText"), QStringLiteral("显示百分比"), [ring]() { return ring->ShowText(); },
                          [ring](bool show) { ring->SetShowText(show); }, true)
              << BoolProp(QStringLiteral("error"), QStringLiteral("错误态"), [ring]() { return ring->IsError(); },
                          [ring](bool error) { ring->SetError(error); }, false);
        AddEntry(QStringLiteral("progress-ring"), QStringLiteral("ProgressRing"), badge, group,
                 QStringLiteral("widgets/progress_bar.*"),
                 QStringLiteral("环形进度：轨道加圆头进度弧，可显示中心百分比与自定义描边宽度。"), page, props);
    }

    // IndeterminateProgressRing
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("indeterminate-progress-ring"), &layout);
        auto* ring = new IndeterminateProgressRing(page, true);
        ring->setObjectName(QStringLiteral("controls-progress-ring-indeterminate"));
        ring->setFixedSize(92, 92);
        ring->SetStrokeWidth(5);
        layout->addWidget(ring, 0, Qt::AlignHCenter);
        QVector<PropertyDef> props;
        props << RangeProp(QStringLiteral("stroke"), QStringLiteral("描边宽度"), 3, 10, 1, QStringLiteral("px"),
                           [ring]() { return ring->StrokeWidth(); },
                           [ring](int width) { ring->SetStrokeWidth(width); }, 5)
              << BoolProp(QStringLiteral("running"), QStringLiteral("运行动画"),
                          [ring]() { return ring->IsRunning(); },
                          [ring](bool running) { ring->SetRunning(running); }, true);
        AddEntry(QStringLiteral("indeterminate-progress-ring"), QStringLiteral("IndeterminateProgressRing"), badge,
                 group, QStringLiteral("widgets/progress_bar.*"),
                 QStringLiteral("不确定环形进度：一段弧绕圈旋转并伸缩。"), page, props);
    }
}

void ControlsPage::BuildDateTimeEntries() {
    const QString group = QStringLiteral("日期与时间");
    const QString badge = QStringLiteral("移植");

    // DatePicker
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("date-picker"), &layout);
        auto* row = new QWidget(page);
        auto* row_layout = new QHBoxLayout(row);
        row_layout->setContentsMargins(0, 0, 0, 0);
        row_layout->setSpacing(10);
        date_picker_ = new DatePicker(row);
        date_picker_->setObjectName(QStringLiteral("controls-date-picker"));
        date_picker_->SetDate(QDate::currentDate());
        date_picker_->SetResetEnabled(true);
        row_layout->addWidget(date_picker_);
        ymd_picker_ = new DatePicker(row, DatePicker::Format::kYearMonthDay);
        ymd_picker_->setObjectName(QStringLiteral("controls-date-picker-ymd"));
        ymd_picker_->SetDate(QDate::currentDate());
        ymd_picker_->SetResetEnabled(true);
        row_layout->addWidget(ymd_picker_);
        layout->addWidget(row, 0, Qt::AlignHCenter);
        datetime_label_ = new QLabel(page);
        datetime_label_->setObjectName(QStringLiteral("controls-datetime-label"));
        layout->addWidget(datetime_label_, 0, Qt::AlignHCenter);
        connect(date_picker_, &DatePicker::DateChanged, this, [this](const QDate&) {
            UpdateDateTimeLabel();
            RefreshInspector();
        });
        connect(ymd_picker_, &DatePicker::DateChanged, this, [this](const QDate&) { RefreshInspector(); });
        QVector<PropertyDef> props;
        props << ChoiceProp(QStringLiteral("format"), QStringLiteral("格式"),
                            {QStringLiteral("月/日/年"), QStringLiteral("年/月/日")},
                            [this]() { return date_picker_->FormatName() == QLatin1String("ymd") ? 1 : 0; },
                            [this](int index) {
                                date_picker_->SetFormatName(index == 0 ? QStringLiteral("mdy") : QStringLiteral("ymd"));
                            },
                            0)
              << BoolProp(QStringLiteral("reset"), QStringLiteral("重置按钮"),
                          [this]() { return date_picker_->IsResetEnabled(); },
                          [this](bool enabled) { date_picker_->SetResetEnabled(enabled); }, true);
        AddEntry(QStringLiteral("date-picker"), QStringLiteral("DatePicker"), badge, group,
                 QStringLiteral("widgets/date_picker.*"),
                 QStringLiteral("年月日三段式日期选择；支持两种格式、重置按钮与属性回显。"), page, props);
    }

    // TimePicker
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("time-picker"), &layout);
        auto* row = new QWidget(page);
        auto* row_layout = new QHBoxLayout(row);
        row_layout->setContentsMargins(0, 0, 0, 0);
        row_layout->setSpacing(10);
        time_picker_ = new TimePicker(row);
        time_picker_->setObjectName(QStringLiteral("controls-time-picker"));
        time_picker_->SetTime(QTime(9, 30, 0));
        row_layout->addWidget(time_picker_);
        extended_time_ = new TimePicker(row, true, true);
        extended_time_->setObjectName(QStringLiteral("controls-time-picker-extended"));
        extended_time_->SetTime(QTime(14, 5, 9));
        extended_time_->SetResetEnabled(true);
        row_layout->addWidget(extended_time_);
        layout->addWidget(row, 0, Qt::AlignHCenter);
        connect(time_picker_, &TimePicker::TimeChanged, this, [this](const QTime&) {
            UpdateDateTimeLabel();
            RefreshInspector();
        });
        connect(extended_time_, &TimePicker::TimeChanged, this, [this](const QTime&) { RefreshInspector(); });
        QVector<PropertyDef> props;
        props << BoolProp(QStringLiteral("seconds"), QStringLiteral("显示秒"),
                          [this]() { return extended_time_->IsSecondVisible(); },
                          [this](bool visible) { extended_time_->SetSecondVisible(visible); }, true)
              << BoolProp(QStringLiteral("ampm"), QStringLiteral("12 小时制"),
                          [this]() { return extended_time_->IsAmPmFormat(); },
                          [this](bool enabled) { extended_time_->SetAmPmFormat(enabled); }, true)
              << BoolProp(QStringLiteral("reset"), QStringLiteral("重置按钮"),
                          [this]() { return extended_time_->IsResetEnabled(); },
                          [this](bool enabled) { extended_time_->SetResetEnabled(enabled); }, true);
        AddEntry(QStringLiteral("time-picker"), QStringLiteral("TimePicker"), badge, group,
                 QStringLiteral("widgets/time_picker.*"),
                 QStringLiteral("时分秒时间选择；可选秒、12/24 小时制与重置按钮。"), page, props);
    }

    // CalendarPicker
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("calendar-picker"), &layout);
        calendar_picker_ = new CalendarPicker(page);
        calendar_picker_->setObjectName(QStringLiteral("controls-calendar-picker"));
        calendar_picker_->SetDate(QDate::currentDate());
        calendar_picker_->SetResetEnabled(true);
        layout->addWidget(calendar_picker_, 0, Qt::AlignHCenter);
        connect(calendar_picker_, &CalendarPicker::DateChanged, this, [this](const QDate&) {
            UpdateDateTimeLabel();
            RefreshInspector();
        });
        QVector<PropertyDef> props;
        props << TextProp(QStringLiteral("dateText"), QStringLiteral("日期"),
                          [this]() {
                              return calendar_picker_->Date().isValid()
                                         ? calendar_picker_->Date().toString(Qt::ISODate)
                                         : QString();
                          },
                          [this](const QString& text) { calendar_picker_->SetDateText(text); },
                          QDate::currentDate().toString(Qt::ISODate))
              << BoolProp(QStringLiteral("reset"), QStringLiteral("重置按钮"),
                          [this]() { return calendar_picker_->IsResetEnabled(); },
                          [this](bool enabled) { calendar_picker_->SetResetEnabled(enabled); }, true);
        AddEntry(QStringLiteral("calendar-picker"), QStringLiteral("CalendarPicker"), badge, group,
                 QStringLiteral("widgets/calendar_picker.*"),
                 QStringLiteral("日期字段加弹出式日历；支持日期格式、重置与展开状态。"), page, props);
    }
}

void ControlsPage::BuildDataEntries() {
    const QString group = QStringLiteral("数据与图表");
    const QString badge = QStringLiteral("移植");

    // ChartWidget
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("chart-widget"), &layout);
        auto* chart = new ChartWidget(page);
        chart->setObjectName(QStringLiteral("controls-chart"));
        chart->setMinimumSize(540, 240);
        chart->SetOptionJson(QString::fromUtf8(kChartLineJson));
        layout->addWidget(chart);
        QVector<PropertyDef> props;
        props << ChoiceProp(QStringLiteral("type"), QStringLiteral("图表类型"),
                            {QStringLiteral("折线图"), QStringLiteral("柱状图"), QStringLiteral("饼图")},
                            [chart]() {
                                const QString option = chart->OptionJson();
                                if (option.contains(QLatin1String("\"pie\""))) {
                                    return 2;
                                }
                                if (option.contains(QLatin1String("\"bar\""))) {
                                    return 1;
                                }
                                return 0;
                            },
                            [chart](int index) {
                                if (index == 2) {
                                    chart->SetOptionJson(QString::fromUtf8(kChartPieJson));
                                } else if (index == 1) {
                                    chart->SetOptionJson(QString::fromUtf8(kChartBarJson));
                                } else {
                                    chart->SetOptionJson(QString::fromUtf8(kChartLineJson));
                                }
                            },
                            0);
        AddEntry(QStringLiteral("chart-widget"), QStringLiteral("ChartWidget"), badge, group,
                 QStringLiteral("widgets/chart_widget.*"),
                 QStringLiteral("声明式图表：传入 JSON option 渲染折线、柱状、饼图等。"), page, props);
    }

    // RealtimePlotWidget
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("realtime-plot"), &layout);
        auto* plot = new RealtimePlotWidget(page);
        plot->setObjectName(QStringLiteral("controls-realtime-plot"));
        plot->setMinimumSize(540, 240);
        plot->SetSeriesName(0, QStringLiteral("正弦"));
        plot->AddSeries(QStringLiteral("余弦"), QColor(22, 163, 74));
        layout->addWidget(plot);
        QVector<PropertyDef> props;
        props << BoolProp(QStringLiteral("grid"), QStringLiteral("显示网格"),
                          [plot]() { return plot->IsGridVisible(); },
                          [plot](bool visible) { plot->SetGridVisible(visible); }, true)
              << BoolProp(QStringLiteral("fill"), QStringLiteral("面积填充"),
                          [plot]() { return plot->IsFillVisible(); },
                          [plot](bool visible) { plot->SetFillVisible(visible); }, true)
              << BoolProp(QStringLiteral("points"), QStringLiteral("显示采样点"),
                          [plot]() { return plot->ArePointsVisible(); },
                          [plot](bool visible) { plot->SetPointsVisible(visible); }, true)
              << BoolProp(QStringLiteral("crosshair"), QStringLiteral("十字线"),
                          [plot]() { return plot->IsCrosshairVisible(); },
                          [plot](bool visible) { plot->SetCrosshairVisible(visible); }, false)
              << BoolProp(QStringLiteral("legend"), QStringLiteral("显示图例"),
                          [plot]() { return plot->IsLegendVisible(); },
                          [plot](bool visible) { plot->SetLegendVisible(visible); }, true)
              << BoolProp(QStringLiteral("autoScroll"), QStringLiteral("自动滚动"),
                          [plot]() { return plot->AutoScroll(); },
                          [plot](bool enabled) { plot->SetAutoScroll(enabled); }, true);
        AddEntry(QStringLiteral("realtime-plot"), QStringLiteral("RealtimePlotWidget"), badge, group,
                 QStringLiteral("widgets/realtime_plot_widget.*"),
                 QStringLiteral("实时曲线：追加采样点、自动滚动与自动 Y 范围，支持网格、面积、点、十字线和图例。"),
                 page, props);
    }
}

void ControlsPage::BuildFeedbackEntries() {
    const QString group = QStringLiteral("反馈与浮层");
    const QString badge = QStringLiteral("自绘");

    // Md3Badge
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("md3-badge"), &layout);
        auto* row = new QWidget(page);
        auto* row_layout = new QHBoxLayout(row);
        row_layout->setContentsMargins(0, 0, 0, 0);
        row_layout->setSpacing(10);
        auto* label = new QLabel(QStringLiteral("界面缩放"), row);
        label->setObjectName(QStringLiteral("controls-badge-label"));
        auto* badge_widget = new Md3Badge(QStringLiteral("重启生效"), row);
        badge_widget->setObjectName(QStringLiteral("controls-md3-badge-preview"));
        badge_widget->SetTone(Md3Badge::Tone::Warning);
        connect(badge_widget, &Md3Badge::BadgeChanged, this, [this]() { RefreshInspector(); });
        row_layout->addWidget(label);
        row_layout->addWidget(badge_widget);
        layout->addWidget(row, 0, Qt::AlignHCenter);
        auto* dot = new Md3Badge(Md3Badge::Variant::Dot, page);
        dot->setObjectName(QStringLiteral("controls-md3-badge-dot"));
        layout->addWidget(dot, 0, Qt::AlignHCenter);
        auto* note = new QLabel(
            QStringLiteral("MD3 Badge：小圆点 6px；大号标签 16px 高、label-small、全圆角。"
                           "默认 error/on-error，可切 warning/neutral 语义色。"),
            page);
        note->setObjectName(QStringLiteral("controls-note"));
        note->setWordWrap(true);
        note->setAlignment(Qt::AlignCenter);
        layout->addWidget(note, 0, Qt::AlignHCenter);
        QVector<PropertyDef> props;
        props << TextProp(QStringLiteral("text"), QStringLiteral("文案"),
                          [badge_widget]() { return badge_widget->Text(); },
                          [badge_widget](const QString& text) { badge_widget->SetText(text); },
                          QStringLiteral("重启生效"))
              << ChoiceProp(QStringLiteral("variant"), QStringLiteral("形态"),
                            {QStringLiteral("小圆点"), QStringLiteral("大号标签")},
                            [badge_widget]() { return badge_widget->VariantIndex(); },
                            [badge_widget](int index) { badge_widget->SetVariantIndex(index); }, 1)
              << ChoiceProp(QStringLiteral("tone"), QStringLiteral("语义色"),
                            {QStringLiteral("Error"), QStringLiteral("Warning"), QStringLiteral("Neutral")},
                            [badge_widget]() { return badge_widget->ToneIndex(); },
                            [badge_widget](int index) { badge_widget->SetToneIndex(index); }, 1);
        AddEntry(QStringLiteral("md3-badge"), QStringLiteral("Md3Badge"), QStringLiteral("MD3"), group,
                 QStringLiteral("widgets/md3_badge.*"),
                 QStringLiteral("通知计数与状态徽章：小圆点 / 大号标签两种形态，默认 error/on-error，"
                                "warning 用于重启生效等语义。"),
                 page, props);
    }

    // Toast
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("toast"), &layout);
        auto* row = new QWidget(page);
        auto* row_layout = new QHBoxLayout(row);
        row_layout->setContentsMargins(0, 0, 0, 0);
        row_layout->setSpacing(10);
        auto duration = std::make_shared<int>(2200);
        const auto make_button = [this, row, duration](const QString& text, const QString& name, const QString& toast,
                                                       ToastKind kind) {
            auto* button = new Md3Button(text, row);
            button->setObjectName(name);
            button->SetVariant(Md3Button::Variant::FilledTonal);
            button->setFixedWidth(120);
            connect(button, &QAbstractButton::clicked, this,
                    [this, toast, kind, duration]() { ShowToast(window(), toast, kind, *duration); });
            return button;
        };
        row_layout->addWidget(make_button(QStringLiteral("信息提示"), QStringLiteral("controls-toast-info"),
                                          QStringLiteral("这是一条信息提示"), ToastKind::kInfo));
        row_layout->addWidget(make_button(QStringLiteral("成功提示"), QStringLiteral("controls-toast-success"),
                                          QStringLiteral("操作已完成"), ToastKind::kSuccess));
        row_layout->addWidget(make_button(QStringLiteral("警告提示"), QStringLiteral("controls-toast-warning"),
                                          QStringLiteral("请注意：参数可能不生效"), ToastKind::kWarning));
        row_layout->addWidget(make_button(QStringLiteral("错误提示"), QStringLiteral("controls-toast-error"),
                                          QStringLiteral("保存失败，请重试"), ToastKind::kError));
        layout->addWidget(row, 0, Qt::AlignHCenter);
        auto* note = new QLabel(QStringLiteral("MD3 Snackbar：inverse-surface 底、4px 圆角、48px 高度、底部居中。"), page);
        note->setObjectName(QStringLiteral("controls-note"));
        layout->addWidget(note, 0, Qt::AlignHCenter);
        QVector<PropertyDef> props;
        props << RangeProp(QStringLiteral("duration"), QStringLiteral("停留时间"), 800, 5000, 200,
                           QStringLiteral("ms"), [duration]() { return *duration; },
                           [duration](int value) { *duration = value; }, 2200);
        AddEntry(QStringLiteral("toast"), QStringLiteral("Toast / Snackbar"), badge, group,
                 QStringLiteral("widgets/toast.*"),
                 QStringLiteral("宿主窗口上的临时提示浮层，按 MD3 Snackbar 统一样式。"), page, props);
    }

    // TooltipBubble
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("tooltip-bubble"), &layout);
        auto* target = new Md3Button(QStringLiteral("悬停查看提示"), page);
        target->setObjectName(QStringLiteral("controls-tooltip-target"));
        target->SetVariant(Md3Button::Variant::Outlined);
        target->setToolTip(QStringLiteral("关闭之后回退到系统默认的提示样式，适合展示较长的一段说明文字。"));
        layout->addWidget(target, 0, Qt::AlignHCenter);
        auto* note = new QLabel(QStringLiteral("应用级 TooltipBubble 会接管 setToolTip；可在设置页关闭后回退 Qt 默认提示。"),
                                page);
        note->setObjectName(QStringLiteral("controls-note"));
        note->setWordWrap(true);
        layout->addWidget(note, 0, Qt::AlignHCenter);
        QVector<PropertyDef> props;
        props << TextProp(QStringLiteral("text"), QStringLiteral("提示文案"),
                          [target]() { return target->toolTip(); },
                          [target](const QString& text) { target->setToolTip(text); },
                          QStringLiteral("关闭之后回退到系统默认的提示样式，适合展示较长的一段说明文字。"));
        AddEntry(QStringLiteral("tooltip-bubble"), QStringLiteral("TooltipBubble"), badge, group,
                 QStringLiteral("widgets/tooltip_bubble.*"),
                 QStringLiteral("MD3 Plain Tooltip：inverse-surface 容器、4px 圆角、无尾巴无投影。"), page, props);
    }

    // Banner
    {
        QVBoxLayout* layout = nullptr;
        QWidget* page = CreatePreviewPage(QStringLiteral("banner"), &layout);
        auto* host = new BannerHost(page);
        host->setObjectName(QStringLiteral("controls-banner-host"));
        host->setMinimumWidth(560);
        layout->addWidget(host, 0, Qt::AlignHCenter);
        auto text = std::make_shared<QString>(QStringLiteral("检测到新版本，是否立即查看？"));
        auto kind = std::make_shared<BannerKind>(BannerKind::kInfo);
        auto apply = [host, text, kind]() {
            BannerSpec spec;
            spec.id = QStringLiteral("controls-banner-demo");
            spec.text = *text;
            spec.kind = *kind;
            BannerAction action;
            action.text = QStringLiteral("查看");
            action.object_name = QStringLiteral("controls-banner-action");
            spec.actions.append(action);
            BannerAction close;
            close.text = QStringLiteral("关闭");
            close.object_name = QStringLiteral("controls-banner-close");
            close.on_clicked = [host]() { host->Remove(QStringLiteral("controls-banner-demo")); };
            spec.actions.append(close);
            host->AddOrUpdate(spec);
        };
        apply();
        QVector<PropertyDef> props;
        props << ChoiceProp(QStringLiteral("kind"), QStringLiteral("语义"),
                            {QStringLiteral("信息"), QStringLiteral("警告"), QStringLiteral("需要操作")},
                            [kind]() {
                                if (*kind == BannerKind::kWarning) {
                                    return 1;
                                }
                                if (*kind == BannerKind::kAction) {
                                    return 2;
                                }
                                return 0;
                            },
                            [kind, apply](int index) {
                                *kind = index == 2 ? BannerKind::kAction
                                                   : (index == 1 ? BannerKind::kWarning : BannerKind::kInfo);
                                apply();
                            },
                            0, QStringLiteral("外观"))
              << TextProp(QStringLiteral("text"), QStringLiteral("文案"), [text]() { return *text; },
                          [text, apply](const QString& value) {
                              *text = value;
                              apply();
                          },
                          QStringLiteral("检测到新版本，是否立即查看？"), QStringLiteral("外观"));
        AddEntry(QStringLiteral("banner"), QStringLiteral("BannerBar / BannerHost"), badge, group,
                 QStringLiteral("widgets/banner.*"),
                 QStringLiteral("窗口顶部或底部可增长横幅；支持信息/警告/需操作语义与动作按钮。"), page, props,
                 [apply]() { apply(); });
    }
}

void ControlsPage::BuildScrollEntry() {
    QVBoxLayout* layout = nullptr;
    QWidget* page = CreatePreviewPage(QStringLiteral("smooth-scroll"), &layout);
    auto* scroll = new QScrollArea(page);
    scroll->setObjectName(QStringLiteral("controls-scroll-area"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setFixedHeight(200);
    scroll->setMinimumWidth(440);
    auto* content = new QWidget(scroll);
    content->setObjectName(QStringLiteral("controls-scroll-content"));
    auto* content_layout = new QVBoxLayout(content);
    content_layout->setContentsMargins(12, 8, 12, 8);
    content_layout->setSpacing(6);
    for (int i = 1; i <= 30; ++i) {
        auto* row = new QLabel(QStringLiteral("第 %1 行：滚轮在这些条目上按平滑曲线滚动").arg(i, 2, 10, QLatin1Char('0')),
                               content);
        row->setObjectName(QStringLiteral("controls-scroll-row"));
        content_layout->addWidget(row);
    }
    content_layout->addStretch(1);
    scroll->setWidget(content);
    layout->addWidget(scroll, 0, Qt::AlignHCenter);
    smooth_scroll_ = new SmoothScrollDelegate(scroll, this);
    smooth_scroll_->SetMode(::SmoothScrollMode::kLinear);
    smooth_scroll_->SetDurationMs(360);
    smooth_scroll_->SetFps(60);
    connect(smooth_scroll_, &SmoothScrollDelegate::ModeChanged, this, [this]() { RefreshInspector(); });
    connect(smooth_scroll_, &SmoothScrollDelegate::TuningChanged, this, [this]() { RefreshInspector(); });
    auto* note = new QLabel(QStringLiteral("在列表上滚动滚轮查看平滑效果；实现直接驱动原生滚动条，不替换滚动条控件。"), page);
    note->setObjectName(QStringLiteral("controls-note"));
    note->setWordWrap(true);
    layout->addWidget(note, 0, Qt::AlignHCenter);
    QVector<PropertyDef> props;
    props << ChoiceProp(QStringLiteral("mode"), QStringLiteral("曲线模式"),
                        {QStringLiteral("关闭"), QStringLiteral("匀速"), QStringLiteral("线性"),
                         QStringLiteral("二次"), QStringLiteral("余弦")},
                        [this]() { return SmoothScrollModeIndex(); },
                        [this](int index) { SetSmoothScrollModeIndex(index); }, 2)
          << RangeProp(QStringLiteral("duration"), QStringLiteral("持续时长"), 80, 800, 20, QStringLiteral("ms"),
                       [this]() { return SmoothScrollDurationMs(); },
                       [this](int value) { SetSmoothScrollDurationMs(value); }, 360)
          << ChoiceProp(QStringLiteral("fps"), QStringLiteral("帧率"),
                        {QStringLiteral("30"), QStringLiteral("60"), QStringLiteral("120")},
                        [this]() {
                            const int fps = smooth_scroll_ != nullptr ? smooth_scroll_->Fps() : 60;
                            return fps == 30 ? 0 : (fps == 120 ? 2 : 1);
                        },
                        [this](int index) {
                            if (smooth_scroll_ != nullptr) {
                                smooth_scroll_->SetFps(index == 0 ? 30 : (index == 2 ? 120 : 60));
                            }
                        },
                        1)
          << RangeProp(QStringLiteral("stepRatio"), QStringLiteral("步长比例"), 50, 200, 10, QStringLiteral("%"),
                       [this]() {
                           return smooth_scroll_ != nullptr ? qRound(smooth_scroll_->StepRatio() * 100.0) : 100;
                       },
                       [this](int value) {
                           if (smooth_scroll_ != nullptr) {
                               smooth_scroll_->SetStepRatio(value / 100.0);
                           }
                       },
                       100);
    AddEntry(QStringLiteral("smooth-scroll"), QStringLiteral("SmoothScrollDelegate"), QStringLiteral("委托"),
             QStringLiteral("滚动与容器"), QStringLiteral("widgets/smooth_scroll_delegate.*"),
             QStringLiteral("挂在 QAbstractScrollArea viewport 上的滚轮平滑委托；不替换滚动条、不改 QSS。"), page,
             props);
}

void ControlsPage::BuildGaugeEntry() {
    QVBoxLayout* layout = nullptr;
    QWidget* page = CreatePreviewPage(QStringLiteral("gauges"), &layout);
    auto* gauge = new RingGauge(page);
    gauge->setObjectName(QStringLiteral("controls-gauges-preview"));
    gauge->setFixedSize(170, 170);
    gauge->SetValue(68);
    layout->addWidget(gauge, 0, Qt::AlignHCenter);
    auto* open = new Md3Button(QStringLiteral("打开仪表盘页"), page);
    open->setObjectName(QStringLiteral("controls-open-gauges"));
    open->SetVariant(Md3Button::Variant::Outlined);
    connect(open, &QAbstractButton::clicked, this, [this]() { emit PageRequested(QStringLiteral("gauges")); });
    layout->addWidget(open, 0, Qt::AlignHCenter);
    auto* note = new QLabel(
        QStringLiteral("ArcGauge / RingGauge / HalfGauge / NeedleGauge / AttitudeIndicator 与六种进度变体保留独立页，"
                       "带完整属性面板。"),
        page);
    note->setObjectName(QStringLiteral("controls-note"));
    note->setWordWrap(true);
    layout->addWidget(note, 0, Qt::AlignHCenter);
    QVector<PropertyDef> props;
    props << RangeProp(QStringLiteral("value"), QStringLiteral("数值"), 0, 100, 1, QString(),
                       [gauge]() { return qRound(gauge->Value()); },
                       [gauge](int value) { gauge->SetValue(value); }, 68);
    AddEntry(QStringLiteral("gauges"), QStringLiteral("仪表盘族（独立页）"), QStringLiteral("自绘"),
             QStringLiteral("仪表盘族"), QStringLiteral("widgets/arc_gauge.* 等"),
             QStringLiteral("仪表盘族与进度变体保留独立「仪表盘」页，提供完整交互与属性调试。"), page, props);
}

void ControlsPage::BuildCatalog() {
    catalog_group_ = new QButtonGroup(this);
    catalog_group_->setExclusive(true);
    QString last_group;
    for (int i = 0; i < entries_.size(); ++i) {
        const ControlEntry& entry = entries_.at(i);
        if (entry.group != last_group) {
            last_group = entry.group;
            auto* label = new QLabel(entry.group, catalog_content_layout_->parentWidget());
            label->setObjectName(QStringLiteral("controls-catalog-group"));
            catalog_content_layout_->addSpacing(6);
            catalog_content_layout_->addWidget(label);
            catalog_group_labels_.append(qMakePair(entry.group, label));
        }
        auto* button = new CatalogButton(entry.name, entry.badge, catalog_content_layout_->parentWidget());
        button->setObjectName(QStringLiteral("controls-catalog-") + entry.id);
        button->setToolTip(entry.path);
        catalog_group_->addButton(button, i);
        catalog_content_layout_->addWidget(button);
        catalog_buttons_.insert(entry.id, button);
        connect(button, &QAbstractButton::clicked, this, [this, i]() { ShowEntry(i); });
    }
    catalog_content_layout_->addStretch(1);
}

void ControlsPage::ShowEntry(int index) {
    if (index < 0 || index >= entries_.size()) {
        return;
    }
    current_entry_ = index;
    const ControlEntry& entry = entries_.at(index);
    preview_stack_->setCurrentIndex(index);
    stage_name_->setText(entry.name);
    stage_badge_->setText(entry.badge);
    stage_badge_->setProperty("badgeKind", entry.badge == QLatin1String("MD3") ? QStringLiteral("md3")
                                                                               : QStringLiteral("muted"));
    stage_badge_->style()->unpolish(stage_badge_);
    stage_badge_->style()->polish(stage_badge_);
    stage_path_->setText(entry.path);
    stage_desc_->setText(entry.description);
    if (auto* button = catalog_buttons_.value(entry.id, nullptr)) {
        if (auto* abstract_button = qobject_cast<QAbstractButton*>(button)) {
            abstract_button->setChecked(true);
        }
    }
    RebuildInspector();
    if (inspector_scroll_ != nullptr) {
        inspector_scroll_->verticalScrollBar()->setValue(0);
    }
}

void ControlsPage::RebuildInspector() {
    if (inspector_layout_ == nullptr || current_entry_ < 0 || current_entry_ >= entries_.size()) {
        return;
    }
    prop_editors_.clear();
    prop_value_labels_.clear();
    while (QLayoutItem* item = inspector_layout_->takeAt(0)) {
        if (QWidget* widget = item->widget()) {
            delete widget;
        }
        delete item;
    }
    const ControlEntry& entry = entries_.at(current_entry_);
    QString last_section;
    for (const PropertyDef& prop : entry.props) {
        if (!prop.section.isEmpty() && prop.section != last_section) {
            last_section = prop.section;
            auto* section = new QLabel(prop.section, inspector_content_);
            section->setObjectName(QStringLiteral("controls-prop-section"));
            inspector_layout_->addWidget(section);
        }
        QWidget* editor = nullptr;
        if (prop.type == PropertyDef::Type::Bool) {
            auto* check = new QCheckBox(prop.label, inspector_content_);
            check->setObjectName(QStringLiteral("controls-prop-") + prop.key);
            check->setChecked(prop.get().toBool());
            const PropertyDef captured = prop;
            connect(check, &QCheckBox::toggled, this, [this, captured](bool value) {
                captured.set(value);
                RefreshInspector();
            });
            editor = check;
            inspector_layout_->addWidget(check);
        } else {
            auto* label = new QLabel(prop.label, inspector_content_);
            label->setObjectName(QStringLiteral("controls-prop-label"));
            inspector_layout_->addWidget(label);
            const PropertyDef captured = prop;
            if (prop.type == PropertyDef::Type::Text) {
                auto* edit = new Md3LineEdit(inspector_content_);
                edit->setObjectName(QStringLiteral("controls-prop-") + prop.key);
                edit->setText(prop.get().toString());
                connect(edit, &QLineEdit::textEdited, this, [this, captured](const QString& value) {
                    captured.set(value);
                    RefreshInspector();
                });
                editor = edit;
                inspector_layout_->addWidget(edit);
            } else if (prop.type == PropertyDef::Type::Choice) {
                auto* combo = new Md3ComboBox(inspector_content_);
                combo->setObjectName(QStringLiteral("controls-prop-") + prop.key);
                combo->addItems(prop.choices);
                combo->setCurrentIndex(prop.get().toInt());
                connect(combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, captured](int index) {
                    captured.set(index);
                    RefreshInspector();
                });
                editor = combo;
                inspector_layout_->addWidget(combo);
            } else if (prop.type == PropertyDef::Type::Int) {
                auto* spin = new QSpinBox(inspector_content_);
                spin->setObjectName(QStringLiteral("controls-prop-") + prop.key);
                spin->setRange(prop.min, prop.max);
                spin->setSingleStep(qMax(1, prop.step));
                if (!prop.unit.isEmpty()) {
                    spin->setSuffix(QStringLiteral(" ") + prop.unit);
                }
                spin->setValue(prop.get().toInt());
                connect(spin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this, captured](int value) {
                    captured.set(value);
                    RefreshInspector();
                });
                editor = spin;
                inspector_layout_->addWidget(spin);
            } else if (prop.type == PropertyDef::Type::Range) {
                auto* row_widget = new QWidget(inspector_content_);
                auto* row_layout = new QHBoxLayout(row_widget);
                row_layout->setContentsMargins(0, 0, 0, 0);
                row_layout->setSpacing(8);
                auto* slider = new Md3Slider(Qt::Horizontal, row_widget);
                slider->setObjectName(QStringLiteral("controls-prop-") + prop.key);
                slider->setRange(prop.min, prop.max);
                slider->setSingleStep(qMax(1, prop.step));
                const int value = prop.get().toInt();
                slider->setValue(value);
                auto* value_label = new QLabel(PctText(value, prop.unit), row_widget);
                value_label->setObjectName(QStringLiteral("controls-prop-range-value"));
                value_label->setMinimumWidth(46);
                value_label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
                connect(slider, &QSlider::valueChanged, this,
                        [this, captured, value_label](int new_value) {
                            captured.set(new_value);
                            value_label->setText(PctText(new_value, captured.unit));
                            RefreshInspector();
                        });
                row_layout->addWidget(slider, 1);
                row_layout->addWidget(value_label);
                prop_value_labels_.insert(prop.key, value_label);
                editor = slider;
                inspector_layout_->addWidget(row_widget);
            }
        }
        if (editor != nullptr) {
            prop_editors_.insert(prop.key, editor);
        }
    }
    auto* note = new QLabel(
        QStringLiteral("属性修改只作用于当前演示实例，不写入用户配置；预览交互也会回写到右侧属性。"), inspector_content_);
    note->setObjectName(QStringLiteral("controls-inspector-note"));
    note->setWordWrap(true);
    inspector_layout_->addWidget(note);
    auto* path = new QLabel(entry.path, inspector_content_);
    path->setObjectName(QStringLiteral("controls-inspector-path"));
    path->setTextInteractionFlags(Qt::TextSelectableByMouse);
    inspector_layout_->addWidget(path);
    inspector_layout_->addStretch(1);
}

void ControlsPage::RefreshInspector() {
    if (current_entry_ < 0 || current_entry_ >= entries_.size()) {
        return;
    }
    const ControlEntry& entry = entries_.at(current_entry_);
    for (const PropertyDef& prop : entry.props) {
        QWidget* editor = prop_editors_.value(prop.key, nullptr);
        if (editor == nullptr) {
            continue;
        }
        const QVariant value = prop.get();
        if (auto* check = qobject_cast<QCheckBox*>(editor)) {
            const QSignalBlocker blocker(check);
            check->setChecked(value.toBool());
        } else if (auto* edit = qobject_cast<QLineEdit*>(editor)) {
            if (!edit->hasFocus() && edit->text() != value.toString()) {
                const QSignalBlocker blocker(edit);
                edit->setText(value.toString());
            }
        } else if (auto* combo = qobject_cast<QComboBox*>(editor)) {
            const QSignalBlocker blocker(combo);
            combo->setCurrentIndex(value.toInt());
        } else if (auto* spin = qobject_cast<QSpinBox*>(editor)) {
            const QSignalBlocker blocker(spin);
            spin->setValue(value.toInt());
        } else if (auto* slider = qobject_cast<QSlider*>(editor)) {
            const QSignalBlocker blocker(slider);
            slider->setValue(value.toInt());
            if (QLabel* label = prop_value_labels_.value(prop.key, nullptr)) {
                label->setText(PctText(value.toInt(), prop.unit));
            }
        }
    }
}

void ControlsPage::ResetInspector() {
    if (current_entry_ < 0 || current_entry_ >= entries_.size()) {
        return;
    }
    const ControlEntry& entry = entries_.at(current_entry_);
    for (const PropertyDef& prop : entry.props) {
        if (prop.set) {
            prop.set(prop.default_value);
        }
    }
    if (entry.reset) {
        entry.reset();
    }
    RefreshInspector();
    UpdateDateTimeLabel();
}

void ControlsPage::FilterCatalog(const QString& query) {
    const QString needle = query.trimmed().toLower();
    QHash<QString, int> visible_counts;
    for (int i = 0; i < entries_.size(); ++i) {
        const ControlEntry& entry = entries_.at(i);
        const bool match = needle.isEmpty() ||
                           entry.name.toLower().contains(needle) ||
                           entry.path.toLower().contains(needle) ||
                           entry.id.toLower().contains(needle) ||
                           entry.group.toLower().contains(needle);
        if (QWidget* button = catalog_buttons_.value(entry.id, nullptr)) {
            button->setVisible(match);
        }
        if (match) {
            visible_counts[entry.group] += 1;
        }
    }
    for (const auto& item : catalog_group_labels_) {
        if (item.second != nullptr) {
            item.second->setVisible(visible_counts.value(item.first, 0) > 0);
        }
    }
}

void ControlsPage::UpdateDateTimeLabel() {
    if (datetime_label_ == nullptr) {
        return;
    }
    const QString date_text = date_picker_ != nullptr && date_picker_->Date().isValid()
                                  ? date_picker_->Date().toString(QStringLiteral("yyyy-MM-dd"))
                                  : QStringLiteral("未选");
    const QString time_text = time_picker_ != nullptr && time_picker_->Time().isValid()
                                  ? time_picker_->Time().toString(QStringLiteral("HH:mm"))
                                  : QStringLiteral("未选");
    const QString calendar_text = calendar_picker_ != nullptr && calendar_picker_->Date().isValid()
                                      ? calendar_picker_->Date().toString(QStringLiteral("yyyy-MM-dd"))
                                      : QStringLiteral("未选");
    datetime_label_->setText(
        QStringLiteral("日期：%1    时间：%2    日历：%3").arg(date_text, time_text, calendar_text));
}

void ControlsPage::OnRealtimeTick() {
    auto* plot = findChild<RealtimePlotWidget*>(QStringLiteral("controls-realtime-plot"));
    if (plot == nullptr) {
        return;
    }
    const qreal sine = std::sin(sample_phase_);
    const qreal cosine = std::cos(sample_phase_) * 0.7;
    plot->AppendSample(0, sine);
    plot->AppendSample(1, cosine);
    sample_phase_ += 0.12;
}

int ControlsPage::SmoothScrollModeIndex() const {
    return smooth_scroll_ != nullptr ? smooth_scroll_->ModeIndex() : 0;
}

void ControlsPage::SetSmoothScrollModeIndex(int mode) {
    if (smooth_scroll_ == nullptr || smooth_scroll_->ModeIndex() == mode) {
        return;
    }
    smooth_scroll_->SetModeIndex(mode);
    emit SmoothScrollChanged();
    RefreshInspector();
}

int ControlsPage::SmoothScrollDurationMs() const {
    return smooth_scroll_ != nullptr ? smooth_scroll_->DurationMs() : 0;
}

void ControlsPage::SetSmoothScrollDurationMs(int duration_ms) {
    if (smooth_scroll_ == nullptr || smooth_scroll_->DurationMs() == duration_ms) {
        return;
    }
    smooth_scroll_->SetDurationMs(duration_ms);
    emit SmoothScrollChanged();
    RefreshInspector();
}

void ControlsPage::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    if (realtime_timer_ != nullptr && !realtime_timer_->isActive()) {
        realtime_timer_->start();
    }
}

void ControlsPage::hideEvent(QHideEvent* event) {
    if (realtime_timer_ != nullptr) {
        realtime_timer_->stop();
    }
    if (smooth_scroll_ != nullptr) {
        smooth_scroll_->Stop();
    }
    QWidget::hideEvent(event);
}

void ControlsPage::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange ||
        event->type() == QEvent::ApplicationPaletteChange) {
        for (QWidget* widget : findChildren<QWidget*>()) {
            widget->update();
        }
    }
}
