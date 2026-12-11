#pragma once
#include "sdl3_normalized.h"
#include <cmath>
namespace sdl3_gameplay_axes {
using Id=sdl3_ownership::Id;
using State=sdl3_normalized::State;
// Native manager registration at 0x453a5d..0x453a78:
// action 0xc2 = joystick logical Y (5), 0xc3 = X (4).
// Keep camera, button and delta actions out of this first trial.
inline constexpr int x_action=0xc3,y_action=0xc2;
inline float value(const State& state,int action) noexcept {
    return action==x_action?state.axes[0]:action==y_action?state.axes[1]:0.f;
}
inline float combine(float native,float pad) noexcept {
    // Preserve native input whenever it is active, including an
    // opposing keyboard direction. Never sum two full-scale inputs.
    return native!=0.f||!std::isfinite(pad)?native:pad;
}
class Policy {
    Id owner_=0;
    bool armed_=false;
    State state_{};
public:
    void reset() noexcept {owner_=0;armed_=false;state_={};}
    void update(const State& s,Id owner,bool allowed) noexcept {
        if(!allowed||!owner){reset();return;}
        if(owner_!=owner){reset();owner_=owner;}
        if(!armed_) {
            if(s.axes[0]==0.f&&s.axes[1]==0.f)armed_=true;
            return;
        }
        state_=s;
    }
    float read(int action) const noexcept {
        return armed_?value(state_,action):0.f;
    }
};
}
