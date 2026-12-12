#ifndef QWIDGET_NEW_UI_PAGES_ABOUT_ABOUT_BANNER_H_
#define QWIDGET_NEW_UI_PAGES_ABOUT_ABOUT_BANNER_H_

#include "pages/about/big_text.h"

#include <QElapsedTimer>
#include <QString>
#include <QTimer>
#include <QWidget>

// 关于页顶部的自绘字标：BigText 的 (step, color) 缓冲画成圆点。
// 颜色全部取自 QPalette，两套主题下不用另配一套色。
class AboutBanner : public QWidget {
    Q_OBJECT
    // 字标文案：外部工具（funq 等）靠它断言当前显示的是什么
    Q_PROPERTY(QString text READ Text WRITE SetText)
public:
    explicit AboutBanner(const QString& text, QWidget* parent = nullptr);

    QString Text() const { return text_; }
    void SetText(const QString& text);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    void ApplyPalette();

    QString text_;
    BigText scene_;
    QElapsedTimer clock_;
    QTimer tick_;
    QColor colors_[BigText::kColorCount];
};

#endif  // QWIDGET_NEW_UI_PAGES_ABOUT_ABOUT_BANNER_H_
