#include "pak.hpp"

#include <cstdio>
#include <cstring>

namespace {
uint32_t rd32(const unsigned char* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | (uint32_t(p[3]) << 24); }
}

bool Pak::load(const char* path) {
    FILE* f = fopen(path, "rb");
    if(!f) return false;
    std::vector<unsigned char> d;
    unsigned char buf[65536];
    size_t n;
    while((n = fread(buf, 1, sizeof(buf), f)) > 0) d.insert(d.end(), buf, buf + n);
    fclose(f);
    if(d.size() < 16 || memcmp(d.data(), "CRPK", 4) != 0 || rd32(&d[4]) != 1) return false;
    const uint32_t count = rd32(&d[8]), tabLen = rd32(&d[12]);
    size_t p = 16;
    const size_t dataStart = 16 + tabLen;
    if(dataStart > d.size()) return false;
    for(uint32_t i = 0; i < count; i++) {
        if(p + 2 > dataStart) return false;
        const int kind = d[p], nl = d[p + 1];
        p += 2;
        if(p + size_t(nl) + 24 > dataStart) return false;
        std::string name(reinterpret_cast<const char*>(&d[p]), size_t(nl));
        p += size_t(nl);
        const uint32_t a = rd32(&d[p]), b = rd32(&d[p + 4]);
        const int32_t c = int32_t(rd32(&d[p + 8])), dd = int32_t(rd32(&d[p + 12]));
        const uint32_t off = rd32(&d[p + 16]), size = rd32(&d[p + 20]);
        p += 24;
        if(dataStart + off + size > d.size()) return false;
        const unsigned char* data = &d[dataStart + off];
        if(kind == 0) {
            if(size != a * b * 4) return false;
            Sprite s;
            s.w = int(a); s.h = int(b); s.ax = c; s.ay = dd;
            s.px.resize(size_t(a) * b);
            for(size_t k = 0; k < s.px.size(); k++) s.px[k] = rd32(data + k * 4);
            sprites_[name] = std::move(s);
        } else {
            if(size != a * 2) return false;
            SoundData s;
            s.frames = int(a); s.rate = int(b);
            s.mono.resize(a);
            s.stereo.resize(size_t(a) * 2);
            for(size_t k = 0; k < a; k++) {
                int16_t v = int16_t(data[k * 2] | (data[k * 2 + 1] << 8));
                s.mono[k] = v;
                s.stereo[k * 2] = s.stereo[k * 2 + 1] = v;
            }
            sounds_[name] = std::move(s);
        }
    }
    return true;
}

const Sprite* Pak::sprite(const std::string& name) const {
    auto it = sprites_.find(name);
    return it == sprites_.end() ? nullptr : &it->second;
}

const SoundData* Pak::sound(const std::string& name) const {
    auto it = sounds_.find(name);
    return it == sounds_.end() ? nullptr : &it->second;
}
