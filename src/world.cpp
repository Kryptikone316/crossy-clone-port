#include "world.hpp"

#include <cstdio>
#include <cstdlib>
#include <sstream>

#include "config.hpp"

namespace {

// Chance (percent) that a new lane is grass: starts high near the start and settles at 28 %, like 0.96^n.
int grassPercent(int row) {
    int n = row + 11;
    if(n > 31) n = 31;
    if(n < 0) n = 0;
    int p = 10000;                                  // percent x 100, integer maths only
    for(int i = 0; i < n; i++) p = p * 96 / 100;
    return p / 100;
}

}  // namespace

int World::vehicleLength(VType t) {
    switch(t) {
        case VType::Truck: return 1500;
        case VType::Ambulance: return 1050;
        default: return 900;
    }
}

World::World(uint64_t seed) : rng_(seed) { newRun(seed); }

void World::newRun(uint64_t seed) {
    rng_.reseed(seed);
    lanes_.clear();
    best_ = 0;
    prow_ = 0;
    px_ = kStartX;
    face_ = Dir::Up;
    phase_ = Phase::Playing;
    honkClock_ = 0;
    honkAt_ = rng_.range(60, 119);
    first_ = -kKeepBehind;
    for(int r = first_; r <= 0; r++) {            // the start and what is behind it: plain grass
        Lane l;
        l.row = r;
        lanes_.push_back(l);
    }
    ensureRows();
}

// One tick of a lane that is not stopped: a vehicle may enter, all of them move, the ones that left are dropped.
// Vehicles enter well outside the playable strip (and the picture) so they never pop up in view.
void World::moveLane(Lane& l) {
    if(l.clock >= l.spawnEvery) {
        Vehicle v;
        v.type = VType(rng_.range(0, 3));
        v.x = l.speed > 0 ? -kMargin * kMilli : (kLaneTiles + kMargin - 1) * kMilli;
        l.cars.push_back(v);
        l.spawnEvery = rng_.range(60, 75);
        l.clock = 0;
    }
    for(Vehicle& v : l.cars) v.x += l.speed;
    for(size_t i = 0; i < l.cars.size();) {
        if(l.cars[i].x > (kLaneTiles + kMargin) * kMilli || l.cars[i].x < -(kMargin + 1) * kMilli) l.cars.erase(l.cars.begin() + long(i));
        else i++;
    }
    l.clock++;
}

Lane World::makeLane(int row) {
    Lane l;
    l.row = row;
    if(!rng_.percent(grassPercent(row))) {
        int k = rng_.range(0, 9 + best_ / 5);       // faster lanes appear as the score grows; backwards stays at most 0.25
        l.speed = (k - 5) * 50;
        l.lightClock = rng_.range(0, 179);
        l.spawnEvery = 75;
        l.clock = l.spawnEvery / 2;
        for(int t = 0; t < 700; t++) moveLane(l);      // traffic is already flowing when a lane comes into being
    }
    return l;
}

void World::ensureRows() {
    while(lastRow() < prow_ + kAhead) lanes_.push_back(makeLane(lastRow() + 1));
    while(first_ < best_ - kKeepBehind) {
        lanes_.pop_front();
        first_++;
    }
}

const Lane& World::lane(int row) const {
    static const Lane none;
    if(row < first_ || row > lastRow()) return none;
    return lanes_[size_t(row - first_)];
}

// The player is a narrow body in the middle of the tile it stands on.
bool World::hits(const Lane& l) const {
    const int c = px_ * kMilli + kMilli / 2;
    const int lo = c - 140, hi = c + 140;
    for(const Vehicle& v : l.cars)
        if(v.x < hi && v.x + vehicleLength(v.type) > lo) return true;
    return false;
}

void World::startDying(Events& e) {
    phase_ = Phase::Dying;
    e.crash = true;
    Lane& l = laneRef(prow_);
    l.cars.clear();
    int start = px_ - 14;
    if(start < -2) start = -2;
    amb_ = Vehicle{start * kMilli, VType::Ambulance};
}

Events World::step(Dir d) {
    Events e;
    if(phase_ != Phase::Playing) return e;
    face_ = d;
    switch(d) {
        case Dir::Up: prow_++; break;
        case Dir::Left: if(px_ > 0) px_--; break;
        case Dir::Right: if(px_ < kLaneTiles - 1) px_++; break;
        case Dir::Down:
            if(prow_ <= bottomRow()) {       // backing off the bottom of the window
                startDying(e);
                return e;
            }
            prow_--;
            break;
    }
    if(prow_ > best_) {                      // new ground: the window follows and the score counts
        best_ = prow_;
        e.scored = true;
    }
    ensureRows();
    (laneRef(prow_).road() ? e.stepRoad : e.stepGrass) = true;
    if(hits(laneRef(prow_))) startDying(e);
    return e;
}

Events World::tick() {
    Events e;
    if(phase_ == Phase::Dead) return e;

    for(Lane& l : lanes_) {
        if(!l.road()) continue;
        if(++l.lightClock > kTrafficInterval) {       // the light flips every 240 ticks
            l.red = !l.red;
            l.lightClock = 0;
        }
        if(l.red) continue;                           // stopped traffic stays put and nothing new arrives
        moveLane(l);
    }

    if(phase_ == Phase::Dying) {
        amb_.x += 250;                                // the ambulance drives up to where the player stands
        if(amb_.x + vehicleLength(VType::Ambulance) > (px_ * kMilli + kMilli / 2) - 140) {
            phase_ = Phase::Dead;
            e.died = true;
        }
        return e;
    }

    if(hits(laneRef(prow_))) {
        startDying(e);
        return e;
    }

    // a honk now and then while standing on a road: once per two seconds, at a random moment
    if(laneRef(prow_).road()) {
        if(honkClock_ == honkAt_) e.honk = true;
        if(++honkClock_ >= 120) {
            honkClock_ = 0;
            honkAt_ = rng_.range(60, 119);
        }
    }
    return e;
}

std::string World::serialize() const {
    std::ostringstream o;
    o << "world 1\n" << rng_.state() << ' ' << best_ << ' ' << prow_ << ' ' << px_ << ' ' << int(face_) << ' ' << honkClock_ << ' ' << honkAt_ << '\n';
    o << first_ << ' ' << lanes_.size() << '\n';
    for(const Lane& l : lanes_) {
        o << l.row << ' ' << l.speed << ' ' << l.spawnEvery << ' ' << l.clock << ' ' << int(l.red) << ' ' << l.lightClock << ' ' << l.cars.size();
        for(const Vehicle& v : l.cars) o << ' ' << v.x << ' ' << int(v.type);
        o << '\n';
    }
    return o.str();
}

bool World::deserialize(const std::string& text) {
    std::istringstream in(text);
    std::string tag;
    int ver = 0;
    in >> tag >> ver;
    if(tag != "world" || ver != 1) return false;
    unsigned long long st;
    int face, nl;
    World w(1);
    in >> st >> w.best_ >> w.prow_ >> w.px_ >> face >> w.honkClock_ >> w.honkAt_ >> w.first_ >> nl;
    if(!in || nl < 1 || nl > 200 || face < 0 || face > 3 || w.px_ < 0 || w.px_ >= kLaneTiles) return false;
    w.rng_.setState(st);
    w.face_ = Dir(face);
    w.lanes_.clear();
    for(int i = 0; i < nl; i++) {
        Lane l;
        int red, nc;
        in >> l.row >> l.speed >> l.spawnEvery >> l.clock >> red >> l.lightClock >> nc;
        if(!in || nc < 0 || nc > 100) return false;
        l.red = red != 0;
        for(int k = 0; k < nc; k++) {
            int t;
            Vehicle v;
            in >> v.x >> t;
            if(!in || t < 0 || t > 3) return false;
            v.type = VType(t);
            l.cars.push_back(v);
        }
        w.lanes_.push_back(l);
    }
    if(w.prow_ < w.first_ || w.prow_ > w.lastRow()) return false;
    w.phase_ = Phase::Playing;
    *this = w;
    ensureRows();
    return true;
}
