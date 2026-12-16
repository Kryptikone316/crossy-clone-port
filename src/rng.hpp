// Small deterministic random generator (xorshift64*), so a seed always plays the same on every CPU.
#ifndef RNG_HPP_
#define RNG_HPP_

#include <cstdint>

class Rng {
    uint64_t s;

public:
    explicit Rng(uint64_t seed = 1) { reseed(seed); }
    void reseed(uint64_t seed) { s = seed * 0x9E3779B97F4A7C15ull + 0x1234567ull; if(!s) s = 1; for(int i = 0; i < 4; i++) next(); }
    uint32_t next() {
        s ^= s >> 12; s ^= s << 25; s ^= s >> 27;
        return uint32_t((s * 0x2545F4914F6CDD1Dull) >> 32);
    }
    // inclusive range
    int range(int lo, int hi) { return lo + int(next() % uint32_t(hi - lo + 1)); }
    bool percent(int p) { return range(1, 100) <= p; }
    uint64_t state() const { return s; }
    void setState(uint64_t v) { s = v ? v : 1; }
};

#endif
