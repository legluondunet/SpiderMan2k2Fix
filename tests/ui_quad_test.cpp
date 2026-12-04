#include "graphics_settings.h"
#include <array>
#include <cmath>
// Reproduce the legacy Win32 header macro which broke the DLL build.
#ifndef near
#define near
#endif
#include "ui_quad.h"
#include <limits>
#include <cmath>
#include <cstring>
int main() {
    using namespace ui_quad;
    Quad q{{{0,100,.1f,1,0xffffffff,0,0},{1920,100,.1f,1,0xffffffff,1,0},
            {0,500,.1f,1,0xffffffff,0,1},{1920,500,.1f,1,0xffffffff,1,1}}},out{};
    if(!map(q,out,1920,1200))return 1;
    if(std::fabs(out[0].x-160)>.01f||std::fabs(out[1].x-1760)>.01f||
       out[0].y!=q[0].y)return 2;
    for(unsigned i=0;i<4;++i)
        if(std::memcmp(&q[i].z,&out[i].z,20)!=0)return 3;
    if(map(q,out,1600,1200))return 4;
    q[0].x=std::numeric_limits<float>::quiet_NaN();
    if(map(q,out,1920,1200))return 5;
    q[0].x=0;q[0].y=q[1].y=0;q[2].y=q[3].y=1200;
    if(map(q,out,1920,1200))return 6;
    q[2].y=q[3].y=200;
    if(map(q,out,1920,1200))return 7;
    // Build 57 showed this family both inside and far outside the viewport.
    for(auto& v:q){v.z=0;v.rhw=20;}
    q[0].x=q[2].x=1327.75f;q[1].x=q[3].x=1483.31f;
    q[0].y=q[1].y=349.975f;q[2].y=q[3].y=505.533f;
    if(!protected_projection_candidate(q)||map(q,out,1920,1200))return 8;
    for(auto& v:q){v.z=.000998333f;v.rhw=998333.f;}
    if(protected_projection_candidate(q)||!map(q,out,1920,1200))return 9;
    ToggleKey key;
    if(key.sample(true,true,0)||key.sample(true,false,10)||
       key.sample(true,false,130)||!key.sample(true,true,131)||
       key.sample(true,true,200))return 10;
    if(key.sample(false,true,300)||key.sample(true,true,400)||
       key.sample(true,false,401)||key.sample(true,true,410))return 11;
    if(key.sample(true,false,500)||key.sample(true,false,620)||
       !key.sample(true,true,621))return 12;
    float x=0,y=0;
    if(!map_anchor(.7f,.5f,1920,1200,x,y)||std::fabs(x-2.f/3)>.00001f||y!=.5f)return 13;
    if(map_anchor(.7f,.5f,1600,1200,x,y)||map_anchor(-1,.5f,1920,1200,x,y))return 14;
    if(!map_anchor(.7f,.5f,1920,1080,x,y)||std::fabs(x-.65f)>.00001f)return 15;
    CaptureSet<2> set;
    CaptureKey a{1,2,3,4,0,1,0},b{1,2,3,4,0,0,0},c{2,2,3,4,0,1,0};
    if(!set.insert(a)||set.insert(a)||!set.insert(b)||set.insert(c)||set.size()!=2)return 16;
    set.reset();if(set.size()||!set.insert(c))return 17;
    if(capture_bin(1.e20f)!=8192||capture_bin(-1.e20f)!=-8192||
       capture_bin(std::numeric_limits<float>::quiet_NaN())!=0)return 18;
    Bounds bb{};if(!bounds(q,bb)||capture_key(q,bb,true)==capture_key(q,bb,false))return 19;
    // Real 1920x1080 Wine trace: outline must remain attached to its
    // untransformed matte panel, while an ordinary inside frame maps.
    for(auto& v:q){v.z=.000329175f;v.rhw=329175.f;}
    q[0].x=q[2].x=-288;q[1].x=q[3].x=-286;
    q[0].y=q[1].y=-432;q[2].y=q[3].y=216;
    if(!bounds(q,bb)||!overscan_matte_outline(q,bb,1920,1080)||map(q,out,1920,1080))return 20;
    q[0].x=q[2].x=-288;q[1].x=q[3].x=2208;
    q[0].y=q[1].y=214;q[2].y=q[3].y=216;
    if(!bounds(q,bb)||!overscan_matte_outline(q,bb,1920,1080)||map(q,out,1920,1080))return 21;
    q[0].x=q[2].x=96;q[1].x=q[3].x=98;
    q[0].y=q[1].y=60;q[2].y=q[3].y=1020;
    if(!bounds(q,bb)||overscan_matte_outline(q,bb,1920,1080)||!map(q,out,1920,1080))return 22;
    // Capture classification is independent of the mapping decision.
    Quad glyph{{{900,420,.00033f,330000.f,0xffffffff,.2f,.3f},
                {920,420,.00033f,330000.f,0xffffffff,.24f,.3f},
                {900,450,.00033f,330000.f,0xffffffff,.2f,.38f},
                {920,450,.00033f,330000.f,0xffffffff,.24f,.38f}}};
    if(!bounds(glyph,bb)||capture_family(glyph,bb,1920,1080)!=CaptureFamily::atlas_candidate)return 23;
    const auto akey=capture_key(glyph,bb,true,1);
    if(akey==capture_key(glyph,bb,true,2))return 24;
    glyph[0].u+=.01f;
    if(akey==capture_key(glyph,bb,true,1))return 25;
    CaptureBuckets buckets;
    for(int i=0;i<40;++i) {
        CaptureKey k{};k[0]=i;
        if(!buckets.insert(CaptureFamily::atlas_candidate,k))return 26;
    }
    CaptureKey extra{};extra[0]=40;
    if(buckets.insert(CaptureFamily::atlas_candidate,extra)||
       !buckets.insert(CaptureFamily::small,extra)||
       !buckets.insert(CaptureFamily::projected,extra)||
       !buckets.insert(CaptureFamily::large,extra)||buckets.size()!=43)return 27;
    buckets.reset();if(buckets.size()!=0)return 28;
    TextureTokens tokens;
    if(tokens.token(0)!=0||tokens.token(100)!=1||tokens.token(200)!=2||
       tokens.token(100)!=1)return 29;
    tokens.reset();if(tokens.token(200)!=1)return 30;
    for(std::uintptr_t i=1;i<=63;++i)if(tokens.token(i)!=int(i+1))return 31;
    if(tokens.token(500)!=-1||tokens.token(200)!=1)return 32;
    // Real capture 3 geometry, normalized across the approved sizes.
    Quad title{{{831.77f,358.691f,.000581667f,581667.f,0xffffffff,.447266f,.0742188f},
                {865.65f,358.691f,.000581667f,581667.f,0xffffffff,.488281f,.0742188f},
                {831.77f,407.971f,.000581667f,581667.f,0xffffffff,.447266f,.134766f},
                {865.65f,407.971f,.000581667f,581667.f,0xffffffff,.488281f,.134766f}}};
    PauseSequence seq;
    if(pause_part(title,1920,1080)!=PausePart::title||
       seq.observe(PausePart::title)!=PausePart::none||
       seq.observe(PausePart::backdrop)!=PausePart::none||
       seq.observe(PausePart::title)!=PausePart::title||
       seq.observe(PausePart::none)!=PausePart::none||
       seq.observe(PausePart::entry)!=PausePart::none)return 33;
    for(const auto size:std::array<std::array<int,2>,5>{{{640,480},{1280,720},{1280,1024},{1920,1080},{1920,1200}}}) {
        const int w=size[0],h=size[1];
        Quad scaled=title;
        for(auto& v:scaled){v.x*=w/1920.f;v.y*=h/1080.f;}
        if(pause_part(scaled,w,h)!=PausePart::title)return 34;
        if(map(scaled,out,w,h))scaled=out;
        Bounds before{},after{};
        if(!bounds(scaled,before)||!enlarge_pause(scaled,PausePart::title,w,h)||!bounds(scaled,after))return 35;
        const auto c=graphics::fit_4_3(w,h);
        if(std::fabs((after.r-after.l)-(before.r-before.l)*1.25f)>.001f||
           std::fabs((after.b-after.t)-(before.b-before.t)*1.25f)>.001f||
           std::fabs(after.l-(c.x+c.w*.5f+(before.l-c.x-c.w*.5f)*1.25f))>.001f||
           std::fabs(after.t+after.b-before.t-before.b)>.001f)return 36;
    }
    // Main menu and gameplay font depths must not be classified as pause.
    for(auto& v:title){v.z=.000331667f;v.rhw=331667.f;}
    if(pause_part(title,1920,1080)!=PausePart::none)return 37;
    return 0;
}
