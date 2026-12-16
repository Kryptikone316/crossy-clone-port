// Software drawing: a 0xAARRGGBB frame, sprite blits with clipping and alpha, and the block font.
#ifndef GFX_HPP_
#define GFX_HPP_

#include <cstdint>
#include <string>
#include <vector>

#include "pak.hpp"

struct Frame {
    int w, h;
    std::vector<uint32_t> px;
    Frame(int w_, int h_) : w(w_), h(h_), px(size_t(w_) * h_, 0xFF000000u) {}

    void clear(uint32_t c) { for(auto& p : px) p = c; }
    void rect(int x, int y, int rw, int rh, uint32_t c);               // opaque or alpha-blended by c's alpha
    void blit(const Sprite& s, int x, int y);                          // top-left at (x, y)
    void blitAnchored(const Sprite& s, int x, int y) { blit(s, x - s.ax, y - s.ay); }
};

constexpr uint32_t rgb(int r, int g, int b, int a = 255) { return (uint32_t(a) << 24) | (uint32_t(r) << 16) | (uint32_t(g) << 8) | uint32_t(b); }

enum Tint { kWhite = 0, kYellow, kBlue, kDark, kRed, kTints };

// Block letters at three sizes (0 small, 1 medium, 2 large), drawn from the pack's glyph sprites.
class Font {
    const Sprite* g_[3][kTints][128] = {};
public:
    void load(const Pak& pak);
    int advance(int size) const;                    // pixels per character
    int height(int size) const;
    int width(const std::string& s, int size) const;
    void draw(Frame& f, const std::string& s, int size, Tint t, int x, int y) const;
    void drawCentered(Frame& f, const std::string& s, int size, Tint t, int cx, int y) const { draw(f, s, size, t, cx - width(s, size) / 2, y); }
};

#endif
