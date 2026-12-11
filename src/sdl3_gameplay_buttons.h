#pragma once
#include "sdl3_normalized.h"
namespace sdl3_gameplay_buttons {
using Id=sdl3_ownership::Id;
using State=sdl3_normalized::State;
// Native registration 0x4539ad..0x4539ec and script getters:
// b8 jump = logical 10 (South); b9 kick = 11 (East);
// ba punch = 13 (West); bb web = 14 (North).
inline constexpr unsigned face_mask=0xfu;
inline constexpr int index(int action) noexcept {
    return action>=0xb8&&action<=0xbb?action-0xb8:-1;
}
class Policy {
    Id owner_=0;
    unsigned armed_=0,current_=0,previous_=0;
public:
    void reset() noexcept {owner_=0;armed_=current_=previous_=0;}
    // Called at the native player-one controller update, not on
    // individual queries: all consumers see the same edge per tick.
    // Arm each released button independently. Chords are permitted.
    void tick(const State& s,Id owner,bool allowed) noexcept {
        if(!allowed||!owner){reset();return;}
        if(owner_!=owner){reset();owner_=owner;}
        const unsigned held=s.buttons&face_mask;
        previous_=current_;
        current_=held&armed_;
        armed_|=(~held)&face_mask;
    }
    float current(int action) const noexcept {
        const int i=index(action);
        return i>=0&&(current_&(1u<<i))?1.f:0.f;
    }
    float delta(int action) const noexcept {
        const int i=index(action);
        if(i<0)return 0.f;
        const unsigned bit=1u<<i;
        return float((current_&bit)!=0)-float((previous_&bit)!=0);
    }
};
}
