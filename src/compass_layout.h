#pragma once
#include <array>
#include <cmath>

namespace compass_layout {
using Matrix=std::array<float,16>;
// Row-vector affine widget transform. Scale its horizontal basis only;
// keep translation, vertical/depth basis and homogeneous column intact.
// The caller must establish compass ownership and the actual UI viewport.
// This is a geometric trial, not a general projection correction.
inline bool narrow_horizontal(Matrix& matrix,int viewport_width,int canvas_width) noexcept {
    if(viewport_width<=0||canvas_width<=0||canvas_width>=viewport_width)return false;
    const float factor=float(canvas_width)/float(viewport_width);
    if(factor<.749f||factor>=1.f)return false;
    for(float f:matrix)if(!std::isfinite(f))return false;
    if(std::fabs(matrix[3])>1e-5f||std::fabs(matrix[7])>1e-5f||
       std::fabs(matrix[11])>1e-5f||std::fabs(matrix[15]-1.f)>1e-5f)return false;
    for(unsigned i:{0u,4u,8u})matrix[i]*=factor;
    return true;
}
}
