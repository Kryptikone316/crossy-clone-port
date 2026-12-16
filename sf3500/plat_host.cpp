// Test back end (x86 or QEMU): no window. The pad is a script, the clock is virtual (one frame per 1/60 s of sleeping),
// frames can be written as PPM files, sound goes to a mixer that has no device behind it (so it only exercises the loaders).
//
//   CROSSY_KEYS="30:U,40:-,60:U+A"    from that frame on, hold these buttons (L R U D A B S=start E=select, - = none)
//   CROSSY_MAXFRAMES=n                quit after n frames
//   CROSSY_SHOT_DIR=dir  CROSSY_SHOT_EVERY=n | CROSSY_SHOT_FRAMES="1,50,300"   write dir/f<frame>.ppm
//   CROSSY_TRACE=1                    log the time each frame took to draw (wall clock) every 60 frames
#include <time.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>

#include "sf3500_mixer.hpp"
#include "platform.hpp"

namespace plat {

static uint64_t g_now = 0;
static long g_frame = 0;
static long g_max = -1;
static long g_every = 0;
static std::set<long> g_shotFrames;
static std::string g_dir;
static std::map<long, unsigned> g_script;
static bool g_trace = false;
static uint64_t g_wallDraw = 0;

static uint64_t wall() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return uint64_t(ts.tv_sec) * 1000000000ull + uint64_t(ts.tv_nsec);
}

static unsigned parseMask(const std::string& s) {
    unsigned m = 0;
    size_t i = 0;
    while(i < s.size()) {
        switch(s[i]) {
            case 'L': m |= PAD_LEFT; break;
            case 'R': m |= PAD_RIGHT; break;
            case 'U': m |= PAD_UP; break;
            case 'D': m |= PAD_DOWN; break;
            case 'A': m |= PAD_A; break;
            case 'B': m |= PAD_B; break;
            case 'S': m |= PAD_START; break;
            case 'E': m |= PAD_SELECT; break;
            default: break;
        }
        i++;
    }
    return m;
}

bool init(int, int) {
    if(const char* e = getenv("CROSSY_MAXFRAMES")) g_max = atol(e);
    if(const char* e = getenv("CROSSY_SHOT_EVERY")) g_every = atol(e);
    if(const char* e = getenv("CROSSY_SHOT_DIR")) g_dir = e;
    g_trace = getenv("CROSSY_TRACE") != nullptr;
    if(const char* e = getenv("CROSSY_SHOT_FRAMES")) {
        std::string s = e;
        size_t p = 0;
        while(p < s.size()) {
            size_t q = s.find(',', p);
            if(q == std::string::npos) q = s.size();
            g_shotFrames.insert(atol(s.substr(p, q - p).c_str()));
            p = q + 1;
        }
    }
    if(const char* e = getenv("CROSSY_KEYS")) {
        std::string s = e;
        size_t p = 0;
        while(p < s.size()) {
            size_t q = s.find(',', p);
            if(q == std::string::npos) q = s.size();
            std::string item = s.substr(p, q - p);
            size_t c = item.find(':');
            if(c != std::string::npos) g_script[atol(item.substr(0, c).c_str())] = parseMask(item.substr(c + 1));
            p = q + 1;
        }
    }
    sf3500_mixer_init();  // fails without the device driver; the voices still load
    return true;
}

void shutdown() {
    sf3500_mixer_deinit();
}

static void writePpm(const uint32_t* argb, int w, int h) {
    char name[512];
    snprintf(name, sizeof(name), "%s/f%05ld.ppm", g_dir.empty() ? "." : g_dir.c_str(), g_frame);
    FILE* f = fopen(name, "wb");
    if(!f) return;
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for(int i = 0; i < w * h; i++) {
        unsigned char rgb[3] = {(unsigned char)(argb[i] >> 16), (unsigned char)(argb[i] >> 8), (unsigned char)argb[i]};
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

void present(const uint32_t* argb, int width, int height) {
    g_frame++;
    if((g_every && g_frame % g_every == 0) || g_shotFrames.count(g_frame)) writePpm(argb, width, height);
    if(g_trace) {
        uint64_t t = wall();
        if(g_frame % 60 == 0) fprintf(stderr, "frame %ld: %.2f ms since last present\n", g_frame, double(t - g_wallDraw) / 1e6 / 60);
        if(g_frame % 60 == 0) g_wallDraw = t;
    }
}

unsigned pad() {
    auto it = g_script.upper_bound(g_frame);
    if(it == g_script.begin()) return 0;
    --it;
    return it->second;
}

uint64_t nowNs() {
    return g_now;
}

void sleepUntilNs(uint64_t t) {
    if(t > g_now) g_now = t;
}

bool quitRequested() {
    return g_max >= 0 && g_frame >= g_max;
}

}  // namespace plat
