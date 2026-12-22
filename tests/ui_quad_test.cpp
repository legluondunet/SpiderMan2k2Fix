#include "graphics_settings.h"
#include <array>
#include <cmath>
// Reproduce the legacy Win32 header macro which broke the DLL build.
#ifndef near
#define near
#endif
#include "ui_quad.h"
#include "combo_prompts.h"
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
    if(!map_anchor(.7f,.5f,3440,1440,x,y)||std::fabs(x-(760.f+.7f*1920.f)/3440.f)>.00001f||y!=.5f)return 242;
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
    Bounds before{},after{};
    // Exit-dialog outlines use the ordinary canvas path again; no
    // special suppression of the vertical lines.
    Quad edge{{{-288,-54,.000329175f,329175.f,0xffffffff,0,0},
                {-286,-54,.000329175f,329175.f,0xffffffff,1,0},
                {-288,594,.000329175f,329175.f,0xffffffff,0,1},
                {-286,594,.000329175f,329175.f,0xffffffff,1,1}}};
    if(!bounds(edge,bb)||!map(edge,out,1920,1080)||!bounds(out,before)||
       std::fabs(before.l-24.f)>.01f)return 55;
    for(auto& v:edge){v.x=(v.x==-288?-288.f:2208.f);v.y=(v.y==-54?594.f:596.f);}
    if(!bounds(edge,bb)||!map(edge,out,1920,1080))return 56;
    Quad seam{{{-288,592,.000329175f,329175.f,0xffb2b2b2u,0,0},
                {2208,592,.000329175f,329175.f,0xffb2b2b2u,1,0},
                {-288,594,.000329175f,329175.f,0xffb2b2b2u,0,1},
                {2208,594,.000329175f,329175.f,0xffb2b2b2u,1,1}}};
    if(!bounds(seam,bb)||!map(seam,out,1920,1080)||!center_exit_seam(seam,out,bb,1920,1080)||
       !bounds(out,after)||std::fabs(after.b-540.f)>.02f||std::fabs(after.l-24.f)>.02f||
       std::fabs(after.r-1896.f)>.02f||std::fabs(after.b-after.t-2.f)>.02f)return 69;
    for(auto& v:seam)v.y-=4.f;
    if(!bounds(seam,bb)||!map(seam,out,1920,1080)||!center_exit_seam(seam,out,bb,1920,1080)||
       !bounds(out,after)||std::fabs(after.b-536.f)>.02f)return 70;
    for(auto& v:seam)v.y-=.35f*1080;
    if(!bounds(seam,bb)||center_exit_seam(seam,out,bb,1920,1080))return 71;
    if(center_exit_seam(seam,out,bb,1440,1080))return 72;
    // Carousel and submenu detection remain part of the input and menu renderer.
    Quad carousel{{{960,280,.000749167f,749167.f,0xffffffff,.001953125f,.001953125f},
                   {1728,280,.000749167f,749167.f,0xffffffff,.998046875f,.001953125f},
                   {960,920,.000749167f,749167.f,0xffffffff,.001953125f,.998046875f},
                   {1728,920,.000749167f,749167.f,0xffffffff,.998046875f,.998046875f}}};
    FrontendCarouselContext context;
    if(!bounds(carousel,bb))return 85;
    context.observe(carousel,bb,1920,1200);
    if(!context.seen())return 86;
    Quad background{{{0,0,.000915f,915000.f,0xffffffff,.00390625f,.001953125f},
                     {384,0,.000915f,915000.f,0xffffffff,.99609375f,.001953125f},
                     {0,640,.000915f,915000.f,0xffffffff,.00390625f,.998046875f},
                     {384,640,.000915f,915000.f,0xffffffff,.99609375f,.998046875f}}};
    if(!bounds(background,bb))return 91;
    context.observe(background,bb,1920,1200);
    if(context.seen())return 92;
    // Unrelated circle-shaped artwork must not arm the guard.
    for(auto& v:carousel)v.z=.000665833f;
    if(!bounds(carousel,bb))return 93;
    context.observe(carousel,bb,1920,1200);
    if(context.seen())return 94;
    Quad open_matte{{{-288,-432,.0003325f,332500.f,0xff000000,.5f,.5f},
                      {2208,-432,.0003325f,332500.f,0xff000000,.5f,.5f},
                      {-288,216,.0003325f,332500.f,0xff000000,.5f,.5f},
                      {2208,216,.0003325f,332500.f,0xff000000,.5f,.5f}}};
    FrontendCarouselContext submenu_context;
    if(!bounds(open_matte,bb))return 112;
    submenu_context.observe(open_matte,bb,1920,1080);
    if(!submenu_context.submenu()||!submenu_context.legacy_submenu())return 113;
    auto bg1080=background;
    for(auto& v:bg1080)v.y*=.9f;
    if(!bounds(bg1080,bb))return 118;
    submenu_context.observe(bg1080,bb,1920,1080);
    if(submenu_context.submenu())return 119;
    auto closed_matte=open_matte;
    for(auto& v:closed_matte)v.y+=.35f*1080;
    if(!bounds(closed_matte,bb))return 120;
    submenu_context.observe(closed_matte,bb,1920,1080);
    if(submenu_context.submenu())return 121;
    auto make_build99_quad=[](float l,float top,float rr,float bottom,float z,float rhw,float u,float v,float u2,float v2) {
        return Quad{{{l,top,z,rhw,0xffffffff,u,v},{rr,top,z,rhw,0xffffffff,u2,v},
                     {l,bottom,z,rhw,0xffffffff,u,v2},{rr,bottom,z,rhw,0xffffffff,u2,v2}}};
    };
    // Real Windows 1920x1200 confirmation outline, left and right.
    auto pause_left=make_build99_quad(655.26f,465.52f,657.26f,734.48f,.000246675f,246675.f,0,0,1,1);
    for(auto& v:pause_left)v.diffuse=0xffb2b2b2u;
    if(!bounds(pause_left,bb)||!map(pause_left,out,1920,1200)||
       !pause_confirmation_vertical(pause_left,out,bb,1920,1200)||!bounds(out,after)||
       std::fabs(after.l-705.f)>.02f||std::fabs(after.r-707.f)>.02f||
       after.t!=bb.t||after.b!=bb.b)return 137;
    auto pause_right=pause_left;
    for(auto& v:pause_right)v.x+=607.48f;
    if(!bounds(pause_right,bb)||!map(pause_right,out,1920,1200)||
       !pause_confirmation_vertical(pause_right,out,bb,1920,1200)||!bounds(out,after)||
       std::fabs(after.l-1213.f)>.02f||std::fabs(after.r-1215.f)>.02f)return 138;
    auto unrelated_border=pause_left;
    for(auto& v:unrelated_border)v.x+=30.f;
    if(!bounds(unrelated_border,bb)||!map(unrelated_border,out,1920,1200)||
       pause_confirmation_vertical(unrelated_border,out,bb,1920,1200))return 139;
    if(!bounds(pause_left,bb)||pause_confirmation_vertical(pause_left,out,bb,1600,1200))return 140;
    // Synthetic capture candidate, not an asserted measured font.
    auto modal_sample=make_build99_quad(950,490,960,514,.000165f,165000.f,.1f,.1f,.13f,.16f);
    if(!bounds(modal_sample,bb)||!pause_confirmation_atlas(modal_sample,bb,1920,1200))return 141;
    for(auto& v:modal_sample)v.z=.000498333f;
    if(!bounds(modal_sample,bb)||pause_confirmation_atlas(modal_sample,bb,1920,1200))return 142;
    if(!bounds(pause_left,bb)||pause_confirmation_atlas(pause_left,bb,1920,1200))return 143;
    // Exit modal evidence is independent of aspect correction.
    auto exit_upper=make_build99_quad(-288,-54,2208,594,.0003325f,332500.f,.5f,.5f,.5f,.5f);
    auto exit_lower=make_build99_quad(-288,594,2208,1242,.0003325f,332500.f,.5f,.5f,.5f,.5f);
    for(auto* q:{&exit_upper,&exit_lower})for(auto& v:*q)v.diffuse=0xff000000u;
    if(!bounds(exit_upper,bb)||exit_dialog_panel(exit_upper,bb,1920,1080)!=1)return 175;
    if(!bounds(exit_lower,bb)||exit_dialog_panel(exit_lower,bb,1920,1080)!=2)return 176;
    exit_lower[0].diffuse=0xffffffffu;
    if(exit_dialog_panel(exit_lower,bb,1920,1080))return 177;
    exit_lower[0].diffuse=0xff000000u;
    for(auto& v:exit_lower)v.z=.000665833f;
    if(exit_dialog_panel(exit_lower,bb,1920,1080))return 178;
    auto movie_top=make_build99_quad(0,0,1920,225,.000165833f,165833.f,.5f,.5f,.5f,.5f);
    auto movie_bottom=make_build99_quad(0,855,1920,1080,.000165833f,165833.f,.5f,.5f,.5f,.5f);
    auto movie_full=make_build99_quad(0,0,1920,1080,.000165833f,165833.f,.5f,.5f,.5f,.5f);
    if(!bounds(movie_top,bb)||cinematic_band(movie_top,bb,1920,1080)!=1)return 179;
    if(!bounds(movie_bottom,bb)||cinematic_band(movie_bottom,bb,1920,1080)!=2)return 180;
    if(!bounds(movie_full,bb)||cinematic_band(movie_full,bb,1920,1080)!=0)return 181;
    for(auto& v:movie_top)v.z=.0003325f;
    if(!bounds(movie_top,bb)||cinematic_band(movie_top,bb,1920,1080)!=0)return 182;
    auto setup_upper=make_build99_quad(-288,-237.6f,2208,194.4f,.0003325f,332500.f,.5f,.5f,.5f,.5f);
    auto setup_lower=make_build99_quad(-288,885.6f,2208,1317.6f,.0003325f,332500.f,.5f,.5f,.5f,.5f);
    for(auto* q:{&setup_upper,&setup_lower})for(auto& v:*q)v.diffuse=0xff000000u;
    FrontendCarouselContext setup;
    if(!bounds(setup_upper,bb))return 183;
    setup.observe(setup_upper,bb,1920,1080);
    if(setup.submenu())return 184;
    if(!bounds(setup_lower,bb))return 185;
    setup.observe(setup_lower,bb,1920,1080);
    if(!setup.submenu()||!setup.compact_submenu()||setup.legacy_submenu())return 186;
    setup.reset();
    if(setup.submenu())return 187;
    // One matte from each different frame must not combine.
    setup.observe(setup_lower,bb,1920,1080);
    if(setup.submenu())return 188;
    setup_upper[0].diffuse=0x80ffffffu;
    if(!bounds(setup_upper,bb))return 189;
    setup.observe(setup_upper,bb,1920,1080);
    if(setup.submenu())return 190;
    setup_upper[0].diffuse=0xff000000u;
    setup.observe(setup_upper,bb,1920,1080);
    if(!setup.compact_submenu())return 191;
    if(!bounds(exit_upper,bb))return 192;
    setup.reset();setup.observe(exit_upper,bb,1920,1080);
    if(setup.submenu())return 193;
    if(!bounds(carousel,bb))return 194;
    setup.observe(carousel,bb,1920,1200);
    if(setup.submenu())return 195;
    // Native font loading recognition: no vertex modification, and
    // both text families preserve their original atlas aspect.
    for(const auto dims:std::array<std::array<int,2>,11>{{{{640,480}},{{1024,768}},{{1600,1200}},{{1280,720}},{{1920,1080}},{{1920,1200}},{{2560,1440}},{{3840,2160}},{{2560,1080}},{{3440,1440}},{{5120,2160}}}}) {
        const int w=dims[0],h=dims[1];
        const float sx=w/1024.f,sy=h/768.f;
        for(bool is_tip:{false,true}) {
            const float cx=(is_tip?.4f:.48f)*w,cy=(is_tip?.5f:.85f)*h;
            const float hw=(is_tip?12.75f:14.45f)*sx*.5f,hh=24.65f*sy*.5f;
            auto sample=make_build99_quad(cx-hw,cy-hh,cx+hw,cy+hh,
                is_tip?.0000499148f:.0000665815f,is_tip?499167.f:665833.f,
                is_tip?.66796875f:.857421875f,.068359375f,
                is_tip?.6953125f:.888671875f,.123046875f);
            if(!bounds(sample,bb)||!native_font_loading_candidate(sample,bb,w,h))return 200;
            const auto ref=native_font_reference_bounds(bb,w,h);
            if(std::fabs(ref.b-ref.t-24.65f)>.02f||
               std::fabs(ref.r-ref.l-(is_tip?12.75f:14.45f))>.02f)return 201;
            for(auto& v:sample)v.y-=.25f*h;
            if(!bounds(sample,bb)||native_font_loading_candidate(sample,bb,w,h))return 202;
            for(auto& v:sample){v.y+=.25f*h;v.z=.000331667f;v.rhw=331667.f;}
            if(!bounds(sample,bb)||native_font_loading_candidate(sample,bb,w,h))return 203;
        }
    }
    // Native global-font combo symbols: exact measured source cells,
    // preserved quad geometry, tint, and rejection of other UI cells.
    using combo_prompts::Action;
    constexpr std::array<float,5> combo_u{.15234375f,.224609375f,.296875f,.369140625f,.44140625f};
    for(auto dim:std::array<std::array<int,2>,11>{{{{640,480}},{{1024,768}},{{1600,1200}},{{1280,720}},{{1920,1080}},{{1920,1200}},{{2560,1440}},{{3840,2160}},{{2560,1080}},{{3440,1440}},{{5120,2160}}}}) {
        const int w=dim[0],h=dim[1];
        for(unsigned i=0;i<combo_u.size();++i) {
            for(unsigned tint:{0xff4c4c4cu,0xffafafafu}) {
                const float l=.5f*w,t=(.17f+.045f*9)*h;
                auto q=make_build99_quad(l,t,l+34.031f*w/1920.f,t+27.844f*h/1080.f,
                    .000248333f,248333.f,combo_u[i],.03125f,
                    combo_u[i]+(i==4?.068359375f:.0625f),.578125f);
                for(auto& v:q)v.diffuse=tint;
                if(!bounds(q,bb)||combo_prompts::recognize(q,bb,w,h)!=static_cast<Action>(i+1))return 204;
                if(identity_layout(w,h)) {
                    if(map(q,out,w,h))return 205;
                    out=q;
                }else if(!map(q,out,w,h))return 205;
                const auto before=out;
                if(!combo_prompts::remap(out,static_cast<Action>(i+1)))return 206;
                for(unsigned j=0;j<4;++j)
                    if(std::memcmp(&before[j],&out[j],20)!=0||
                       out[j].u<float(i)/8||out[j].u>=float(i+1)/8)return 207;
                auto wrong=q;for(auto& v:wrong)v.y+=.014f*h;
                if(!bounds(wrong,bb)||combo_prompts::recognize(wrong,bb,w,h)!=Action::none)return 208;
                wrong=q;for(auto& v:wrong)v.diffuse=0xffffffff;
                if(!bounds(wrong,bb)||combo_prompts::recognize(wrong,bb,w,h)!=Action::none)return 209;
                wrong=q;for(auto& v:wrong)v.u-=combo_u[i]-.001953125f;
                if(!bounds(wrong,bb)||combo_prompts::recognize(wrong,bb,w,h)!=Action::none)return 210;
            }
        }
    }
    // Actual Field Goal notification from F7: P, P, K. Its native row
    // is not a combat-list row, and no list alignment must be applied.
    for(auto dim:std::array<std::array<int,2>,11>{{{{640,480}},{{1024,768}},{{1600,1200}},{{1280,720}},{{1920,1080}},{{1920,1200}},{{2560,1440}},{{3840,2160}},{{2560,1080}},{{3440,1440}},{{5120,2160}}}}) {
        const int w=dim[0],h=dim[1];
        constexpr std::array<float,3> lefts{855.6f,940.2f,1024.8f};
        constexpr std::array<Action,3> actions{Action::punch,Action::punch,Action::kick};
        for(unsigned i=0;i<actions.size();++i) {
            const float l=lefts[i]*w/1920.f,t=.385f*h,u=combo_u[combo_prompts::index(actions[i])];
            auto q=make_build99_quad(l,t,l+40.838f*w/1920.f,t+33.412f*h/1080.f,
                .0003325f,332500.f,u,.03125f,u+.0625f,.578125f);
            for(auto& v:q)v.diffuse=0xffffffffu;
            if(!bounds(q,bb)||combo_prompts::recognize_unlock(q,bb,w,h)!=actions[i]||
               combo_prompts::recognize(q,bb,w,h)!=Action::none)return 243;
            if(identity_layout(w,h))out=q;else if(!map(q,out,w,h))return 244;
            const auto prior=out;
            if(combo_prompts::align_sequence(q,out,bb,w,h)||std::memcmp(out.data(),prior.data(),sizeof(out))!=0)return 245;
            if(!combo_prompts::remap(out,actions[i]))return 246;
            for(unsigned j=0;j<4;++j)if(std::memcmp(&prior[j],&out[j],20)!=0)return 247;
            auto wrong=q;for(auto& v:wrong)v.y+=.020f*h;
            if(!bounds(wrong,bb)||combo_prompts::recognize_unlock(wrong,bb,w,h)!=Action::none)return 248;
            wrong=q;for(auto& v:wrong){v.z=.000248333f;v.rhw=248333.f;}
            if(!bounds(wrong,bb)||combo_prompts::recognize_unlock(wrong,bb,w,h)!=Action::none)return 249;
            wrong=q;for(auto& v:wrong)v.x-=.4f*w;
            if(!bounds(wrong,bb)||combo_prompts::recognize_unlock(wrong,bb,w,h)!=Action::none)return 250;
            wrong=q;for(auto& v:wrong)v.diffuse=0xffff0000u;
            if(!bounds(wrong,bb)||combo_prompts::recognize_unlock(wrong,bb,w,h)!=Action::none)return 251;
            wrong=q;wrong[0].u+=.003f;
            if(!bounds(wrong,bb)||combo_prompts::recognize_unlock(wrong,bb,w,h)!=Action::none)return 252;
        }
        // Other known source cells share the notification geometry and fade.
        for(unsigned i=0;i<combo_u.size();++i) {
            auto q=make_build99_quad(.46f*w,.385f*h,.46f*w+40.838f*w/1920.f,.385f*h+33.412f*h/1080.f,
                .0003325f,332500.f,combo_u[i],.03125f,combo_u[i]+(i==4?.068359375f:.0625f),.578125f);
            for(auto& v:q)v.diffuse=0x80bbbbbb;
            if(!bounds(q,bb)||combo_prompts::recognize_unlock(q,bb,w,h)!=static_cast<Action>(i+1))return 253;
        }
        // Punctuation, font atlas and unverified alternate web cell remain native.
        for(float u:{.416015625f,.001953125f}) {
            const bool comma=u>.4f;
            auto q=make_build99_quad(.46f*w,.385f*h,.46f*w+40.838f*w/1920.f,.385f*h+33.412f*h/1080.f,
                .0003325f,332500.f,u,comma?.00390625f:.03125f,u+(comma?.015625f:.0625f),comma?.064453125f:.578125f);
            for(auto& v:q)v.diffuse=0xffffffffu;
            if(!bounds(q,bb)||combo_prompts::recognize_unlock(q,bb,w,h)!=Action::none)return 254;
        }
    }
    const auto xbox=combo_prompts::make_atlas(combo_prompts::Style::xbox);
    const auto ps=combo_prompts::make_atlas(combo_prompts::Style::playstation);
    if(xbox==ps||xbox[0]||ps[0])return 211;
    for(unsigned a=0;a<5;++a) {
        unsigned bright_x=0,bright_p=0;
        for(unsigned y=0;y<64;++y)for(unsigned x=0;x<64;++x) {
            const auto idx=y*combo_prompts::atlas_w+a*64+x;
            bright_x+=xbox[idx]==0xfff8f8f8u;
            bright_p+=ps[idx]==0xfff8f8f8u;
        }
        if(bright_x<40||bright_p<40)return 212;
    }
    // Same sequence alignment in all input styles: exact native source
    // positions at 1080p, scaled proportionately in other viewports.
    for(const auto dim:std::array<std::array<int,2>,11>{{{{640,480}},{{1024,768}},{{1600,1200}},{{1280,720}},{{1920,1080}},{{1920,1200}},{{2560,1440}},{{3840,2160}},{{2560,1080}},{{3440,1440}},{{5120,2160}}}}) {
        const int w=dim[0],h=dim[1];
        for(unsigned row:{0u,6u,13u}) {
            for(unsigned type=0;type<8;++type) {
                const bool punctuation=type>=6;
                const float u=type<5?combo_u[type]:type==5?.001953125f:type==6?.416015625f:.376953125f;
                const float du=type==4?.068359375f:type==6?.015625f:type==7?.029296875f:.0625f;
                const float x=(type==4?153.6f:punctuation?186.6f:199.1f)*w/1920.f;
                const float y=(punctuation?176.707f:183.6f)*h/1080.f+row*.045f*h;
                const float width=(punctuation?14.062f:34.031f)*w/1920.f;
                const float height=(punctuation?37.5f:27.844f)*h/1080.f;
                auto q=make_build99_quad(x,y,x+width,y+height,.000248333f,248333.f,
                    u,punctuation?.00390625f:.03125f,u+du,punctuation?.064453125f:.578125f);
                for(auto& v:q)v.diffuse=0xff4c4c4cu;
                if(!bounds(q,bb))return 213;
                if(identity_layout(w,h)) {
                    if(map(q,out,w,h))return 213;
                    out=q;
                }else if(!map(q,out,w,h))return 213;
                const auto before=out;
                if(!combo_prompts::align_sequence(q,out,bb,w,h))return 214;
                for(unsigned j=0;j<4;++j)
                    if(std::fabs(out[j].y-before[j].y-15.442f*h/1080.f)>.002f||
                       out[j].x!=before[j].x||std::memcmp(&out[j].z,&before[j].z,20)!=0)return 215;
                for(auto& v:q)v.y+=.012f*h;
                if(!bounds(q,bb)||combo_prompts::align_sequence(q,out,bb,w,h))return 216;
            }
        }
    }
    // Functional menu context is recognized at exact 4:3 without
    // transforming geometry or authorizing unrelated viewport shapes.
    for(const auto dims:std::array<std::array<int,2>,3>{{{{640,480}},{{1024,768}},{{1600,1200}}}}) {
        const int w=dims[0],h=dims[1];
        if(!identity_layout(w,h))return 217;
        auto circle=make_build99_quad(.5f*w,(.5f-4.f/15)*h,.9f*w,(.5f+4.f/15)*h,
            .000749167f,749167.f,.001953125f,.001953125f,.998046875f,.998046875f);
        FrontendCarouselContext ctx;
        if(!bounds(circle,bb))return 218;
        ctx.observe(circle,bb,w,h);
        if(!ctx.seen())return 219;
        auto back=make_build99_quad(0,0,.2f*w,(8.f/15)*h,.000915f,915000.f,
            .00390625f,.001953125f,.99609375f,.998046875f);
        if(!bounds(back,bb))return 220;
        ctx.observe(back,bb,w,h);
        if(ctx.seen())return 221;
        for(bool top:{true,false}) {
            auto matte=make_build99_quad(-.15f*w,(top?-.22f:.82f)*h,1.15f*w,(top?.18f:1.22f)*h,
                .0003325f,332500.f,.5f,.5f,.5f,.5f);
            for(auto& v:matte)v.diffuse=0xff000000u;
            if(!bounds(matte,bb))return 222;
            ctx.observe(matte,bb,w,h);
        }
        if(!ctx.compact_submenu())return 223;
    }
    if(identity_layout(1920,1080)||identity_layout(800,800)||!combat_layout_size(2560,1440)||!combat_layout_size(3840,2160)||combat_layout_size(5121,2160)||!combat_layout_size(3440,1440)||combat_layout_size(5120,1440))return 224;
    if(!combat_layout_size(1366,768)||identity_layout(1366,768)||!combat_layout_size(1367,768))return 233;
    // Real 4K F7 frontend outline and 1920x1200 regression: preserve two whole pixels.
    for(const auto dims:std::array<std::array<int,2>,4>{{{{1920,1080}},{{1920,1200}},{{2560,1440}},{{3840,2160}}}}) {
        const int w=dims[0],h=dims[1];
        for(float edge:{.3638671875f*w,.6361328125f*w}) {
            auto line=make_build99_quad(edge-1.f,.41612f*h,edge+1.f,.58388f*h,
                .000246675f,246675.f,0.f,0.f,1.f,1.f);
            for(auto& v:line)v.diffuse=0xffb2b2b2u;
            if(!bounds(line,bb)||!map(line,out,w,h))return 234;
            const auto prior=out;
            if(!frontend_vertical_pixel_border(line,out,bb,w,h))return 235;
            {
                const unsigned side=frontend_exit_border_side(line,bb,w,h);
                if(side!=(edge<.5f*w?1u:2u))return 239;
                Quad mirror{};
                if(frontend_exit_mirror(out,side,w,mirror)!=(side==1))return 240;
                if(side==1) {
                    Bounds lb{},rb{};
                    if(!bounds(out,lb)||!bounds(mirror,rb)||std::fabs(lb.l+rb.r-w)>.02f||
                       std::fabs(lb.r+rb.l-w)>.02f||lb.t!=rb.t||lb.b!=rb.b)return 241;
                    for(unsigned i=0;i<4;++i)
                        if(std::memcmp(&out[i].y,&mirror[i].y,24)!=0)return 242;
                }
                if(!bounds(out,after)||std::fabs(after.r-after.l-2.f)>.01f||
                   std::fabs(after.l-std::round(after.l))>.01f)return 236;
                for(std::size_t i=0;i<out.size();++i)
                    if(out[i].y!=prior[i].y||out[i].z!=prior[i].z||out[i].rhw!=prior[i].rhw||
                       out[i].diffuse!=prior[i].diffuse||out[i].u!=prior[i].u||out[i].v!=prior[i].v)return 237;
                auto wrong=line;wrong[0].diffuse=0xffffffff;
                out=prior;
                if(frontend_vertical_pixel_border(wrong,out,bb,w,h))return 238;
            }
        }
    }
    // Real F7 level-end screen: require every evidence family.
    for(const auto dims:std::array<std::array<int,2>,11>{{{{640,480}},{{1024,768}},{{1600,1200}},{{1366,768}},{{1920,1080}},{{1920,1200}},{{2560,1440}},{{3840,2160}},{{2560,1080}},{{3440,1440}},{{5120,2160}}}}) {
        const int w=dims[0],h=dims[1];
        std::array<Quad,4> bonus{{
            make_build99_quad(-.15f*w,-.4f*h,1.15f*w,.2f*h,.000415833f,415833.f,.5f,.5f,.5f,.5f),
            make_build99_quad(-.15f*w,.8f*h,1.15f*w,1.4f*h,.000415833f,415833.f,.5f,.5f,.5f,.5f),
            make_build99_quad(0,0,1.2f*w,1.2f*h,.000915833f,915833.f,.015625f,.015625f,.984375f,.984375f),
            make_build99_quad(.08f*w,126.856f*h/1080.f,215.944f*w/1920.f,205.606f*h/1080.f,
                .000248333f,248333.f,114.f/512,38.f/512,132.f/512,69.f/512)
        }};
        unsigned mask=0;
        for(unsigned i=0;i<bonus.size();++i) {
            for(auto& v:bonus[i])v.diffuse=i==3?0xffafafafu:0xff000000u;
            if(!bounds(bonus[i],bb)||bonus_evidence(bonus[i],bb,w,h)!=(1u<<i))return 225;
            mask|=1u<<i;
            auto wrong=bonus[i];wrong[0].diffuse=0xffffffff;
            if(bonus_evidence(wrong,bb,w,h))return 226;
            wrong=bonus[i];wrong[0].rhw+=200.f;
            if(bonus_evidence(wrong,bb,w,h))return 227;
            if(bonus_frame_ready(15u^(1u<<i)))return 228;
        }
        if(!bonus_frame_ready(mask)||bonus_frame_ready(0))return 229;
        if(!bounds(bonus[3],bb))return 230;
        auto wrong=bonus[3];wrong[0].u+=1.f/512;
        if(bonus_evidence(wrong,bb,w,h))return 231;
        auto ordinary=make_build99_quad(-.15f*w,-.4f*h,1.15f*w,.2f*h,
            .0003325f,332500.f,.5f,.5f,.5f,.5f);
        for(auto& v:ordinary)v.diffuse=0xff000000u;
        if(!bounds(ordinary,bb)||bonus_evidence(ordinary,bb,w,h))return 232;
    }
    return 0;
}
