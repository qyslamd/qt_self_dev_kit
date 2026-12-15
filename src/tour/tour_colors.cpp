#include "tour_colors.h"

#include <QApplication>
#include <QColor>
#include <QString>

namespace {

TourColorProvider& Provider() {
    static TourColorProvider provider;
    return provider;
}

}  // namespace

void SetTourColorProvider(TourColorProvider provider) {
    Provider() = std::move(provider);
}

QColor TourMaskColor() {
    if (Provider()) {
        return Provider()(TourColorRole::kMask);
    }
    return QColor(0, 0, 0, 128);
}

QColor TourBubbleColor() {
    if (Provider()) {
        return Provider()(TourColorRole::kBubble);
    }
    QColor color(0xF0, 0xF0, 0xF0);
    color.setAlpha(245);
    return color;
}

QColor TourAccentColor() {
    if (Provider()) {
        return Provider()(TourColorRole::kAccent);
    }
    const QColor configured(qApp != nullptr ? qApp->property("accentColor").toString() : QString());
    return configured.isValid() ? configured : QColor("#007ACC");
}
