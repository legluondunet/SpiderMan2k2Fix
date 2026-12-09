#pragma once
#include <cstdint>
namespace loading_tip_timing {
// Passive estimate of a continuous draw run, not the native loading state.
// A long gap, focus loss or clock discontinuity ends the observation.
struct Observation {
    bool ended=false;
    std::uint64_t first=0,last=0;
};
class Tracker {
    bool active_=false;
    std::uint64_t first_=0,last_=0;
public:
    static constexpr std::uint64_t gap_ms=250;
    Observation sample(std::uint64_t now,bool focused,bool tip) noexcept {
        Observation result{};
        if(active_&&(!focused||now<last_||now-last_>gap_ms)) {
            result={true,first_,last_};active_=false;
        }
        if(focused&&tip) {
            if(!active_){first_=now;active_=true;}
            last_=now;
        }
        return result;
    }
};
}
