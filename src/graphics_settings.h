#pragma once
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>

namespace graphics {
inline constexpr char default_ini[]="[Graphics]\r\nAspectRatio=auto\r\nFPSLimit=60\r\n\r\n[Features]\r\nLoadingTipsDuration=5000\r\nLoadingWaitDuration=2500\r\n\r\n[Debug]\r\nLog=0\r\n";
enum class Aspect { automatic, classic };
struct Settings {Aspect aspect=Aspect::automatic; unsigned fps=60;};
// Aspect selects geometry only. All standard profiles use the same
// modernization group. QHD/UHD validated under Wine/Gamescope;
// 3440x1440 and 5120x1440 validated under Wine/Gamescope.
// Keep the build 266 dimensional ceiling: Dual UHD rendering quality
// was rejected by the maintainer despite successful initialization.
enum class LaunchProfile { combined_widescreen, classic_requested, classic_native, classic_fallback };
// Allow the first integer pixel at or above the ideal 16:9 width.
// 1366x768 is a common rounded 16:9 mode, not an ultrawide mode.
// Use the actual dimensions for projection and HUD mapping.
inline constexpr bool at_most_rounded_16_9(unsigned w,unsigned h) noexcept {
    return h!=0&&std::uint64_t(w)<=(16ull*h+8)/9;
}
// Commercial 21:9 modes and 32:9 (3840x1080, 5120x1440)
// share the same horizontal projection and centered 4:3 UI.
// Keep ratios above 32:9 and widths above 5120 out.
inline constexpr bool at_most_ultrawide(unsigned w,unsigned h) noexcept {
    return h!=0&&9ull*w<=32ull*h;
}
inline constexpr unsigned max_render_width=5120,max_render_height=2160;
inline constexpr bool render_extent(unsigned w,unsigned h) noexcept {
    return w>=640&&h>=480&&w<=max_render_width&&h<=max_render_height;
}
inline constexpr bool standard_canvas(unsigned w,unsigned h) noexcept {
    return render_extent(w,h)&&3*w>=4*h&&at_most_ultrawide(w,h);
}
inline constexpr LaunchProfile standard_profile(Aspect aspect,unsigned w,unsigned h) noexcept {
    if(aspect==Aspect::classic)return LaunchProfile::classic_requested;
    if(standard_canvas(w,h)&&3*w==4*h)
        return LaunchProfile::classic_native;
    if(standard_canvas(w,h)&&3*w>4*h)
        return LaunchProfile::combined_widescreen;
    return LaunchProfile::classic_fallback;
}
struct RenderSize {unsigned width,height;};
inline constexpr RenderSize classic_render_size(unsigned w,unsigned h) noexcept {
    const auto units=(std::min)((std::min)(w/4,h/3),max_render_height/3);
    // Retain a supported reference even on unusually small desktops.
    return units<160?RenderSize{1024,768}:RenderSize{4*units,3*units};
}

inline Settings parse(std::string_view aspect,std::string_view fps) {
    Settings result;
    if(aspect=="auto")result.aspect=Aspect::automatic;
    else if(aspect=="4:3")result.aspect=Aspect::classic;
    else throw std::runtime_error("Graphics.AspectRatio must be auto or 4:3");
    unsigned value=0;
    if(fps.empty()||fps.size()>3)throw std::runtime_error("Graphics.FPSLimit must be 1..240");
    for(char c:fps) {
        if(c<'0'||c>'9')throw std::runtime_error("Graphics.FPSLimit must be 1..240");
        value=value*10+unsigned(c-'0');
    }
    if(value<1||value>240)throw std::runtime_error("Graphics.FPSLimit must be 1..240");
    result.fps=value;return result;
}
struct Rect {int x,y,w,h;};
inline Rect fit_4_3(int width,int height) {
    if(width<=0||height<=0)throw std::runtime_error("Invalid display dimensions");
    const auto w=std::int64_t(width),h=std::int64_t(height);
    // Keep an exact 4:3 viewport, centered with at most one-pixel asymmetric margin.
    const auto units=(std::min)(w/4,h/3);
    if(!units)throw std::runtime_error("Display too small for 4:3 viewport");
    const int vw=int(units*4),vh=int(units*3);
    return {(width-vw)/2,(height-vh)/2,vw,vh};
}
inline Rect scene(int width,int height,Aspect aspect) {
    if(width<=0||height<=0)throw std::runtime_error("Invalid display dimensions");
    if(aspect==Aspect::classic)return fit_4_3(width,height);
    return {0,0,width,height};
}
// Horizontal projection scale for a confirmed perspective matrix that was
// authored for 4:3. Do not apply to arbitrary matrices or screen-space UI.
inline double horizontal_projection_multiplier(int width,int height) {
    if(width<=0||height<=0)throw std::runtime_error("Invalid projection dimensions");
    return (4.0*height)/(3.0*width);
}
// A rational deadline sequence for a future frame pacing implementation.
// Keep a fixed epoch and round only after calculating each frame index;
// never accumulate rounded frame durations. Actual wait/present integration
// is intentionally separate and has not been enabled in the original game.
inline std::chrono::nanoseconds frame_offset(std::uint64_t frame,unsigned fps) {
    if(!fps||fps>240||frame>86400000ULL)throw std::runtime_error("Invalid frame pacing input");
    return std::chrono::nanoseconds((frame*1000000000ULL)/fps);
}

// Monotonic cap scheduler for presentation, not simulation. Anchor the
// next deadline to the actual frame start, so missed frames never trigger
// a catch-up burst. Ceiling avoids requesting an interval below the cap.
class FrameCap {
    std::chrono::nanoseconds interval_;
    std::chrono::nanoseconds next_{0};
public:
    explicit FrameCap(unsigned fps) {
        if(!fps||fps>240)throw std::runtime_error("Invalid FPS cap");
        interval_=std::chrono::nanoseconds((1000000000ULL+fps-1)/fps);
    }
    bool ready(std::chrono::nanoseconds now) const {return now>=next_;}
    void start(std::chrono::nanoseconds now) {
        if(!ready(now))throw std::runtime_error("Frame started before cap deadline");
        next_=now+interval_;
    }
    std::chrono::nanoseconds next() const {return next_;}
};
}
