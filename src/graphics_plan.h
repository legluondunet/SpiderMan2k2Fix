#pragma once
#include "graphics_settings.h"
#include <cstdint>
#include <type_traits>

// Versioned, fixed-width C ABI shared between the standalone client and fix.dll.
// No ownership of game objects, no calls into another process.
namespace graphics {
struct PlanV1 {
    std::uint32_t size;
    std::int32_t width,height;
    std::int32_t scene_x,scene_y,scene_w,scene_h;
    std::int32_t hud_x,hud_y,hud_w,hud_h;
    std::uint32_t fps,interval_ns;
    double projection_x_multiplier;
};
static_assert(std::is_standard_layout<PlanV1>::value,"Graphics ABI requires standard layout");
inline PlanV1 make_plan(int width,int height,const Settings& settings) {
    if(width<4||height<3||width>65535||height>65535||settings.fps<1||settings.fps>240)
        throw std::runtime_error("Invalid presentation plan dimensions or rate");
    auto r=scene(width,height,settings.aspect);
    auto h=fit_4_3(r.w,r.h);
    return {sizeof(PlanV1),width,height,r.x,r.y,r.w,r.h,r.x+h.x,r.y+h.y,h.w,h.h,
            settings.fps,static_cast<std::uint32_t>((1000000000ULL+settings.fps-1)/settings.fps),
            horizontal_projection_multiplier(r.w,r.h)};
}
#ifdef _WIN32
using PlanFn=int (__cdecl*)(int,int,unsigned,unsigned,PlanV1*,std::uint32_t);
#endif
}
