#include "audio.hpp"

#include <cstdio>
#include <cstring>
#include <vector>

#include "sf3500_mixer.hpp"

#ifndef CROSSY_NO_OGG
#include <tremor/ivorbisfile.h>
#endif

namespace {
// Volume steps -> linear gain. The device has one shared hardware volume and very low digital levels sound poor on it,
// so the steps are closer together than 0/25/50/75/100.
const float kGain[5] = {0.0f, 0.40f, 0.60f, 0.80f, 1.0f};
const char* kTrackFiles[3] = {"slow_crossing.ogg", "wooden_steps.ogg", "island_crosswalk.ogg"};
const char* kTrackNames[3] = {"SLOW CROSSING", "WOODEN STEPS", "ISLAND CROSSWALK"};
const char* kSfxNames[] = {"click", "move", "step_grass1", "step_grass2", "step_road", "honk", "honk2", "crash", "siren", "hop"};
}

const char* Audio::trackName(int i) { return kTrackNames[i < 0 ? 0 : (i > 2 ? 2 : i)]; }

struct Audio::Impl {
    const Pak* pak = nullptr;
    std::string musicDir;
    Sf3500Voice* sfx[int(Sfx::Count)] = {};
    float sfxGain = kGain[3], musicGain = kGain[2];

    // music
    Sf3500Voice* mvoice = nullptr;
    int track = -1;
#ifndef CROSSY_NO_OGG
    OggVorbis_File vf;
    bool vfOpen = false;
    static int fill(void* user, short* dst, int frames) {
        Impl* m = static_cast<Impl*>(user);
        int done = 0;
        while(done < frames) {
            int bs = 0;
            long got = ov_read(&m->vf, reinterpret_cast<char*>(dst + size_t(done) * 2), (frames - done) * 4, &bs);
            if(got > 0) {
                done += int(got / 4);
            } else if(got == 0 || got < 0) {          // end of the loop (or a bad packet): start again
                if(ov_pcm_seek(&m->vf, 0) != 0) break;
            }
        }
        return done;
    }
#endif
    void closeMusic() {
        if(mvoice) {
            sf3500_voice_stop(mvoice);
            sf3500_voice_destroy(mvoice);          // returns once the mixer thread is no longer inside fill()
            mvoice = nullptr;
        }
#ifndef CROSSY_NO_OGG
        if(vfOpen) {
            ov_clear(&vf);
            vfOpen = false;
        }
#endif
    }
};

Audio::Audio() : p_(new Impl) {}

Audio::~Audio() {
    p_->closeMusic();
    for(auto v : p_->sfx) if(v) sf3500_voice_destroy(v);
    delete p_;
}

void Audio::init(const Pak& pak, const std::string& musicDir) {
    p_->pak = &pak;
    p_->musicDir = musicDir;
    for(int i = 0; i < int(Sfx::Count); i++) {
        const SoundData* sd = pak.sound(kSfxNames[i]);
        if(sd) p_->sfx[i] = sf3500_voice_create_static(sd->stereo.data(), sd->frames);
        else fprintf(stderr, "crossy: missing sound %s\n", kSfxNames[i]);
    }
}

void Audio::play(Sfx s) {
    if(p_->sfxGain <= 0.0f) return;
    Sf3500Voice* v = p_->sfx[int(s)];
    if(!v) return;
    sf3500_voice_set_gain(v, p_->sfxGain);
    sf3500_voice_play(v);
}

void Audio::stopSfx() {
    for(auto v : p_->sfx) if(v) sf3500_voice_stop(v);
}

void Audio::setSfxLevel(int l) { p_->sfxGain = kGain[l < 0 ? 0 : (l > 4 ? 4 : l)]; }

void Audio::setMusicLevel(int l) {
    p_->musicGain = kGain[l < 0 ? 0 : (l > 4 ? 4 : l)];
    if(p_->mvoice) {
        if(p_->musicGain > 0.0f) sf3500_voice_set_gain(p_->mvoice, p_->musicGain);
        else sf3500_voice_pause(p_->mvoice);
    }
    if(p_->musicGain > 0.0f && p_->mvoice && sf3500_voice_paused(p_->mvoice)) sf3500_voice_resume(p_->mvoice);
}

void Audio::stopMusic() { p_->closeMusic(); p_->track = -1; }

void Audio::playTrack(int index) {
    if(index < 0 || index >= kTracks) index = 0;
    if(p_->mvoice && p_->track == index) {
        if(p_->musicGain > 0.0f) {
            sf3500_voice_set_gain(p_->mvoice, p_->musicGain);
            if(sf3500_voice_paused(p_->mvoice)) sf3500_voice_resume(p_->mvoice);
        }
        return;
    }
    p_->closeMusic();
    p_->track = index;
#ifndef CROSSY_NO_OGG
    if(!sf3500_mixer_active()) return;
    std::string path = p_->musicDir + "/" + kTrackFiles[index];
    FILE* f = fopen(path.c_str(), "rb");
    if(!f) { fprintf(stderr, "crossy: no music file %s\n", path.c_str()); return; }
    if(ov_open(f, &p_->vf, nullptr, 0) < 0) { fclose(f); fprintf(stderr, "crossy: cannot decode %s\n", path.c_str()); return; }
    vorbis_info* vi = ov_info(&p_->vf, -1);
    if(!vi || vi->channels != 2 || vi->rate != 48000) { ov_clear(&p_->vf); fprintf(stderr, "crossy: %s must be 48 kHz stereo\n", path.c_str()); return; }
    p_->vfOpen = true;
    p_->mvoice = sf3500_voice_create_stream(Impl::fill, p_, 48000, 2);
    if(!p_->mvoice) { p_->closeMusic(); return; }
    sf3500_voice_set_relative(p_->mvoice, true);
    sf3500_voice_set_gain(p_->mvoice, p_->musicGain);
    if(p_->musicGain > 0.0f) sf3500_voice_play(p_->mvoice);
    else sf3500_voice_pause(p_->mvoice);
#endif
}
