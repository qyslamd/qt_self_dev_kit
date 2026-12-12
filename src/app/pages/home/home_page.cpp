#include "home_page.h"

#include <QLabel>
#include <QVBoxLayout>

HomePage::HomePage(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("home-page"));
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    auto* label = new QLabel(QStringLiteral("首页"), this);
    label->setObjectName(QStringLiteral("page-placeholder"));
    label->setAlignment(Qt::AlignCenter);
    layout->addWidget(label);
}
