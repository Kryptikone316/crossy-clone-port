// Platform layer: the only place that knows about the target. Two back ends share this header:
//   plat_device.cpp  SF3500 (display driver through hwdisp, pad through joykey, sound through the software mixer)
//   plat_host.cpp    headless test build (PPM screenshots, scripted pad, no sound, virtual clock)
#ifndef PLATFORM_HPP_
#define PLATFORM_HPP_

#include <cstdint>

namespace plat {

// Pad bits, same order as joykey's JK_* enum.
enum Pad : unsigned {
    PAD_LEFT = 1u << 0, PAD_RIGHT = 1u << 1, PAD_UP = 1u << 2, PAD_DOWN = 1u << 3,
    PAD_A = 1u << 4, PAD_B = 1u << 5, PAD_L1 = 1u << 6, PAD_R1 = 1u << 7, PAD_X = 1u << 8, PAD_Y = 1u << 9,
    PAD_START = 1u << 10, PAD_SELECT = 1u << 11, PAD_L2 = 1u << 12, PAD_R2 = 1u << 13
};

bool init(int width, int height);
void shutdown();

// A finished frame, 0xAARRGGBB words, width*height.
void present(const uint32_t* argb, int width, int height);

// Held buttons right now (Pad bits). Also advances the host build's frame counter.
unsigned pad();

// Monotonic time, nanoseconds. The host build uses a virtual clock (one frame per call of tick()).
uint64_t nowNs();
void sleepUntilNs(uint64_t t);

// True when the platform wants the game to stop (host build: frame limit reached).
bool quitRequested();

}  // namespace plat

#endif
