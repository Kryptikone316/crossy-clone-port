// Sound: effects from the pack through the software mixer, and the background track streamed from an OGG file.
#ifndef AUDIO_HPP_
#define AUDIO_HPP_

#include <string>

#include "pak.hpp"

struct Sf3500Voice;

enum class Sfx { Click, Move, StepGrass1, StepGrass2, StepRoad, Honk, Honk2, Crash, Siren, Hop, Count };

class Audio {
public:
    static constexpr int kTracks = 3;
    static const char* trackName(int i);

    Audio();
    ~Audio();
    void init(const Pak& pak, const std::string& musicDir);

    void play(Sfx s);
    void stopSfx();
    void setSfxLevel(int level);       // 0..4
    void setMusicLevel(int level);
    void playTrack(int index);         // starts (or switches to) a loop; silent at level 0
    void stopMusic();

private:
    struct Impl;
    Impl* p_;
};

#endif
