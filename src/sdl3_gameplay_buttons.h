#pragma once
#include "sdl3_normalized.h"
namespace sdl3_gameplay_buttons {
using Id=sdl3_ownership::Id;
using State=sdl3_normalized::State;
// Native registration 0x4539ad..0x4539ec and script getters:
// b8 jump = logical 10 (South); b9 kick = 11 (East);
// ba punch = 13 (West); bb web = 14 (North).
// Remaining player-one registrations 0x4539ed..0x453a58:
// bc=L2 (web modifier), bd=L1 (camera lock), be=L3 (crawl),
// bf=R1 (zip), c0=R2 (swing), c1=R3 (user camera).
inline constexpr unsigned action_count=10,action_mask=(1u<<action_count)-1;
inline constexpr int index(int action) noexcept {
    return action>=0xb8&&action<=0xc1?action-0xb8:-1;
}
inline unsigned held_actions(const State& s,unsigned prior) noexcept {
    unsigned held=s.buttons&0xfu;
    if(s.buttons&(1u<<9))held|=1u<<5; // L1 / LB
    if(s.buttons&(1u<<7))held|=1u<<6; // L3
    if(s.buttons&(1u<<10))held|=1u<<7; // R1 / RB
    if(s.buttons&(1u<<8))held|=1u<<9; // R3
    // Separate trigger hysteresis avoids spurious digital edges near
    // the threshold. Only the normalized SDL trigger axes are used.
    if(s.axes[4]>=((prior&(1u<<4))?.35f:.55f))held|=1u<<4;
    if(s.axes[5]>=((prior&(1u<<8))?.35f:.55f))held|=1u<<8;
    return held;
}
// For an already completed loading operation, expose a held confirm
// only after this owner has first released South in the loading context.
class LoadingConfirm {
    Id owner_=0;
    bool armed_=false,down_=false;
public:
    void reset() noexcept {owner_=0;armed_=down_=false;}
    void update(const State& s,Id owner,bool allowed) noexcept {
        if(!allowed||!owner){reset();return;}
        if(owner_!=owner){reset();owner_=owner;}
        const bool held=(s.buttons&1u)!=0;
        if(!held)armed_=true;
        down_=armed_&&held;
    }
    bool down() const noexcept {return down_;}
};
// Movie confirmation is a one-shot edge, not a held button. Repeated
// native queries or a subsequent movie cannot reuse a consumed press.
class MovieConfirm {
    Id owner_=0;
    bool armed_=false,held_=false,pending_=false;
public:
    void reset() noexcept {owner_=0;armed_=held_=pending_=false;}
    void update(const State& s,Id owner,bool allowed) noexcept {
        if(!allowed||!owner){reset();return;}
        if(owner_!=owner){reset();owner_=owner;}
        const bool held=(s.buttons&1u)!=0;
        if(!held){armed_=true;pending_=false;}
        else if(armed_&&!held_)pending_=true;
        held_=held;
    }
    bool take() noexcept {
        const bool pressed=pending_;
        pending_=false;
        return pressed;
    }
};
class Policy {
    Id owner_=0;
    unsigned armed_=0,current_=0,previous_=0,raw_held_=0;
public:
    void reset() noexcept {owner_=0;armed_=current_=previous_=raw_held_=0;}
    // Called at the native player-one controller update, not on
    // individual queries: all consumers see the same edge per tick.
    // Arm each released button independently. Chords are permitted.
    // Reserve South for a cinematic confirmation. Discard its current
    // and previous bits as well as arming, without manufacturing a
    // release event or changing any of the other nine actions.
    void suppress_south() noexcept {
        armed_&=~1u;current_&=~1u;previous_&=~1u;
    }
    void tick(const State& s,Id owner,bool allowed,bool block_south=false) noexcept {
        if(!allowed||!owner){reset();return;}
        if(owner_!=owner){reset();owner_=owner;}
        const unsigned held=held_actions(s,raw_held_);
        raw_held_=held;
        previous_=current_;
        current_=held&armed_;
        armed_|=(~held)&action_mask;
        if(block_south)suppress_south();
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
