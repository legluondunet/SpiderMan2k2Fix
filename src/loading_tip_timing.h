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
// Independent transition policy. NOT connected to the game yet.
// The eventual caller must supply verified native completion and actual
// readable elapsed time (not time spent loading with no visible tip).
// One instance per transition; reset on entry/cancellation/level change.
enum class Decision { loading, reading, continue_automatic, continue_confirmed };
class ReadingGate {
    bool armed_=false;
public:
    static constexpr std::uint64_t default_minimum_ms=5000;
    void reset() noexcept {armed_=false;}
    Decision sample(bool load_complete,std::uint64_t readable_ms,
                    bool focused,bool confirm_down,
                    std::uint64_t minimum_ms=default_minimum_ms) noexcept {
        if(!load_complete) {
            armed_=false;
            return Decision::loading;
        }
        if(readable_ms>=minimum_ms) {
            armed_=false;
            return Decision::continue_automatic;
        }
        if(!focused) {
            armed_=false;
            return Decision::reading;
        }
        if(!confirm_down) {
            armed_=true;
            return Decision::reading;
        }
        const bool pressed=armed_;
        armed_=false;
        return pressed?Decision::continue_confirmed:Decision::reading;
    }
};
}
