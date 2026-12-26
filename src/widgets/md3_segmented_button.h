#ifndef QWIDGET_NEW_UI_WIDGETS_MD3_SEGMENTED_BUTTON_H_
#define QWIDGET_NEW_UI_WIDGETS_MD3_SEGMENTED_BUTTON_H_

#include "qt_self_dev_kit_export.h"
#include "theme/theme_style.h"

#include <QStringList>
#include <QVariantAnimation>
#include <QVector>
#include <QWidget>

// Material Design 3 分段按钮：透明容器 + outline 描边 + secondary-container 选中段，
// 分段数量由 labels 决定；每段宽度按文字和可选图标自适应，切换时滑块滑动过渡。
// 分 Normal（标准 40px 轨道）/ Compact（标题栏用压扁 32px）两档；图标与文字的关系可由 Content 控制。
class QT_SELF_DEV_KIT_API Md3SegmentedButton : public QWidget {
    Q_OBJECT
    Q_PROPERTY(int currentIndex READ CurrentIndex WRITE SetCurrentIndex NOTIFY CurrentIndexChanged)
    Q_PROPERTY(int count READ Count)
    Q_PROPERTY(bool compact READ IsCompact WRITE SetCompact NOTIFY SizeChanged)
    Q_PROPERTY(int contentMode READ ContentModeIndex WRITE SetContentModeIndex NOTIFY ContentChanged)
public:
    enum class Size {
        Normal,
        Compact,
    };
    Q_ENUM(Size)

    enum class Content {
        IconAndText,
        TextOnly,
        IconOnly,
    };
    Q_ENUM(Content)

    explicit Md3SegmentedButton(const QStringList& labels, QWidget* parent = nullptr);
    Md3SegmentedButton(const QStringList& labels, const QStringList& icons, QWidget* parent = nullptr);

    int CurrentIndex() const { return current_; }
    int Count() const { return static_cast<int>(labels_.size()); }
    // animate=false 用于按配置初始化；默认滑动过渡
    void SetCurrentIndex(int index, bool animate = true);

    void SetSize(Size size);
    Size GetSize() const { return size_; }
    bool IsCompact() const { return size_ == Size::Compact; }
    void SetCompact(bool compact);

    // 段内同时有图标和文字时的展示方式；缺少某项时自动回退到可用的那项
    void SetContent(Content content);
    Content GetContent() const { return content_; }
    int ContentModeIndex() const { return static_cast<int>(content_); }
    void SetContentModeIndex(int mode);

    QSize sizeHint() const override;

signals:
    void CurrentIndexChanged(int index);
    void SizeChanged();
    void ContentChanged();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    struct Metrics {
        int height = 44;
        int label_px = design_tokens::kFontBodyLarge;
        int label_padding = 24;
        int min_segment_width = 64;
        int icon_size = design_tokens::kIconSizeMd;
        int icon_text_gap = 8;
        int icon_only_width = 42;
        int separator_inset = 8;
        qreal inset = 2.0;
    };

    Metrics CurrentMetrics() const;
    void UpdateGeometry();
    void EffectiveContent(int index, bool* show_icon, bool* show_label) const;
    int IndexAt(const QPointF& pos) const;
    QRectF TrackRect() const;
    QRectF SegmentRect(int index) const;
    QRectF SegmentInnerRect(int index) const;
    // 连续位置对应的滑块矩形，用于段宽不相等时的滑动过渡
    QRectF IndicatorRect(qreal position) const;
    void StartAnimation();

    QStringList labels_;
    QStringList icons_;
    QVector<int> segment_widths_;
    QVariantAnimation animation_;
    Size size_ = Size::Normal;
    Content content_ = Content::IconAndText;
    int current_ = 0;
    int hovered_ = -1;
    // 当前高亮滑块的连续位置，动画期间连续变化
    qreal indicator_ = 0.0;
    bool focus_visible_ = false;
    bool pressed_ = false;
    int pressed_index_ = -1;
};

#endif  // QWIDGET_NEW_UI_WIDGETS_MD3_SEGMENTED_BUTTON_H_
