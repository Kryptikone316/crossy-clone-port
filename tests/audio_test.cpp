// Drives Audio's music stream without a device: a stand-in mixer hands the fill callback to the test, which pulls frames
// like the mixer thread would, runs past the end of the loop, switches track, and checks the output is sane.
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "audio.hpp"
#include "sf3500_mixer.hpp"

struct Sf3500Voice { Sf3500StreamFillFn fill = nullptr; void* user = nullptr; bool playing = false; float gain = 1; };
static Sf3500Voice* g_stream = nullptr;
static int g_created = 0, g_destroyed = 0;

extern "C" {
bool sf3500_mixer_init(void) { return true; }
void sf3500_mixer_deinit(void) {}
bool sf3500_mixer_active(void) { return true; }
Sf3500Voice* sf3500_voice_create_static(const short*, int) { return new Sf3500Voice; }
Sf3500Voice* sf3500_voice_create_stream(Sf3500StreamFillFn f, void* u, int, int) { auto v = new Sf3500Voice; v->fill = f; v->user = u; g_stream = v; g_created++; return v; }
void sf3500_voice_destroy(Sf3500Voice* v) { if(v == g_stream) { g_stream = nullptr; g_destroyed++; } delete v; }
void sf3500_voice_play(Sf3500Voice* v) { v->playing = true; }
void sf3500_voice_stop(Sf3500Voice* v) { v->playing = false; }
void sf3500_voice_pause(Sf3500Voice* v) { v->playing = false; }
void sf3500_voice_resume(Sf3500Voice* v) { v->playing = true; }
bool sf3500_voice_playing(Sf3500Voice* v) { return v->playing; }
bool sf3500_voice_paused(Sf3500Voice* v) { return !v->playing; }
void sf3500_voice_set_looping(Sf3500Voice*, bool) {}
void sf3500_voice_set_gain(Sf3500Voice* v, float g) { v->gain = g; }
void sf3500_voice_set_relative(Sf3500Voice*, bool) {}
}

static long pull(long frames, int& peak, double& energy) {
    std::vector<short> buf(4096 * 2);
    long total = 0;
    peak = 0;
    energy = 0;
    while(total < frames) {
        int got = g_stream->fill(g_stream->user, buf.data(), 4096);
        if(got <= 0) return -total;
        for(int i = 0; i < got * 2; i++) { int a = abs(buf[size_t(i)]); if(a > peak) peak = a; energy += double(buf[size_t(i)]) * buf[size_t(i)]; }
        total += got;
    }
    return total;
}

int main(int argc, char** argv) {
    Pak pak;
    if(!pak.load((std::string(argv[1]) + "/crossy.pak").c_str())) { puts("pak load failed"); return 1; }
    Audio a;
    a.init(pak, std::string(argv[1]) + "/music");
    int fails = 0;
    for(int t = 0; t < Audio::kTracks; t++) {
        a.playTrack(t);
        if(!g_stream) { printf("track %d: no stream voice\n", t); fails++; continue; }
        int peak; double e;
        long n = pull(48000L * 75, peak, e);      // longer than any loop: crosses the wrap
        printf("track %d (%s): pulled %ld frames, peak %d, rms %.0f\n", t, Audio::trackName(t), n, peak, n > 0 ? __builtin_sqrt(e / (2.0 * double(n))) : 0.0);
        if(n < 48000L * 75 || peak < 2000 || peak > 32767) fails++;
    }
    a.playTrack(0);
    a.playTrack(0);      // same track again: must not restart
    a.playTrack(1);
    a.stopMusic();
    printf("voices created %d destroyed %d\n", g_created, g_destroyed);
    if(g_created != g_destroyed) fails++;
    puts(fails ? "FAIL" : "OK");
    return fails ? 1 : 0;
}
