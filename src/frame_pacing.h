#pragma once
#include "graphics_settings.h"
#include <cstdint>
#include <limits>

namespace frame_pacing {
inline constexpr bool supported(unsigned fps) noexcept {return fps==graphics::limited_fps;}
using Tick=std::int64_t;
// Deadline is relative to each actual frame start, not a fixed epoch.
// A slow frame never triggers a catch-up burst.
struct State {
    Tick start=0,frequency=0,interval=0;
    unsigned fps=0;
    bool valid=false,slept=false;
    void begin(unsigned rate,Tick hz,Tick now) noexcept {
        *this={};
        if(!supported(rate)||hz<1000||hz>(std::numeric_limits<Tick>::max)()/1000||now<0)return;
        start=now;frequency=hz;fps=rate;
        interval=hz/rate+(hz%rate!=0);
        valid=true;
    }
    // Keep at most a short final wait active. The game's existing
    // timeBeginPeriod(1) supports the coarse Sleep phase.
    unsigned sleep_ms(Tick remaining) const noexcept {
        const auto whole=remaining*1000/frequency;
        return whole>1?static_cast<unsigned>(whole-1):0u;
    }
    // A native stopwatch sample is always available as a fallback.
    // Wait only on phase 1; phase 2 measures the actual elapsed time.
    template<class Clock,class Sleep,class Pause>
    float sample(unsigned rate,float native_elapsed,bool wait,Clock&& clock,
                 Sleep&& sleep,Pause&& pause) noexcept {
        if(!valid||rate!=fps)return native_elapsed;
        // Limit polling even if a broken clock stops advancing.
        for(unsigned tries=0;tries<1000000;++tries) {
            Tick now=0;
            if(!clock(now)||now<start)break;
            const Tick elapsed=now-start;
            if(!wait||elapsed>=interval)
                return static_cast<float>(static_cast<double>(elapsed)/static_cast<double>(frequency));
            const unsigned ms=sleep_ms(interval-elapsed);
            if(ms) {slept=true;sleep(ms);}
            else pause();
        }
        valid=false;
        return native_elapsed;
    }
};
// The engine can issue several Presents per outer update, including
// duplicate refreshes without new drawing. Pace every native Present,
// independently of artwork recognition; movie playback owns its timing.
struct NativePresentState {
    State timing;
    const void* device=nullptr;
    template<class Clock,class Sleep,class Pause>
    bool before_present(unsigned rate,bool native_frame,const void* current,Tick hz,
                        Clock&& clock,Sleep&& sleep,Pause&& pause) noexcept {
        if(!supported(rate)||!native_frame||!current) { *this={};return false; }
        bool paced=false;
        if(device==current&&timing.valid) {
            timing.sample(rate,0.0f,true,clock,sleep,pause);
            paced=timing.valid;
        }
        Tick now=0;
        const bool ok=clock(now);
        timing.begin(rate,ok?hz:0,now);
        device=current;
        return paced;
    }
};

}
