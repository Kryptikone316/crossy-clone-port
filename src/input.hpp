// Pad -> per-tick actions. A press counts the moment the button goes down (sample() is called between ticks so a short
// tap is never lost); held directions repeat in menus. Select + Start together asks to quit.
#ifndef INPUT_HPP_
#define INPUT_HPP_

struct Actions {
    bool up = false, down = false, left = false, right = false;
    bool ok = false, back = false, start = false, select = false;
};

class Input {
    unsigned held_ = 0, latched_ = 0;
    int holdUp_ = 0, holdDown_ = 0, holdLeft_ = 0, holdRight_ = 0;
public:
    void sample();                 // poll the pad, remember new presses
    Actions take(bool repeat);     // the presses since the last take; with repeat, held directions re-fire
    bool quitCombo() const;
};

#endif
