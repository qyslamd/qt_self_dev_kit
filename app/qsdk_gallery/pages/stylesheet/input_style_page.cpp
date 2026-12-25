#include "pages/stylesheet/input_style_page.h"

#include "pages/stylesheet/stylesheet_section.h"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDateTime>
#include <QDateTimeEdit>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QTextEdit>
#include <QTime>
#include <QTimeEdit>
#include <QVBoxLayout>
#include <QVariant>

InputStylePage::InputStylePage(QWidget* parent) : QWidget(parent) {
    InitUi();
}

void InputStylePage::InitUi() {
    setObjectName(QStringLiteral("input-style-page"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(16);

    // QLineEdit：默认、错误态、表单变体与禁用态
    QWidget* line_body = nullptr;
    auto* line_card = MakeStyleSheetSection(
        QStringLiteral("QLineEdit"),
        QStringLiteral(
            "默认输入框、error 属性错误态、role=\"form\" 表单变体、role=\"cellEditor\" 单元格编辑器与禁用态；"
            "聚焦时边框与底色随主题令牌变化。"),
        this, &line_body);
    auto* line_grid = new QGridLayout(line_body);
    line_grid->setContentsMargins(0, 0, 0, 0);
    line_grid->setHorizontalSpacing(12);
    line_grid->setVerticalSpacing(10);

    auto* line_default = new QLineEdit(line_body);
    line_default->setObjectName(QStringLiteral("stylesheet-line-edit"));
    line_default->setPlaceholderText(QStringLiteral("请输入内容"));
    auto* line_error = new QLineEdit(QStringLiteral("校验失败的输入"), line_body);
    line_error->setObjectName(QStringLiteral("stylesheet-line-edit-error"));
    line_error->setProperty("error", true);
    auto* line_form = new QLineEdit(line_body);
    line_form->setObjectName(QStringLiteral("stylesheet-line-edit-form"));
    line_form->setProperty("role", QStringLiteral("form"));
    line_form->setPlaceholderText(QStringLiteral("表单输入框"));
    auto* line_disabled = new QLineEdit(QStringLiteral("禁用输入框"), line_body);
    line_disabled->setObjectName(QStringLiteral("stylesheet-line-edit-disabled"));
    line_disabled->setEnabled(false);
    auto* line_cell = new QLineEdit(QStringLiteral("单元格编辑器"), line_body);
    line_cell->setObjectName(QStringLiteral("stylesheet-line-edit-cell"));
    line_cell->setProperty("role", QStringLiteral("cellEditor"));

    line_grid->addWidget(line_default, 0, 0);
    line_grid->addWidget(line_error, 0, 1);
    line_grid->addWidget(line_form, 1, 0);
    line_grid->addWidget(line_disabled, 1, 1);
    line_grid->addWidget(line_cell, 2, 0, 1, 2);
    line_grid->setColumnStretch(0, 1);
    line_grid->setColumnStretch(1, 1);

    // QComboBox：默认、已选与禁用态
    QWidget* combo_body = nullptr;
    auto* combo_card = MakeStyleSheetSection(
        QStringLiteral("QComboBox"),
        QStringLiteral("原生 QComboBox 的悬停、聚焦、下拉箭头与禁用态；弹出列表同样沿用当前主题的选中色。"), this,
        &combo_body);
    auto* combo_grid = new QGridLayout(combo_body);
    combo_grid->setContentsMargins(0, 0, 0, 0);
    combo_grid->setHorizontalSpacing(12);
    combo_grid->setVerticalSpacing(10);

    auto* combo_default = new QComboBox(combo_body);
    combo_default->setObjectName(QStringLiteral("stylesheet-combo-box"));
    combo_default->addItems({QStringLiteral("选项一"), QStringLiteral("选项二"), QStringLiteral("选项三")});
    auto* combo_selected = new QComboBox(combo_body);
    combo_selected->setObjectName(QStringLiteral("stylesheet-combo-box-selected"));
    combo_selected->addItems({QStringLiteral("列表项"), QStringLiteral("已选项"), QStringLiteral("另一项")});
    combo_selected->setCurrentIndex(1);
    auto* combo_disabled = new QComboBox(combo_body);
    combo_disabled->setObjectName(QStringLiteral("stylesheet-combo-box-disabled"));
    combo_disabled->addItems({QStringLiteral("禁用下拉框"), QStringLiteral("选项二")});
    combo_disabled->setEnabled(false);

    combo_grid->addWidget(combo_default, 0, 0);
    combo_grid->addWidget(combo_selected, 0, 1);
    combo_grid->addWidget(combo_disabled, 1, 0);
    combo_grid->setColumnStretch(0, 1);
    combo_grid->setColumnStretch(1, 1);

    // 微调框族：QAbstractSpinBox 统一外观
    QWidget* spin_body = nullptr;
    auto* spin_card = MakeStyleSheetSection(
        QStringLiteral("QSpinBox / QDoubleSpinBox / QDateEdit / QTimeEdit / QDateTimeEdit"),
        QStringLiteral("微调框族共用 QAbstractSpinBox 样式：透明底、1px 描边、悬停加深、聚焦 2px 主色，"
                       "上下按钮带独立悬停底色。"),
        this, &spin_body);
    auto* spin_grid = new QGridLayout(spin_body);
    spin_grid->setContentsMargins(0, 0, 0, 0);
    spin_grid->setHorizontalSpacing(12);
    spin_grid->setVerticalSpacing(10);

    auto* spin_box = new QSpinBox(spin_body);
    spin_box->setObjectName(QStringLiteral("stylesheet-spin-box"));
    spin_box->setRange(0, 100);
    spin_box->setValue(42);
    auto* double_spin = new QDoubleSpinBox(spin_body);
    double_spin->setObjectName(QStringLiteral("stylesheet-double-spin-box"));
    double_spin->setRange(0.0, 100.0);
    double_spin->setDecimals(2);
    double_spin->setValue(3.14);
    auto* date_edit = new QDateEdit(spin_body);
    date_edit->setObjectName(QStringLiteral("stylesheet-date-edit"));
    date_edit->setCalendarPopup(true);
    date_edit->setDate(QDate::currentDate());
    auto* time_edit = new QTimeEdit(spin_body);
    time_edit->setObjectName(QStringLiteral("stylesheet-time-edit"));
    time_edit->setTime(QTime(12, 30));
    auto* datetime_edit = new QDateTimeEdit(spin_body);
    datetime_edit->setObjectName(QStringLiteral("stylesheet-datetime-edit"));
    datetime_edit->setDateTime(QDateTime::currentDateTime());
    auto* disabled_spin = new QSpinBox(spin_body);
    disabled_spin->setObjectName(QStringLiteral("stylesheet-spin-box-disabled"));
    disabled_spin->setRange(0, 100);
    disabled_spin->setValue(10);
    disabled_spin->setEnabled(false);

    spin_grid->addWidget(spin_box, 0, 0);
    spin_grid->addWidget(double_spin, 0, 1);
    spin_grid->addWidget(date_edit, 1, 0);
    spin_grid->addWidget(time_edit, 1, 1);
    spin_grid->addWidget(datetime_edit, 2, 0);
    spin_grid->addWidget(disabled_spin, 2, 1);
    spin_grid->setColumnStretch(0, 1);
    spin_grid->setColumnStretch(1, 1);

    // QTextEdit / QPlainTextEdit：多行文本控件
    QWidget* text_body = nullptr;
    auto* text_card = MakeStyleSheetSection(QStringLiteral("QTextEdit / QPlainTextEdit"),
                                            QStringLiteral("多行文本控件的无边框圆角底色，聚焦时出现 1px 主色描边。"),
                                            this, &text_body);
    auto* text_layout = new QVBoxLayout(text_body);
    text_layout->setContentsMargins(0, 0, 0, 0);
    text_layout->setSpacing(10);

    auto* plain_edit = new QPlainTextEdit(text_body);
    plain_edit->setObjectName(QStringLiteral("stylesheet-plain-text-edit"));
    plain_edit->setPlainText(QStringLiteral("QPlainTextEdit：多行纯文本输入"));
    plain_edit->setMinimumHeight(84);
    auto* text_edit = new QTextEdit(text_body);
    text_edit->setObjectName(QStringLiteral("stylesheet-text-edit"));
    text_edit->setPlainText(QStringLiteral("QTextEdit：多行富文本输入"));
    text_edit->setMinimumHeight(84);
    text_layout->addWidget(plain_edit);
    text_layout->addWidget(text_edit);

    auto* first_row = new QHBoxLayout();
    first_row->setContentsMargins(0, 0, 0, 0);
    first_row->setSpacing(16);
    first_row->addWidget(line_card, 1);
    first_row->addWidget(combo_card, 1);
    root->addLayout(first_row);

    auto* second_row = new QHBoxLayout();
    second_row->setContentsMargins(0, 0, 0, 0);
    second_row->setSpacing(16);
    second_row->addWidget(spin_card, 1);
    second_row->addWidget(text_card, 1);
    root->addLayout(second_row);
    root->addStretch(1);
}
