#pragma once
#include "sdl3_ownership.h"
#include <algorithm>
#include <array>
namespace sdl3_normalized {
// SDL semantic state, independent of legacy DirectInput object numbers.
// Use the same per-axis neutral thresholds as ownership arming. This
// ensures that a newly armed controller cannot already have a nonzero
// normalized axis. Rescale outside the dead zone to preserve full travel.
// Signed SDL axes have asymmetric endpoints; triggers are unipolar.
inline float stick(int raw) noexcept {
    const int v=std::clamp(raw,-32768,32767);
    constexpr int dead=sdl3_ownership::stick_off;
    if(v>dead)return float(v-dead)/float(32767-dead);
    if(v<-dead)return float(v+dead)/float(32768-dead);
    return 0.0f;
}
inline float trigger(int raw) noexcept {
    constexpr int dead=sdl3_ownership::trigger_off;
    const int v=std::clamp(raw,0,32767);
    return v<=dead?0.0f:float(v-dead)/float(32767-dead);
}
struct State {
    std::uint32_t buttons=0;
    std::array<float,6> axes{};
};
inline State convert(const sdl3_ownership::Sample& s) noexcept {
    State out{};
    out.buttons=s.buttons;
    for(unsigned i=0;i<4;++i)out.axes[i]=stick(s.axes[i]);
    for(unsigned i=4;i<6;++i)out.axes[i]=trigger(s.axes[i]);
    return out;
}
// Only gated, selected SDL input reaches this normalization layer.
inline State selected(const sdl3_ownership::Samples& samples,
                      const sdl3_ownership::Result& owner) noexcept {
    return convert(sdl3_ownership::selected_sample(samples,owner));
}
}
