// The game rules: lanes of grass and traffic, the player's hops, collisions and the ambulance. No drawing, no sound, no
// platform: everything is integers (positions in thousandths of a tile), driven by tick() at 60 Hz, fully deterministic.
#ifndef WORLD_HPP_
#define WORLD_HPP_

#include <deque>
#include <string>
#include <vector>

#include "rng.hpp"

enum class Dir { Up, Down, Left, Right };    // Up = forward (away from the start)
enum class VType : uint8_t { CarBlue, CarOrange, Taxi, Truck, Ambulance };
enum class Phase { Playing, Dying, Dead };

struct Vehicle {
    int x;        // left end, thousandths of a tile
    VType type;
};

struct Lane {
    int row = 0;
    int speed = 0;          // thousandths of a tile per tick, sign = direction; 0 = grass
    int spawnEvery = 75;    // ticks between vehicles
    int clock = 0;
    bool red = false;       // traffic light
    int lightClock = 0;
    std::vector<Vehicle> cars;
    bool road() const { return speed != 0; }
};

// What happened during a call, for the sound and the screen.
struct Events {
    bool stepGrass = false, stepRoad = false, honk = false, crash = false, scored = false, died = false;
};

class World {
public:
    static constexpr int kLaneTiles = 44;        // playable tiles per lane, 0..43
    static constexpr int kStartX = 22;
    static constexpr int kBehind = 10;           // how far back the player may retreat (the original's window)
    static constexpr int kKeepBehind = 16;       // rows kept behind the best row, for the picture
    static constexpr int kAhead = 36;            // rows generated ahead of the player
    static constexpr int kTrafficInterval = 240;
    static constexpr int kMargin = 16;           // tiles of road drawn (and traffic travelling) beyond each end of the strip

    explicit World(uint64_t seed = 1);

    void newRun(uint64_t seed);
    Events step(Dir d);       // the player hops
    Events tick();            // time passes one tick (lanes, light, ambulance, honks)

    Phase phase() const { return phase_; }
    int score() const { return best_; }
    int playerRow() const { return prow_; }
    int playerX() const { return px_; }
    Dir facing() const { return face_; }
    int bottomRow() const { return best_ - kBehind; }
    const Lane& lane(int row) const;
    int firstRow() const { return first_; }
    int lastRow() const { return first_ + int(lanes_.size()) - 1; }
    const Vehicle& ambulance() const { return amb_; }
    int ambulanceRow() const { return prow_; }

    // Saved run: text, one line per fact. Returns false if it does not parse.
    std::string serialize() const;
    bool deserialize(const std::string& text);

    static int vehicleLength(VType t);       // thousandths of a tile, for collisions

private:
    Rng rng_;
    std::deque<Lane> lanes_;
    int first_ = 0;
    int best_ = 0, prow_ = 0, px_ = kStartX;
    Dir face_ = Dir::Up;
    Phase phase_ = Phase::Playing;
    Vehicle amb_{0, VType::Ambulance};
    int honkClock_ = 0, honkAt_ = 90;

    Lane makeLane(int row);
    void ensureRows();
    void moveLane(Lane& l);
    bool hits(const Lane& l) const;
    void startDying(Events& e);
    Lane& laneRef(int row) { return lanes_[size_t(row - first_)]; }
};

#endif
