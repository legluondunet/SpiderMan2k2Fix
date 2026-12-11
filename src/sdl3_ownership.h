#pragma once
#include <array>
#include <cstdint>
#include <map>

namespace sdl3_ownership {
using Id=std::uint32_t;
struct Sample {
    std::uint32_t buttons=0;
    std::array<int,6> axes{};
};
using Samples=std::map<Id,Sample>;
constexpr std::uint32_t claim_buttons=0x7fffu&~((1u<<5)|(1u<<6)); // Guide and Start never claim.
constexpr int stick_on=12000,stick_off=8000,trigger_on=12000,trigger_off=4000;
inline bool neutral(const Sample& s) noexcept {
    if(s.buttons)return false;
    for(unsigned i=0;i<4;++i)
        if(s.axes[i]<-stick_off||s.axes[i]>stick_off)return false;
    return s.axes[4]<=trigger_off&&s.axes[5]<=trigger_off;
}
// Independent hysteresis per direction/trigger. A held stick does not
// repeatedly reclaim ownership, even if its raw sample jitters.
inline std::uint32_t activity(const Sample& s,std::uint32_t previous) noexcept {
    auto result=s.buttons&claim_buttons;
    for(unsigned i=0;i<4;++i) {
        const auto neg=1u<<(16+2*i),pos=1u<<(17+2*i);
        if(s.axes[i]<=-((previous&neg)?stick_off:stick_on))result|=neg;
        if(s.axes[i]>= ((previous&pos)?stick_off:stick_on))result|=pos;
    }
    for(unsigned i=4;i<6;++i) {
        const auto bit=1u<<(24+i-4);
        if(s.axes[i]>=((previous&bit)?trigger_off:trigger_on))result|=bit;
    }
    return result;
}
struct Result {Id owner=0;bool ready=false;bool ambiguous=false;};
// A consumer must use this gated snapshot, never the raw sample of an
// unarmed owner. Also fail closed if the owner vanished between scans.
inline Sample selected_sample(const Samples& samples,const Result& selection) noexcept {
    const auto it=samples.find(selection.owner);
    return selection.owner&&selection.ready&&it!=samples.end()?it->second:Sample{};
}
class Policy {
    struct State {bool armed=false;std::uint32_t previous=0;};
    std::map<Id,State> states_;
    Id owner_=0;
public:
    Result update(const Samples& samples,bool focused=true) {
        if(!focused) {states_.clear();owner_=0;return {};}
        for(auto it=states_.begin();it!=states_.end();) {
            if(!samples.count(it->first))it=states_.erase(it);else ++it;
        }
        // If the active pad disappears, discard every previous arming
        // state. An already held button/stick on a surviving pad must
        // not become a fresh game command through automatic fallback.
        if(owner_&&!samples.count(owner_)) {
            owner_=0;
            states_.clear();
        }
        Id claimant=0;
        unsigned claims=0;
        for(const auto& item:samples) {
            if(!item.first)continue;
            auto& state=states_[item.first];
            const auto& sample=item.second;
            if(!state.armed) {
                if(neutral(sample)){state.armed=true;state.previous=0;}
                continue;
            }
            const auto now=activity(sample,state.previous);
            if(now&~state.previous){claimant=item.first;++claims;}
            state.previous=now;
        }
        if(samples.size()==1)owner_=samples.begin()->first;
        else if(claims==1)owner_=claimant;
        // Two fresh claims in the same polling interval are ambiguous.
        // Keep the existing owner, or wait for the next deliberate action.
        const auto it=states_.find(owner_);
        return {owner_,it!=states_.end()&&it->second.armed,claims>1};
    }
};
}
