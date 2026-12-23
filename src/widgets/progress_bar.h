#ifndef QWIDGET_NEW_UI_SHARED_PROGRESS_BAR_H_
#define QWIDGET_NEW_UI_SHARED_PROGRESS_BAR_H_

#include "qt_self_dev_kit_export.h"

#include <QColor>
#include <QProgressBar>

class QPropertyAnimation;
class QVariantAnimation;

// 细长圆角进度条：数值变化用动画过渡，颜色默认取主题色。
// 配色不写死在 QSS 里，换主题时靠调色板变化事件重绘。
class QT_SELF_DEV_KIT_API ProgressBar : public QProgressBar {
    Q_OBJECT
    Q_PROPERTY(qreal animatedValue READ AnimatedValue WRITE SetAnimatedValue)
    Q_PROPERTY(bool useAnimation READ UseAnimation WRITE SetUseAnimation)
    Q_PROPERTY(bool paused READ IsPaused WRITE SetPaused)
    Q_PROPERTY(bool error READ IsError WRITE SetError)
    Q_PROPERTY(QColor barColor READ BarColor WRITE SetBarColor)
    Q_PROPERTY(QColor trackColor READ TrackColor WRITE SetTrackColor)
public:
    explicit ProgressBar(QWidget* parent = nullptr, bool use_animation = true);

    qreal AnimatedValue() const;
    void SetAnimatedValue(qreal value);
    bool UseAnimation() const;
    void SetUseAnimation(bool use_animation);
    bool IsPaused() const;
    void SetPaused(bool paused);
    bool IsError() const;
    void SetError(bool error);
    QColor BarColor() const;
    void SetBarColor(const QColor& color);
    QColor TrackColor() const;
    void SetTrackColor(const QColor& color);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void changeEvent(QEvent* event) override;
    QColor ResolvedBarColor() const;

    qreal animated_value_ = 0.0;
    bool use_animation_ = true;
    bool paused_ = false;
    bool error_ = false;
    QColor bar_color_;
    QColor track_color_;
    QPropertyAnimation* value_animation_ = nullptr;
};

// 不确定进度条：两段圆角条按不同节奏循环滑过
class QT_SELF_DEV_KIT_API IndeterminateProgressBar : public QProgressBar {
    Q_OBJECT
    Q_PROPERTY(bool running READ IsRunning WRITE SetRunning)
    Q_PROPERTY(QColor barColor READ BarColor WRITE SetBarColor)
public:
    explicit IndeterminateProgressBar(QWidget* parent = nullptr, bool start = true);

    bool IsRunning() const;
    void SetRunning(bool running);
    void Start();
    void Stop();
    QColor BarColor() const;
    void SetBarColor(const QColor& color);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    QVariantAnimation* animation_ = nullptr;
    qreal phase_ = 0.0;
    bool suspended_ = false;
    QColor bar_color_;
};

// 环形进度：轨道 + 圆头进度弧，可选中心百分比文字
class QT_SELF_DEV_KIT_API ProgressRing : public ProgressBar {
    Q_OBJECT
    Q_PROPERTY(int strokeWidth READ StrokeWidth WRITE SetStrokeWidth)
    Q_PROPERTY(bool showText READ ShowText WRITE SetShowText)
public:
    explicit ProgressRing(QWidget* parent = nullptr, bool use_animation = true);

    int StrokeWidth() const;
    void SetStrokeWidth(int width);
    bool ShowText() const;
    void SetShowText(bool show);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    int stroke_width_ = 7;
    bool show_text_ = false;
};

// 不确定环形进度：一段弧绕圈旋转并伸缩
class QT_SELF_DEV_KIT_API IndeterminateProgressRing : public QProgressBar {
    Q_OBJECT
    Q_PROPERTY(bool running READ IsRunning WRITE SetRunning)
    Q_PROPERTY(int strokeWidth READ StrokeWidth WRITE SetStrokeWidth)
    Q_PROPERTY(QColor barColor READ BarColor WRITE SetBarColor)
    Q_PROPERTY(QColor trackColor READ TrackColor WRITE SetTrackColor)
public:
    explicit IndeterminateProgressRing(QWidget* parent = nullptr, bool start = true);

    bool IsRunning() const;
    void SetRunning(bool running);
    void Start();
    void Stop();
    int StrokeWidth() const;
    void SetStrokeWidth(int width);
    QColor BarColor() const;
    void SetBarColor(const QColor& color);
    QColor TrackColor() const;
    void SetTrackColor(const QColor& color);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    QVariantAnimation* animation_ = nullptr;
    qreal phase_ = 0.0;
    bool suspended_ = false;
    int stroke_width_ = 5;
    QColor bar_color_;
    QColor track_color_;
};

#endif  // QWIDGET_NEW_UI_SHARED_PROGRESS_BAR_H_
