// SF3500 back end: frames through the display driver (hwdisp), the pad through cubevol's shared word (joykey), sound
// through the software mixer. See plat/ for those modules.
#include <errno.h>
#include <time.h>

#include <cstdio>
#include <vector>

#include "hwdisp.hpp"
#include "joykey.hpp"
#include "sf3500_mixer.hpp"
#include "platform.hpp"

namespace plat {

static std::vector<uint16_t> g_565;

bool init(int width, int height) {
    // The driver sometimes needs a moment after the front-end hands over.
    for(int tries = 0; tries < 5 && hwdisp_init() != 0; tries++) {
        fprintf(stderr, "crossy: hwdisp_init failed (try %d), retrying\n", tries + 1);
        struct timespec ts = {0, 400000000};
        nanosleep(&ts, NULL);
    }
    if(!hwdisp_active()) {
        fprintf(stderr, "crossy: no display driver, giving up\n");
        return false;
    }
    joykey_init();
    if(!sf3500_mixer_init()) fprintf(stderr, "crossy: no audio, continuing silent\n");
    g_565.assign(size_t(width) * height, 0);
    return true;
}

void shutdown() {
    sf3500_mixer_deinit();
    hwdisp_deinit();
}

// Timing log, one line every 300 presented frames: frames per second, the average and the worst gap between frames,
// and the average time the conversion plus the driver call took.
static uint64_t g_lastPresent = 0, g_gapSum = 0, g_gapMax = 0, g_callSum = 0;
static unsigned g_count = 0;

static uint64_t monoNs() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return uint64_t(ts.tv_sec) * 1000000000ull + uint64_t(ts.tv_nsec);
}

void present(const uint32_t* argb, int width, int height) {
    const uint64_t t0 = monoNs();
    const size_t n = size_t(width) * height;
    uint16_t* out = g_565.data();
    for(size_t i = 0; i < n; i++) {
        const uint32_t p = argb[i];
        out[i] = uint16_t(((p >> 8) & 0xF800) | ((p >> 5) & 0x07E0) | ((p >> 3) & 0x001F));
    }
    hwdisp_present(out, width, height, width * 2);

    const uint64_t t1 = monoNs();
    if(g_lastPresent) {
        const uint64_t gap = t0 - g_lastPresent;
        g_gapSum += gap;
        if(gap > g_gapMax) g_gapMax = gap;
        g_callSum += t1 - t0;
        if(++g_count == 300) {
            // the gap runs from the end of one present to the start of the next (drawing + waiting); the call is on top of it
            fprintf(stderr, "crossy: %.1f fps, draw+wait avg %.1f ms max %.1f ms, convert+present avg %.2f ms\n", 300e9 / double(g_gapSum + g_callSum),
                    double(g_gapSum) / 300e6, double(g_gapMax) / 1e6, double(g_callSum) / 300e6);
            g_count = 0;
            g_gapSum = g_gapMax = g_callSum = 0;
        }
    }
    g_lastPresent = t1;
}

unsigned pad() {
    return joykey_read();
}

uint64_t nowNs() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return uint64_t(ts.tv_sec) * 1000000000ull + uint64_t(ts.tv_nsec);
}

void sleepUntilNs(uint64_t t) {
    struct timespec ts;
    ts.tv_sec = time_t(t / 1000000000ull);
    ts.tv_nsec = long(t % 1000000000ull);
    // a signal (the audio or display driver's timers) cuts a sleep short; keep going until the time has really come
    while(clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, NULL) == EINTR) {}
}

bool quitRequested() {
    return false;
}

}  // namespace plat
