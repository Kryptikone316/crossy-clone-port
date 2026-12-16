// Settings, the three best scores and the run in progress, kept as small text files in data/.
#ifndef SAVE_HPP_
#define SAVE_HPP_

#include <string>

struct Settings {
    int music = 2, sfx = 3;          // volume steps 0..4
    int skin = 1;                    // 0 chicken, 1 duck, 2 cat
    int track = 0;                   // which background loop
    int crashBanner = 1;             // show the CRASH banner when hit
    std::string name[3] = {"", "", ""};
    int score[3] = {0, 0, 0};
};

class Save {
    std::string dir_;
public:
    Settings s;
    explicit Save(const std::string& dir = "data") : dir_(dir) {}

    void load();
    void store() const;
    // Where a score would land (0..2), or -1 if it does not make the top three. Inserts it with an empty name.
    int addScore(int score);
    bool hasRun() const;
    std::string readRun() const;
    void writeRun(const std::string& text) const;
    void clearRun() const;
};

#endif
