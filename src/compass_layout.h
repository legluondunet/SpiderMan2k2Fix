#pragma once
#include "graphics_settings.h"
#include <array>
#include <cmath>

namespace compass_layout {
using Matrix=std::array<float,16>;
// Authenticated frontend carousel anchor, not an asset-name match.
inline bool carousel_candidate(bool mapped,bool frontend,bool gameplay,
                               bool entity_type,float x,float y) noexcept {
    return mapped&&frontend&&!gameplay&&entity_type&&
        std::fabs(x-.7f)<.0002f&&std::fabs(y-.5f)<.0002f;
}
// Scoped render-stage correction. Map the full viewport horizontally around
// the already mapped carousel anchor, not around the screen centre.
// X' = anchor + factor*(X-anchor); leave Y, depth and rotation alone.
struct CarouselViewport {int x=0,width=0;};
inline bool carousel_viewport(int w,int h,CarouselViewport& out) noexcept {
    if(w<640||h<480||!graphics::standard_canvas(unsigned(w),unsigned(h)))return false;
    const auto canvas=graphics::fit_4_3(w,h);
    if(canvas.w>=w)return false;
    const double center=double(w-canvas.w)*.5+double(canvas.w)*.7;
    const int x=int(std::lround(center*(1.-double(canvas.w)/w)));
    if(x<0||x+canvas.w>w)return false;
    out={x,canvas.w};return true;
}
// Exact US 1.3 carousel mesh signatures observed in all tested modes.
// Buffered draws carry a start vertex in the pointer slot (zero is valid).
// Never dereference it; UP draws require a non-null vertex buffer.
inline constexpr bool carousel_mesh_signature(bool buffered,bool vertices,unsigned primitive,
                                               unsigned count,unsigned stride) noexcept {
    return primitive==5&&(buffered?(stride==0x80000040u&&(count==1097||count==1700)):
        (vertices&&stride==64&&count==1056));
}
// Row-vector affine widget transform. Scale its horizontal basis only;
// keep translation, vertical/depth basis and homogeneous column intact.
// The caller must establish compass ownership and the actual UI viewport.
// This is a geometric trial, not a general projection correction.
inline bool narrow_horizontal(Matrix& matrix,int viewport_width,int viewport_height) noexcept {
    // Use the same supported display envelope and exact 4:3 canvas as
    // the UI mapper, rather than a fixed minimum 16:9 scale factor.
    if(viewport_width<640||viewport_height<480||
       !graphics::standard_canvas(unsigned(viewport_width),unsigned(viewport_height)))return false;
    const auto canvas=graphics::fit_4_3(viewport_width,viewport_height);
    if(canvas.w>=viewport_width)return false;
    const float factor=float(canvas.w)/float(viewport_width);
    for(float f:matrix)if(!std::isfinite(f))return false;
    if(std::fabs(matrix[3])>1e-5f||std::fabs(matrix[7])>1e-5f||
       std::fabs(matrix[11])>1e-5f||std::fabs(matrix[15]-1.f)>1e-5f)return false;
    for(unsigned i:{0u,4u,8u})matrix[i]*=factor;
    return true;
}
}
