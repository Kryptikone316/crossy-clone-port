// The game: scenes (menu, play, pause, game over, options, leaderboard, credits), the isometric picture and the main loop.
#ifndef GAME_HPP_
#define GAME_HPP_

#include <string>
#include <vector>

#include "audio.hpp"
#include "gfx.hpp"
#include "input.hpp"
#include "pak.hpp"
#include "save.hpp"
#include "world.hpp"

class Game {
public:
    Game();
    bool init(const std::string& home);
    void run();

private:
    enum class Scene { Menu, Play, Pause, GameOver, Options, Leaderboard, Credits };

    static const int kSkins = 9;

    struct Art {
        const Sprite* grass[3];
        const Sprite *road, *roadPlain;
        const Sprite* veh[5][2];          // [type][0 heading +x, 1 heading -x]
        const Sprite* chr[kSkins][4];     // [skin][F B L R]
        const Sprite* mascot[kSkins];
        const Sprite* light[2];           // red, green
        const Sprite* cup[3];             // gold, silver, bronze
    };

    Pak pak_;
    Font font_;
    Art art_{};
    Audio audio_;
    Save save_;
    Input input_;
    Frame frame_;
    World world_;

    Scene scene_ = Scene::Menu, optionsReturn_ = Scene::Menu;
    int sel_ = 0;
    bool quit_ = false;
    bool haveRun_ = false;
    uint64_t seedCounter_ = 1;

    // play
    int vx_ = 0, vy_ = 0;                 // where the player is drawn (thousandths of a tile), chasing the real position
    int camX_ = 0, camY_ = 0;
    bool camInit_ = false;
    int deadTicks_ = 0;
    int crashTicks_ = 0;              // ticks since the hit, for the CRASH banner
    int stepAlt_ = 0, honkAlt_ = 0;

    // game over / name entry
    int rank_ = -1;
    std::string entry_;
    int cursor_ = 0;
    unsigned anim_ = 0;
    std::vector<uint32_t> frozen_;    // pause and game over show the stopped world dimmed: drawn once, copied after
    bool frozenValid_ = false;
    Scene lastScene_ = Scene::Menu;
    bool confirmReset_ = false;       // leaderboard: asking whether to wipe the scores

    bool loadArt();
    void startRun(bool resume);
    void finishRun(bool toBoard);
    void tick();
    void tickMenu(const Actions& a);
    void tickPlay(const Actions& a);
    void tickPause(const Actions& a);
    void tickGameOver(const Actions& a);
    void tickOptions(const Actions& a);
    void tickBoard(const Actions& a);
    void tickCredits(const Actions& a);
    void playEvents(const Events& e);
    void saveRunIfActive();

    void render();
    void drawWorld();
    void drawPlayer(int cx, int cy);
    void drawBackdrop();
    void drawMenu();
    void drawPause();
    void drawCrash();
    void drawGameOver();
    void drawOptions();
    void drawBoard();
    void drawCredits();
    void text(const std::string& s, int size, Tint t, int x, int y) { font_.draw(frame_, s, size, t, x, y); }
    void textC(const std::string& s, int size, Tint t, int y) { font_.drawCentered(frame_, s, size, t, kCenter, y); }
    void slider(int x, int y, int level);
    static const int kCenter = 320;
};

#endif
