// crossy.pak: the game's sprites and sound effects in one file, made by tools/build_assets.py.
#ifndef PAK_HPP_
#define PAK_HPP_

#include <cstdint>
#include <map>
#include <string>
#include <vector>

struct Sprite {
    int w = 0, h = 0, ax = 0, ay = 0;     // (ax, ay) is where world (0,0,0) lands inside the image
    std::vector<uint32_t> px;             // 0xAARRGGBB
};

struct SoundData {
    int frames = 0, rate = 48000;
    std::vector<int16_t> mono;
    std::vector<int16_t> stereo;          // frames x 2, ready for the mixer
};

class Pak {
    std::map<std::string, Sprite> sprites_;
    std::map<std::string, SoundData> sounds_;

public:
    bool load(const char* path);
    const Sprite* sprite(const std::string& name) const;
    const SoundData* sound(const std::string& name) const;
};

#endif
