#pragma once
#include "sdl3_normalized.h"
namespace sdl3_menu_events {
using Id=sdl3_ownership::Id;
using State=sdl3_normalized::State;
// Native enable/disable and controller block are dispatch gates. The
// legacy scan-stop flag is deliberately not part of this interface.
inline constexpr const char* native_dispatch_gate(bool enabled,bool disabled,bool blocked) noexcept {
    if(!enabled||disabled)return "native_disabled";
    if(blocked)return "controller_disabled";
    return "ready";
}
// Native script_controller event ordinals, not device object IDs.
// left, right, up, down, South (X/A), East (Circle/B).
inline constexpr std::array<int,6> pressed_ids{20,22,24,26,0,6};
inline unsigned mask(const State& s,unsigned previous=0) noexcept {
    const auto b=s.buttons;
    auto held=[&](unsigned i){return (b&(1u<<i))!=0;};
    auto direction=[&](unsigned i,float v){return v>=((previous&(1u<<i))?.40f:.65f);};
    unsigned m=0;
    if(held(13)||direction(0,-s.axes[0]))m|=1u;
    if(held(14)||direction(1,s.axes[0]))m|=2u;
    if(held(11)||direction(2,-s.axes[1]))m|=4u;
    if(held(12)||direction(3,s.axes[1]))m|=8u;
    if(held(0))m|=16u;
    if(held(1))m|=32u;
    // Opposed directions cancel; a diagonal/face chord is not a second
    // menu action. Retain the physical mask for subsequent edge tracking.
    if((m&3u)==3u)m&=~3u;
    if((m&12u)==12u)m&=~12u;
    return m;
}
// Start remains latched across gameplay/pause transitions. A held
// button never reopens/closes the next scene. Losing eligibility or
// ownership requires a fresh release before a subsequent press.
enum class PauseAction { none,open,resume };
inline constexpr PauseAction pause_action(bool gameplay,bool pause,bool paused) noexcept {
    if(gameplay==pause)return PauseAction::none;
    if(gameplay&&!paused)return PauseAction::open;
    if(pause&&paused)return PauseAction::resume;
    return PauseAction::none;
}
class StartPolicy {
    Id owner_=0;
    bool armed_=false,held_=false;
public:
    void reset() noexcept {owner_=0;armed_=false;held_=false;}
    int update(const State& s,Id owner,bool allowed) noexcept {
        if(!allowed||!owner){reset();return -1;}
        if(owner_!=owner){reset();owner_=owner;}
        const bool down=(s.buttons&(1u<<6))!=0;
        if(!armed_) {
            if(!down)armed_=true;
            return -1;
        }
        if(down==held_)return -1;
        held_=down;
        return down?28:29;
    }
};
class Policy {
    Id owner_=0;
    unsigned previous_=0;
    int delivered_=-1;
    bool armed_=false;
public:
    void reset() noexcept {owner_=0;previous_=0;delivered_=-1;armed_=false;}
    // At most one native event per native controller tick. No repeat.
    // On context/owner loss discard pending inputs, requiring neutral
    // before another press. This is an edge-only frontend experiment.
    int update(const State& s,Id owner,bool allowed) noexcept {
        if(!allowed||!owner){reset();return -1;}
        if(owner_!=owner){reset();owner_=owner;}
        const unsigned m=mask(s,previous_);
        if(!armed_) {
            previous_=m;
            if(!m)armed_=true;
            return -1;
        }
        const unsigned rising=m&~previous_;
        previous_=m;
        if(delivered_>=0) {
            if(m&(1u<<delivered_))return -1;
            const int release=pressed_ids[delivered_]+1;
            delivered_=-1;
            return release;
        }
        if(!rising||(rising&(rising-1)))return -1;
        for(unsigned i=0;i<pressed_ids.size();++i)if(rising&(1u<<i)){
            delivered_=int(i);return pressed_ids[i];
        }
        return -1;
    }
};
}
