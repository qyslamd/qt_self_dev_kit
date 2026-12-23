#ifndef QWIDGET_NEW_UI_PAGES_ABOUT_BIG_TEXT_H_
#define QWIDGET_NEW_UI_PAGES_ABOUT_BIG_TEXT_H_

#include <QString>
#include <cstdint>
#include <vector>

// 半色调大字：5 行块状字体落在 8 行网格上，带右下双层阴影与横向扫光。
//
// 只产 (step, color) 两个缓冲，不碰任何具体颜色；渲染方按主题把 color 槽
// 映射成 QPalette 里的颜色。网格宽度随文案长度变化，高度固定 8 行。
class BigText {
public:
    // 颜色槽：渲染方负责映射
    enum ColorSlot {
        kShadow = 0,    // 阴影点
        kInk = 1,       // 字形本体
        kInkTrail = 2,  // 扫光拖尾
        kSweep = 3,     // 扫光峰值
        kColorCount = 4,
    };

    explicit BigText(const QString& text);

    int Width() const { return width_; }
    int Height() const { return height_; }

    // 扫光随时间平移；t 是秒，同一 t 永远得到同一帧
    void Update(double t);

    const std::vector<uint8_t>& Step() const { return step_; }
    const std::vector<uint8_t>& Colors() const { return color_; }

private:
    void BuildKind(const QString& text);

    int width_ = 1;
    int height_ = 8;
    std::vector<uint8_t> kind_;  // 0 空 / 1 阴影 / 2 字形墨
    std::vector<uint8_t> step_;
    std::vector<uint8_t> color_;
    int sweep_left_ = 0;
    int sweep_right_ = 0;
};

#endif  // QWIDGET_NEW_UI_PAGES_ABOUT_BIG_TEXT_H_
