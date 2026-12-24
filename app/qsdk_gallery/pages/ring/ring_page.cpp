#include "pages/ring/ring_page.h"

#include "pages/ring/bagua_wheel.h"
#include "pages/ring/multi_ring_menu.h"
#include "pages/ring/radial_navigator.h"
#include "pages/ring/radial_navigator_v1.h"
#include "widgets/md3_button.h"
#include "widgets/md3_line_edit.h"
#include "widgets/md3_slider.h"
#include "widgets/md3_switch.h"

#include <QColorDialog>
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSlider>
#include <QTabWidget>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QVariant>
#include <algorithm>

namespace {

// 滑块只走整数：比例类属性按千分之一换算，拖动时不会有浮点抖动
constexpr int kRatioScale = 1000;
// 与 RadialNavigatorV1 的几何约束保持一致：底座半径 + 按钮半径不超过该比例
constexpr qreal kRadialV1MaxOuterExtent = 0.48;

QString HexText(const QColor& color) {
    return color.name(QColor::HexArgb).toUpper();
}

// 色块图标：底色透明，画一块带描边的圆角方块；alpha 为 0 时等于「无填充」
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

QLabel* MakeSectionTitle(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("donut-section-title"));
    return label;
}

QLabel* MakeFieldLabel(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName(QStringLiteral("donut-field-label"));
    return label;
}

QLabel* MakeValueLabel(QWidget* parent) {
    auto* label = new QLabel(parent);
    label->setObjectName(QStringLiteral("donut-value-label"));
    label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    return label;
}

Md3Button* MakeActionButton(const QString& text, QWidget* parent) {
    auto* button = new Md3Button(text, parent);
    button->setObjectName(QStringLiteral("donut-action-button"));
    button->SetVariant(Md3Button::Variant::FilledTonal);
    return button;
}

// 一行「标题 + 当前值」在上、滑块在下；数值标签由页面自己更新
QWidget* SliderField(QWidget* parent, const QString& title, int minimum, int maximum, QSlider** slider,
                     QLabel** value) {
    auto* field = new QWidget(parent);
    auto* layout = new QVBoxLayout(field);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    auto* head = new QWidget(field);
    auto* head_layout = new QHBoxLayout(head);
    head_layout->setContentsMargins(0, 0, 0, 0);
    head_layout->setSpacing(8);
    head_layout->addWidget(MakeFieldLabel(title, head));
    head_layout->addStretch(1);
    *value = MakeValueLabel(head);
    head_layout->addWidget(*value);
    layout->addWidget(head);

    *slider = new Md3Slider(Qt::Horizontal, field);
    (*slider)->setRange(minimum, maximum);
    (*slider)->setSingleStep(1);
    (*slider)->setPageStep(10);
    layout->addWidget(*slider);
    return field;
}

QWidget* TextField(QWidget* parent, const QString& title, QLineEdit** edit) {
    auto* field = new QWidget(parent);
    auto* layout = new QVBoxLayout(field);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);
    layout->addWidget(MakeFieldLabel(title, field));
    *edit = new Md3LineEdit(field);
    (*edit)->setClearButtonEnabled(true);
    layout->addWidget(*edit);
    return field;
}

QWidget* SwitchRow(QWidget* parent, const QString& title, Md3Switch** toggle) {
    auto* row = new QWidget(parent);
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    layout->addWidget(MakeFieldLabel(title, row));
    layout->addStretch(1);
    *toggle = new Md3Switch(row);
    layout->addWidget(*toggle);
    return row;
}

// 颜色行：标题在左，色块按钮在右（图标是纯色方块，文字是 #AARRGGBB）
QWidget* ColorField(QWidget* parent, const QString& title, QToolButton** button) {
    auto* row = new QWidget(parent);
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    layout->addWidget(MakeFieldLabel(title, row));
    layout->addStretch(1);
    *button = new QToolButton(row);
    (*button)->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    (*button)->setCursor(Qt::PointingHandCursor);
    layout->addWidget(*button);
    return row;
}

struct Inspector {
    QScrollArea* scroll = nullptr;
    QWidget* panel = nullptr;
    QVBoxLayout* layout = nullptr;
};

// 右侧属性栏：和 DonutMenu 的属性面板同一套布局约定
Inspector MakeInspector(QWidget* parent, const QString& object_name) {
    Inspector inspector;
    inspector.scroll = new QScrollArea(parent);
    inspector.scroll->setObjectName(object_name);
    inspector.scroll->setWidgetResizable(true);
    inspector.scroll->setFrameShape(QFrame::NoFrame);
    inspector.scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    inspector.scroll->setFixedWidth(320);

    inspector.panel = new QWidget(inspector.scroll);
    inspector.panel->setObjectName(object_name + QStringLiteral("-panel"));
    inspector.layout = new QVBoxLayout(inspector.panel);
    inspector.layout->setContentsMargins(18, 18, 18, 18);
    inspector.layout->setSpacing(12);
    inspector.scroll->setWidget(inspector.panel);
    return inspector;
}

donut::DonutItem Item(const QString& id, const QString& label, const QString& caption = QString()) {
    donut::DonutItem item;
    item.id = id;
    item.label = label;
    if (!caption.isEmpty())
        item.caption = caption;
    return item;
}

donut::DonutItem GroupItem(const QString& id, const QString& label, const QVector<donut::DonutItem>& children) {
    donut::DonutItem item = Item(id, label, QStringLiteral("分组 %1 项").arg(children.size()));
    item.children = children;
    return item;
}

QVector<donut::DonutItem> PresetItems(int preset) {
    if (preset == 1) {
        return {Item(QStringLiteral("jpg70"), QStringLiteral("JPG 70%"), QStringLiteral("同格式")),
                Item(QStringLiteral("gif"), QStringLiteral("GIF")),
                Item(QStringLiteral("avif"), QStringLiteral("AVIF"))};
    }
    if (preset == 2) {
        return {Item(QStringLiteral("merge"), QStringLiteral("合并 PDF"))};
    }
    if (preset == 3) {
        donut::DonutItem disabled = Item(QStringLiteral("gray"), QStringLiteral("灰度"), QStringLiteral("同格式"));
        disabled.is_enabled = false;
        disabled.disabled_reason = QStringLiteral("当前格式不支持灰度");
        return {
            GroupItem(QStringLiteral("docs"), QStringLiteral("文档"),
                      {Item(QStringLiteral("docx"), QStringLiteral("DOCX")),
                       Item(QStringLiteral("hwp"), QStringLiteral("HWP")),
                       Item(QStringLiteral("epub"), QStringLiteral("EPUB"))}),
            GroupItem(QStringLiteral("images"), QStringLiteral("图片"),
                      {Item(QStringLiteral("jpg70"), QStringLiteral("JPG 70%"), QStringLiteral("同格式")),
                       Item(QStringLiteral("gif"), QStringLiteral("GIF")),
                       Item(QStringLiteral("avif"), QStringLiteral("AVIF"))}),
            Item(QStringLiteral("zip"), QStringLiteral("压缩包 ZIP"), QStringLiteral("体积更小")),
            Item(QStringLiteral("merge"), QStringLiteral("合并 PDF")),
            Item(QStringLiteral("ocr"), QStringLiteral("OCR 文本"), QStringLiteral("提取文字")),
            Item(QStringLiteral("scan"), QStringLiteral("扫描件"), QStringLiteral("增强对比")),
            disabled,
            Item(QStringLiteral("encrypt"), QStringLiteral("加密文档"), QStringLiteral("需密码")),
            Item(QStringLiteral("stitch"), QStringLiteral("长图拼接")),
            Item(QStringLiteral("print"), QStringLiteral("打印"), QStringLiteral("双面")),
        };
    }

    donut::DonutItem disabled = Item(QStringLiteral("gray"), QStringLiteral("灰度"), QStringLiteral("同格式"));
    disabled.is_enabled = false;
    disabled.disabled_reason = QStringLiteral("当前格式不支持灰度");
    return {
        GroupItem(
            QStringLiteral("docs"), QStringLiteral("文档"),
            {Item(QStringLiteral("docx"), QStringLiteral("DOCX")), Item(QStringLiteral("hwp"), QStringLiteral("HWP")),
             Item(QStringLiteral("epub"), QStringLiteral("EPUB"))}),
        Item(QStringLiteral("jpg70"), QStringLiteral("JPG 70%"), QStringLiteral("同格式")),
        Item(QStringLiteral("gif"), QStringLiteral("GIF")),
        Item(QStringLiteral("avif"), QStringLiteral("AVIF")),
        disabled,
        Item(QStringLiteral("merge"), QStringLiteral("合并 PDF")),
    };
}

// 配色属性的唯一出处：面板按顺序生成色块按钮，读回也走同一张表
struct ColorProperty {
    const char* title;
    QColor (donut::DonutMenu::*get)() const;
    void (donut::DonutMenu::*set)(const QColor&);
    QColor fallback;
};

const ColorProperty kColorProperties[] = {
    {"切片底 SliceBrush", &donut::DonutMenu::SliceBrush, &donut::DonutMenu::SetSliceBrush, Qt::white},
    {"切片描边 SliceBorderBrush", &donut::DonutMenu::SliceBorderBrush, &donut::DonutMenu::SetSliceBorderBrush,
     QColor(0, 0, 0, 0x16)},
    {"中心底 CenterBrush", &donut::DonutMenu::CenterBrush, &donut::DonutMenu::SetCenterBrush, Qt::white},
    {"强调色 AccentBrush", &donut::DonutMenu::AccentBrush, &donut::DonutMenu::SetAccentBrush, QColor(0x93, 0x70, 0xDB)},
    {"强调文字 OnAccentBrush", &donut::DonutMenu::OnAccentBrush, &donut::DonutMenu::SetOnAccentBrush, Qt::white},
    {"主文字 Foreground", &donut::DonutMenu::Foreground, &donut::DonutMenu::SetForeground, QColor(0x1F, 0x1E, 0x1D)},
    {"次文字 SecondaryForeground", &donut::DonutMenu::SecondaryForeground, &donut::DonutMenu::SetSecondaryForeground,
     QColor(0x6B, 0x6A, 0x66)},
    {"危险色 DangerBrush", &donut::DonutMenu::DangerBrush, &donut::DonutMenu::SetDangerBrush, QColor(0xCD, 0x5C, 0x5C)},
    {"成功色 SuccessBrush", &donut::DonutMenu::SuccessBrush, &donut::DonutMenu::SetSuccessBrush,
     QColor(0x2E, 0x8B, 0x57)},
};

constexpr int kColorCount = int(sizeof(kColorProperties) / sizeof(kColorProperties[0]));

QString SegmentLabel(const donut::DonutMenu* menu, int index) {
    const QVector<donut::DonutItem>& items = menu->Items();
    if (index < 0 || index >= items.size())
        return QStringLiteral("越界");
    return items[index].label;
}

}  // namespace

namespace {

struct DemoButton {
    const char* icon;
    const char* title;
    const char* tooltip;
    QColor color;
};

const DemoButton kDemoButtons[] = {
    {":/icons/guide.svg", "引导", "打开引导演示", QColor(0x4F, 0x46, 0xE5)},
    {":/icons/toolbox.svg", "工具箱", "打开控件工具箱", QColor(0x0E, 0xA5, 0xE9)},
    {":/icons/toast.svg", "Toast", "在控件工具箱演示 Toast 浮层", QColor(0x14, 0xB8, 0xA6)},
    {":/icons/tetris.svg", "方块", "打开俄罗斯方块页", QColor(0x10, 0xB9, 0x81)},
    {":/icons/donut.svg", "环形", "当前环形导航页", QColor(0xF5, 0x9E, 0x0B)},
    {":/icons/home.svg", "首页", "返回首页", QColor(0xF9, 0x73, 0x16)},
    {":/icons/info.svg", "关于", "打开关于页", QColor(0xEF, 0x44, 0x44)},
    {":/icons/settings.svg", "设置", "打开设置页", QColor(0xA8, 0x55, 0xF7)},
};

constexpr int kDemoButtonCount = int(sizeof(kDemoButtons) / sizeof(kDemoButtons[0]));

QPixmap TintedIcon(const QString& path, const QColor& color, int size) {
    const QPixmap source = QIcon(path).pixmap(size, size);
    if (source.isNull()) {
        return source;
    }
    QPixmap result(source.size());
    result.fill(Qt::transparent);
    QPainter painter(&result);
    painter.drawPixmap(0, 0, source);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(result.rect(), color);
    return result;
}

QString DemoTitle(int index) {
    if (index < 0 || index >= kDemoButtonCount) {
        return QStringLiteral("越界");
    }
    return QString::fromUtf8(kDemoButtons[index].title);
}

QString ControlButtonName(MultiRingMenu::ControlButton button) {
    switch (button) {
    case MultiRingMenu::ControlButton::Close:
        return QStringLiteral("Close");
    case MultiRingMenu::ControlButton::Settings:
        return QStringLiteral("Settings");
    case MultiRingMenu::ControlButton::RotateLeft:
        return QStringLiteral("RotateLeft");
    case MultiRingMenu::ControlButton::RotateRight:
        return QStringLiteral("RotateRight");
    }
    return QStringLiteral("Unknown");
}

QString ControlButtonLabel(MultiRingMenu::ControlButton button) {
    switch (button) {
    case MultiRingMenu::ControlButton::Close:
        return QStringLiteral("关闭");
    case MultiRingMenu::ControlButton::Settings:
        return QStringLiteral("设置");
    case MultiRingMenu::ControlButton::RotateLeft:
        return QStringLiteral("向左旋转");
    case MultiRingMenu::ControlButton::RotateRight:
        return QStringLiteral("向右旋转");
    }
    return QStringLiteral("未知");
}

}  // namespace

RingPage::RingPage(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("ring-page"));

    progress_timer_ = new QTimer(this);
    progress_timer_->setInterval(50);
    // 定时推进：到 100% 就按参考版的 RadialController 走「成功」收尾
    connect(progress_timer_, &QTimer::timeout, this, [this]() {
        progress_value_ = std::min(1.0, progress_value_ + 0.06);
        menu_->SetProgress(progress_value_);
        if (progress_value_ < 1.0)
            return;

        progress_timer_->stop();
        menu_->CompleteProgress(donut::DonutMenu::DonutProgressOutcome::Succeeded,
                                [this]() { SetStatus(QStringLiteral("CompleteProgress 回调：自动成功")); });
    });

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 24);
    root->setSpacing(12);
    tabs_ = new QTabWidget(this);
    tabs_->setObjectName(QStringLiteral("ring-tabs"));
    tabs_->addTab(BuildDonutTab(), QStringLiteral("DonutMenu"));
    tabs_->addTab(BuildRadialTab(), QStringLiteral("RadialNavigator"));
    tabs_->addTab(BuildRadialV1Tab(), QStringLiteral("RadialNavigatorV1"));
    tabs_->addTab(BuildMultiRingTab(), QStringLiteral("MultiRingMenu"));
    tabs_->addTab(BuildBaguaTab(), QStringLiteral("BaguaWheel"));
    root->addWidget(tabs_);

    WireMenuSignals();
    ApplyDefaults();
}

QWidget* RingPage::BuildDonutTab() {
    auto* page = new QWidget(this);
    page->setObjectName(QStringLiteral("donut-tab"));
    auto* layout = new QHBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(18);
    layout->addWidget(BuildStage(page), 1);
    layout->addWidget(BuildPanel(page), 0);
    return page;
}

QWidget* RingPage::BuildRadialTab() {
    auto* page = new QWidget(this);
    page->setObjectName(QStringLiteral("radial-tab"));
    auto* layout = new QHBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(18);

    auto* stage = new QFrame(page);
    stage->setObjectName(QStringLiteral("radial-stage"));
    auto* stage_layout = new QVBoxLayout(stage);
    stage_layout->setContentsMargins(18, 18, 18, 18);
    stage_layout->setSpacing(12);

    auto* navigator = new RadialNavigator(stage);
    navigator->setObjectName(QStringLiteral("radial-navigator"));
    navigator->setMinimumSize(360, 360);
    navigator->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    stage_layout->addWidget(navigator, 1);

    auto* status = new QLabel(QStringLiteral("点击中心开关展开，再点击外圈扇区查看 buttonClicked 回显"), stage);
    status->setObjectName(QStringLiteral("radial-status"));
    status->setWordWrap(true);
    stage_layout->addWidget(status);

    for (int i = 0; i < kDemoButtonCount; ++i) {
        const DemoButton& item = kDemoButtons[i];
        const QPixmap icon = QIcon(QString::fromLatin1(item.icon)).pixmap(24, 24);
        navigator->addButton(icon, QString::fromUtf8(item.title), QString::fromUtf8(item.tooltip), item.color);
    }
    connect(navigator, &RadialNavigator::buttonClicked, this, [status](int index) {
        status->setText(QStringLiteral("buttonClicked(%1)：%2").arg(index).arg(DemoTitle(index)));
    });
    navigator->setCurrentIndex(0);
    layout->addWidget(stage, 1);

    Inspector inspector = MakeInspector(page, QStringLiteral("radial-inspector"));
    inspector.layout->addWidget(MakeSectionTitle(QStringLiteral("几何与动画"), inspector.panel));

    QSlider* outer_slider = nullptr;
    QLabel* outer_value = nullptr;
    inspector.layout->addWidget(
        SliderField(inspector.panel, QStringLiteral("外半径 OuterRadius"), 700, 1000, &outer_slider, &outer_value));
    outer_slider->setObjectName(QStringLiteral("radial-outer-slider"));
    outer_slider->setValue(qRound(navigator->outerRadiusRatio() * kRatioScale));
    outer_value->setText(QString::number(navigator->outerRadiusRatio(), 'f', 2));
    connect(outer_slider, &QSlider::valueChanged, this, [navigator, outer_value](int value) {
        navigator->setOuterRadiusRatio(value / double(kRatioScale));
        outer_value->setText(QString::number(navigator->outerRadiusRatio(), 'f', 2));
    });

    QSlider* inner_slider = nullptr;
    QLabel* inner_value = nullptr;
    inspector.layout->addWidget(
        SliderField(inspector.panel, QStringLiteral("内半径 InnerRadius"), 200, 650, &inner_slider, &inner_value));
    inner_slider->setObjectName(QStringLiteral("radial-inner-slider"));
    inner_slider->setValue(qRound(navigator->innerRadiusRatio() * kRatioScale));
    inner_value->setText(QString::number(navigator->innerRadiusRatio(), 'f', 2));
    connect(inner_slider, &QSlider::valueChanged, this, [navigator, inner_value](int value) {
        navigator->setInnerRadiusRatio(value / double(kRatioScale));
        inner_value->setText(QString::number(navigator->innerRadiusRatio(), 'f', 2));
    });

    QSlider* angle_slider = nullptr;
    QLabel* angle_value = nullptr;
    inspector.layout->addWidget(
        SliderField(inspector.panel, QStringLiteral("起始角 StartAngle"), 0, 360, &angle_slider, &angle_value));
    angle_slider->setObjectName(QStringLiteral("radial-start-angle-slider"));
    angle_slider->setValue(qRound(navigator->drawingStartAngle()));
    angle_value->setText(QStringLiteral("%1°").arg(qRound(navigator->drawingStartAngle())));
    connect(angle_slider, &QSlider::valueChanged, this, [navigator, angle_value](int value) {
        navigator->setDrawingStartAngle(value);
        angle_value->setText(QStringLiteral("%1°").arg(qRound(navigator->drawingStartAngle())));
    });

    QSlider* switch_slider = nullptr;
    QLabel* switch_value = nullptr;
    inspector.layout->addWidget(
        SliderField(inspector.panel, QStringLiteral("开关半径 SwitchRadius"), 60, 180, &switch_slider, &switch_value));
    switch_slider->setObjectName(QStringLiteral("radial-switch-radius-slider"));
    switch_slider->setValue(qRound(navigator->switchRadiusRatio() * kRatioScale));
    switch_value->setText(QString::number(navigator->switchRadiusRatio(), 'f', 2));
    connect(switch_slider, &QSlider::valueChanged, this, [navigator, switch_value](int value) {
        navigator->setSwitchRadiusRatio(value / double(kRatioScale));
        switch_value->setText(QString::number(navigator->switchRadiusRatio(), 'f', 2));
    });

    QSlider* duration_slider = nullptr;
    QLabel* duration_value = nullptr;
    inspector.layout->addWidget(SliderField(inspector.panel, QStringLiteral("动画时长 Duration"), 200, 1500,
                                            &duration_slider, &duration_value));
    duration_slider->setObjectName(QStringLiteral("radial-duration-slider"));
    duration_slider->setSingleStep(50);
    duration_slider->setPageStep(100);
    duration_slider->setValue(navigator->animationDuration());
    duration_value->setText(QStringLiteral("%1 ms").arg(navigator->animationDuration()));
    connect(duration_slider, &QSlider::valueChanged, this, [navigator, duration_value](int value) {
        navigator->setAnimationDuration(value);
        duration_value->setText(QStringLiteral("%1 ms").arg(navigator->animationDuration()));
    });

    Md3Switch* animated_switch = nullptr;
    inspector.layout->addWidget(SwitchRow(inspector.panel, QStringLiteral("展开动画 Animated"), &animated_switch));
    animated_switch->setObjectName(QStringLiteral("radial-animated-switch"));
    animated_switch->setChecked(navigator->isAnimated());
    connect(animated_switch, &QAbstractButton::clicked, this,
            [navigator](bool checked) { navigator->setAnimated(checked); });

    inspector.layout->addStretch(1);
    auto* hint = new QLabel(QStringLiteral("滑块实时写入 RadialNavigator；样式和配色跟随当前主题。"), inspector.panel);
    hint->setObjectName(QStringLiteral("donut-status"));
    hint->setWordWrap(true);
    inspector.layout->addWidget(hint);
    layout->addWidget(inspector.scroll, 0);
    return page;
}

QWidget* RingPage::BuildRadialV1Tab() {
    auto* page = new QWidget(this);
    page->setObjectName(QStringLiteral("radial-v1-tab"));
    auto* layout = new QHBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(18);

    auto* stage = new QFrame(page);
    stage->setObjectName(QStringLiteral("radial-v1-stage"));
    auto* stage_layout = new QVBoxLayout(stage);
    stage_layout->setContentsMargins(18, 18, 18, 18);
    stage_layout->setSpacing(12);

    auto* navigator = new RadialNavigatorV1(stage);
    navigator->setObjectName(QStringLiteral("radial-navigator-v1"));
    navigator->setMinimumSize(360, 360);
    navigator->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    // 演示页右侧有属性面板，点击面板不应把菜单收起；需要时可在面板里打开
    navigator->setDismissOnOutsideClick(false);
    stage_layout->addWidget(navigator, 1);

    auto* status = new QLabel(QStringLiteral("图标在上、文字在下；点击中心圆形开关展开或收起"), stage);
    status->setObjectName(QStringLiteral("radial-v1-status"));
    status->setWordWrap(true);
    stage_layout->addWidget(status);

    const QColor icon_color = palette().color(QPalette::Highlight);
    for (int i = 0; i < kDemoButtonCount; ++i) {
        const DemoButton& item = kDemoButtons[i];
        const QString title = QString::fromUtf8(item.title);
        const QPixmap icon = TintedIcon(QString::fromLatin1(item.icon), icon_color, 28);
        navigator->addButton(
            icon, title,
            [status, i, title]() { status->setText(QStringLiteral("onClicked(%1)：%2").arg(i).arg(title)); },
            QString::fromUtf8(item.tooltip), QColor());
    }
    navigator->setCurrentIndex(0);
    layout->addWidget(stage, 1);

    Inspector inspector = MakeInspector(page, QStringLiteral("radial-v1-inspector"));
    inspector.layout->addWidget(MakeSectionTitle(QStringLiteral("几何与动画"), inspector.panel));

    QSlider* base_slider = nullptr;
    QLabel* base_value = nullptr;
    inspector.layout->addWidget(
        SliderField(inspector.panel, QStringLiteral("旋转半径 BaseRadius"), 200, 460, &base_slider, &base_value));
    base_slider->setObjectName(QStringLiteral("radial-v1-base-slider"));
    base_slider->setValue(qRound(navigator->baseRadiusRatio() * kRatioScale));
    base_value->setText(QString::number(navigator->baseRadiusRatio(), 'f', 2));

    QSlider* item_slider = nullptr;
    QLabel* item_value = nullptr;
    inspector.layout->addWidget(
        SliderField(inspector.panel, QStringLiteral("按钮尺寸 ItemSize"), 80, 240, &item_slider, &item_value));
    item_slider->setObjectName(QStringLiteral("radial-v1-item-slider"));
    item_slider->setValue(qRound(navigator->itemSizeRatio() * kRatioScale));
    item_value->setText(QString::number(navigator->itemSizeRatio(), 'f', 2));

    // 两个滑块互相约束上限，避免按钮超出控件边界；不靠 setter 截断导致滑块与属性不一致
    const auto sync_v1_ranges = [navigator, base_slider, item_slider]() {
        const qreal base = navigator->baseRadiusRatio();
        const qreal item = navigator->itemSizeRatio();
        const int base_max = qMin(460, qRound((kRadialV1MaxOuterExtent - item / 2.0) * kRatioScale));
        const int item_max = qMin(240, qRound(2.0 * (kRadialV1MaxOuterExtent - base) * kRatioScale));
        if (base_slider->maximum() != base_max) {
            QSignalBlocker blocker(base_slider);
            base_slider->setMaximum(qMax(base_slider->minimum(), base_max));
        }
        if (item_slider->maximum() != item_max) {
            QSignalBlocker blocker(item_slider);
            item_slider->setMaximum(qMax(item_slider->minimum(), item_max));
        }
    };
    sync_v1_ranges();

    connect(base_slider, &QSlider::valueChanged, this, [navigator, base_value, sync_v1_ranges](int value) {
        navigator->setBaseRadiusRatio(value / double(kRatioScale));
        base_value->setText(QString::number(navigator->baseRadiusRatio(), 'f', 2));
        sync_v1_ranges();
    });
    connect(item_slider, &QSlider::valueChanged, this, [navigator, item_value, sync_v1_ranges](int value) {
        navigator->setItemSizeRatio(value / double(kRatioScale));
        item_value->setText(QString::number(navigator->itemSizeRatio(), 'f', 2));
        sync_v1_ranges();
    });

    QSlider* angle_slider = nullptr;
    QLabel* angle_value = nullptr;
    inspector.layout->addWidget(
        SliderField(inspector.panel, QStringLiteral("起始角 StartAngle"), 0, 360, &angle_slider, &angle_value));
    angle_slider->setObjectName(QStringLiteral("radial-v1-start-angle-slider"));
    angle_slider->setValue(qRound(navigator->startAngle()));
    angle_value->setText(QStringLiteral("%1°").arg(qRound(navigator->startAngle())));
    connect(angle_slider, &QSlider::valueChanged, this, [navigator, angle_value](int value) {
        navigator->setStartAngle(value);
        angle_value->setText(QStringLiteral("%1°").arg(qRound(navigator->startAngle())));
    });

    QSlider* duration_slider = nullptr;
    QLabel* duration_value = nullptr;
    inspector.layout->addWidget(SliderField(inspector.panel, QStringLiteral("动画时长 Duration"), 100, 1200,
                                            &duration_slider, &duration_value));
    duration_slider->setObjectName(QStringLiteral("radial-v1-duration-slider"));
    duration_slider->setSingleStep(50);
    duration_slider->setPageStep(100);
    duration_slider->setValue(navigator->animationDuration());
    duration_value->setText(QStringLiteral("%1 ms").arg(navigator->animationDuration()));
    connect(duration_slider, &QSlider::valueChanged, this, [navigator, duration_value](int value) {
        navigator->setAnimationDuration(value);
        duration_value->setText(QStringLiteral("%1 ms").arg(navigator->animationDuration()));
    });

    QSlider* stagger_slider = nullptr;
    QLabel* stagger_value = nullptr;
    inspector.layout->addWidget(
        SliderField(inspector.panel, QStringLiteral("逐项延迟 Stagger"), 0, 80, &stagger_slider, &stagger_value));
    stagger_slider->setObjectName(QStringLiteral("radial-v1-stagger-slider"));
    stagger_slider->setSingleStep(5);
    stagger_slider->setValue(navigator->staggerMs());
    stagger_value->setText(QStringLiteral("%1 ms").arg(navigator->staggerMs()));
    connect(stagger_slider, &QSlider::valueChanged, this, [navigator, stagger_value](int value) {
        navigator->setStaggerMs(value);
        stagger_value->setText(QStringLiteral("%1 ms").arg(navigator->staggerMs()));
    });

    Md3Switch* outside_switch = nullptr;
    inspector.layout->addWidget(SwitchRow(inspector.panel, QStringLiteral("点击外部收起"), &outside_switch));
    outside_switch->setObjectName(QStringLiteral("radial-v1-outside-switch"));
    outside_switch->setChecked(navigator->dismissOnOutsideClick());
    connect(outside_switch, &QAbstractButton::clicked, this,
            [navigator](bool checked) { navigator->setDismissOnOutsideClick(checked); });

    inspector.layout->addStretch(1);
    auto* hint =
        new QLabel(QStringLiteral("旋转半径与按钮尺寸互相约束，避免按钮超出边界；样式跟随当前主题。"), inspector.panel);
    hint->setObjectName(QStringLiteral("donut-status"));
    hint->setWordWrap(true);
    inspector.layout->addWidget(hint);
    layout->addWidget(inspector.scroll, 0);
    return page;
}

QWidget* RingPage::BuildMultiRingTab() {
    auto* page = new QWidget(this);
    page->setObjectName(QStringLiteral("multi-ring-tab"));
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);

    auto* stage = new QFrame(page);
    stage->setObjectName(QStringLiteral("multi-ring-stage"));
    auto* stage_layout = new QVBoxLayout(stage);
    stage_layout->setContentsMargins(18, 18, 18, 18);
    stage_layout->setSpacing(12);

    auto* menu = new MultiRingMenu(stage);
    menu->setObjectName(QStringLiteral("multi-ring-menu"));
    menu->setMinimumSize(360, 360);
    stage_layout->addWidget(menu, 1);

    auto* status = new QLabel(
        QStringLiteral("点击中心开关展开/收起；内环控制键可旋转、设置、关闭；中环为可勾选项，外环为功能项"), stage);
    status->setObjectName(QStringLiteral("multi-ring-status"));
    status->setWordWrap(true);
    stage_layout->addWidget(status);
    layout->addWidget(stage, 1);

    struct ToggleSpec {
        const char* title;
        const char* tooltip;
        bool checked;
    };
    const ToggleSpec toggles[] = {
        {"对齐", "切换对齐吸附", false},  {"吸附", "切换网格吸附", true},  {"网格", "显示或隐藏网格", false},
        {"标尺", "显示或隐藏标尺", true}, {"预览", "切换预览模式", false}, {"锁定", "锁定当前布局", false},
    };
    for (const ToggleSpec& item : toggles) {
        const QString title = QString::fromUtf8(item.title);
        const int index = menu->AddButton(QPixmap(), title, QString::fromUtf8(item.tooltip), QVariant(title));
        menu->SetButtonCheckable(index, true);
        menu->SetButtonChecked(index, item.checked);
    }

    const QColor icon_color = palette().color(QPalette::WindowText);
    for (int i = 0; i < kDemoButtonCount; ++i) {
        const DemoButton& item = kDemoButtons[i];
        const QString title = QString::fromUtf8(item.title);
        const QPixmap icon = TintedIcon(QString::fromLatin1(item.icon), icon_color, 26);
        menu->AddButton(icon, title, QString::fromUtf8(item.tooltip), QVariant(title));
    }

    connect(menu, &MultiRingMenu::ButtonClicked, this, [menu, status](int index) {
        status->setText(QStringLiteral("ButtonClicked(%1)：%2").arg(index).arg(menu->ButtonTitle(index)));
    });
    connect(menu, &MultiRingMenu::ButtonToggled, this, [menu, status](int index, bool checked) {
        status->setText(QStringLiteral("ButtonToggled(%1, %2)：%3")
                            .arg(index)
                            .arg(checked ? QStringLiteral("true") : QStringLiteral("false"))
                            .arg(menu->ButtonTitle(index)));
    });
    connect(menu, &MultiRingMenu::ControlClicked, this, [menu, status](MultiRingMenu::ControlButton button) {
        status->setText(QStringLiteral("ControlClicked(%1)：%2，rotation=%3°")
                            .arg(ControlButtonName(button), ControlButtonLabel(button))
                            .arg(menu->RotationDegrees()));
    });
    connect(menu, &MultiRingMenu::OpenChanged, this, [status](bool open) {
        status->setText(open ? QStringLiteral("OpenChanged(true)：已展开")
                             : QStringLiteral("OpenChanged(false)：已收起"));
    });
    return page;
}

QWidget* RingPage::BuildBaguaTab() {
    auto* page = new QWidget(this);
    page->setObjectName(QStringLiteral("bagua-tab"));
    auto* layout = new QHBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(18);

    auto* stage = new QFrame(page);
    stage->setObjectName(QStringLiteral("bagua-stage"));
    auto* stage_layout = new QVBoxLayout(stage);
    stage_layout->setContentsMargins(18, 18, 18, 18);
    stage_layout->setSpacing(12);

    auto* wheel = new BaguaWheel(stage);
    wheel->setObjectName(QStringLiteral("bagua-wheel"));
    stage_layout->addWidget(wheel, 1);

    auto* status =
        new QLabel(QStringLiteral("平移坐标中心后按扇区旋转绘制：外圈刻度、二十四节气、八卦三爻与中心太极"), stage);
    status->setObjectName(QStringLiteral("bagua-status"));
    status->setWordWrap(true);
    stage_layout->addWidget(status);
    layout->addWidget(stage, 1);

    Inspector inspector = MakeInspector(page, QStringLiteral("bagua-inspector"));
    inspector.layout->addWidget(MakeSectionTitle(QStringLiteral("旋转与显示"), inspector.panel));

    QSlider* speed_slider = nullptr;
    QLabel* speed_value = nullptr;
    inspector.layout->addWidget(
        SliderField(inspector.panel, QStringLiteral("旋转速度 Speed"), 0, 60, &speed_slider, &speed_value));
    speed_slider->setObjectName(QStringLiteral("bagua-speed-slider"));
    speed_slider->setValue(qRound(wheel->RotationSpeed()));
    speed_value->setText(QStringLiteral("%1 °/s").arg(qRound(wheel->RotationSpeed())));
    connect(speed_slider, &QSlider::valueChanged, this, [wheel, speed_value](int value) {
        wheel->SetRotationSpeed(value);
        speed_value->setText(QStringLiteral("%1 °/s").arg(qRound(wheel->RotationSpeed())));
    });

    Md3Switch* auto_switch = nullptr;
    inspector.layout->addWidget(SwitchRow(inspector.panel, QStringLiteral("自动旋转 AutoRotate"), &auto_switch));
    auto_switch->setObjectName(QStringLiteral("bagua-auto-switch"));
    auto_switch->setChecked(wheel->AutoRotate());
    connect(auto_switch, &QAbstractButton::clicked, this, [wheel](bool checked) { wheel->SetAutoRotate(checked); });

    Md3Switch* solar_switch = nullptr;
    inspector.layout->addWidget(SwitchRow(inspector.panel, QStringLiteral("二十四节气 SolarTerms"), &solar_switch));
    solar_switch->setObjectName(QStringLiteral("bagua-solar-switch"));
    solar_switch->setChecked(wheel->ShowSolarTerms());
    connect(solar_switch, &QAbstractButton::clicked, this,
            [wheel](bool checked) { wheel->SetShowSolarTerms(checked); });

    Md3Switch* trigram_switch = nullptr;
    inspector.layout->addWidget(SwitchRow(inspector.panel, QStringLiteral("八卦 Trigrams"), &trigram_switch));
    trigram_switch->setObjectName(QStringLiteral("bagua-trigram-switch"));
    trigram_switch->setChecked(wheel->ShowTrigrams());
    connect(trigram_switch, &QAbstractButton::clicked, this,
            [wheel](bool checked) { wheel->SetShowTrigrams(checked); });

    Md3Switch* earlier_switch = nullptr;
    inspector.layout->addWidget(SwitchRow(inspector.panel, QStringLiteral("先天八卦 EarlierHeaven"), &earlier_switch));
    earlier_switch->setObjectName(QStringLiteral("bagua-earlier-switch"));
    earlier_switch->setChecked(wheel->IsEarlierHeaven());
    connect(earlier_switch, &QAbstractButton::clicked, this, [wheel, status](bool checked) {
        wheel->SetEarlierHeaven(checked);
        status->setText(checked ? QStringLiteral("先天八卦：乾南坤北、离东坎西；平移坐标中心后按扇区旋转绘制")
                                : QStringLiteral("后天八卦：离南坎北、震东兑西；平移坐标中心后按扇区旋转绘制"));
    });

    Md3Switch* traditional_switch = nullptr;
    inspector.layout->addWidget(
        SwitchRow(inspector.panel, QStringLiteral("传统五行色 TraditionalColors"), &traditional_switch));
    traditional_switch->setObjectName(QStringLiteral("bagua-traditional-switch"));
    traditional_switch->setChecked(wheel->UseTraditionalColors());
    connect(traditional_switch, &QAbstractButton::clicked, this,
            [wheel](bool checked) { wheel->SetUseTraditionalColors(checked); });

    inspector.layout->addStretch(1);
    auto* hint = new QLabel(
        QStringLiteral("绘制顺序：translate 到圆心 → rotate 到扇区角度 → 在统一的顶部局部坐标里画弧线和文字。"),
        inspector.panel);
    hint->setObjectName(QStringLiteral("donut-status"));
    hint->setWordWrap(true);
    inspector.layout->addWidget(hint);
    layout->addWidget(inspector.scroll, 0);
    return page;
}

QWidget* RingPage::BuildStage(QWidget* parent) {
    auto* stage = new QFrame(parent);
    stage->setObjectName(QStringLiteral("donut-stage"));

    auto* layout = new QVBoxLayout(stage);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(12);

    menu_ = new donut::DonutMenu(stage);
    menu_->setObjectName(QStringLiteral("donut-menu"));
    layout->addWidget(menu_, 1, Qt::AlignCenter);

    status_ = new QLabel(QStringLiteral("把鼠标移到切片上、点中心圆、右键切片，事件都会在这里回显"), stage);
    status_->setObjectName(QStringLiteral("donut-status"));
    status_->setWordWrap(true);
    layout->addWidget(status_, 0);
    return stage;
}

QWidget* RingPage::BuildPanel(QWidget* parent) {
    auto* scroll = new QScrollArea(parent);
    scroll->setObjectName(QStringLiteral("donut-scroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setFixedWidth(368);

    auto* panel = new QWidget(scroll);
    panel->setObjectName(QStringLiteral("donut-panel"));
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(12);

    // --- Items：切片数据 ---
    layout->addWidget(MakeSectionTitle(QStringLiteral("切片数据 Items"), panel));
    preset_combo_ = new QComboBox(panel);
    preset_combo_->setObjectName(QStringLiteral("donut-preset-combo"));
    preset_combo_->addItem(QStringLiteral("6 项（含分组、含禁用）"));
    preset_combo_->addItem(QStringLiteral("3 项"));
    preset_combo_->addItem(QStringLiteral("1 项"));
    preset_combo_->addItem(QStringLiteral("10 项（两组、含禁用）"));
    layout->addWidget(preset_combo_);

    // --- 尺寸与透明度 ---
    layout->addWidget(MakeSectionTitle(QStringLiteral("尺寸与透明度"), panel));
    layout->addWidget(SliderField(panel, QStringLiteral("外半径 OuterRadius"), 100, 240, &outer_radius_slider_,
                                  &outer_radius_value_));
    outer_radius_slider_->setObjectName(QStringLiteral("donut-outer-slider"));
    layout->addWidget(
        SliderField(panel, QStringLiteral("中心洞比例 HoleRatio"), 200, 750, &hole_ratio_slider_, &hole_ratio_value_));
    hole_ratio_slider_->setObjectName(QStringLiteral("donut-hole-slider"));
    layout->addWidget(SliderField(panel, QStringLiteral("切片不透明度 SliceOpacity"), 200, 1000, &slice_opacity_slider_,
                                  &slice_opacity_value_));
    slice_opacity_slider_->setObjectName(QStringLiteral("donut-opacity-slider"));

    // --- 中心文案 ---
    layout->addWidget(MakeSectionTitle(QStringLiteral("中心文案"), panel));
    layout->addWidget(TextField(panel, QStringLiteral("标题 CenterTitle"), &center_title_edit_));
    center_title_edit_->setObjectName(QStringLiteral("donut-title-edit"));
    layout->addWidget(TextField(panel, QStringLiteral("副标题 CenterSubtitle"), &center_subtitle_edit_));
    center_subtitle_edit_->setObjectName(QStringLiteral("donut-subtitle-edit"));

    // --- 交互开关 ---
    layout->addWidget(MakeSectionTitle(QStringLiteral("交互开关"), panel));
    layout->addWidget(SwitchRow(panel, QStringLiteral("编辑模式 IsEditMode"), &edit_mode_switch_));
    edit_mode_switch_->setObjectName(QStringLiteral("donut-edit-switch"));
    layout->addWidget(SwitchRow(panel, QStringLiteral("允许右键编辑 AllowContextEdit"), &context_edit_switch_));
    context_edit_switch_->setObjectName(QStringLiteral("donut-context-switch"));
    layout->addWidget(SwitchRow(panel, QStringLiteral("预留子环 ReserveSubRing"), &sub_ring_switch_));
    sub_ring_switch_->setObjectName(QStringLiteral("donut-subring-switch"));

    // --- 配色 ---
    layout->addWidget(MakeSectionTitle(QStringLiteral("配色（点击取色）"), panel));
    color_buttons_.reserve(kColorCount);
    for (int i = 0; i < kColorCount; ++i) {
        QToolButton* button = nullptr;
        layout->addWidget(ColorField(panel, QString::fromUtf8(kColorProperties[i].title), &button));
        button->setMinimumWidth(126);
        color_buttons_.append(button);
        button->setObjectName(QStringLiteral("donut-color-%1").arg(i));
        connect(button, &QToolButton::clicked, this, [this, i]() { PickColor(i); });
    }

    // --- 演示动作 ---
    layout->addWidget(MakeSectionTitle(QStringLiteral("演示动作"), panel));
    auto* open_button = MakeActionButton(QStringLiteral("播放打开动画"), panel);
    auto* close_button = MakeActionButton(QStringLiteral("播放关闭动画"), panel);
    auto* pulse_button = MakeActionButton(QStringLiteral("中心脉冲"), panel);
    auto* progress_button = MakeActionButton(QStringLiteral("进度：开始"), panel);
    auto* success_button = MakeActionButton(QStringLiteral("进度：成功结束"), panel);
    auto* failure_button = MakeActionButton(QStringLiteral("进度：失败结束"), panel);
    auto* reset_button = MakeActionButton(QStringLiteral("恢复默认属性"), panel);
    // 每个动作按钮单独命名：funq 按名字定位控件，同名只能靠 -1/-2 后缀猜，改不了顺序就挂
    open_button->setObjectName(QStringLiteral("donut-open-button"));
    close_button->setObjectName(QStringLiteral("donut-close-button"));
    pulse_button->setObjectName(QStringLiteral("donut-pulse-button"));
    progress_button->setObjectName(QStringLiteral("donut-progress-button"));
    success_button->setObjectName(QStringLiteral("donut-success-button"));
    failure_button->setObjectName(QStringLiteral("donut-failure-button"));
    reset_button->setObjectName(QStringLiteral("donut-reset-button"));
    for (Md3Button* button :
         {open_button, close_button, pulse_button, progress_button, success_button, failure_button, reset_button}) {
        layout->addWidget(button);
    }

    layout->addStretch(1);
    auto* hint = new QLabel(QStringLiteral("编辑模式下拖动切片可以排序；分组切片向外移动会展开子环。"), panel);
    hint->setObjectName(QStringLiteral("donut-status"));
    hint->setWordWrap(true);
    layout->addWidget(hint);

    connect(preset_combo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int index) { ApplyPresetItems(index); });
    connect(outer_radius_slider_, &QSlider::valueChanged, this, [this](int value) {
        menu_->SetOuterRadius(value);
        outer_radius_value_->setText(QStringLiteral("%1 px").arg(value));
    });
    connect(hole_ratio_slider_, &QSlider::valueChanged, this, [this](int value) {
        menu_->SetHoleRatio(value / double(kRatioScale));
        hole_ratio_value_->setText(QString::number(menu_->HoleRatio(), 'f', 2));
    });
    connect(slice_opacity_slider_, &QSlider::valueChanged, this, [this](int value) {
        menu_->SetSliceOpacity(value / double(kRatioScale));
        slice_opacity_value_->setText(QString::number(menu_->SliceOpacity(), 'f', 2));
    });
    connect(center_title_edit_, &QLineEdit::textEdited, this,
            [this](const QString& text) { menu_->SetCenterTitle(text); });
    connect(center_subtitle_edit_, &QLineEdit::textEdited, this,
            [this](const QString& text) { menu_->SetCenterSubtitle(text); });
    // clicked 只由用户操作发出：程序里 SetChecked 同步面板时不会回调回来
    connect(edit_mode_switch_, &QAbstractButton::clicked, this,
            [this](bool checked) { menu_->SetIsEditMode(checked); });
    connect(context_edit_switch_, &QAbstractButton::clicked, this,
            [this](bool checked) { menu_->SetAllowContextEdit(checked); });
    connect(sub_ring_switch_, &QAbstractButton::clicked, this,
            [this](bool checked) { menu_->SetReserveSubRing(checked); });

    connect(open_button, &QAbstractButton::clicked, this, [this]() {
        menu_->PlayOpenAnimation();
        SetStatus(QStringLiteral("PlayOpenAnimation：切片按 28ms 交错打开"));
    });
    connect(close_button, &QAbstractButton::clicked, this, [this]() {
        menu_->PlayCloseAnimation([this]() {
            menu_->PlayOpenAnimation();
            SetStatus(QStringLiteral("PlayCloseAnimation 回调：已经重新打开"));
        });
        SetStatus(QStringLiteral("PlayCloseAnimation：淡出后回调"));
    });
    connect(pulse_button, &QAbstractButton::clicked, this, [this]() {
        menu_->PulseCenter();
        SetStatus(QStringLiteral("PulseCenter：中心圆脉冲一次"));
    });
    connect(progress_button, &QAbstractButton::clicked, this, [this]() { StartProgress(); });
    connect(success_button, &QAbstractButton::clicked, this,
            [this]() { FinishProgress(donut::DonutMenu::DonutProgressOutcome::Succeeded, QStringLiteral("成功")); });
    connect(failure_button, &QAbstractButton::clicked, this,
            [this]() { FinishProgress(donut::DonutMenu::DonutProgressOutcome::Failed, QStringLiteral("失败")); });
    connect(reset_button, &QAbstractButton::clicked, this, [this]() {
        preset_combo_->setCurrentIndex(0);
        ApplyDefaults();
    });

    scroll->setWidget(panel);
    return scroll;
}

void RingPage::WireMenuSignals() {
    connect(menu_, &donut::DonutMenu::SegmentInvoked, this, [this](int index) {
        SetStatus(QStringLiteral("SegmentInvoked(%1)：%2").arg(index).arg(SegmentLabel(menu_, index)));
    });
    connect(menu_, &donut::DonutMenu::SubSegmentInvoked, this, [this](int group, int sub) {
        const QVector<donut::DonutItem>& items = menu_->Items();
        QString label = QStringLiteral("越界");
        if (group >= 0 && group < items.size() && items[group].children && sub >= 0 &&
            sub < items[group].children->size())
            label = items[group].children->at(sub).label;
        SetStatus(QStringLiteral("SubSegmentInvoked(%1, %2)：%3/%4")
                      .arg(group)
                      .arg(sub)
                      .arg(SegmentLabel(menu_, group), label));
    });
    connect(menu_, &donut::DonutMenu::SegmentContextRequested, this, [this](int index) {
        SetStatus(QStringLiteral("SegmentContextRequested(%1)：%2").arg(index).arg(SegmentLabel(menu_, index)));
    });
    connect(menu_, &donut::DonutMenu::SubSegmentContextRequested, this, [this](int group, int sub) {
        SetStatus(QStringLiteral("SubSegmentContextRequested(%1, %2)").arg(group).arg(sub));
    });
    connect(menu_, &donut::DonutMenu::CenterInvoked, this,
            [this]() { SetStatus(QStringLiteral("CenterInvoked：%1").arg(menu_->CenterTitle())); });
    connect(menu_, &donut::DonutMenu::SegmentDragStarted, this, [this](int index, QPoint) {
        SetStatus(QStringLiteral("SegmentDragStarted(%1)：%2").arg(index).arg(SegmentLabel(menu_, index)));
    });
    connect(menu_, &donut::DonutMenu::ProgressCancelRequested, this, [this]() {
        progress_timer_->stop();
        menu_->LeaveProgressMode();
        SetStatus(QStringLiteral("ProgressCancelRequested：退出进度模式"));
    });
    connect(menu_, &donut::DonutMenu::ProgressClicked, this,
            [this]() { SetStatus(QStringLiteral("ProgressClicked：进度环被点了一下")); });
}

void RingPage::ApplyDefaults() {
    menu_->SetItems(PresetItems(preset_combo_->currentIndex()));
    menu_->SetOuterRadius(150.0);
    menu_->SetHoleRatio(0.42);
    menu_->SetSliceOpacity(0.96);
    menu_->SetCenterTitle(QStringLiteral("开始"));
    menu_->SetCenterSubtitle(QStringLiteral("Esc 关闭"));
    menu_->SetIsEditMode(false);
    menu_->SetAllowContextEdit(true);
    menu_->SetReserveSubRing(false);
    for (int i = 0; i < kColorCount; ++i) {
        (menu_->*kColorProperties[i].set)(kColorProperties[i].fallback);
    }
    SyncPanelFromMenu();
    menu_->PlayOpenAnimation();
    SetStatus(QStringLiteral("已恢复默认属性"));
}

void RingPage::ApplyPresetItems(int preset) {
    menu_->SetItems(PresetItems(preset));
    menu_->PlayOpenAnimation();
    SetStatus(QStringLiteral("SetItems：%1 个切片").arg(menu_->Items().size()));
}

void RingPage::SyncPanelFromMenu() {
    outer_radius_slider_->setValue(qRound(menu_->OuterRadius()));
    hole_ratio_slider_->setValue(qRound(menu_->HoleRatio() * kRatioScale));
    slice_opacity_slider_->setValue(qRound(menu_->SliceOpacity() * kRatioScale));
    outer_radius_value_->setText(QStringLiteral("%1 px").arg(qRound(menu_->OuterRadius())));
    hole_ratio_value_->setText(QString::number(menu_->HoleRatio(), 'f', 2));
    slice_opacity_value_->setText(QString::number(menu_->SliceOpacity(), 'f', 2));

    center_title_edit_->setText(menu_->CenterTitle());
    center_subtitle_edit_->setText(menu_->CenterSubtitle());

    edit_mode_switch_->setChecked(menu_->IsEditMode());
    context_edit_switch_->setChecked(menu_->AllowContextEdit());
    sub_ring_switch_->setChecked(menu_->ReserveSubRing());

    for (int i = 0; i < color_buttons_.size(); ++i) {
        const QColor color = (menu_->*kColorProperties[i].get)();
        color_buttons_[i]->setText(HexText(color));
        color_buttons_[i]->setIcon(SwatchIcon(color));
    }
}

void RingPage::PickColor(int index) {
    if (index < 0 || index >= kColorCount)
        return;

    const ColorProperty& property = kColorProperties[index];
    const QColor current = (menu_->*property.get)();
    const QColor picked =
        QColorDialog::getColor(current, this, QString::fromUtf8(property.title), QColorDialog::ShowAlphaChannel);
    if (!picked.isValid())
        return;

    (menu_->*property.set)(picked);
    color_buttons_[index]->setText(HexText(picked));
    color_buttons_[index]->setIcon(SwatchIcon(picked));
    SetStatus(QStringLiteral("%1 = %2").arg(QString::fromUtf8(property.title), HexText(picked)));
}

void RingPage::StartProgress() {
    if (menu_->IsInProgressMode()) {
        SetStatus(QStringLiteral("已经在进度模式里了"));
        return;
    }

    progress_value_ = 0.0;
    menu_->BeginProgress();
    menu_->SetProgress(progress_value_);
    progress_timer_->start();
    SetStatus(QStringLiteral("BeginProgress：每 50ms 加 6%，到 100% 自动成功"));
}

void RingPage::FinishProgress(donut::DonutMenu::DonutProgressOutcome outcome, const QString& text) {
    progress_timer_->stop();
    if (!menu_->IsInProgressMode()) {
        SetStatus(QStringLiteral("当前不在进度模式，先点「进度：开始」"));
        return;
    }

    menu_->CompleteProgress(outcome,
                            [this, text]() { SetStatus(QStringLiteral("CompleteProgress 回调：%1").arg(text)); });
    SetStatus(QStringLiteral("CompleteProgress：%1").arg(text));
}

void RingPage::SetStatus(const QString& text) {
    status_->setText(text);
}
