#pragma once

// Tiny 3x5 bitmap HUD font (digits + A-Z) drawn as solid Sprite quads — the engine
// primitive that replaces the kFont tables copy-pasted across the demo games (flappy,
// knockdown, platformer, mario, harvest). Deliberately a debug/HUD font: caps-only,
// no kerning, no atlas — don't grow it into a typography system.
//
// Metrics: a glyph cell is 3x5 at `px` per cell-pixel; the advance is 4*px (one px
// gap). Text draws left-to-right from `left` and DOWNWARD from `top` (y-up worlds).
// Centering (the harvest lesson): use text_width()/num_width() — the real pitch is
// 4*px, and guessing a smaller constant overflows every centered label.

#include <okn/render/sprite2d/sprite_batch.hpp>

namespace okn::render::sprite2d {

namespace bitmap_font_detail {

inline constexpr const char* kDigits[10][5] = {
    {"###","# #","# #","# #","###"},{" # ","## "," # "," # ","###"},{"###","  #","###","#  ","###"},
    {"###","  #","###","  #","###"},{"# #","# #","###","  #","  #"},{"###","#  ","###","  #","###"},
    {"###","#  ","###","# #","###"},{"###","  #"," # "," # "," # "},{"###","# #","###","# #","###"},
    {"###","# #","###","  #","###"}};

inline constexpr const char* kUpper[26][5] = {
    {"###","# #","###","# #","# #"},{"## ","# #","## ","# #","## "},{"###","#  ","#  ","#  ","###"},
    {"## ","# #","# #","# #","## "},{"###","#  ","## ","#  ","###"},{"###","#  ","## ","#  ","#  "},
    {"###","#  ","# #","# #","###"},{"# #","# #","###","# #","# #"},{"###"," # "," # "," # ","###"},
    {"###","  #","  #","# #"," # "},{"# #","# #","## ","# #","# #"},{"#  ","#  ","#  ","#  ","###"},
    {"# #","###","# #","# #","# #"},{"# #","###","###","###","# #"},{"###","# #","# #","# #","###"},
    {"###","# #","###","#  ","#  "},{"###","# #","# #","###","  #"},{"###","# #","###","## ","# #"},
    {"###","#  ","###","  #","###"},{"###"," # "," # "," # "," # "},{"# #","# #","# #","# #","###"},
    {"# #","# #","# #","# #"," # "},{"# #","# #","# #","###","# #"},{"# #","# #"," # ","# #","# #"},
    {"# #","# #"," # "," # "," # "},{"###","  #"," # ","#  ","###"}};

// The 3x5 rows for `ch` (digits + letters, lowercase folded to caps), or nullptr.
inline auto glyph(char ch) -> const char* const* {
    if (ch >= 'a' && ch <= 'z') { ch = static_cast<char>(ch - 32); }
    if (ch >= '0' && ch <= '9') { return kDigits[ch - '0']; }
    if (ch >= 'A' && ch <= 'Z') { return kUpper[ch - 'A']; }
    return nullptr;
}

} // namespace bitmap_font_detail

// Per-glyph advance (cell + 1px gap) — the real pitch of this font.
inline auto glyph_advance(float px) -> float { return 4.0f * px; }

// Width of a rendered string / number, for centering. Unknown glyphs still advance
// (they render as a space), so width == glyphs * advance.
inline auto text_width(const char* s, float px) -> float {
    int n = 0;
    for (const char* p = s; *p != '\0'; ++p) { ++n; }
    return static_cast<float>(n) * glyph_advance(px);
}
inline auto num_width(int n, float px) -> float {
    if (n < 0) { n = 0; }
    int cnt = 0;
    do { ++cnt; n /= 10; } while (n > 0 && cnt < 10);
    return static_cast<float>(cnt) * glyph_advance(px);
}

// One glyph at (left, top), px per cell-pixel, as solid untextured quads.
inline void draw_glyph(SpriteBatch& b, char ch, float left, float top, float px, Rgba8 col) {
    const char* const* g5 = bitmap_font_detail::glyph(ch);
    if (g5 == nullptr) { return; }
    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (g5[r][c] == '#') {
                Sprite s;
                s.position = {left + (static_cast<float>(c) + 0.5f) * px,
                              top - (static_cast<float>(r) + 0.5f) * px};
                s.size = {px, px};
                s.color = col;
                b.add(s);
            }
        }
    }
}

// Digits + A-Z (lowercase folded); unknown glyphs render as a space.
inline void draw_text(SpriteBatch& b, const char* s, float left, float top, float px, Rgba8 col) {
    for (const char* p = s; *p != '\0'; ++p) {
        draw_glyph(b, *p, left, top, px, col);
        left += glyph_advance(px);
    }
}

// Non-negative integer at (left, top). Negative values clamp to 0.
inline void draw_num(SpriteBatch& b, int n, float left, float top, float px, Rgba8 col) {
    if (n < 0) { n = 0; }
    int ds[10], cnt = 0;
    do { ds[cnt++] = n % 10; n /= 10; } while (n > 0 && cnt < 10);
    for (int i = cnt - 1; i >= 0; --i) {
        draw_glyph(b, static_cast<char>('0' + ds[i]), left, top, px, col);
        left += glyph_advance(px);
    }
}

} // namespace okn::render::sprite2d
