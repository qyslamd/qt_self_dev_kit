#include "toast_page.h"

#include "shared/toast.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

QLabel* MakeLabel(const QString& text, const QString& object_name, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    label->setObjectName(object_name);
    return label;
}

QPushButton* MakeToastButton(const QString& text, const QString& object_name, QWidget* parent) {
    auto* button = new QPushButton(text, parent);
    button->setObjectName(object_name);
    button->setCursor(Qt::PointingHandCursor);
    button->setFixedWidth(120);
    return button;
}

}  // namespace

ToastPage::ToastPage(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("toast-page"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 24);
    root->setSpacing(14);

    root->addWidget(MakeLabel(QStringLiteral("Toast 浮层"), QStringLiteral("toast-title"), this));
    auto* desc = MakeLabel(QStringLiteral("宿主是主窗口：浮层底部居中、淡入淡出、自动消失，"
                                          "不受页面布局裁剪。点击按钮查看四种定制样式。"),
                           QStringLiteral("toast-desc"), this);
    desc->setWordWrap(true);
    root->addWidget(desc);

    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("toast-card"));
    auto* card_layout = new QVBoxLayout(card);
    card_layout->setContentsMargins(18, 16, 18, 16);
    card_layout->setSpacing(12);
    card_layout->addWidget(MakeLabel(QStringLiteral("定制样式"), QStringLiteral("toast-section-title"), card));

    auto* row = new QHBoxLayout();
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(10);

    QWidget* host = window();
    auto* info = MakeToastButton(QStringLiteral("信息提示"), QStringLiteral("toast-info-button"), card);
    auto* success = MakeToastButton(QStringLiteral("成功提示"), QStringLiteral("toast-success-button"), card);
    auto* warning = MakeToastButton(QStringLiteral("警告提示"), QStringLiteral("toast-warning-button"), card);
    auto* error = MakeToastButton(QStringLiteral("错误提示"), QStringLiteral("toast-error-button"), card);

    connect(info, &QPushButton::clicked, this,
            [host]() { ShowToast(host, QStringLiteral("这是一条信息提示"), ToastKind::kInfo); });
    connect(success, &QPushButton::clicked, this,
            [host]() { ShowToast(host, QStringLiteral("操作已完成"), ToastKind::kSuccess); });
    connect(warning, &QPushButton::clicked, this,
            [host]() { ShowToast(host, QStringLiteral("请注意：参数可能不生效"), ToastKind::kWarning); });
    connect(error, &QPushButton::clicked, this,
            [host]() { ShowToast(host, QStringLiteral("保存失败，请重试"), ToastKind::kError); });

    row->addWidget(info);
    row->addWidget(success);
    row->addWidget(warning);
    row->addWidget(error);
    row->addStretch(1);
    card_layout->addLayout(row);

    auto* note = MakeLabel(QStringLiteral("实现：ToastOverlay 挂在宿主窗口上，QTimer 控制停留时间，"
                                          "QVariantAnimation 做淡入淡出；同一宿主只保留一个浮层，"
                                          "重复触发会更新文案并重新计时。"),
                           QStringLiteral("toast-note"), card);
    note->setWordWrap(true);
    card_layout->addWidget(note);

    root->addWidget(card);
    root->addStretch(1);
}
