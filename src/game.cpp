#include "game.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "config.hpp"
#include "platform.hpp"

namespace {

const uint32_t kSky = rgb(0, 162, 232);
const char* kSkinNames[9] = {"CHICKEN", "DUCK", "CAT", "PIGEON", "SQUIRREL", "BULLDOG", "CROW", "RABBIT", "GOAT"};
const char* kVehNames[5] = {"car_blue", "car_orange", "taxi", "truck", "ambulance"};

int floordiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
int ceildiv(int a, int b) { return -floordiv(-a, b); }
int sgn(int v) { return v > 0 ? 1 : (v < 0 ? -1 : 0); }

// Which look a grass tile gets: mostly plain, some flowers, some pebbles. A fixed hash so it never flickers.
int grassLook(int row, int x) {
    unsigned h = unsigned(row) * 73856093u ^ unsigned(x + 100) * 19349663u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    h ^= h >> 15;
    const unsigned v = h % 100;
    return v < 72 ? 0 : (v < 86 ? 1 : 2);
}

const char kNameChars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ";
const int kNameCharCount = int(sizeof(kNameChars)) - 1;

}  // namespace

Game::Game() : frame_(kScreenW, kScreenH), world_(1) {}

bool Game::loadArt() {
    bool ok = true;
    auto get = [&](const std::string& n) -> const Sprite* {
        const Sprite* s = pak_.sprite(n);
        if(!s) {
            fprintf(stderr, "crossy: missing sprite %s\n", n.c_str());
            ok = false;
        }
        return s;
    };
    for(int i = 0; i < 3; i++) art_.grass[i] = get("t_grass" + std::to_string(i));
    art_.road = get("t_road");
    art_.roadPlain = get("t_roadplain");
    for(int t = 0; t < 5; t++) {
        art_.veh[t][0] = get(std::string("v_") + kVehNames[t] + "_p");
        art_.veh[t][1] = get(std::string("v_") + kVehNames[t] + "_m");
    }
    const char* skins[kSkins] = {"chicken", "duck", "cat", "pigeon", "squirrel", "bulldog", "crow", "rabbit", "goat"};
    for(int s = 0; s < kSkins; s++) {
        const char* faces = "FBLR";
        for(int f = 0; f < 4; f++) art_.chr[s][f] = get(std::string("c_") + skins[s] + "_" + faces[f]);
        art_.mascot[s] = get(std::string("m_") + skins[s]);
    }
    art_.light[0] = get("l_red");
    art_.light[1] = get("l_green");
    art_.cup[0] = get("cup_gold");
    art_.cup[1] = get("cup_silver");
    art_.cup[2] = get("cup_bronze");
    return ok;
}

bool Game::init(const std::string& home) {
    if(!pak_.load((home + "/crossy.pak").c_str())) {
        fprintf(stderr, "crossy: cannot read %s/crossy.pak\n", home.c_str());
        return false;
    }
    if(!loadArt()) return false;
    font_.load(pak_);
    save_ = Save(home + "/data");
    save_.load();
    audio_.init(pak_, home + "/music");
    audio_.setSfxLevel(save_.s.sfx);
    audio_.setMusicLevel(save_.s.music);
    audio_.playTrack(save_.s.track);
    haveRun_ = save_.hasRun();
    seedCounter_ = uint64_t(plat::nowNs() / 1000) | 1;
    return true;
}

void Game::startRun(bool resume) {
    bool ok = false;
    if(resume) ok = world_.deserialize(save_.readRun());
    if(!ok) {
        seedCounter_ = seedCounter_ * 6364136223846793005ull + 1442695040888963407ull;
        world_.newRun(seedCounter_ ^ (plat::nowNs() >> 4));
    }
    save_.clearRun();
    haveRun_ = false;
    vx_ = world_.playerX() * kMilli;
    vy_ = world_.playerRow() * kMilli;
    camInit_ = false;
    deadTicks_ = 0;
    crashTicks_ = 0;
    scene_ = Scene::Play;
}

void Game::saveRunIfActive() {
    if(scene_ == Scene::Play || scene_ == Scene::Pause) {
        if(world_.phase() == Phase::Playing) {
            save_.writeRun(world_.serialize());
            haveRun_ = true;
        }
    }
}

// ---------------------------------------------------------------------------------------------------- logic

void Game::playEvents(const Events& e) {
    if(e.stepGrass) audio_.play((stepAlt_++ & 1) ? Sfx::StepGrass1 : Sfx::StepGrass2);
    if(e.stepRoad) audio_.play(Sfx::StepRoad);
    if(e.honk) audio_.play((honkAlt_++ & 1) ? Sfx::Honk : Sfx::Honk2);
    if(e.crash) {
        crashTicks_ = 0;
        audio_.play(Sfx::Crash);
        audio_.play(Sfx::Siren);
    }
}

void Game::tickMenu(const Actions& a) {
    const int n = haveRun_ ? 6 : 5;
    if(a.up) { sel_ = (sel_ + n - 1) % n; audio_.play(Sfx::Move); }
    if(a.down) { sel_ = (sel_ + 1) % n; audio_.play(Sfx::Move); }
    if(!a.ok) return;
    audio_.play(Sfx::Click);
    int item = sel_;
    if(!haveRun_) item++;                 // 0 continue, 1 start, 2 options, 3 leaderboard, 4 credits, 5 quit
    switch(item) {
        case 0: startRun(true); break;
        case 1: startRun(false); break;
        case 2: optionsReturn_ = Scene::Menu; scene_ = Scene::Options; sel_ = 0; break;
        case 3: scene_ = Scene::Leaderboard; confirmReset_ = false; break;
        case 4: scene_ = Scene::Credits; break;
        case 5: quit_ = true; break;
    }
    if(item >= 2 && item <= 4) { /* sel_ reset by the screens that need it */ }
}

void Game::tickPlay(const Actions& a) {
    Events e;
    if(world_.phase() == Phase::Playing) {
        if(a.start) { scene_ = Scene::Pause; sel_ = 0; audio_.play(Sfx::Click); return; }
        Events s;
        if(a.up) s = world_.step(Dir::Up);
        else if(a.down) s = world_.step(Dir::Down);
        else if(a.left) s = world_.step(Dir::Left);
        else if(a.right) s = world_.step(Dir::Right);
        playEvents(s);
        e = world_.tick();
        playEvents(e);
    } else {
        e = world_.tick();
        crashTicks_++;
        if(world_.phase() == Phase::Dead) deadTicks_++;
        if(deadTicks_ > 50) finishRun(false);
    }
    // the drawn player hurries after the real one
    const int tx = world_.playerX() * kMilli, ty = world_.playerRow() * kMilli;
    const int step = 190;
    vx_ += sgn(tx - vx_) * std::min(step, std::abs(tx - vx_));
    vy_ += sgn(ty - vy_) * std::min(step, std::abs(ty - vy_));
}

void Game::finishRun(bool) {
    save_.clearRun();
    haveRun_ = false;
    audio_.stopSfx();
    rank_ = save_.addScore(world_.score());
    entry_.clear();
    cursor_ = 0;
    if(rank_ >= 0) entry_ = "A";
    scene_ = Scene::GameOver;
    sel_ = 0;
}

void Game::tickPause(const Actions& a) {
    if(a.start || a.back) { scene_ = Scene::Play; return; }
    if(a.up) { sel_ = (sel_ + 2) % 3; audio_.play(Sfx::Move); }
    if(a.down) { sel_ = (sel_ + 1) % 3; audio_.play(Sfx::Move); }
    if(!a.ok) return;
    audio_.play(Sfx::Click);
    if(sel_ == 0) scene_ = Scene::Play;
    else if(sel_ == 1) { optionsReturn_ = Scene::Pause; scene_ = Scene::Options; sel_ = 0; }
    else {
        saveRunIfActive();
        scene_ = Scene::Menu;
        sel_ = 0;
    }
}

void Game::tickGameOver(const Actions& a) {
    if(rank_ < 0) {
        if(a.ok || a.back || a.start) { audio_.play(Sfx::Click); scene_ = Scene::Menu; sel_ = 0; }
        return;
    }
    char& c = entry_[size_t(cursor_)];
    const char* at = std::find(kNameChars, kNameChars + kNameCharCount, c);
    int idx = int(at - kNameChars);
    if(a.up) { c = kNameChars[(idx + 1) % kNameCharCount]; audio_.play(Sfx::Move); }
    if(a.down) { c = kNameChars[(idx + kNameCharCount - 1) % kNameCharCount]; audio_.play(Sfx::Move); }
    bool done = a.start;
    if(a.ok || a.right) {
        if(cursor_ < 7) {
            cursor_++;
            if(int(entry_.size()) <= cursor_) entry_ += entry_[size_t(cursor_ - 1)];
            audio_.play(Sfx::Click);
        } else if(a.ok) done = true;
    }
    if(a.back || a.left) {
        if(cursor_ > 0) {
            entry_.erase(size_t(cursor_));
            cursor_--;
            audio_.play(Sfx::Move);
        }
    }
    if(done) {
        std::string n = entry_;
        while(!n.empty() && n.back() == ' ') n.pop_back();
        save_.s.name[rank_] = n.empty() ? "PLAYER" : n;
        save_.store();
        audio_.play(Sfx::Click);
        scene_ = Scene::Leaderboard;
    }
}

void Game::tickOptions(const Actions& a) {
    if(a.back || a.start) {
        save_.store();
        audio_.play(Sfx::Click);
        scene_ = optionsReturn_;
        sel_ = optionsReturn_ == Scene::Pause ? 1 : 2 - (haveRun_ ? 0 : 1);
        return;
    }
    if(a.up) { sel_ = (sel_ + 4) % 5; audio_.play(Sfx::Move); }
    if(a.down) { sel_ = (sel_ + 1) % 5; audio_.play(Sfx::Move); }
    const int d = (a.right || a.ok ? 1 : 0) - (a.left ? 1 : 0);
    if(!d) return;
    Settings& s = save_.s;
    switch(sel_) {
        case 0:
            s.music = std::max(0, std::min(4, s.music + d));
            audio_.setMusicLevel(s.music);
            break;
        case 1:
            s.sfx = std::max(0, std::min(4, s.sfx + d));
            audio_.setSfxLevel(s.sfx);
            audio_.play(Sfx::Click);
            break;
        case 2:
            s.skin = (s.skin + kSkins + d) % kSkins;
            audio_.play(Sfx::Move);
            break;
        case 3:
            s.track = (s.track + Audio::kTracks + d) % Audio::kTracks;
            audio_.playTrack(s.track);
            break;
        case 4:
            s.crashBanner = !s.crashBanner;
            audio_.play(Sfx::Move);
            break;
    }
}

void Game::tickBoard(const Actions& a) {
    if(confirmReset_) {
        if(a.ok) {
            for(int i = 0; i < 3; i++) { save_.s.score[i] = 0; save_.s.name[i].clear(); }
            save_.store();
            confirmReset_ = false;
            audio_.play(Sfx::Crash);
        } else if(a.back || a.start || a.select) {
            confirmReset_ = false;
            audio_.play(Sfx::Move);
        }
        return;
    }
    if(a.select && (save_.s.score[0] > 0)) { confirmReset_ = true; audio_.play(Sfx::Click); return; }
    if(a.ok || a.back || a.start) { audio_.play(Sfx::Click); scene_ = Scene::Menu; sel_ = 0; }
}

void Game::tickCredits(const Actions& a) {
    if(a.ok || a.back || a.start) { audio_.play(Sfx::Click); scene_ = Scene::Menu; sel_ = 0; }
}

void Game::tick() {
    anim_++;
    const bool repeat = scene_ == Scene::Options || scene_ == Scene::GameOver || scene_ == Scene::Menu || scene_ == Scene::Pause;
    const Actions a = input_.take(repeat);
    if(input_.quitCombo()) {
        saveRunIfActive();
        quit_ = true;
        return;
    }
    switch(scene_) {
        case Scene::Menu: tickMenu(a); break;
        case Scene::Play: tickPlay(a); break;
        case Scene::Pause: tickPause(a); break;
        case Scene::GameOver: tickGameOver(a); break;
        case Scene::Options: tickOptions(a); break;
        case Scene::Leaderboard: tickBoard(a); break;
        case Scene::Credits: tickCredits(a); break;
    }
}

// ---------------------------------------------------------------------------------------------------- picture

void Game::drawPlayer(int cx, int cy) {
    // d = how far the hop still has to go (0..1000); the body rises along a parabola
    const int tx = world_.playerX() * kMilli, ty = world_.playerRow() * kMilli;
    int d = std::max(std::abs(tx - vx_), std::abs(ty - vy_));
    if(d > kMilli) d = kMilli;
    const int z = d * (kMilli - d) * 2 / kMilli;                 // up to half a tile
    int face = 0;
    switch(world_.facing()) {
        case Dir::Up: face = 0; break;
        case Dir::Down: face = 1; break;
        case Dir::Left: face = 2; break;
        case Dir::Right: face = 3; break;
    }
    const Sprite* s = art_.chr[save_.s.skin][face];
    const int sx = kIsoDx * (vx_ + vy_) / kMilli - cx;
    const int sy = kIsoDy * (vx_ - vy_) / kMilli - cy - kIsoDz * z / kMilli;
    frame_.blitAnchored(*s, sx, sy);
}

void Game::drawWorld() {
    const int L = World::kLaneTiles, M = World::kMargin;

    // camera: keep the player near (260, 250), moving smoothly
    const int px = kIsoDx * (vx_ + vy_) / kMilli, py = kIsoDy * (vx_ - vy_) / kMilli;
    const int tcx = px - 260, tcy = py - 250;
    if(!camInit_) {
        camX_ = tcx;
        camY_ = tcy;
        camInit_ = true;
    } else {
        camX_ += (tcx - camX_ + 2 * sgn(tcx - camX_)) / 4;
        camY_ += (tcy - camY_ + 2 * sgn(tcy - camY_)) / 4;
    }
    const int cx = camX_, cy = camY_;

    const int playerLayer = floordiv(vy_, kMilli);
    const Phase ph = world_.phase();

    for(int r = world_.lastRow(); r >= world_.firstRow(); r--) {
        // tiles of this row that can reach the screen
        int xa = floordiv(cx - 48, kIsoDx) - r - 1, xb = ceildiv(cx + kScreenW + 48, kIsoDx) - r + 1;
        int xc = floordiv(cy - 40, kIsoDy) + r - 1, xd = ceildiv(cy + kScreenH + 40, kIsoDy) + r + 1;
        const int x0 = std::max(std::max(xa, xc), -M), x1 = std::min(std::min(xb, xd), L + M - 1);
        const Lane& lane = world_.lane(r);
        if(x0 <= x1) {
            for(int x = x0; x <= x1; x++) {
                const Sprite* t;
                if(lane.road()) t = (x & 3) == 1 ? art_.road : art_.roadPlain;
                else t = art_.grass[grassLook(r, x)];
                frame_.blitAnchored(*t, kIsoDx * (x + r) - cx, kIsoDy * (x - r) - cy);
            }
            // traffic light just beyond the far edge of the road, every eighth tile
            if(lane.road()) {
                const Sprite* ls = art_.light[lane.red ? 0 : 1];
                for(int x = ((x0 + 7) / 8) * 8 + 1; x <= x1; x += 8) {
                    if(x < 0) continue;
                    frame_.blitAnchored(*ls, kIsoDx * (x * kMilli + r * kMilli + 550) / kMilli - cx, kIsoDy * (x * kMilli - r * kMilli - 550) / kMilli - cy);
                }
            }
        }

        // vehicles and the player, back to front along the lane
        struct Item { int key; const Sprite* s; int sx, sy; bool player; };
        Item items[40];
        int n = 0;
        auto addVeh = [&](const Vehicle& v, int dirSign) {
            if(n >= 38) return;
            const Sprite* s = art_.veh[int(v.type)][dirSign < 0 ? 1 : 0];
            const int sx = kIsoDx * (v.x + r * kMilli) / kMilli - cx, sy = kIsoDy * (v.x - r * kMilli) / kMilli - cy;
            if(sx - s->ax > kScreenW || sx - s->ax + s->w < 0 || sy - s->ay > kScreenH || sy - s->ay + s->h < 0) return;
            items[n++] = Item{v.x + World::vehicleLength(v.type) / 2, s, sx, sy, false};
        };
        for(const Vehicle& v : lane.cars) addVeh(v, lane.speed);
        if(ph != Phase::Playing && r == world_.ambulanceRow()) addVeh(world_.ambulance(), 1);
        if(r == playerLayer && ph != Phase::Dead) items[n++] = Item{vx_ + kMilli / 2, nullptr, 0, 0, true};
        std::sort(items, items + n, [](const Item& a, const Item& b) { return a.key < b.key; });
        for(int i = 0; i < n; i++) {
            if(items[i].player) drawPlayer(cx, cy);
            else frame_.blitAnchored(*items[i].s, items[i].sx, items[i].sy);
        }
    }
}

void Game::slider(int x, int y, int level) {
    for(int i = 0; i < 4; i++) {
        const bool on = i < level;
        frame_.rect(x + i * 34, y, 28, 20, on ? rgb(255, 230, 40) : rgb(20, 90, 140));
        frame_.rect(x + i * 34, y + 14, 28, 6, on ? rgb(200, 120, 20) : rgb(12, 60, 100));
    }
}

void Game::drawBackdrop() {
    frame_.clear(kSky);
    // a ragged strip of grass along the bottom, as scenery behind the menus
    frame_.rect(0, 336, kScreenW, kScreenH - 336, rgb(10, 206, 65));
    for(int i = -1; i < 14; i++) {
        frame_.blitAnchored(*art_.grass[0], i * 48, 324);
        frame_.blitAnchored(*art_.grass[0], i * 48 + 24, 336);
    }
}

void Game::drawMenu() {
    drawBackdrop();
    textC("CROSSY ROAD", 2, kWhite, 22);
    textC("CLONE", 2, kYellow, 70);
    frame_.blitAnchored(*art_.mascot[save_.s.skin], 470, 318);
    const char* names[6] = {"CONTINUE", "START", "OPTIONS", "LEADERBOARD", "CREDITS", "QUIT"};
    int n = haveRun_ ? 6 : 5, first = haveRun_ ? 0 : 1;
    for(int i = 0; i < n; i++) {
        const bool on = i == sel_;
        const int y = 128 + i * 32;
        text(names[first + i], 1, on ? kYellow : kWhite, on ? 74 : 60, y);
        if(on) text(">", 1, kYellow, 36 + int(anim_ / 12 % 2) * 3, y);
    }
    text("A SELECT", 0, kDark, 14, kScreenH - 20);
}

// The hit: a quick white flash, then a banner that blinks while the ambulance comes.
void Game::drawCrash() {
    if(crashTicks_ < 8) frame_.rect(0, 0, kScreenW, kScreenH, rgb(255, 255, 255, 170 - crashTicks_ * 20));
    frame_.rect(0, 62, kScreenW, 74, 0xC0102840);
    frame_.rect(0, 62, kScreenW, 3, rgb(255, 90, 80));
    frame_.rect(0, 133, kScreenW, 3, rgb(255, 90, 80));
    const bool on = crashTicks_ < 20 || (crashTicks_ / 8) % 2 == 0;
    const int jitter = crashTicks_ < 14 ? ((crashTicks_ & 1) ? 3 : -3) : 0;      // a short shake as it lands
    font_.drawCentered(frame_, "CRASH!", 2, on ? kRed : kWhite, kCenter + jitter, 78);
}

void Game::drawPause() {
    textC("PAUSED", 2, kYellow, 70);
    const char* names[3] = {"CONTINUE", "OPTIONS", "SAVE AND QUIT"};
    for(int i = 0; i < 3; i++) textC(names[i], 1, i == sel_ ? kYellow : kWhite, 150 + i * 36);
}

void Game::drawGameOver() {
    textC("GAME OVER", 2, kRed, 36);
    textC("SCORE " + std::to_string(world_.score()), 1, kWhite, 108);
    if(rank_ < 0) {
        textC("A CONTINUE", 0, kBlue, 200);
        return;
    }
    textC(rank_ == 0 ? "NEW BEST!" : "TOP THREE!", 1, kYellow, 148);
    textC("ENTER YOUR NAME", 0, kBlue, 190);
    const int adv = font_.advance(1);
    const int x0 = kCenter - adv * 8 / 2;
    for(int i = 0; i < 8; i++) {
        const int x = x0 + i * adv;
        frame_.rect(x, 252, adv - 4, 4, i == cursor_ ? rgb(255, 230, 40) : rgb(20, 90, 140));
        if(i < int(entry_.size())) text(std::string(1, entry_[size_t(i)]), 1, i == cursor_ ? kYellow : kWhite, x, 220);
    }
    textC("UP DOWN LETTER   A NEXT   B BACK   START DONE", 0, kBlue, 290);
}

void Game::drawOptions() {
    drawBackdrop();
    textC("OPTIONS", 2, kWhite, 18);
    const char* labels[5] = {"MUSIC", "SOUND", "SKIN", "TRACK", "CRASH BANNER"};
    const Settings& s = save_.s;
    for(int i = 0; i < 5; i++) {
        const int y = 84 + i * 42;
        const bool on = i == sel_;
        text(labels[i], 1, on ? kYellow : kWhite, 60, y);
        if(on) text(">", 1, kYellow, 30, y);
        if(i == 0) slider(340, y, s.music);
        else if(i == 1) slider(340, y, s.sfx);
        else if(i == 2) {
            const std::string nm = std::string("< ") + kSkinNames[s.skin] + " >";
            if(nm.size() > 12) text(nm, 0, on ? kYellow : kWhite, 340, y + 4);
            else text(nm, 1, on ? kYellow : kWhite, 340, y);
        }
        else if(i == 3) text(std::string("< ") + Audio::trackName(s.track) + " >", 0, on ? kYellow : kWhite, 340, y + 4);
        else text(std::string("< ") + (s.crashBanner ? "ON" : "OFF") + " >", 1, on ? kYellow : kWhite, 340, y);
    }
    if(sel_ == 2) frame_.blitAnchored(*art_.chr[s.skin][3], 590, 148);
    textC("LEFT RIGHT CHANGE   B BACK", 0, kDark, kScreenH - 20);
}

void Game::drawBoard() {
    drawBackdrop();
    textC("LEADERBOARD", 2, kWhite, 16);
    const Settings& s = save_.s;
    // podium order on screen: silver, gold, bronze
    const int order[3] = {1, 0, 2};
    const int cupY[3] = {2, 0, 3};
    for(int c = 0; c < 3; c++) {
        const int i = order[c];
        const int cx = 120 + c * 200;
        frame_.blitAnchored(*art_.cup[i], cx - 52, 175 + cupY[i] * 10 - (i == 0 ? 14 : 0));
        const bool set = s.score[i] > 0;
        const Tint t = i == 0 ? kYellow : kWhite;
        font_.drawCentered(frame_, set ? (s.name[i].empty() ? std::string("PLAYER") : s.name[i]) : std::string("EMPTY"), 1, set ? t : kBlue, cx, 246);
        if(set) font_.drawCentered(frame_, std::to_string(s.score[i]), 2, t, cx, 280);
    }
    if(confirmReset_) {
        frame_.rect(110, 120, 420, 120, rgb(16, 40, 64));
        frame_.rect(110, 120, 420, 4, rgb(255, 230, 40));
        frame_.rect(110, 236, 420, 4, rgb(255, 230, 40));
        textC("RESET ALL SCORES?", 1, kYellow, 140);
        textC("A YES      B NO", 0, kWhite, 200);
    } else {
        textC(s.score[0] > 0 ? "SELECT RESET SCORES      A BACK" : "A BACK", 0, kDark, kScreenH - 20);
    }
}

void Game::drawCredits() {
    drawBackdrop();
    textC("CREDITS", 2, kWhite, 14);
    const char* lines[] = {
        "CROSSY ROAD CLONE FOR THE SF3500",
        "AN ORIGINAL REMAKE, CODE AND ART FROM SCRATCH",
        "INSPIRED BY CROSSY CLONE BY HYDROSHIBA",
        "AND GROUP 01 22CLC06 (2023)",
        "MUSIC: THREE ORIGINAL TRACKS, MIDI",
        "RENDERED WITH THE FLUIDR3 GM SOUND FONT (MIT)",
        "SOUND EFFECTS SYNTHESISED IN CODE",
        "",
        "UNOFFICIAL FAN PROJECT, NOT AFFILIATED WITH",
        "HIPSTER WHALE, YODO1 OR THE CROSSY ROAD GAME",
    };
    for(int i = 0; i < 10; i++) textC(lines[i], 0, i % 2 ? kBlue : kWhite, 62 + i * 24);
    textC("A BACK", 0, kDark, kScreenH - 20);
}

void Game::render() {
    switch(scene_) {
        case Scene::Menu: drawMenu(); break;
        case Scene::Options: drawOptions(); break;
        case Scene::Leaderboard: drawBoard(); break;
        case Scene::Credits: drawCredits(); break;
        case Scene::Play:
        case Scene::Pause:
        case Scene::GameOver:
            if(scene_ != lastScene_) frozenValid_ = false;
            if(scene_ != Scene::Play && frozenValid_) {
                frame_.px = frozen_;                                  // nothing moves: reuse the dimmed picture
            } else {
                frame_.clear(kSky);
                drawWorld();
                text(std::to_string(world_.score()), 2, kWhite, 14, 10);
                if(save_.s.score[0] > 0) text("BEST " + std::to_string(std::max(save_.s.score[0], world_.score())), 0, kDark, 14, 54);
                if(scene_ == Scene::Play && world_.phase() != Phase::Playing && save_.s.crashBanner) drawCrash();
                if(scene_ != Scene::Play) {
                    frame_.rect(0, 0, kScreenW, kScreenH, 0xB0102840);
                    frozen_ = frame_.px;
                    frozenValid_ = true;
                }
            }
            if(scene_ == Scene::Pause) drawPause();
            if(scene_ == Scene::GameOver) drawGameOver();
            break;
    }
    lastScene_ = scene_;
    plat::present(frame_.px.data(), frame_.w, frame_.h);
}

// ---------------------------------------------------------------------------------------------------- loop

void Game::run() {
    const uint64_t tickNs = 1000000000ull / kTicksPerSecond;
    uint64_t next = plat::nowNs();
    while(!quit_ && !plat::quitRequested()) {
        input_.sample();
        uint64_t now = plat::nowNs();
        int ran = 0;
        while(next <= now && ran < 4) {
            tick();
            next += tickNs;
            ran++;
        }
        if(next + 4 * tickNs < now) next = now;           // far behind: drop the lag instead of racing to catch up
        render();
        plat::sleepUntilNs(next - tickNs / 2);
        input_.sample();                                  // a second look mid-frame so short taps are not missed
        plat::sleepUntilNs(next);
    }
    saveRunIfActive();
    save_.store();
    audio_.stopMusic();
}
