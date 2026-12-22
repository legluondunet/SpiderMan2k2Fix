#pragma once
#include <cstdint>
#include <cmath>

namespace sdl3_rumble {
// The PC scheduler exposes one scalar, not independent motor strengths.
inline std::uint16_t motor(float level) noexcept {
    if(!std::isfinite(level)||level<=0.f)return 0;
    if(level>=1.f)return 65535;
    return static_cast<std::uint16_t>(level*65535.f+0.5f);
}
inline constexpr std::uint32_t duration_ms=150,refresh_ms=60,change_ms=20,preview_ms=250;
struct State {
    std::uint32_t owner=0;
    std::uint16_t desired=0,sent=0;
    std::uint64_t last=0,preview_until=0;
    bool attempted=false,preview=false;
    void clear() noexcept {*this={};}
    bool expired(std::uint64_t now) const noexcept {return preview&&now>=preview_until;}
    bool due(std::uint64_t now) const noexcept {
        return owner&&desired&&(!attempted||now-last>=refresh_ms||
            (desired!=sent&&now-last>=change_ms));
    }
    void mark(std::uint64_t now) noexcept {attempted=true;last=now;sent=desired;}
};
}
