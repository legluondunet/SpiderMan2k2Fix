#pragma once
#include "sdl3_normalized.h"
#include <cmath>
namespace sdl3_gameplay_axes {
using Id=sdl3_ownership::Id;
using State=sdl3_normalized::State;
// Native manager registration at 0x453a5d..0x453a78:
// action 0xc2 = joystick logical Y (5), 0xc3 = X (4).
// Native camera consumers at 0x4a9f8b and 0x4aa072 read c4
// (vertical, native inversion option) and c5 (horizontal).
// SDL signs are retained; orientation requires live validation.
inline constexpr int x_action=0xc3,y_action=0xc2;
inline constexpr int camera_x_action=0xc5,camera_y_action=0xc4;
inline constexpr int axis_index(int action) noexcept {
    return action==x_action?0:action==y_action?1:
        action==camera_x_action?2:action==camera_y_action?3:-1;
}
inline float value(const State& state,int action) noexcept {
    const int i=axis_index(action);
    return i<0?0.f:state.axes[static_cast<unsigned>(i)];
}
inline float combine(float native,float pad) noexcept {
    // Preserve native input whenever it is active, including an
    // opposing keyboard direction. Never sum two full-scale inputs.
    return native!=0.f||!std::isfinite(pad)?native:pad;
}
class Policy {
    Id owner_=0;
    std::array<bool,2> armed_{};
    State state_{};
public:
    void reset() noexcept {owner_=0;armed_={};state_={};}
    void update(const State& s,Id owner,bool allowed) noexcept {
        if(!allowed||!owner){reset();return;}
        if(owner_!=owner){reset();owner_=owner;}
        // Independently arm each stick only after both axes are neutral.
        // Holding camera on entry must not prevent normal movement.
        for(unsigned pair=0;pair<2;++pair) {
            const unsigned i=pair*2;
            if(!armed_[pair]) {
                if(s.axes[i]==0.f&&s.axes[i+1]==0.f)armed_[pair]=true;
                continue;
            }
            state_.axes[i]=s.axes[i];
            state_.axes[i+1]=s.axes[i+1];
        }
    }
    float read(int action) const noexcept {
        const int i=axis_index(action);
        return i>=0&&armed_[static_cast<unsigned>(i)/2]?value(state_,action):0.f;
    }
};
}
