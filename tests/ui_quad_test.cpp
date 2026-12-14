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
    // Real F7 sample: native 32.67 x 35.64, mapped 24.50 x 35.64.
    Quad button{{{153.6f,295.92f,.000248333f,248333.f,0xff8c8c8c,.224609375f,.03125f},
                 {186.27f,295.92f,.000248333f,248333.f,0xff8c8c8c,.287109375f,.03125f},
                 {153.6f,331.56f,.000248333f,248333.f,0xff8c8c8c,.224609375f,.578125f},
                 {186.27f,331.56f,.000248333f,248333.f,0xff8c8c8c,.287109375f,.578125f}}};
    Bounds native{},before{},after{};
    if(!bounds(button,native)||!map(button,out,1920,1080)||!bounds(out,before))return 33;
    if(!restore_combat_button_width(button,out,native,1920,1080)||!bounds(out,after))return 34;
    if(std::fabs((after.r-after.l)-(native.r-native.l))>.01f||
       std::fabs((after.l+after.r)-(before.l+before.r))>.01f||
       after.t!=before.t||after.b!=before.b)return 35;
    for(std::size_t i=0;i<out.size();++i)
        if(out[i].u!=button[i].u||out[i].v!=button[i].v||out[i].diffuse!=button[i].diffuse)return 36;
    auto wrong=button;wrong[0].u=.1f;
    if(combat_button_width_candidate(wrong,native,1920,1080)||combat_button_width_candidate(button,native,1440,1080))return 37;
    wrong=button;for(auto& v:wrong)v.z=.0003325f;
    if(combat_button_width_candidate(wrong,native,1920,1080))return 38;
    Quad panel{{{96,54,.0003325f,332500.f,0xff000000,.5f,.5f},
                {1824,54,.0003325f,332500.f,0xff000000,.5f,.5f},
                {96,1026,.0003325f,332500.f,0xff000000,.5f,.5f},
                {1824,1026,.0003325f,332500.f,0xff000000,.5f,.5f}}};
    if(!bounds(panel,bb)||!combat_panel(panel,bb,1920,1080))return 39;
    panel[0].diffuse=0xffffffff;
    if(combat_panel(panel,bb,1920,1080))return 40;
    // Real build 80 right-column pitch: 43.68 native, 32.76 mapped,
    // with restored width 32.67. Target width unchanged, pitch 45.9.
    auto left=button,right=button;
    for(auto& v:left)v.x+=960.f-153.6f;
    right=left;for(auto& v:right)v.x+=43.68f;
    Bounds l{},rr{},lo{},ro{};Quad lout{},rout{};
    if(!bounds(left,l)||!bounds(right,rr)||!map(left,lout,1920,1080)||!map(right,rout,1920,1080)||
       !restore_combat_button_width(left,lout,l,1920,1080)||!restore_combat_button_width(right,rout,rr,1920,1080)||
       !spread_combat_sequence(left,lout,l,1920,1080)||!spread_combat_sequence(right,rout,rr,1920,1080)||
       !bounds(lout,lo)||!bounds(rout,ro))return 41;
    if(std::fabs((ro.l-lo.l)-45.9f)>.02f||std::fabs((ro.l-lo.r)-13.23f)>.02f||
       std::fabs((ro.r-ro.l)-32.67f)>.02f||lo.t!=l.t||ro.b!=rr.b)return 42;
    // Synthetic punctuation in the same measured strip, between icons:
    // move its center with the same advance, not its glyph dimensions.
    auto comma=left;for(auto& v:comma) {
        v.x=998.f+(v.x-960.f)*.2f;v.y+=3;
        v.u=.01f+(v.u-.224609375f)*.2f;v.v=.1f+(v.v-.03125f)*.1f;
    }
    Bounds cb{},cbo{},cba{};Quad cout{};
    if(!bounds(comma,cb)||!map(comma,cout,1920,1080)||!bounds(cout,cbo)||
       !spread_combat_sequence(comma,cout,cb,1920,1080)||!bounds(cout,cba))return 43;
    if(cba.l<=cbo.l||std::fabs((cba.r-cba.l)-(cbo.r-cbo.l))>.01f)return 44;
    for(auto& v:left)v.diffuse=0xffafafafu;
    if(!map(left,lout,1920,1080)||!brighten_combat_available(left,lout,l,1920,1080)||
       lout[0].diffuse!=0xffe6e6e6u)return 45;
    for(auto& v:left)v.diffuse=0xff666666u;
    if(!map(left,lout,1920,1080)||brighten_combat_available(left,lout,l,1920,1080)||
       lout[0].diffuse!=0xff666666u)return 46;
    // Real attack-label bounds from F7; color available is synthetic.
    Quad label{{{384,678.001f,.000248333f,248333.f,0xffafafaf,.722656f,.144531f},
                {408.225f,678.001f,.000248333f,248333.f,0xffafafaf,.757812f,.144531f},
                {384,718.801f,.000248333f,248333.f,0xffafafaf,.722656f,.205078f},
                {408.225f,718.801f,.000248333f,248333.f,0xffafafaf,.757812f,.205078f}}};
    Bounds lb{};if(!bounds(label,lb)||!map(label,out,1920,1080)||!brighten_combat_available(label,out,lb,1920,1080)||
       spread_combat_sequence(label,out,lb,1920,1080)||out[0].diffuse!=0xffe6e6e6u)return 47;
    for(auto& v:label)v.y-=100;
    if(!bounds(label,lb)||!map(label,out,1920,1080)||brighten_combat_available(label,out,lb,1920,1080))return 48;
    // Real build 81 F7: fifth circular cell at ADV IMPACT WEB and
    // WC square cell at the start of the same sequence.
    Quad alternate{{{1017.15f,830.52f,.000248333f,248333.f,0xff666666,.001953125f,.03125f},
                    {1049.82f,830.52f,.000248333f,248333.f,0xff666666,.064453125f,.03125f},
                    {1017.15f,866.16f,.000248333f,248333.f,0xff666666,.001953125f,.578125f},
                    {1049.82f,866.16f,.000248333f,248333.f,0xff666666,.064453125f,.578125f}}};
    Quad wc{{{960,830.52f,.000248333f,248333.f,0xff666666,.44140625f,.03125f},
             {995.64f,830.52f,.000248333f,248333.f,0xff666666,.509765625f,.03125f},
             {960,866.16f,.000248333f,248333.f,0xff666666,.44140625f,.578125f},
             {995.64f,866.16f,.000248333f,248333.f,0xff666666,.509765625f,.578125f}}};
    Quad plus{{{994.65f,826.233f,.000248333f,248333.f,0xff666666,.376953125f,.00390625f},
               {1018.65f,826.233f,.000248333f,248333.f,0xff666666,.40625f,.00390625f},
               {994.65f,874.233f,.000248333f,248333.f,0xff666666,.376953125f,.064453125f},
               {1018.65f,874.233f,.000248333f,248333.f,0xff666666,.40625f,.064453125f}}};
    Bounds ao{},wo{},po{};
    for(auto* q:{&alternate,&wc,&plus}) {
        Bounds b{};Quad mapped{};
        if(!bounds(*q,b)||!map(*q,mapped,1920,1080))return 49;
        const bool restored=restore_combat_button_width(*q,mapped,b,1920,1080);
        if(restored!=(q!=&plus)||!spread_combat_sequence(*q,mapped,b,1920,1080))return 50;
        Bounds output{};if(!bounds(mapped,output))return 51;
        if(std::fabs((output.r-output.l)-(b.r-b.l)*(restored?1.f:.75f))>.02f||
           output.t!=b.t||output.b!=b.b)return 52;
        if(q==&alternate)ao=output;else if(q==&wc)wo=output;else po=output;
    }
    if(po.l-wo.r<2.f||ao.l-po.r<2.f)return 53;
    auto wrong_wc=wc;for(auto& v:wrong_wc)v.x+=43.68f;
    if(!bounds(wrong_wc,bb)||combat_button_width_candidate(wrong_wc,bb,1920,1080))return 54;
    // Exit-dialog outlines use the ordinary canvas path again; no
    // special suppression of the vertical lines.
    Quad edge{{{-288,-54,.000329175f,329175.f,0xffffffff,0,0},
                {-286,-54,.000329175f,329175.f,0xffffffff,1,0},
                {-288,594,.000329175f,329175.f,0xffffffff,0,1},
                {-286,594,.000329175f,329175.f,0xffffffff,1,1}}};
    if(!bounds(edge,bb)||!map(edge,out,1920,1080)||!bounds(out,before)||
       std::fabs(before.l-24.f)>.01f)return 55;
    for(auto& v:edge){v.x=(v.x==-288?-288.f:2208.f);v.y=(v.y==-54?594.f:596.f);}
    if(!bounds(edge,bb)||!map(edge,out,1920,1080)||
       restore_frontend_width(edge,out,bb,1920,1080)!=FrontendWidth::none)return 56;
    for(auto& v:edge){v.y=(v.y==594?-54.f:594.f);v.z=.0003325f;v.rhw=332500.f;}
    if(!bounds(edge,bb)||frontend_capture_anchor(edge,bb,1920,1080)!=3)return 57;
    if(frontend_capture_anchor(edge,bb,1440,1080)!=0)return 58;
    for(auto& v:edge){v.x=v.x<0?0.f:384.f;v.y=v.y<0?0.f:576.f;v.z=.0000999149f;v.rhw=999167.f;}
    if(!bounds(edge,bb)||frontend_capture_anchor(edge,bb,1920,1080)!=1)return 59;
    for(auto& v:edge){v.z=.0000582481f;v.rhw=582500.f;}
    if(frontend_capture_anchor(edge,bb,1920,1080)!=2)return 60;
    edge[0].z=.001f;
    if(frontend_capture_anchor(edge,bb,1920,1080)!=0)return 61;
    Quad dialog{{{740.52f,449.692f,.000249167f,249167.f,0xff000000,.5f,.5f},
                 {1179.48f,449.692f,.000249167f,249167.f,0xff000000,.5f,.5f},
                 {740.52f,630.308f,.000249167f,249167.f,0xff000000,.5f,.5f},
                 {1179.48f,630.308f,.000249167f,249167.f,0xff000000,.5f,.5f}}};
    if(!bounds(dialog,bb)||!map(dialog,out,1920,1080)||
       restore_frontend_width(dialog,out,bb,1920,1080)!=FrontendWidth::frame||
       !bounds(out,before)||std::fabs(before.r-before.l-392.f)>.02f||
       before.t!=bb.t||before.b!=bb.b)return 62;
    auto border=dialog;
    for(auto& v:border){v.z=.000246675f;v.rhw=246675.f;v.diffuse=0xffb2b2b2u;
        if(v.x>960)v.x=742.52f;}
    if(!bounds(border,bb)||!map(border,out,1920,1080)||
       restore_frontend_width(border,out,bb,1920,1080)!=FrontendWidth::frame||
       !bounds(out,after)||std::fabs(after.l-before.l)>.02f)return 63;
    Quad letter{{{836.52f,473.103f,.000165f,165000.f,0xffffffff,.595703f,.0800781f},
                 {856.12f,473.103f,.000165f,165000.f,0xffffffff,.632812f,.0800781f},
                 {836.52f,507.403f,.000165f,165000.f,0xffffffff,.595703f,.146484f},
                 {856.12f,507.403f,.000165f,165000.f,0xffffffff,.632812f,.146484f}}};
    if(!bounds(letter,bb)||!map(letter,out,1920,1080)||
       restore_frontend_width(letter,out,bb,1920,1080)!=FrontendWidth::glyph||
       !bounds(out,after)||std::fabs(after.l-bb.l)>.02f||std::fabs(after.r-bb.r)>.02f||
       after.t!=bb.t||after.b!=bb.b)return 64;
    auto next=letter;for(auto& v:next)v.x+=18.62f;
    if(!bounds(next,bb)||!map(next,out,1920,1080)||
       restore_frontend_width(next,out,bb,1920,1080)!=FrontendWidth::glyph||
       !bounds(out,before)||std::fabs(before.l-after.l-18.62f)>.02f)return 65;
    for(auto& v:letter)v.diffuse=0xffafafafu;
    if(!bounds(letter,bb)||!map(letter,out,1920,1080)||
       restore_frontend_width(letter,out,bb,1920,1080)!=FrontendWidth::none)return 66;
    if(restore_frontend_width(dialog,out,bb,1440,1080)!=FrontendWidth::none)return 67;
    // Slightly larger native measurements must still produce a
    // centered frame of the approved reference width and matching edges.
    auto larger=dialog;
    for(auto& v:larger){v.x=960.f+(v.x-960.f)*1.07f;v.y=540.f+(v.y-540.f)*1.07f;}
    if(!bounds(larger,bb)||!map(larger,out,1920,1080)||
       restore_frontend_width(larger,out,bb,1920,1080)!=FrontendWidth::frame||
       !bounds(out,before)||std::fabs(before.r-before.l-392.f)>.02f||before.t!=bb.t)return 68;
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
    // Real F7 samples from New Game: uppercase font is distinct from
    // Exit, and the two run anchors differ.
    Quad menu{{{894.2f,463.501f,.000331667f,331667.f,0xffffffff,.775391f,.183594f},
               {911.f,463.501f,.000331667f,331667.f,0xffffffff,.820312f,.183594f},
               {894.2f,492.901f,.000331667f,331667.f,0xffffffff,.775391f,.263672f},
               {911.f,492.901f,.000331667f,331667.f,0xffffffff,.820312f,.263672f}}};
    if(!bounds(menu,bb)||!map(menu,out,1920,1080)||
       enlarge_frontend_menu_text(menu,out,bb,1920,1080)!=FrontendMenuText::entry||
       !bounds(out,before)||std::fabs(before.r-before.l-16.8f*1.4f)>.02f||
       std::fabs(before.b-before.t-29.4f*1.4f)>.02f||
       std::fabs(before.l-(960.f+(894.2f-960.f)*1.4f))>.02f||
       std::fabs((before.t+before.b)-(bb.t+bb.b))>.02f)return 73;
    auto menu_next=menu;for(auto& v:menu_next)v.x+=16.1f;
    if(!bounds(menu_next,bb)||!map(menu_next,out,1920,1080)||
       enlarge_frontend_menu_text(menu_next,out,bb,1920,1080)!=FrontendMenuText::entry||
       !bounds(out,after)||std::fabs(after.l-before.l-16.1f*1.4f)>.02f)return 74;
    Quad title{{{192,90.921f,.0000816667f,81666.8f,0xffffffff,.40625f,.183594f},
                {225.6f,90.921f,.0000816667f,81666.8f,0xffffffff,.462891f,.183594f},
                {192,137.961f,.0000816667f,81666.8f,0xffffffff,.40625f,.263672f},
                {225.6f,137.961f,.0000816667f,81666.8f,0xffffffff,.462891f,.263672f}}};
    if(!bounds(title,bb)||!map(title,out,1920,1080)||
       enlarge_frontend_menu_text(title,out,bb,1920,1080)!=FrontendMenuText::title||
       !bounds(out,after)||std::fabs(after.l-384.f)>.02f||
       std::fabs(after.r-after.l-33.6f*1.4f)>.02f||after.t!=bb.t)return 75;
    for(auto& v:letter)v.diffuse=0xffffffffu;
    if(!bounds(letter,bb)||!map(letter,out,1920,1080)||
       enlarge_frontend_menu_text(letter,out,bb,1920,1080)!=FrontendMenuText::none)return 76;
    for(auto& v:menu)v.z=.000165f;
    if(!bounds(menu,bb)||!map(menu,out,1920,1080)||
       enlarge_frontend_menu_text(menu,out,bb,1920,1080)!=FrontendMenuText::none)return 77;
    if(!bounds(title,bb)||enlarge_frontend_menu_text(title,out,bb,1440,1080)!=FrontendMenuText::none)return 78;
    // The same observed menu geometry, normalized to 720p, must
    // retain physical glyph proportions and the shared run anchors.
    auto small_title=title;
    for(auto& v:small_title){v.x*=2.f/3.f;v.y*=2.f/3.f;}
    if(!bounds(small_title,bb)||!map(small_title,out,1280,720)||
       enlarge_frontend_menu_text(small_title,out,bb,1280,720)!=FrontendMenuText::title||
       !bounds(out,after)||std::fabs(after.l-256.f)>.02f||
       std::fabs(after.r-after.l-33.6f*2.f/3.f*1.4f)>.02f||
       std::fabs(after.b-after.t-47.04f*2.f/3.f*1.4f)>.02f||
       std::fabs(after.t-bb.t)>.02f)return 79;
    auto small_entry=menu_next;
    for(auto& v:small_entry){v.x*=2.f/3.f;v.y*=2.f/3.f;}
    if(!bounds(small_entry,bb)||!map(small_entry,out,1280,720)||
       enlarge_frontend_menu_text(small_entry,out,bb,1280,720)!=FrontendMenuText::entry||
       !bounds(out,after)||std::fabs(after.l-(640.f+(bb.l-640.f)*1.4f))>.02f||
       std::fabs(after.r-after.l-16.8f*2.f/3.f*1.4f)>.02f||
       std::fabs(after.b-after.t-29.4f*2.f/3.f*1.4f)>.02f||
       std::fabs(after.t+after.b-bb.t-bb.b)>.02f)return 80;
    // Unidentified atlas rows and tinted artwork must keep ordinary
    // canvas mapping, even if they occupy a matching depth and position.
    auto wrong_atlas=menu_next;
    for(auto& v:wrong_atlas)if(v.v>.2f)v.v+=.01f;
    if(!bounds(wrong_atlas,bb)||!map(wrong_atlas,out,1920,1080))return 81;
    const auto ordinary=out;
    if(enlarge_frontend_menu_text(wrong_atlas,out,bb,1920,1080)!=FrontendMenuText::none)return 82;
    for(std::size_t i=0;i<out.size();++i)
        if(out[i].x!=ordinary[i].x||out[i].y!=ordinary[i].y)return 83;
    auto tinted=menu_next;
    for(auto& v:tinted)v.diffuse=0xffafafafu;
    if(!bounds(tinted,bb)||!map(tinted,out,1920,1080)||
       enlarge_frontend_menu_text(tinted,out,bb,1920,1080)!=FrontendMenuText::none)return 84;
    // Actual build 94 Windows 1920x1200 carousel and animated START
    // sample. Test a separate guarded label scale, not generic menu sizing.
    Quad carousel{{{960,280,.000749167f,749167.f,0xffffffff,.001953125f,.001953125f},
                   {1728,280,.000749167f,749167.f,0xffffffff,.998046875f,.001953125f},
                   {960,920,.000749167f,749167.f,0xffffffff,.001953125f,.998046875f},
                   {1728,920,.000749167f,749167.f,0xffffffff,.998046875f,.998046875f}}};
    FrontendCarouselContext context;
    if(!bounds(carousel,bb))return 85;
    context.observe(carousel,bb,1920,1200);
    if(!context.seen())return 86;
    Quad start{{{1271.47f,551.854f,.000331667f,331667.f,0xffffffff,.7265625f,.18359375f},
                {1298.23f,551.854f,.000331667f,331667.f,0xffffffff,.765625f,.18359375f},
                {1271.47f,605.362f,.000331667f,331667.f,0xffffffff,.7265625f,.263671875f},
                {1298.23f,605.362f,.000331667f,331667.f,0xffffffff,.765625f,.263671875f}}};
    if(!bounds(start,bb)||!map(start,out,1920,1200))return 87;
    const auto start_mapped=out;
    constexpr float carousel_scale=1.8f;
    if(enlarge_frontend_menu_text(start,out,bb,1920,1200,context.seen())!=FrontendMenuText::entry||
       !bounds(out,after)||std::fabs(after.b-after.t-(bb.b-bb.t)*carousel_scale)>.02f||
       std::fabs(after.t-(576.f+(bb.t-576.f)*carousel_scale))>.02f)return 88;
    const auto start_scaled=out;
    if(std::fabs(after.l-(1280.f+(bb.l-1344.f)*carousel_scale))>.02f||
       std::fabs(after.r-after.l-(bb.r-bb.l)*carousel_scale)>.02f)return 89;
    auto next_start=start;for(auto& v:next_start)v.x+=25.f;
    if(!bounds(next_start,bb)||!map(next_start,out,1920,1200)||
       enlarge_frontend_menu_text(next_start,out,bb,1920,1200,context.seen())!=FrontendMenuText::entry||
       std::fabs(out[0].x-start_scaled[0].x-25.f*carousel_scale)>.02f)return 189;
    if(!bounds(start,bb)||!map(start,out,1920,1200)||
       enlarge_frontend_menu_text(start,out,bb,1920,1200)!=FrontendMenuText::none)return 190;
    for(std::size_t i=0;i<out.size();++i)
        if(out[i].x!=start_mapped[i].x||out[i].y!=start_mapped[i].y)return 191;
    // Synthetic smaller translucent trail uses the historically observed
    // second depth and the same atlas. Its offset and relative size
    // must use exactly the same transform as the foreground.
    auto small_start=start;
    for(auto& v:small_start){
        v.x=1344.f+(v.x-1344.f)*.6f+4.f;
        v.y=580.f+(v.y-580.f)*.6f-6.f;
        v.z=.000248333f;v.rhw=248333.f;v.diffuse=0x80ffffffu;
    }
    if(!bounds(small_start,bb)||!map(small_start,out,1920,1200)||
       enlarge_frontend_menu_text(small_start,out,bb,1920,1200,true)!=FrontendMenuText::entry||
       !bounds(out,after)||std::fabs((after.b-after.t)-carousel_scale*(bb.b-bb.t))>.02f)return 192;
    for(std::size_t i=0;i<out.size();++i) {
        if(std::fabs((out[i].x-start_scaled[i].x)-(small_start[i].x-start[i].x)*carousel_scale)>.02f||
           std::fabs((out[i].y-start_scaled[i].y)-(small_start[i].y-start[i].y)*carousel_scale)>.02f||
           out[i].diffuse!=small_start[i].diffuse||out[i].z!=small_start[i].z||
           out[i].u!=small_start[i].u||out[i].v!=small_start[i].v)return 193;
    }
    if(!bounds(carousel,bb)||!map(carousel,out,1920,1200)||
       enlarge_frontend_menu_text(carousel,out,bb,1920,1200,true)!=FrontendMenuText::none)return 194;
    auto wrong_carousel_atlas=small_start;
    for(auto& v:wrong_carousel_atlas)if(v.v>.2f)v.v+=.01f;
    if(!bounds(wrong_carousel_atlas,bb)||!map(wrong_carousel_atlas,out,1920,1200)||
       enlarge_frontend_menu_text(wrong_carousel_atlas,out,bb,1920,1200,true)!=FrontendMenuText::none)return 195;
    // A central submenu glyph must not be changed during the carousel pass.
    auto submenu=menu_next;
    for(auto& v:submenu)v.y+=54.f;
    if(!bounds(submenu,bb)||!map(submenu,out,1920,1200)||
       enlarge_frontend_menu_text(submenu,out,bb,1920,1200,context.seen())!=FrontendMenuText::none)return 90;
    Quad background{{{0,0,.000915f,915000.f,0xffffffff,.00390625f,.001953125f},
                     {384,0,.000915f,915000.f,0xffffffff,.99609375f,.001953125f},
                     {0,640,.000915f,915000.f,0xffffffff,.00390625f,.998046875f},
                     {384,640,.000915f,915000.f,0xffffffff,.99609375f,.998046875f}}};
    if(!bounds(background,bb))return 91;
    context.observe(background,bb,1920,1200);
    if(context.seen()||!bounds(submenu,bb)||!map(submenu,out,1920,1200)||
       enlarge_frontend_menu_text(submenu,out,bb,1920,1200,context.seen())!=FrontendMenuText::entry)return 92;
    // Unrelated circle-shaped artwork must not arm the guard.
    for(auto& v:carousel)v.z=.000665833f;
    if(!bounds(carousel,bb))return 93;
    context.observe(carousel,bb,1920,1200);
    if(context.seen())return 94;
    // Build 95 startup capture: independent legal font atlas. The
    // same text row was captured at 1080p and 1200p.
    Quad legal{{{792.32f,860.096f,.0000915815f,915833.f,0xffffffff,.29296875f,.197265625f},
                {800.f,860.096f,.0000915815f,915833.f,0xffffffff,.314453125f,.197265625f},
                {792.32f,879.526f,.0000915815f,915833.f,0xffffffff,.29296875f,.251953125f},
                {800.f,879.526f,.0000915815f,915833.f,0xffffffff,.314453125f,.251953125f}}};
    if(!bounds(legal,bb)||!map(legal,out,1920,1080)||
       !enlarge_startup_notice_text(legal,out,bb,1920,1080)||!bounds(out,after)||
       std::fabs(after.l-(960.f+(792.32f-960.f)*1.4f))>.02f||
       std::fabs(after.r-after.l-7.68f*1.4f)>.02f||
       std::fabs(after.b-after.t-19.43f*1.4f)>.02f||
       std::fabs(after.t+after.b-bb.t-bb.b)>.02f)return 95;
    const auto legal_first=after;
    auto legal_next=legal;
    for(auto& v:legal_next)v.x+=7.04f;
    if(!bounds(legal_next,bb)||!map(legal_next,out,1920,1080)||
       !enlarge_startup_notice_text(legal_next,out,bb,1920,1080)||!bounds(out,after)||
       std::fabs(after.l-legal_first.l-7.04f*1.4f)>.02f)return 96;
    auto legal1200=legal;
    for(auto& v:legal1200)v.y+=97.2f;
    if(!bounds(legal1200,bb)||!map(legal1200,out,1920,1200)||
       !enlarge_startup_notice_text(legal1200,out,bb,1920,1200))return 97;
    if(!bounds(legal,bb)||enlarge_startup_notice_text(legal,out,bb,1440,1080))return 98;
    auto wrong_legal=legal;
    for(auto& v:wrong_legal)v.z=.0000999149f;
    if(!bounds(wrong_legal,bb)||!map(wrong_legal,out,1920,1080)||
       enlarge_startup_notice_text(wrong_legal,out,bb,1920,1080))return 99;
    if(!bounds(background,bb)||!map(background,out,1920,1200)||
       enlarge_startup_notice_text(background,out,bb,1920,1200))return 100;
    for(auto& v:wrong_legal){v.z=.0000915815f;v.diffuse=0xffafafafu;}
    if(!bounds(wrong_legal,bb)||!map(wrong_legal,out,1920,1080)||
       enlarge_startup_notice_text(wrong_legal,out,bb,1920,1080))return 101;
    // Real objective glyph and height-meter bounds from Dec 4 gameplay.
    Quad objective{{{846.6f,735.248f,.000998333f,998333.f,0xffffffff,.31640625f,.07421875f},
                    {865.5f,735.248f,.000998333f,998333.f,0xffffffff,.35546875f,.07421875f},
                    {846.6f,764.048f,.000998333f,998333.f,0xffffffff,.31640625f,.134765625f},
                    {865.5f,764.048f,.000998333f,998333.f,0xffffffff,.35546875f,.134765625f}}};
    if(!bounds(objective,bb)||!map(objective,out,1920,1080)||
       !enlarge_gameplay_objective(objective,out,bb,1920,1080)||!bounds(out,after)||
       std::fabs(after.l-(960.f+(846.6f-960.f)*1.4f))>.02f||
       std::fabs(after.r-after.l-18.9f*1.4f)>.02f||
       std::fabs(after.b-after.t-28.8f*1.4f)>.02f||
       std::fabs(after.t+after.b-bb.t-bb.b)>.02f)return 102;
    const auto obj_first=after;
    auto obj_next=objective;
    for(auto& v:obj_next){v.x+=18.f;v.diffuse=0x80ffffffu;}
    if(!bounds(obj_next,bb)||!map(obj_next,out,1920,1080)||
       !enlarge_gameplay_objective(obj_next,out,bb,1920,1080)||!bounds(out,after)||
       std::fabs(after.l-obj_first.l-18.f*1.4f)>.02f||out[0].diffuse!=0x80ffffffu)return 103;
    auto obj720=objective;
    for(auto& v:obj720){v.x*=2.f/3.f;v.y*=2.f/3.f;}
    if(!bounds(obj720,bb)||!map(obj720,out,1280,720)||
       !enlarge_gameplay_objective(obj720,out,bb,1280,720))return 104;
    if(enlarge_gameplay_objective(objective,out,bb,1440,1080))return 105;
    auto wrong_objective=objective;
    for(auto& v:wrong_objective)v.y-=100;
    if(!bounds(wrong_objective,bb)||!map(wrong_objective,out,1920,1080)||
       enlarge_gameplay_objective(wrong_objective,out,bb,1920,1080))return 106;
    wrong_objective=objective;
    for(auto& v:wrong_objective)v.z=.000915f;
    if(!bounds(wrong_objective,bb)||!map(wrong_objective,out,1920,1080)||
       enlarge_gameplay_objective(wrong_objective,out,bb,1920,1080))return 107;
    Quad meter{{{1554,546.75f,.000998333f,998333.f,0xffffffff,.0078125f,.00390625f},
                {1746,546.75f,.000998333f,998333.f,0xffffffff,.9921875f,.00390625f},
                {1554,834.75f,.000998333f,998333.f,0xffffffff,.0078125f,.99609375f},
                {1746,834.75f,.000998333f,998333.f,0xffffffff,.9921875f,.99609375f}}};
    if(!bounds(meter,bb)||!map(meter,out,1920,1080)||
       !gameplay_capture_anchor(meter,bb,1920,1080)||
       enlarge_gameplay_objective(meter,out,bb,1920,1080))return 108;
    if(!bounds(objective,bb)||gameplay_capture_anchor(objective,bb,1920,1080))return 109;
    wrong_objective=objective;
    for(auto& v:wrong_objective)if(v.v>.1f)v.v+=.01f;
    if(!bounds(wrong_objective,bb)||!map(wrong_objective,out,1920,1080)||
       enlarge_gameplay_objective(wrong_objective,out,bb,1920,1080))return 110;
    // Build 97 stable Options/Specials: alternate opaque uppercase
    // entry layer shares depth with the carousel trail, not its context.
    Quad alt_entry{{{907.85f,436.501f,.000248333f,248333.f,0xffffffff,.732421875f,.09375f},
                    {925.35f,436.501f,.000248333f,248333.f,0xffffffff,.779296875f,.09375f},
                    {907.85f,465.901f,.000248333f,248333.f,0xffffffff,.732421875f,.173828125f},
                    {925.35f,465.901f,.000248333f,248333.f,0xffffffff,.779296875f,.173828125f}}};
    if(!bounds(alt_entry,bb)||!map(alt_entry,out,1920,1080)||
       enlarge_frontend_menu_text(alt_entry,out,bb,1920,1080)!=FrontendMenuText::none)return 111;
    Quad open_matte{{{-288,-432,.0003325f,332500.f,0xff000000,.5f,.5f},
                      {2208,-432,.0003325f,332500.f,0xff000000,.5f,.5f},
                      {-288,216,.0003325f,332500.f,0xff000000,.5f,.5f},
                      {2208,216,.0003325f,332500.f,0xff000000,.5f,.5f}}};
    FrontendCarouselContext submenu_context;
    if(!bounds(open_matte,bb))return 112;
    submenu_context.observe(open_matte,bb,1920,1080);
    if(!submenu_context.submenu()||!bounds(alt_entry,bb)||!map(alt_entry,out,1920,1080)||
       enlarge_frontend_menu_text(alt_entry,out,bb,1920,1080,submenu_context.seen(),submenu_context.submenu())!=FrontendMenuText::entry||
       !bounds(out,after)||std::fabs(after.r-after.l-17.5f*1.4f)>.02f||
       std::fabs(after.b-after.t-29.4f*1.4f)>.02f||
       std::fabs(after.l-(960.f+(907.85f-960.f)*1.4f))>.02f)return 113;
    const auto alt_first=after;
    auto alt_next=alt_entry;
    for(auto& v:alt_next)v.x+=16.8f;
    if(!bounds(alt_next,bb)||!map(alt_next,out,1920,1080)||
       enlarge_frontend_menu_text(alt_next,out,bb,1920,1080,false,true)!=FrontendMenuText::entry||
       !bounds(out,after)||std::fabs(after.l-alt_first.l-16.8f*1.4f)>.02f)return 114;
    auto alt_selected=alt_entry;
    for(auto& v:alt_selected){v.x=960.f+(v.x-960.f)*1.25f;v.y=451.201f+(v.y-451.201f)*1.25f;}
    if(!bounds(alt_selected,bb)||!map(alt_selected,out,1920,1080)||
       enlarge_frontend_menu_text(alt_selected,out,bb,1920,1080,false,true)!=FrontendMenuText::entry||
       !bounds(out,after)||std::fabs(after.b-after.t-29.4f*1.25f*1.4f)>.02f)return 115;
    auto trail=alt_entry;
    for(auto& v:trail)v.diffuse=0x66ffffffu;
    if(!bounds(trail,bb)||!map(trail,out,1920,1080)||
       enlarge_frontend_menu_text(trail,out,bb,1920,1080,false,true)!=FrontendMenuText::entry||
       out[0].diffuse!=0x66ffffffu||
       enlarge_frontend_menu_text(trail,out,bb,1920,1080,true,true)!=FrontendMenuText::none||
       enlarge_frontend_menu_text(trail,out,bb,1920,1080,false,false)!=FrontendMenuText::none)return 116;
    if(!bounds(alt_entry,bb)||enlarge_frontend_menu_text(alt_entry,out,bb,1920,1080,true,true)!=FrontendMenuText::none||
       enlarge_frontend_menu_text(alt_entry,out,bb,1440,1080,false,true)!=FrontendMenuText::none)return 117;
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
    // Build 99 exact F7 glyphs from Credits, Cheats, Level Warp and loading.
    auto make_build99_quad=[](float l,float top,float rr,float bottom,float z,float rhw,float u,float v,float u2,float v2) {
        return Quad{{{l,top,z,rhw,0xffffffff,u,v},{rr,top,z,rhw,0xffffffff,u2,v},
                     {l,bottom,z,rhw,0xffffffff,u,v2},{rr,bottom,z,rhw,0xffffffff,u2,v2}}};
    };
    auto credit=make_build99_quad(875.285f,461.318f,892.356f,495.46f,.000331667f,331667.f,.7265625f,.18359375f,.765625f,.263671875f);
    if(!bounds(credit,bb)||!map(credit,out,1920,1080)||
       enlarge_frontend_menu_text(credit,out,bb,1920,1080,false,true)!=FrontendMenuText::entry||
       !bounds(out,before))return 122;
    auto credit_trail=credit;
    for(auto& v:credit_trail){v.x-=.768f;v.z=.000248333f;v.rhw=248333.f;v.diffuse=0x19ffffffu;}
    if(!bounds(credit_trail,bb)||!map(credit_trail,out,1920,1080)||
       enlarge_frontend_menu_text(credit_trail,out,bb,1920,1080,false,true)!=FrontendMenuText::entry||
       !bounds(out,after)||std::fabs(before.l-after.l-.768f*1.4f)>.03f||
       std::fabs(before.t-after.t)>.02f||out[0].diffuse!=0x19ffffffu)return 123;
    auto dev=make_build99_quad(692.201f,558.135f,726.343f,609.348f,.000331667f,331667.f,.7890625f,.09375f,.841796875f,.173828125f);
    if(!bounds(dev,bb)||!map(dev,out,1920,1080)||
       enlarge_frontend_menu_text(dev,out,bb,1920,1080,false,true)!=FrontendMenuText::entry||
       !bounds(out,after)||std::fabs(after.b-after.t-51.213f*1.4f)>.02f)return 124;
    auto disk=make_build99_quad(1092.92f,351.692f,1595.08f,728.308f,.000749167f,749167.f,.001953125f,.001953125f,.998046875f,.998046875f);
    FrontendCarouselContext moving;
    if(!bounds(disk,bb))return 125;
    moving.observe(disk,bb,1920,1080);
    if(!moving.seen()||moving.submenu())return 126;
    auto cheat=make_build99_quad(893.85f,359.351f,907.85f,383.851f,.000248333f,248333.f,.595703125f,.080078125f,.6328125f,.146484375f);
    if(!bounds(cheat,bb)||!map(cheat,out,1920,1080)||
       enlarge_frontend_detail(cheat,out,bb,1920,1080,true)!=FrontendDetailText::prompt||
       !bounds(out,after)||std::fabs(after.l-(960.f+(893.85f-960.f)*1.4f))>.02f||
       std::fabs(after.b-after.t-24.5f*1.4f)>.02f)return 127;
    if(enlarge_frontend_detail(cheat,out,bb,1920,1080,false)!=FrontendDetailText::none)return 128;
    auto statistic=make_build99_quad(480.f,590.396f,491.9f,614.896f,.000331667f,331667.f,.34375f,.15625f,.375f,.22265625f);
    if(!bounds(statistic,bb)||!map(statistic,out,1920,1080)||
       enlarge_frontend_detail(statistic,out,bb,1920,1080,true)!=FrontendDetailText::statistic||
       !bounds(out,after)||std::fabs(after.l-600.f)>.02f||
       std::fabs(after.r-after.l-11.9f*1.25f)>.02f||
       std::fabs(after.t+after.b-bb.t-bb.b)>.02f)return 129;
    auto number=make_build99_quad(1426.7f,590.396f,1440.7f,614.896f,.000331667f,331667.f,.599609375f,.00390625f,.63671875f,.0703125f);
    if(!bounds(number,bb)||!map(number,out,1920,1080)||
       enlarge_frontend_detail(number,out,bb,1920,1080,true)!=FrontendDetailText::statistic||
       !bounds(out,after)||std::fabs(after.r-(1320.f+.7f*1.25f))>.02f)return 130;
    auto wait=make_build99_quad(897.525f,903.846f,911.975f,928.496f,.0000665815f,665833.f,.857421875f,.068359375f,.888671875f,.123046875f);
    if(!bounds(wait,bb)||!map(wait,out,1920,1080)||
       !enlarge_loading_text(wait,out,bb,1920,1080)||!bounds(out,after)||
       std::fabs(after.r-after.l-14.45f*1.4f)>.02f||
       std::fabs(after.b-after.t-24.65f*1.4f)>.02f)return 131;
    auto tip=make_build99_quad(725.4f,531.146f,738.15f,555.796f,.0000499148f,499167.f,.66796875f,.068359375f,.6953125f,.123046875f);
    if(!bounds(tip,bb)||!map(tip,out,1920,1080)||
       !enlarge_loading_text(tip,out,bb,1920,1080)||!bounds(out,after)||
       std::fabs(after.l-(960.f+(725.4f-960.f)*1.4f))>.02f)return 132;
    if(enlarge_loading_text(tip,out,bb,1440,1080))return 133;
    if(!bounds(legal,bb)||enlarge_loading_text(legal,out,bb,1920,1080))return 134;
    for(auto& v:tip)v.y-=.20f*1080;
    if(!bounds(tip,bb)||enlarge_loading_text(tip,out,bb,1920,1080))return 135;
    for(auto& v:statistic)v.y-=10.f;
    if(!bounds(statistic,bb)||enlarge_frontend_detail(statistic,out,bb,1920,1080,true)!=FrontendDetailText::none)return 136;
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
    // Build 102 measured black modal panel and the 0x165000 atlas row.
    auto modal_panel=make_build99_quad(655.26f,465.52f,1264.74f,734.48f,.000249167f,249167.f,.5f,.5f,.5f,.5f);
    for(auto& v:modal_panel)v.diffuse=0xff000000u;
    if(!bounds(modal_panel,bb)||!pause_confirmation_panel(modal_panel,bb,1920,1200))return 144;
    auto modal_text=make_build99_quad(882.3f,586.311f,899.1f,613.191f,.000165f,165000.f,.1796875f,.21484375f,.216796875f,.275390625f);
    for(auto& v:modal_text)v.diffuse=0xffafafafu;
    if(!bounds(modal_text,bb)||!map(modal_text,out,1920,1200)||
       !enlarge_pause_confirmation_text(modal_text,out,bb,1920,1200)||!bounds(out,after)||
       std::fabs(after.l-(960.f+(882.3f-960.f)*1.12f))>.02f||
       std::fabs(after.r-after.l-16.8f*1.12f)>.02f||
       std::fabs(after.b-after.t-26.88f*1.12f)>.02f||
       std::fabs(after.t+after.b-bb.t-bb.b)>.02f||
       out[0].diffuse!=0xffafafafu)return 145;
    const auto modal_first=after;
    auto modal_adjacent=modal_text;
    for(auto& v:modal_adjacent)v.x+=15.96f;
    if(!bounds(modal_adjacent,bb)||!map(modal_adjacent,out,1920,1200)||
       !enlarge_pause_confirmation_text(modal_adjacent,out,bb,1920,1200)||
       !bounds(out,after)||std::fabs(after.l-modal_first.l-15.96f*1.12f)>.03f)return 146;
    auto modal_other_row=modal_text;
    for(auto& v:modal_other_row)v.y-=32.04f;
    if(!bounds(modal_other_row,bb)||!map(modal_other_row,out,1920,1200)||
       !enlarge_pause_confirmation_text(modal_other_row,out,bb,1920,1200)||
       !bounds(out,after)||std::fabs(modal_first.t-after.t-32.04f)>.02f)return 147;
    auto modal_wide=modal_text;
    for(auto& v:modal_wide){v.y*=.9f;v.x=960.f+(v.x-960.f)*.9f;}
    if(!bounds(modal_wide,bb)||!map(modal_wide,out,1920,1080)||
       !enlarge_pause_confirmation_text(modal_wide,out,bb,1920,1080)||
       !bounds(out,after)||after.b-after.t>=32.04f*.9f||
       std::fabs(after.b-after.t-26.88f*.9f*(.245f*.75f/.18f))>.02f||
       std::fabs(after.l-(960.f+(bb.l-960.f)*(.245f*.75f/.18f)))>.02f)return 148;
    // The full observed message width must fit, including the margin,
    // at both aspect ratios. Check edge glyphs in the longest row.
    for(const int height:{1080,1200}) {
        const float k=height/1200.f;
        const auto canvas=graphics::fit_4_3(1920,height);
        const float frame_half=.25395f*height*float(canvas.w)/1920.f;
        const float inner_half=.245f*height*float(canvas.w)/1920.f;
        for(const bool left:{true,false}) {
            auto edge_glyph=make_build99_quad(left?751.26f:1162.02f,522.231f,
                left?765.54f:1169.58f,549.111f,.000165f,165000.f,
                left?.39453125f:.416015625f,left?.21484375f:.00390625f,
                left?.42578125f:.431640625f,left?.275390625f:.064453125f);
            for(auto& v:edge_glyph){v.diffuse=0xffafafafu;v.x=960.f+(v.x-960.f)*k;v.y*=k;}
            if(!bounds(edge_glyph,bb)||!map(edge_glyph,out,1920,height)||
               !enlarge_pause_confirmation_text(edge_glyph,out,bb,1920,height)||
               !bounds(out,after)||after.l<960.f-inner_half-.02f||
               after.r>960.f+inner_half+.02f||
               inner_half>=frame_half)return 152;
        }
    }
    if(!bounds(modal_text,bb)||enlarge_pause_confirmation_text(modal_text,out,bb,1600,1200))return 149;
    auto modal_wrong=modal_text;
    for(auto& v:modal_wrong)v.z=.000498333f;
    if(!bounds(modal_wrong,bb)||!map(modal_wrong,out,1920,1200)||
       enlarge_pause_confirmation_text(modal_wrong,out,bb,1920,1200))return 150;
    modal_wrong=modal_text;
    for(auto& v:modal_wrong)v.y+=8.f;
    if(!bounds(modal_wrong,bb)||!map(modal_wrong,out,1920,1200)||
       enlarge_pause_confirmation_text(modal_wrong,out,bb,1920,1200))return 151;
    // Separate capture budget for the lower modal region, not a render rule.
    auto lower_glyph=make_build99_quad(950,640,964,666,.000165f,165000.f,.1f,.1f,.13f,.16f);
    if(!bounds(lower_glyph,bb)||!pause_confirmation_lower_atlas(lower_glyph,bb,1920,1200))return 153;
    for(auto& v:lower_glyph)v.y-=130;
    if(!bounds(lower_glyph,bb)||!pause_confirmation_atlas(lower_glyph,bb,1920,1200)||
       pause_confirmation_lower_atlas(lower_glyph,bb,1920,1200))return 154;
    for(auto& v:lower_glyph){v.y+=130;v.z=.000498333f;}
    if(!bounds(lower_glyph,bb)||pause_confirmation_lower_atlas(lower_glyph,bb,1920,1200))return 155;
    // Build 108 measured unselected OK and animated selected Cancel.
    auto button_ok=make_build99_quad(944.04f,635.711f,963.36f,662.591f,.0000816667f,81666.8f,
        .79296875f,.07421875f,.8359375f,.134765625f);
    auto button_cancel=make_build99_quad(890.108f,666.881f,918.887f,710.735f,.0000816667f,81666.8f,
        .267578125f,.07421875f,.306640625f,.134765625f);
    for(auto* q:{&button_ok,&button_cancel})for(auto& v:*q)v.diffuse=0xffafafafu;
    for(auto* q:{&button_ok,&button_cancel}) {
        if(!bounds(*q,bb)||!map(*q,out,1920,1200)||
           !enlarge_pause_confirmation_buttons(*q,out,bb,1920,1200)||!bounds(out,after)||
           std::fabs(after.r-after.l-(bb.r-bb.l)*1.08f)>.02f||
           std::fabs(after.b-after.t-(bb.b-bb.t)*1.08f)>.02f||
           std::fabs(after.t+after.b-bb.t-bb.b)>.02f||
           out[0].diffuse!=0xffafafafu)return 156;
    }
    auto button_wide=button_cancel;
    for(auto& v:button_wide){v.y*=.9f;v.x=960.f+(v.x-960.f)*.9f;}
    if(!bounds(button_wide,bb)||!map(button_wide,out,1920,1080)||
       !enlarge_pause_confirmation_buttons(button_wide,out,bb,1920,1080)||
       !bounds(out,after)||after.b>=.6120667f*1080)return 157;
    if(!bounds(button_ok,bb)||enlarge_pause_confirmation_buttons(button_ok,out,bb,1600,1200))return 158;
    if(!bounds(modal_text,bb)||enlarge_pause_confirmation_buttons(modal_text,out,bb,1920,1200))return 159;
    auto wrong_button=button_ok;
    for(auto& v:wrong_button)v.y-=60;
    if(!bounds(wrong_button,bb)||enlarge_pause_confirmation_buttons(wrong_button,out,bb,1920,1200))return 160;
    wrong_button=button_ok;
    for(auto& v:wrong_button)v.diffuse=0xffffffffu;
    if(!bounds(wrong_button,bb)||enlarge_pause_confirmation_buttons(wrong_button,out,bb,1920,1200))return 161;
    // Real F7 samples straddling the old .25*w cutoff.
    auto left_arrow=make_build99_quad(1200,721.44f,1296,790.56f,.000249167f,249167.f,
        127.f/128,1.f/256,1.f/128,255.f/256);
    auto right_arrow=make_build99_quad(1776,721.44f,1872,790.56f,.000249167f,249167.f,
        1.f/128,1.f/256,127.f/128,255.f/256);
    if(!bounds(left_arrow,bb)||control_options_arrow(left_arrow,bb,1920,1080)!=1||
       !bounds(right_arrow,bb)||control_options_arrow(right_arrow,bb,1920,1080)!=2)return 162;
    auto first_control=make_build99_quad(408.7f,625.501f,426.2f,654.901f,.000248333f,248333.f,
        .732421875f,.09375f,.779296875f,.173828125f);
    auto later_control=make_build99_quad(483.6f,625.501f,501.8f,654.901f,.000248333f,248333.f,
        .66796875f,.18359375f,.716796875f,.263671875f);
    for(const auto* glyph:{&first_control,&later_control}) {
        if(!bounds(*glyph,bb)||!map(*glyph,out,1920,1080)||
           !enlarge_control_options_label(*glyph,out,bb,1920,1080,3,true)||!bounds(out,after)||
           std::fabs(after.l-(672.f+(bb.l-576.f)*1.4f))>.03f||
           std::fabs(after.b-after.t-41.16f)>.03f)return 163;
        if(enlarge_control_options_label(*glyph,out,bb,1920,1080,1,true)||
           enlarge_control_options_label(*glyph,out,bb,1920,1080,3,false))return 164;
    }
    auto fade_arrow=left_arrow;
    for(auto& v:fade_arrow)v.diffuse=0x80ffffffu;
    if(!bounds(fade_arrow,bb)||control_options_arrow(fade_arrow,bb,1920,1080)!=1)return 167;
    auto fade_control=first_control;
    for(auto& v:fade_control)v.diffuse=0x80ffffffu;
    if(!bounds(fade_control,bb)||!map(fade_control,out,1920,1080)||
       !enlarge_control_options_label(fade_control,out,bb,1920,1080,3,true)||
       !bounds(out,after)||std::fabs(after.b-after.t-41.16f)>.03f)return 168;
    for(const auto& v:out)if(v.diffuse!=0x80ffffffu)return 169;
    if(enlarge_control_options_label(fade_control,out,bb,1920,1080,3,false)||
       enlarge_control_options_label(fade_control,out,bb,1920,1080,1,true))return 170;
    for(auto& a:first_control)a.y+=108.f;
    if(!bounds(first_control,bb)||!map(first_control,out,1920,1080)||
       !enlarge_control_options_label(first_control,out,bb,1920,1080,3,true))return 165;
    for(auto& a:first_control)a.y-=54.f;
    if(!bounds(first_control,bb)||enlarge_control_options_label(first_control,out,bb,1920,1080,3,true))return 166;
    // Build 136: the left and right columns must never use the generic
    // centered anchor, including glyphs on either side of x=.25*w.
    auto compact_first=make_build99_quad(408.7f,517.501f,426.2f,546.901f,.000248333f,248333.f,
        .732421875f,.09375f,.779296875f,.173828125f);
    auto compact_later=make_build99_quad(568.3f,517.501f,586.5f,546.901f,.000248333f,248333.f,
        .66796875f,.18359375f,.716796875f,.263671875f);
    auto compact_value=make_build99_quad(1517.1f,519.751f,1537.26f,546.211f,.000248333f,248333.f,
        .47265625f,.18359375f,.533203125f,.263671875f);
    for(const auto* glyph:{&compact_first,&compact_later,&compact_value}) {
        if(!bounds(*glyph,bb)||!map(*glyph,out,1920,1080)||
           !enlarge_compact_vibration(*glyph,out,bb,1920,1080,true)||!bounds(out,after))return 171;
        const float anchor=bb.l>1400.f?1536.f:576.f;
        if(std::fabs(after.l-(240.f+.75f*anchor+(bb.l-anchor)*1.4f))>.03f)return 172;
        if(enlarge_compact_vibration(*glyph,out,bb,1920,1080,false))return 173;
    }
    for(auto& v:compact_first)v.y+=108.f;
    if(!bounds(compact_first,bb)||enlarge_compact_vibration(compact_first,out,bb,1920,1080,true))return 174;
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
    // Windows 1920x1200 title cells moving across the screen.
    auto moving_title=make_build99_quad(791.487f,69.3009f,817.737f,113.401f,
        .0000816667f,81666.8f,.732422f,.09375f,.779297f,.173828f);
    if(!bounds(moving_title,bb)||!map(moving_title,out,1920,1200)||
       enlarge_frontend_menu_text(moving_title,out,bb,1920,1200,false,false)!=FrontendMenuText::title)return 196;
    auto control_row=make_build99_quad(907.85f,301.501f,925.35f,330.901f,
        .000248333f,248333.f,.732421875f,.09375f,.779296875f,.173828125f);
    if(!bounds(control_row,bb)||!map(control_row,out,1920,1080)||
       !enlarge_control_options_entry(control_row,out,bb,1920,1080,true)||
       !bounds(out,after)||std::fabs(after.b-after.t-29.4f*1.4f)>.03f)return 197;
    if(enlarge_control_options_entry(control_row,out,bb,1920,1080,false))return 198;
    if(!bounds(compact_later,bb)||!enlarge_control_options_entry(compact_later,out,bb,1920,1080,true))return 199;
    // Native font loading recognition: no vertex modification, and
    // both text families preserve their original atlas aspect.
    for(const auto dims:std::array<std::array<int,2>,3>{{{{1280,720}},{{1920,1080}},{{1920,1200}}}}) {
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
    for(auto dim:std::array<std::array<int,2>,3>{{{{1280,720}},{{1920,1080}},{{1920,1200}}}}) {
        const int w=dim[0],h=dim[1];
        for(unsigned i=0;i<combo_u.size();++i) {
            for(unsigned tint:{0xff4c4c4cu,0xffafafafu}) {
                const float l=.5f*w,t=(.17f+.045f*9)*h;
                auto q=make_build99_quad(l,t,l+34.031f*w/1920.f,t+27.844f*h/1080.f,
                    .000248333f,248333.f,combo_u[i],.03125f,
                    combo_u[i]+(i==4?.068359375f:.0625f),.578125f);
                for(auto& v:q)v.diffuse=tint;
                if(!bounds(q,bb)||combo_prompts::recognize(q,bb,w,h)!=static_cast<Action>(i+1))return 204;
                if(!map(q,out,w,h))return 205;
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
    for(const auto dim:std::array<std::array<int,2>,3>{{{{1280,720}},{{1920,1080}},{{1920,1200}}}}) {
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
                if(!bounds(q,bb)||!map(q,out,w,h))return 213;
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
    return 0;
}
