#pragma once
#include <cstdint>
#include <chrono>
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace graphics {
// HRESULT values from D3D8. The policy applies only to the probe's own device.
inline constexpr std::uint32_t device_lost=0x88760868u;
inline constexpr std::uint32_t device_not_reset=0x88760869u;
enum class DeviceAction { render, wait, reset, fail };
inline DeviceAction cooperative_action(std::uint32_t result,bool active) {
    if(result==device_lost)return DeviceAction::wait;
    if(result==device_not_reset)return active?DeviceAction::reset:DeviceAction::wait;
    if(result&0x80000000u)return DeviceAction::fail;
    return active?DeviceAction::render:DeviceAction::wait;
}
inline bool recoverable(std::uint32_t hr) {
    return hr==device_lost || hr==device_not_reset;
}
struct FrameStats {
    using Ns=std::chrono::nanoseconds;
    unsigned frames=0, intervals=0, gaps=0;
    Ns shortest=Ns::max(),longest{0},total{0},last{0};
    bool have_last=false;
    void discontinuity() {if(have_last)++gaps;have_last=false;}
    void present(Ns now) {
        ++frames;
        if(have_last) {
            if(now<last)throw std::runtime_error("Nonmonotonic present clock");
            const auto dt=now-last;
            shortest=(std::min)(shortest,dt);longest=(std::max)(longest,dt);
            total+=dt;++intervals;
        }
        last=now;have_last=true;
    }
    double average_fps() const {
        return total.count()>0?intervals*1e9/double(total.count()):0;
    }
};
}
