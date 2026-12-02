#pragma once
#include "graphics_settings.h"
#include <cstdint>
#include <stdexcept>

namespace movie_layout {
struct Layout {graphics::Rect canvas,content;};
// The original PC movie path is a 640x480 canvas with the Bink image
// centered vertically. Center and uniformly scale the original canvas,
// including its cinematic letterbox; never stretch to widescreen.
inline Layout fit(int width,int height,int movie_width,int movie_height) {
    if(movie_width<=0||movie_height<=0||movie_width>640||movie_height>480)
        throw std::runtime_error("Movie dimensions outside reference 640x480 canvas");
    const auto canvas=graphics::fit_4_3(width,height);
    const auto scale=[&](int size,int extent,int reference) {
        return int((std::int64_t(size)*extent+reference/2)/reference);
    };
    const int w=scale(movie_width,canvas.w,640);
    const int h=scale(movie_height,canvas.h,480);
    if(w<1||h<1)throw std::runtime_error("Movie destination too small");
    // Match original placement for 640-wide movies and center narrower
    // movies rather than anchoring them to the left of the canvas.
    return {canvas,{canvas.x+(canvas.w-w)/2,canvas.y+(canvas.h-h)/2,w,h}};
}
}
