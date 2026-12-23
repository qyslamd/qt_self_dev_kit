#ifndef QWIDGET_NEW_UI_SHARED_DESIGN_TOKENS_H_
#define QWIDGET_NEW_UI_SHARED_DESIGN_TOKENS_H_

// 设计令牌：间距、圆角、字号、动效时长的唯一出处。
//
// 颜色语义已经迁到 MD3：shared/md3_palette.* 生成 Md3Palette，
// 主题、QSS 与自绘控件都从 Md3Palette 取色；这里只保留与颜色无关的尺度。
// QSS 里用 @space-* / @radius-* / @font-* 引用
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
constexpr int kRadiusXs = 4;  // 面板内小按钮、徽章这类紧凑控件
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

}  // namespace design_tokens

#endif  // QWIDGET_NEW_UI_SHARED_DESIGN_TOKENS_H_
