#include "big_text.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <unordered_map>

namespace {

constexpr int kGlyphRows = 5;
constexpr int kGlyphGap = 2;    // 字形之间空几列
constexpr int kSideMargin = 5;  // 网格左右留白，扫光从留白里进出
constexpr float kSweepPeriod = 3.2f;
constexpr float kSweepTravel = 2.4f;

using Glyph5 = std::array<std::string, kGlyphRows>;

// 5 行块状字表：'#' 是墨，字符宽度不等（I 宽 1，M/W 宽 5）。
// 每格按 1 列 x 1 行画，格子是方的，字也就是方的。
const std::unordered_map<char, Glyph5>& FontMap() {
    static const std::unordered_map<char, Glyph5> kFont = {
        {'A', {".##.", "#..#", "####", "#..#", "#..#"}},
        {'B', {"###.", "#..#", "###.", "#..#", "###."}},
        {'C', {".###", "#...", "#...", "#...", ".###"}},
        {'D', {"###.", "#..#", "#..#", "#..#", "###."}},
        {'E', {"####", "#...", "###.", "#...", "####"}},
        {'F', {"####", "#...", "###.", "#...", "#..."}},
        {'G', {".###", "#...", "#.##", "#..#", ".###"}},
        {'H', {"#..#", "#..#", "####", "#..#", "#..#"}},
        {'I', {"#", "#", "#", "#", "#"}},
        {'J', {"...#", "...#", "...#", "#..#", ".##."}},
        {'K', {"#..#", "#.#.", "##..", "#.#.", "#..#"}},
        {'L', {"#...", "#...", "#...", "#...", "####"}},
        {'M', {"#...#", "##.##", "#.#.#", "#...#", "#...#"}},
        {'N', {"#...#", "##..#", "#.#.#", "#..##", "#...#"}},
        {'O', {".##.", "#..#", "#..#", "#..#", ".##."}},
        {'P', {"###.", "#..#", "###.", "#...", "#..."}},
        {'Q', {".##.", "#..#", "#..#", "#.#.", ".#.#"}},
        {'R', {"###.", "#..#", "###.", "#.#.", "#..#"}},
        {'S', {".###", "#...", ".##.", "...#", "###."}},
        {'T', {"#####", "..#..", "..#..", "..#..", "..#.."}},
        {'U', {"#..#", "#..#", "#..#", "#..#", ".##."}},
        {'V', {"#...#", "#...#", "#...#", ".#.#.", "..#.."}},
        {'W', {"#...#", "#...#", "#.#.#", "##.##", "#...#"}},
        {'X', {"#...#", ".#.#.", "..#..", ".#.#.", "#...#"}},
        {'Y', {"#...#", ".#.#.", "..#..", "..#..", "..#.."}},
        {'Z', {"####", "...#", "..#.", ".#..", "####"}},
        {'0', {"###", "#.#", "#.#", "#.#", "###"}},
        {'1', {".#.", "##.", ".#.", ".#.", "###"}},
        {'2', {"###", "..#", "###", "#..", "###"}},
        {'3', {"###", "..#", ".##", "..#", "###"}},
        {'4', {"#.#", "#.#", "###", "..#", "..#"}},
        {'5', {"###", "#..", "###", "..#", "###"}},
        {'6', {"###", "#..", "###", "#.#", "###"}},
        {'7', {"###", "..#", "..#", "..#", "..#"}},
        {'8', {"###", "#.#", "###", "#.#", "###"}},
        {'9', {"###", "#.#", "###", "..#", "###"}},
        {'.', {".", ".", ".", ".", "#"}},
        {',', {".", ".", ".", "#", "#"}},
        {'!', {"#", "#", "#", ".", "#"}},
        {'?', {"###", "..#", ".##", "...", ".#."}},
        {'\'', {"#", "#", ".", ".", "."}},
        {':', {".", "#", ".", "#", "."}},
        {'-', {"...", "...", "###", "...", "..."}},
        {'+', {"...", ".#.", "###", ".#.", "..."}},
        {'=', {"...", "###", "...", "###", "..."}},
        {'/', {"..#", "..#", ".#.", "#..", "#.."}},
        {'_', {"...", "...", "...", "...", "###"}},
        {' ', {".."}},
    };
    return kFont;
}

// 网格上取字形墨，越界算空
int InkAt(const std::vector<uint8_t>& kind, int width, int c, int r) {
    if (c < 0 || c >= width || r < 0 || r >= 8) {
        return 0;
    }
    return kind[r * width + c] == 2 ? 1 : 0;
}

}  // namespace

BigText::BigText(const QString& text) {
    BuildKind(text);
}

void BigText::BuildKind(const QString& text) {
    std::vector<Glyph5> glyphs;
    for (const QChar& ch : text) {
        const char upper = static_cast<char>(ch.toUpper().toLatin1());
        auto it = FontMap().find(upper);
        if (it != FontMap().end()) {
            glyphs.push_back(it->second);
        }
    }

    int span = 0;
    for (const Glyph5& glyph : glyphs) {
        span += static_cast<int>(glyph[0].size()) + kGlyphGap;
    }
    if (span > 0) {
        span -= kGlyphGap;
    }

    width_ = std::max(1, span + 2 * kSideMargin);
    kind_.assign(static_cast<size_t>(width_) * height_, 0);
    step_.assign(static_cast<size_t>(width_) * height_, 0);
    color_.assign(static_cast<size_t>(width_) * height_, 0);

    if (glyphs.empty()) {
        sweep_left_ = 0;
        sweep_right_ = width_ - 1;
        return;
    }

    // 上留 1 行、下留 2 行：阴影要落在字形右下方
    const int x0 = kSideMargin;
    const int y0 = 1;
    int x = x0;
    for (const Glyph5& glyph : glyphs) {
        for (int row = 0; row < kGlyphRows; ++row) {
            const std::string& line = glyph[row];
            for (int col = 0; col < static_cast<int>(line.size()); ++col) {
                if (line[col] == '#') {
                    kind_[static_cast<size_t>(y0 + row) * width_ + x + col] = 2;
                }
            }
        }
        x += static_cast<int>(glyph[0].size()) + kGlyphGap;
    }

    // 阴影：字形轮廓向右下挪半格，空格按左上角四邻接的边决定要不要画点
    for (int r = 0; r < height_; ++r) {
        for (int c = 0; c < width_; ++c) {
            const size_t k = static_cast<size_t>(r) * width_ + c;
            if (kind_[k] == 2) {
                continue;
            }
            const int a = InkAt(kind_, width_, c - 1, r - 1);
            const int b = InkAt(kind_, width_, c, r - 1);
            const int d = InkAt(kind_, width_, c - 1, r);
            const int edges = (a != b ? 1 : 0) | (d ? 2 : 0) | (a != d ? 4 : 0) | (b ? 8 : 0);
            if (edges != 0) {
                kind_[k] = 1;
            }
        }
    }

    sweep_left_ = x0 - 4;
    sweep_right_ = x0 + span + 4;
}

void BigText::Update(double t) {
    // 扫光匀速穿过，穿完在外面歇着；t = 0 时静止
    float u = std::fmod(static_cast<float>(t) - 0.5f, kSweepPeriod);
    if (u < 0.0f) {
        u += kSweepPeriod;
    }
    u /= kSweepTravel;
    const float sweep =
        u < 1.0f ? static_cast<float>(sweep_left_) + static_cast<float>(sweep_right_ - sweep_left_) * u : -99.0f;

    for (int r = 0; r < height_; ++r) {
        for (int c = 0; c < width_; ++c) {
            const size_t k = static_cast<size_t>(r) * width_ + c;
            const uint8_t kind = kind_[k];
            if (kind == 2) {
                // 扫光斜着走：列坐标加上行号的偏移再比距离
                const float d = std::abs(static_cast<float>(c) + 1.2f * static_cast<float>(r) - sweep);
                if (d < 1.2f) {
                    step_[k] = 3;
                    color_[k] = kSweep;
                } else if (d < 2.4f) {
                    step_[k] = 3;
                    color_[k] = kInkTrail;
                } else {
                    step_[k] = 3;
                    color_[k] = kInk;
                }
            } else if (kind == 1) {
                step_[k] = 1;
                color_[k] = kShadow;
            } else {
                step_[k] = 0;
                color_[k] = kShadow;
            }
        }
    }
}
