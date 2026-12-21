#ifndef QWIDGET_NEW_UI_SHARED_DESIGN_TOKENS_H_
#define QWIDGET_NEW_UI_SHARED_DESIGN_TOKENS_H_

#include <QColor>

// 设计令牌：间距、圆角、字号、动效时长与语义色的唯一出处。
//
// 以前这些数是散着写的：开关旋钮 160ms、悬停按钮 220ms、引导 260ms、
// 点击反馈 90ms 各在一处，Toast 的三个语义色和反馈圆点的黄色是硬编码 hex。
// 现在统一收在这里，QSS 里用 @space-* / @radius-* / @font-* 引用
// （见 theme_style::ApplyStyleTokens），自绘控件直接读常量。
//
// 取值不是随便定的：间距一律 4 的倍数，字号只有四档，动效只有五档，
// 这样界面才"看起来是一套"。
namespace design_tokens {

// ---------- 间距 ----------
constexpr int kSpaceXs = 4;
constexpr int kSpaceSm = 8;
constexpr int kSpaceMd = 12;
constexpr int kSpaceLg = 18;
constexpr int kSpaceXl = 24;

// ---------- 圆角 ----------
constexpr int kRadiusSm = 6;
constexpr int kRadiusMd = 8;  // Windows 11 的窗口圆角半径在 100% 显示缩放下为 8 像素 (px)
constexpr int kRadiusLg = 12;

// ---------- 字号（像素）----------
constexpr int kFontCaption = 12;
constexpr int kFontBody = 13;
constexpr int kFontTitle = 16;
constexpr int kFontHeading = 20;

// ---------- 动效时长（毫秒）----------
constexpr int kDurationFast = 120;          // 悬停、按下这类即时反馈
constexpr int kDurationNormal = 160;        // 开关旋钮
constexpr int kDurationSlow = 220;          // 文字滑动、覆盖层
constexpr int kDurationGuide = 260;         // 引导遮罩的锚点移动
constexpr int kDurationClickFeedback = 90;  // 外部点击反馈实心圆保持时长
constexpr int kDurationFadeIn = 140;        // 浮层淡入
constexpr int kDurationFadeOut = 200;       // 浮层淡出

// ---------- 其它 ----------
constexpr int kMinTabWidth = 160;                 // 竖向标签的最小尺寸
constexpr int kSideExpandedWidth = kMinTabWidth;  // 垂直tab的宽度

// ---------- 语义色（深浅主题共用）----------
// 成功/警告/错误不跟着主题走，它们是"状态"而不是"外观"
inline QColor SuccessColor() {
    return QColor(0x16, 0xA3, 0x4A);
}
inline QColor WarningColor() {
    return QColor(0xD9, 0x77, 0x06);
}
inline QColor ErrorColor() {
    return QColor(0xDC, 0x26, 0x26);
}
inline QColor InfoColor() {
    return QColor(0x1F, 0x29, 0x33, 235);
}
// 外部驱动（funq）的点击反馈色：取强调色的互补色并拉开明度。
// 固定黄色在强调色也是黄/橙时会和底层融为一体；互补色保证和强调色区分，
// 深浅主题选不同明度让圆点在浅色或深色底上都醒目
inline QColor AutomationColor(const QColor& accent, bool dark_theme) {
    if (!accent.isValid()) {
        return QColor(0xFF, 0xD6, 0x0A);
    }
    int h = 0;
    int s = 0;
    int v = 0;
    int a = 0;
    accent.getHsv(&h, &s, &v, &a);
    if (h < 0) {
        // 灰度强调色没有色相，沿用原自动化黄的互补方向
        h = 45;
    }
    const int hue = (h + 180) % 360;
    const int saturation = qBound(200, s, 255);
    const int value = dark_theme ? 245 : 190;
    return QColor::fromHsv(hue, saturation, value);
}

}  // namespace design_tokens

#endif  // QWIDGET_NEW_UI_SHARED_DESIGN_TOKENS_H_
