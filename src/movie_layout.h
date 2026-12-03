#pragma once
#include "graphics_settings.h"
#include <cstdint>
#include <stdexcept>

namespace movie_layout {
struct Layout {graphics::Rect canvas,content;};
// The original PC movie path is a 640x480 canvas with the Bink image
// centered vertically. Center and uniformly scale the original canvas,
// including its cinematic letterbox; never stretch to widescreen.
inline Layout fit(int width,int height,int movie_width,int movie_height,
                  graphics::Aspect aspect=graphics::Aspect::classic) {
    if(movie_width<=0||movie_height<=0||movie_width>640||movie_height>480)
        throw std::runtime_error("Movie dimensions outside reference 640x480 canvas");
    if(width<1||height<1)throw std::runtime_error("Invalid movie display dimensions");
    if(aspect==graphics::Aspect::automatic) {
        // Fit the decoded image itself, not a surrounding 4:3 canvas.
        // Never crop or stretch the source, including any encoded bars.
        int w=width,h=height;
        if(std::int64_t(width)*movie_height<=std::int64_t(height)*movie_width)
            h=int((std::int64_t(width)*movie_height+movie_width/2)/movie_width);
        else
            w=int((std::int64_t(height)*movie_width+movie_height/2)/movie_height);
        if(w<1||h<1)throw std::runtime_error("Movie destination too small");
        return {{0,0,width,height},{(width-w)/2,(height-h)/2,w,h}};
    }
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
