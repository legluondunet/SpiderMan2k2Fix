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
// Session state for the eventual native transition loop. Samples MUST
// represent verified presentation/visibility, not individual glyph draws.
// Count only intervals bounded by two visible, focused observations.
// A long sampling gap is not proof the tip remained readable.
class ReadingSession {
    ReadingGate gate_;
    bool active_=false,previous_readable_=false,have_tick_=false,finished_=false;
    std::uint64_t last_=0,readable_=0,minimum_=ReadingGate::default_minimum_ms;
    Decision terminal_=Decision::loading;
public:
    static constexpr std::uint64_t max_sample_gap_ms=250;
    void begin(std::uint64_t minimum_ms=ReadingGate::default_minimum_ms) noexcept {
        gate_.reset();active_=true;previous_readable_=false;have_tick_=false;
        finished_=false;last_=0;readable_=0;minimum_=minimum_ms;
        terminal_=Decision::loading;
    }
    void cancel() noexcept {
        gate_.reset();active_=false;finished_=false;
        previous_readable_=false;have_tick_=false;readable_=0;
    }
    std::uint64_t readable_ms() const noexcept {return readable_;}
    bool finished() const noexcept {return finished_;}
    Decision sample(std::uint64_t now,bool tip_visible,bool focused,
                    bool load_complete,bool confirm_down) noexcept {
        if(!active_)return Decision::loading;
        // A new/incomplete load must never inherit an old completion.
        // Caller must begin() each distinct transition.
        if(!load_complete&&finished_)return Decision::loading;
        if(finished_)return terminal_;
        const bool readable=tip_visible&&focused;
        if(have_tick_&&readable&&previous_readable_&&now>=last_) {
            const auto dt=now-last_;
            if(dt<=max_sample_gap_ms) {
                // Saturate at the requested minimum: no wrap or surplus.
                const auto remaining=minimum_-readable_;
                readable_+=dt<remaining?dt:remaining;
            }
        }
        if(have_tick_&&now<last_)gate_.reset();
        have_tick_=true;last_=now;previous_readable_=readable;
        // Explicit continuation is accepted only from a focused,
        // visible transition; no stale input from a hidden screen.
        const auto result=gate_.sample(load_complete,readable_,
                                       readable,confirm_down,minimum_);
        if(result==Decision::continue_automatic||
           result==Decision::continue_confirmed) {
            terminal_=result;finished_=true;
        }
        return result;
    }
};
}
