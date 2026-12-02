#include "movie_layout.h"
#include "movie_quad.h"
#include "movie_scene.h"
#include <stdexcept>
int main() {
    using movie_scene::Ownership;
    static_assert(movie_scene::classify(0,0)==Ownership::owned);
    static_assert(movie_scene::classify(movie_scene::invalid_call,0)==Ownership::existing_candidate);
    static_assert(movie_scene::classify(movie_scene::invalid_call,0x88760868u)==Ownership::unavailable);
    static_assert(movie_scene::classify(0x88760868u,0)==Ownership::unavailable);
    static_assert(movie_scene::classify(0x80004005u,0)==Ownership::unavailable);
    auto a=movie_layout::fit(1920,1080,640,427);
    if(a.canvas.x!=240||a.canvas.y!=0||a.canvas.w!=1440||a.canvas.h!=1080)return 1;
    if(a.content.x!=240||a.content.y!=59||a.content.w!=1440||a.content.h!=961)return 2;
    auto b=movie_layout::fit(640,480,640,480);
    if(b.content.x||b.content.y||b.content.w!=640||b.content.h!=480)return 3;
    auto c=movie_layout::fit(1280,1024,640,480);
    if(c.canvas.x||c.canvas.y!=32||c.canvas.w!=1280||c.canvas.h!=960)return 4;
    auto e=movie_layout::fit(1080,1920,320,240);
    if(e.canvas.w!=1080||e.canvas.h!=810||e.content.w!=540||e.content.h!=405)return 5;
    try{movie_layout::fit(1920,1080,1024,512);return 6;}catch(const std::runtime_error&){}
    try{movie_layout::fit(1920,1080,0,427);return 7;}catch(const std::runtime_error&){}
    auto q=movie_quad::make(a.content,640,427,1024,512);
    if(q[0].x!=239.5f||q[0].y!=58.5f||q[3].x!=1679.5f||q[3].y!=1019.5f)return 8;
    if(q[0].u!=1.f/1024||q[3].u!=641.f/1024||q[3].v!=428.f/512)return 9;
    try{movie_quad::make(a.content,640,427,640,427);return 10;}catch(const std::runtime_error&){}
    return 0;
}
