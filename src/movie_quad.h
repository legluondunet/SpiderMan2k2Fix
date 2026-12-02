#pragma once
#include "movie_layout.h"
#include <array>
namespace movie_quad {
struct Vertex {float x,y,z,rhw,u,v;};
// D3D8 pretransformed vertices use integer pixel centers. The texture's
// valid content is surrounded by replicated edge texels (one pixel border).
inline std::array<Vertex,4> make(graphics::Rect dst,int w,int h,int tw,int th) {
    if(w<1||h<1||tw<w+2||th<h+2||dst.w<1||dst.h<1)
        throw std::runtime_error("Invalid movie quad dimensions");
    const float l=dst.x-.5f,t=dst.y-.5f,r=l+dst.w,b=t+dst.h;
    const float u0=1.f/tw,v0=1.f/th,u1=float(w+1)/tw,v1=float(h+1)/th;
    return {{{l,t,0,1,u0,v0},{r,t,0,1,u1,v0},{l,b,0,1,u0,v1},{r,b,0,1,u1,v1}}};
}
}
