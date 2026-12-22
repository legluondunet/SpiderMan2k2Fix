#pragma once
#include "ui_quad.h"
#include <array>
#include <cmath>
#include <cstdint>

namespace combo_prompts {
enum class Style {keyboard,xbox,playstation};
enum class Action {none,jump,punch,web,kick,modifier};
inline const char* name(Style s) noexcept {
    return s==Style::xbox?"xbox":s==Style::playstation?"playstation":"keyboard";
}
// Same native button strip for the combo list and in-game unlocks.
// Unknown cells (including the alternate advanced-impact web cell)
// retain their original artwork until their semantics are verified.
inline Action source_cell(const ui_quad::Quad& q) noexcept {
    const auto close=[](float a,float c){return std::fabs(a-c)<.00015f;};
    float ul=1,ur=0,vt=1,vb=0;
    for(const auto& v:q) {
        if(!std::isfinite(v.u)||!std::isfinite(v.v))return Action::none;
        ul=(std::min)(ul,v.u);ur=(std::max)(ur,v.u);
        vt=(std::min)(vt,v.v);vb=(std::max)(vb,v.v);
    }
    if(!close(vt,.03125f)||!close(vb,.578125f))return Action::none;
    for(const auto& v:q)
        if((!close(v.u,ul)&&!close(v.u,ur))||(!close(v.v,vt)&&!close(v.v,vb)))return Action::none;
    if(close(ul,.44140625f)&&close(ur,.509765625f))return Action::modifier;
    if(!close(ur-ul,.0625f))return Action::none;
    if(close(ul,.15234375f))return Action::jump;
    if(close(ul,.224609375f))return Action::punch;
    if(close(ul,.296875f))return Action::web;
    if(close(ul,.369140625f))return Action::kick;
    return Action::none;
}
// Native US 1.3, global font profile, F7 build 196 id 2.
// Preserve the existing list-specific depth, tint, size and row geometry.
inline Action recognize(const ui_quad::Quad& q,const ui_quad::Bounds& b,int w,int h) noexcept {
    if(!ui_quad::combat_layout_size(w,h)||!ui_quad::combat_depth(q,.000248333f,248333.f)||
       !ui_quad::combat_uniform_gray(q))return Action::none;
    const float row=(b.t/h-.17f)/.045f;
    if(row<-.025f||row>13.025f||std::fabs(row-std::round(row))>.025f)return Action::none;
    if(!((b.l>=.079f*w&&b.r<=.20f*w)||(b.l>=.499f*w&&b.r<=.62f*w)))return Action::none;
    if(b.b-b.t<.018f*h||b.b-b.t>.035f*h||b.r-b.l<.012f*w||b.r-b.l>.026f*w)
        return Action::none;
    const auto action=source_cell(q);
    if(action==Action::modifier&&std::fabs(b.l-.08f*w)>=2.f&&std::fabs(b.l-.5f*w)>=2.f)
        return Action::none;
    return action;
}
// Field Goal notification, first-level F7 build 327, 1920x1080:
// P,P,K source bounds top 415.8, height 33.412, width 40.838;
// source z=.0003325, rhw=332500, white tint, same known atlas cells.
// Keep the notification row distinct from the pause list. Accept the
// common central row for different combo lengths, preserving native fade.
// The renderer independently verifies the wide native button texture.
inline Action recognize_unlock(const ui_quad::Quad& q,const ui_quad::Bounds& b,int w,int h) noexcept {
    if(!ui_quad::combat_layout_size(w,h)||!ui_quad::combat_depth(q,.0003325f,332500.f))return Action::none;
    if(std::fabs(b.t-.385f*h)>(std::max)(2.f,.002f*h)||
       b.l<.20f*w||b.r>.80f*w||b.b-b.t<.027f*h||b.b-b.t>.035f*h||
       b.r-b.l<.018f*w||b.r-b.l>.026f*w)return Action::none;
    const auto tint=q[0].diffuse;
    const unsigned gray=tint&255u;
    if((tint&0x00ffffffu)!=gray*0x010101u)return Action::none;
    for(const auto& v:q)
        if(v.diffuse!=tint||!std::isfinite(v.z)||!std::isfinite(v.rhw))return Action::none;
    return source_cell(q);
}
// The original sprite and punctuation widgets have different native
// vertical anchors from the now globally scaled text. F7 1920x1080:
// first icon center 197.522; label center 212.964. Translate the
// complete sequence by that canvas-relative delta, preserving the
// internal punctuation offsets, row pitch, horizontal geometry and tint.
// Includes the unverified alternate web cell without changing its art.
inline bool align_sequence(const ui_quad::Quad& q,ui_quad::Quad& mapped,
        const ui_quad::Bounds& b,int w,int h) noexcept {
    if(!ui_quad::combat_layout_size(w,h)||!ui_quad::combat_depth(q,.000248333f,248333.f)||
       !ui_quad::combat_uniform_gray(q))return false;
    if(!((b.l>=.079f*w&&b.r<=.20f*w)||(b.l>=.499f*w&&b.r<=.62f*w)))return false;
    const auto close=[](float a,float c){return std::fabs(a-c)<.00015f;};
    float ul=1,ur=0,vt=1,vb=0;
    for(const auto& v:q) {
        if(!std::isfinite(v.u)||!std::isfinite(v.v))return false;
        ul=(std::min)(ul,v.u);ur=(std::max)(ur,v.u);
        vt=(std::min)(vt,v.v);vb=(std::max)(vb,v.v);
    }
    const auto row_at=[&](float origin) {
        const float row=(b.t/h-origin)/.045f;
        return row>=-.03f&&row<=13.03f&&std::fabs(row-std::round(row))<=.03f;
    };
    const bool alternate=close(ul,.001953125f)&&close(ur,.064453125f)&&
        close(vt,.03125f)&&close(vb,.578125f)&&row_at(.17f)&&
        b.b-b.t>=.018f*h&&b.b-b.t<=.035f*h&&b.r-b.l>=.012f*w&&b.r-b.l<=.026f*w;
    const bool comma=close(ul,.416015625f)&&close(ur,.431640625f);
    const bool plus=close(ul,.376953125f)&&close(ur,.40625f);
    const bool punctuation=(comma||plus)&&close(vt,.00390625f)&&close(vb,.064453125f)&&
        row_at(176.707f/1080.f)&&b.b-b.t>=.025f*h&&b.b-b.t<=.045f*h;
    if(recognize(q,b,w,h)==Action::none&&!alternate&&!punctuation)return false;
    constexpr float delta=(212.964f-197.522f)/1080.f;
    for(auto& v:mapped)v.y+=delta*h;
    return true;
}
inline constexpr unsigned tile=64,atlas_w=512,atlas_h=64;
using Pixels=std::array<std::uint32_t,atlas_w*atlas_h>;
inline unsigned index(Action a) noexcept {return static_cast<unsigned>(a)-1;}
inline bool remap(ui_quad::Quad& out,Action a) noexcept {
    if(a==Action::none)return false;
    float ul=1,ur=0,vt=1,vb=0;
    for(const auto& v:out) {
        ul=(std::min)(ul,v.u);ur=(std::max)(ur,v.u);
        vt=(std::min)(vt,v.v);vb=(std::max)(vb,v.v);
    }
    if(ur<=ul||vb<=vt)return false;
    for(auto& v:out) {
        v.u=(index(a)*tile+.5f+(v.u-ul)/(ur-ul)*(tile-1))/atlas_w;
        v.v=(.5f+(v.v-vt)/(vb-vt)*(tile-1))/atlas_h;
    }
    return true;
}
inline float segment(float x,float y,float ax,float ay,float bx,float by) noexcept {
    const float dx=bx-ax,dy=by-ay;
    const float t=std::clamp(((x-ax)*dx+(y-ay)*dy)/(dx*dx+dy*dy),0.f,1.f);
    return std::hypot(x-ax-t*dx,y-ay-t*dy);
}
inline bool line(float x,float y,float ax,float ay,float bx,float by,float width=2.7f) noexcept {
    return segment(x,y,ax,ay,bx,by)<=width;
}
// Original procedural artwork only. Draw recognizable face symbols,
// in a dark ring with a colored outline and bright mark. Native diffuse
// (unlocked vs locked) is retained unchanged on every quad.
inline std::uint32_t pixel(Style style,Action action,float x,float y) noexcept {
    const bool ps=style==Style::playstation;
    const bool trigger=action==Action::modifier;
    const float ax=std::fabs(x),ay=std::fabs(y),r=std::hypot(x,y);
    std::uint32_t color=0xffdddddd;
    switch(action) {
        case Action::jump: color=ps?0xff7cbbf8:0xff75dc72;break;
        case Action::punch:color=ps?0xfff0a2ce:0xff73b8ff;break;
        case Action::web:color=ps?0xff75dcb7:0xffffd66c;break;
        case Action::kick:color=0xffff7777;break;
        default:break;
    }
    bool mark=false;
    if(trigger) {
        if(ax>30||ay>23||(ax>25&&ay>18&&std::hypot(ax-25,ay-18)>5))return 0;
        if(ax>27||ay>20)return color;
        const bool l=line(x,y,-17,-10,-17,10,2.1f)||line(x,y,-17,10,-7,10,2.1f);
        const bool second=ps?
            (line(x,y,1,-10,15,-10,2.1f)||line(x,y,15,-10,15,-1,2.1f)||
             line(x,y,15,-1,1,1,2.1f)||line(x,y,1,1,1,10,2.1f)||
             line(x,y,1,10,15,10,2.1f)):
            (line(x,y,0,-10,16,-10,2.1f)||line(x,y,8,-10,8,10,2.1f));
        mark=l||second;
    } else {
        if(r>29)return 0;
        if(r>25)return color;
        switch(action) {
            case Action::jump:
                mark=ps?(line(x,y,-12,-12,12,12)||line(x,y,-12,12,12,-12)):
                    (line(x,y,-12,12,0,-13)||line(x,y,0,-13,12,12)||line(x,y,-7,3,7,3));break;
            case Action::punch:
                mark=ps?(ax<=14&&ay<=14&&(ax>=10||ay>=10)):
                    (line(x,y,-12,-12,12,12)||line(x,y,-12,12,12,-12));break;
            case Action::web:
                mark=ps?(line(x,y,-14,12,0,-14)||line(x,y,0,-14,14,12)||line(x,y,-14,12,14,12)):
                    (line(x,y,-12,-12,0,1)||line(x,y,12,-12,0,1)||line(x,y,0,1,0,13));break;
            case Action::kick:
                mark=ps?(r>=10&&r<=15):
                    (line(x,y,-9,-13,-9,13)||
                     line(x,y,-9,-13,6,-13)||line(x,y,6,-13,12,-6)||
                     line(x,y,12,-6,6,0)||line(x,y,-9,0,6,0)||
                     line(x,y,6,0,13,7)||line(x,y,13,7,6,13)||line(x,y,6,13,-9,13));break;
            default:break;
        }
    }
    return mark?0xfff8f8f8:0xff292b32;
}
inline Pixels make_atlas(Style style) noexcept {
    Pixels out{};
    if(style==Style::keyboard)return out;
    for(unsigned a=1;a<=5;++a)
        for(unsigned y=0;y<tile;++y)
            for(unsigned x=0;x<tile;++x)
                out[y*atlas_w+(a-1)*tile+x]=pixel(style,static_cast<Action>(a),float(x)-31.5f,float(y)-31.5f);
    return out;
}
} // namespace combo_prompts
