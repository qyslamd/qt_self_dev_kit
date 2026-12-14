#include "banner.h"

#include "shared/design_tokens.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>
#include <QVariant>

QString BannerKindName(BannerKind kind) {
    switch (kind) {
    case BannerKind::kWarning:
        return QStringLiteral("warning");
    case BannerKind::kAction:
        return QStringLiteral("action");
    case BannerKind::kInfo:
    default:
        return QStringLiteral("info");
    }
}

BannerBar::BannerBar(const BannerSpec& spec, QWidget* parent) : QFrame(parent) {
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(design_tokens::kSpaceLg, design_tokens::kSpaceSm, design_tokens::kSpaceLg,
                               design_tokens::kSpaceSm);
    layout->setSpacing(design_tokens::kSpaceMd);

    text_ = new QLabel(this);
    text_->setObjectName(spec.id + QStringLiteral("-text"));
    text_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    layout->addWidget(text_, 1);

    for (int i = 0; i < spec.actions.size(); ++i) {
        const BannerAction& action = spec.actions.at(i);
        auto* button = new QPushButton(action.text, this);
        button->setObjectName(action.object_name.isEmpty() ? spec.id + QStringLiteral("-action-%1").arg(i)
                                                           : action.object_name);
        button->setCursor(Qt::PointingHandCursor);
        if (action.on_clicked) {
            connect(button, &QPushButton::clicked, this, action.on_clicked);
        }
        layout->addWidget(button);
    }

    Apply(spec);
}

void BannerBar::Apply(const BannerSpec& spec) {
    spec_ = spec;
    setObjectName(spec.id);
    setProperty("bannerKind", QVariant(BannerKindName(spec.kind)));
    text_->setText(spec.text);
    // 只有文字的横幅居中；带按钮的左对齐，按钮靠右
    text_->setAlignment(spec.actions.isEmpty() ? Qt::AlignCenter : (Qt::AlignLeft | Qt::AlignVCenter));
    style()->unpolish(this);
    style()->polish(this);
}

BannerHost::BannerHost(QWidget* parent) : QWidget(parent) {
    layout_ = new QVBoxLayout(this);
    layout_->setContentsMargins(0, 0, 0, 0);
    layout_->setSpacing(design_tokens::kSpaceXs);
    // 空的时候整体隐藏：否则布局里会留下一条间距
    setVisible(false);
}

void BannerHost::AddOrUpdate(const BannerSpec& spec) {
    if (spec.id.isEmpty()) {
        return;
    }
    if (BannerBar* existing = bars_.value(spec.id, nullptr)) {
        existing->Apply(spec);
        for (BannerSpec& item : specs_) {
            if (item.id == spec.id) {
                item = spec;
                break;
            }
        }
        return;
    }
    specs_.append(spec);
    bars_.insert(spec.id, new BannerBar(spec, this));
    RebuildOrder();
}

void BannerHost::Remove(const QString& id) {
    BannerBar* bar = bars_.take(id);
    if (bar == nullptr) {
        return;
    }
    for (int i = 0; i < specs_.size(); ++i) {
        if (specs_.at(i).id == id) {
            specs_.removeAt(i);
            break;
        }
    }
    bar->hide();
    bar->deleteLater();
    RebuildOrder();
}

void BannerHost::SetContentMargins(const QMargins& margins) {
    layout_->setContentsMargins(margins);
}

void BannerHost::SetGrowth(BannerGrowth growth) {
    if (growth_ == growth) {
        return;
    }
    growth_ = growth;
    RebuildOrder();
}

void BannerHost::RebuildOrder() {
    // 布局项只是摆放记录，takeAt 不会改父对象，重新 addWidget 即可
    while (layout_->count() > 0) {
        delete layout_->takeAt(0);
    }
    if (growth_ == BannerGrowth::kDown) {
        for (const BannerSpec& spec : specs_) {
            layout_->addWidget(bars_.value(spec.id));
        }
    } else {
        for (int i = specs_.size() - 1; i >= 0; --i) {
            layout_->addWidget(bars_.value(specs_.at(i).id));
        }
    }
    setVisible(!specs_.isEmpty());
    emit changed();
}
