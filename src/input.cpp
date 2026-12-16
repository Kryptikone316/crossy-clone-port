#include "input.hpp"

#include "platform.hpp"

void Input::sample() {
    const unsigned now = plat::pad();
    latched_ |= now & ~held_;
    held_ = now;
}

bool Input::quitCombo() const {
    return (held_ & (plat::PAD_SELECT | plat::PAD_START)) == (plat::PAD_SELECT | plat::PAD_START);
}

Actions Input::take(bool repeat) {
    Actions a;
    unsigned fire = latched_;
    latched_ = 0;
    auto rep = [&](unsigned bit, int& cnt) {
        if(held_ & bit) {
            cnt++;
            if(repeat && cnt > 24 && (cnt - 24) % 5 == 0) fire |= bit;
        } else {
            cnt = 0;
        }
    };
    rep(plat::PAD_UP, holdUp_);
    rep(plat::PAD_DOWN, holdDown_);
    rep(plat::PAD_LEFT, holdLeft_);
    rep(plat::PAD_RIGHT, holdRight_);
    a.up = fire & plat::PAD_UP;
    a.down = fire & plat::PAD_DOWN;
    a.left = fire & plat::PAD_LEFT;
    a.right = fire & plat::PAD_RIGHT;
    a.ok = fire & plat::PAD_A;
    a.back = fire & plat::PAD_B;
    a.start = fire & plat::PAD_START;
    a.select = fire & plat::PAD_SELECT;
    return a;
}
