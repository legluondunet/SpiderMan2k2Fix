#pragma once
#include <cstdint>
#include <array>
#include "graphics_settings.h"

namespace graphics {
struct WindowGeometry {
    long left=0,top=0,right=0,bottom=0,client_w=0,client_h=0;
    std::uint32_t style=0;
};
inline bool same_geometry(const WindowGeometry& a,const WindowGeometry& b) {
    return a.left==b.left&&a.top==b.top&&a.right==b.right&&a.bottom==b.bottom&&
           a.client_w==b.client_w&&a.client_h==b.client_h&&a.style==b.style;
}
inline bool covers_monitor(const WindowGeometry& w,long left,long top,long right,long bottom) {
    return right>left&&bottom>top&&w.left==left&&w.top==top&&w.right==right&&w.bottom==bottom&&
           w.client_w==right-left&&w.client_h==bottom-top&&!(w.style&0x00c40000u);
}
inline bool covers_classic_scene(const WindowGeometry& w,long left,long top,long right,long bottom) {
    if(right-left<4||bottom-top<3)return false;
    const auto r=fit_4_3(int(right-left),int(bottom-top));
    return covers_monitor(w,left+r.x,top+r.y,left+r.x+r.w,top+r.y+r.h);
}
// Four disjoint monitor-relative rectangles surrounding the 4:3 scene.
inline std::array<Rect,4> classic_margins(int width,int height) {
    const auto r=fit_4_3(width,height);
    return {{{0,0,r.x,height},{r.x+r.w,0,width-r.x-r.w,height},
             {r.x,0,r.w,r.y},{r.x,r.y+r.h,r.w,height-r.y-r.h}}};
}
// Only counts transitions between available observations. An absent window
// invalidates the last observation; do not infer focus or size while absent.
struct WindowObservations {
    unsigned samples=0,absent=0,changes=0,focus_losses=0,focus_returns=0;
    bool previous=false,focused=false;
    WindowGeometry last{};
    void missing(){++absent;previous=false;}
    void sample(WindowGeometry geometry,bool focus) {
        ++samples;
        if(previous) {
            if(!same_geometry(last,geometry))++changes;
            if(focused&&!focus)++focus_losses;
            if(!focused&&focus)++focus_returns;
        }
        last=geometry;focused=focus;previous=true;
    }
};
}
