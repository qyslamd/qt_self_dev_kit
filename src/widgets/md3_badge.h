#ifndef QWIDGET_NEW_UI_WIDGETS_MD3_BADGE_H_
#define QWIDGET_NEW_UI_WIDGETS_MD3_BADGE_H_

#include "qt_self_dev_kit_export.h"

#include <QColor>
#include <QString>
#include <QWidget>

class QFont;

// Material Design 3 徽章：小圆点（6px）与大号标签（16px 高、4px 横向内边距、全圆角）。
// 默认走 MD3 error / on-error（通知计数）；Warning / Neutral 为项目语义扩展，
// 分别使用 warning-container / secondary-container 的色调配对。
class QT_SELF_DEV_KIT_API Md3Badge : public QWidget {
    Q_OBJECT
    Q_PROPERTY(QString text READ Text WRITE SetText NOTIFY BadgeChanged)
    Q_PROPERTY(int variant READ VariantIndex WRITE SetVariantIndex NOTIFY BadgeChanged)
    Q_PROPERTY(int tone READ ToneIndex WRITE SetToneIndex NOTIFY BadgeChanged)
public:
    enum class Variant {
        Dot,
        Label,
    };
    Q_ENUM(Variant)

    enum class Tone {
        Error,
        Warning,
        Neutral,
    };
    Q_ENUM(Tone)

    explicit Md3Badge(const QString& text, QWidget* parent = nullptr);
    explicit Md3Badge(Variant variant, QWidget* parent = nullptr);

    void SetText(const QString& text);
    QString Text() const { return text_; }

    void SetVariant(Variant variant);
    Variant GetVariant() const { return variant_; }
    int VariantIndex() const { return static_cast<int>(variant_); }
    void SetVariantIndex(int index);

    void SetTone(Tone tone);
    Tone GetTone() const { return tone_; }
    int ToneIndex() const { return static_cast<int>(tone_); }
    void SetToneIndex(int index);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void BadgeChanged();

protected:
    void paintEvent(QPaintEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void UpdateGeometry();
    QFont LabelFont() const;
    QColor ContainerColor() const;
    QColor ContentColor() const;

    QString text_;
    Variant variant_ = Variant::Label;
    Tone tone_ = Tone::Error;
};

#endif  // QWIDGET_NEW_UI_WIDGETS_MD3_BADGE_H_
