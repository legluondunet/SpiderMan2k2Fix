#pragma once
#include <cstdint>

namespace video_mode_observation {
// D3D8 surface description, not a window rectangle or display-mode index.
// Format values match the public D3DFORMAT enumeration.
struct Surface {
    std::uint32_t format=0,type=0,usage=0,pool=0,size=0,multisample=0,width=0,height=0;
};
static_assert(sizeof(Surface)==32);
inline unsigned storage_bits(std::uint32_t format) noexcept {
    switch(format) {
        case 20:return 24; // R8G8B8
        case 21:case 22:case 31:return 32; // A8R8G8B8, X8R8G8B8, A2B10G10R10
        case 23:case 24:case 25:case 26:case 30:return 16;
        default:return 0; // unknown, not assumed 32
    }
}
struct Sample {
    std::uint32_t query_result=0,description_result=0;
    Surface surface{};
    unsigned viewport_w=0,viewport_h=0;
    bool available=false;
    bool same(const Sample& b) const noexcept {
        return query_result==b.query_result&&description_result==b.description_result&&
            available==b.available&&surface.format==b.surface.format&&
            surface.width==b.surface.width&&surface.height==b.surface.height&&
            surface.multisample==b.surface.multisample&&viewport_w==b.viewport_w&&viewport_h==b.viewport_h;
    }
};
// Poll at most once per second except for a new explicit F7 marker or
// a clock discontinuity; report only changes and deliberate captures.
class Observer {
    std::uint64_t last_=0;
    unsigned marker_=0,reports_=0;
    bool sampled_=false,have_report_=false;
    Sample previous_{};
public:
    bool due(std::uint64_t now,unsigned marker) const noexcept {
        return reports_<32&&(!sampled_||marker!=marker_||now<last_||now-last_>=1000);
    }
    bool record(std::uint64_t now,unsigned marker,const Sample& sample) noexcept {
        if(!due(now,marker))return false;
        const bool changed=!have_report_||marker!=marker_||!sample.same(previous_);
        sampled_=true;last_=now;marker_=marker;
        if(!changed)return false;
        ++reports_;previous_=sample;have_report_=true;
        return true;
    }
};
}
