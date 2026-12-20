#pragma once
#include "shadow_draw_trial.h"
#include <array>
#include <cstdint>

namespace shadow_actor_trial {
inline constexpr unsigned max_candidates=32, max_masks=8, missing=max_candidates;
struct Key {
    std::uint32_t root=0,mesh=0,pose=0;
    bool valid()const noexcept{return root&&mesh&&pose;}
};
struct Entry {
    Key key{};
    unsigned submissions=0,receivers=0,skins=0;
    bool paired()const noexcept{return submissions==1&&receivers==1&&skins==1;}
};
// No inference from draw order or spatial proximity. Require the exact
// native entity root and a unique queued mesh/pose identity each frame.
class FrameIndex {
    std::array<Entry,max_candidates> entries_{};
    unsigned used_=0;
    bool overflow_=false;
public:
    unsigned size()const noexcept{return used_;}
    Entry& operator[](unsigned i)noexcept{return entries_[i];}
    const Entry& operator[](unsigned i)const noexcept{return entries_[i];}
    void reset()noexcept{used_=0;overflow_=false;}
    bool overflow()const noexcept{return overflow_;}
    unsigned submit(Key k)noexcept{
        if(!k.valid())return missing;
        bool duplicate=false;
        for(unsigned i=0;i<used_;++i)if(entries_[i].key.root==k.root) {
            ++entries_[i].submissions;duplicate=true;
            if(entries_[i].key.mesh==k.mesh&&entries_[i].key.pose==k.pose)return missing;
        }
        // Keep different mesh/pose keys even for ambiguous roots, so
        // a different actor sharing one of those keys cannot be matched.
        if(used_==max_candidates){overflow_=true;return missing;}
        entries_[used_]={k,duplicate?2u:1u,0,0};return used_++;
    }
    unsigned root(std::uint32_t id)const noexcept{
        if(overflow_)return missing;
        for(unsigned i=0;i<used_;++i)
            if(entries_[i].key.root==id&&entries_[i].submissions==1)return i;
        return missing;
    }
    unsigned skin(std::uint32_t mesh,std::uint32_t pose)const noexcept{
        if(overflow_)return missing;
        unsigned found=missing;
        for(unsigned i=0;i<used_;++i)if(entries_[i].key.mesh==mesh&&entries_[i].key.pose==pose) {
            if(found!=missing||entries_[i].submissions!=1)return missing;
            found=i;
        }
        return found;
    }
};
// Prefix the existing verified player stubs with a cdecl read-only
// observer. PUSHAD offsets: EDI=0, ESI=4, EBP=8, ECX=24.
// The helper receives exactly three register arguments, preserves the
// complete x87/SSE state, and tail-jumps into the existing player stub.
using ObserverStub=std::array<unsigned char,52>;
inline ObserverStub observer_stub(std::uint32_t at,std::uint32_t helper,
    std::uint32_t target,bool submit)noexcept{
    ObserverStub s{
        0x9c,0x60,0x8b,0xec,0x81,0xec,0x10,0x02,0,0,
        0x83,0xe4,0xf0,0x0f,0xae,0x04,0x24,0x83,0xec,0x04,
        0xff,0x75,0,0xff,0x75,0,0xff,0x75,0,
        0xb8,0,0,0,0,0xff,0xd0,0x83,0xc4,0x10,0x0f,0xae,0x0c,0x24,
        0x8b,0xe5,0x61,0x9d,0xe9,0,0,0,0
    };
    // Size and late relative operand are checked by the unit test.
    s[22]=submit?0x18:0;
    s[25]=submit?0:4;
    s[28]=submit?4:8;
    shadow_draw_trial::put(s.data()+30,helper);
    shadow_draw_trial::put(s.data()+48,target-(at+static_cast<std::uint32_t>(s.size())));
    return s;
}
}
