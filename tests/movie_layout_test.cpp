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
    using graphics::Aspect;
    auto wide=movie_layout::fit(1920,1200,640,277,Aspect::automatic);
    if(wide.canvas.w!=1920||wide.canvas.h!=1200||wide.content.x!=0||
       wide.content.y!=184||wide.content.w!=1920||wide.content.h!=831)return 11;
    auto full=movie_layout::fit(1920,1200,640,480,Aspect::automatic);
    if(full.content.x!=160||full.content.y||full.content.w!=1600||full.content.h!=1200)return 12;
    auto portrait=movie_layout::fit(1080,1920,640,480,Aspect::automatic);
    if(portrait.content.x||portrait.content.y!=555||portrait.content.w!=1080||portrait.content.h!=810)return 13;
    auto tall=movie_layout::fit(1920,1080,320,480,Aspect::automatic);
    if(tall.content.x!=600||tall.content.y||tall.content.w!=720||tall.content.h!=1080)return 14;
    auto classic=movie_layout::fit(1920,1200,640,277,Aspect::classic);
    if(classic.content.x!=160||classic.content.w!=1600||classic.content.h!=693)return 15;
    try{movie_layout::fit(0,1200,640,277,Aspect::automatic);return 16;}catch(const std::runtime_error&){}
    for(const auto dims:{graphics::RenderSize{2560,1440},graphics::RenderSize{3840,2160},graphics::RenderSize{2560,1080},graphics::RenderSize{3440,1440},graphics::RenderSize{5120,2160},graphics::RenderSize{3840,1080},graphics::RenderSize{5120,1440},graphics::RenderSize{7680,2160}}) {
        const auto w=int(dims.width),h=int(dims.height);
        auto m=movie_layout::fit(w,h,640,480,Aspect::automatic);
        if(m.content.w!=h*4/3||m.content.h!=h||m.content.x!=(w-m.content.w)/2||m.content.y)return 17;
        const auto quad=movie_quad::make(m.content,640,480,1024,512);
        if(quad[0].x!=m.content.x-.5f||quad[3].x!=m.content.x+m.content.w-.5f||quad[3].y!=h-.5f)return 18;
    }
    return 0;
}
