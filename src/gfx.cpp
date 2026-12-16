#include "gfx.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>

void Frame::rect(int x, int y, int rw, int rh, uint32_t c) {
    int x0 = std::max(0, x), y0 = std::max(0, y), x1 = std::min(w, x + rw), y1 = std::min(h, y + rh);
    const uint32_t a = c >> 24;
    for(int j = y0; j < y1; j++) {
        uint32_t* row = &px[size_t(j) * w];
        if(a == 255) {
            for(int i = x0; i < x1; i++) row[i] = c;
        } else {
            const uint32_t ia = 255 - a;
            for(int i = x0; i < x1; i++) {
                uint32_t d = row[i];
                uint32_t rb = ((c & 0xFF00FF) * a + (d & 0xFF00FF) * ia + 0x800080);
                uint32_t g = ((c & 0x00FF00) * a + (d & 0x00FF00) * ia + 0x008000);
                rb = ((rb + ((rb >> 8) & 0xFF00FF)) >> 8) & 0xFF00FF;
                g = ((g + ((g >> 8) & 0x00FF00)) >> 8) & 0x00FF00;
                row[i] = 0xFF000000u | rb | g;
            }
        }
    }
}

// Source-over blit, clipped per row. Opaque pixels are copied, clear ones skipped, the rare soft edge blended.
void Frame::blit(const Sprite& s, int x, int y) {
    int x0 = 0, x1 = s.w, y0 = 0, y1 = s.h;
    if(x < 0) x0 = -x;
    if(y < 0) y0 = -y;
    if(x + x1 > w) x1 = w - x;
    if(y + y1 > h) y1 = h - y;
    if(x0 >= x1 || y0 >= y1) return;
    for(int j = y0; j < y1; j++) {
        const uint32_t* src = &s.px[size_t(j) * s.w];
        uint32_t* dst = &px[size_t(y + j) * w + x];
        for(int i = x0; i < x1; i++) {
            const uint32_t p = src[i], a = p >> 24;
            if(a == 255) {
                dst[i] = p;
            } else if(a) {
                const uint32_t d = dst[i], ia = 255 - a;
                uint32_t rb = ((p & 0xFF00FF) * a + (d & 0xFF00FF) * ia + 0x800080);
                uint32_t g = ((p & 0x00FF00) * a + (d & 0x00FF00) * ia + 0x008000);
                rb = ((rb + ((rb >> 8) & 0xFF00FF)) >> 8) & 0xFF00FF;
                g = ((g + ((g >> 8) & 0x00FF00)) >> 8) & 0x00FF00;
                dst[i] = 0xFF000000u | rb | g;
            }
        }
    }
}

static const int kSizes[3] = {2, 3, 5};
static const char kTintCode[kTints] = {'w', 'y', 'b', 'k', 'r'};

void Font::load(const Pak& pak) {
    for(int s = 0; s < 3; s++)
        for(int t = 0; t < kTints; t++)
            for(int c = 32; c < 127; c++) {
                char name[32];
                snprintf(name, sizeof(name), "f%d%c_%02x", kSizes[s], kTintCode[t], c);
                g_[s][t][c] = pak.sprite(name);
            }
}

int Font::advance(int size) const { return 6 * kSizes[size]; }
int Font::height(int size) const { return 7 * kSizes[size]; }
int Font::width(const std::string& s, int size) const { return s.empty() ? 0 : int(s.size()) * advance(size) - kSizes[size]; }

void Font::draw(Frame& f, const std::string& str, int size, Tint t, int x, int y) const {
    for(char ch : str) {
        int c = toupper(static_cast<unsigned char>(ch));
        if(c < 128 && g_[size][t][c]) f.blit(*g_[size][t][c], x, y);
        x += advance(size);
    }
}
