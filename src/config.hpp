// Global constants. The picture is 640x360 (16:9) and is shown over the whole handheld screen.
#ifndef CONFIG_HPP_
#define CONFIG_HPP_

constexpr int kScreenW = 640, kScreenH = 360;
constexpr int kTicksPerSecond = 60;

// Isometric grid: one tile is 48 px wide; a step along either axis moves 24 px sideways and 12 px up/down. One unit of height is 24 px.
constexpr int kIsoDx = 24, kIsoDy = 12, kIsoDz = 24;

// World units are thousandths of a tile (positions) so everything stays in integers.
constexpr int kMilli = 1000;

#endif
