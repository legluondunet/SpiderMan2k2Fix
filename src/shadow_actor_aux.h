#pragma once
#include "shadow_draw_trial.h"
#include <array>
#include <cmath>
#include <cstdint>

namespace shadow_actor_aux {
// Direct call-site adapters, original engine call conventions preserved.
// Both save flags, GPRs and x87/SSE. EBP points to PUSHAD's saved registers.
// The original CALL return address is +36; first native argument is +40.
using RayStub=std::array<unsigned char,49>;
inline RayStub ray_stub(std::uint32_t helper) noexcept {
    RayStub s{
        0x9c,0x60,0x8b,0xec,0x81,0xec,0x10,0x02,0,0,
        0x83,0xe4,0xf0,0x0f,0xae,0x04,0x24,
        0x83,0xec,0x08,              // align before two cdecl arguments
        0x8d,0x45,0x28,              // lea eax,[ebp+40] native arguments
        0x50,0xff,0x75,0x00,         // push eax; push saved EDI root
        0xb8,0,0,0,0,0xff,0xd0,      // call helper
        0x83,0xc4,0x10,0x0f,0xae,0x0c,0x24,
        0x89,0x45,0x1c,              // result into saved EAX
        0x8b,0xe5,0x61,0x9d,0xc3     // restore and return to native caller
    };
    shadow_draw_trial::put(s.data()+28,helper);
    return s;
}
using BlobStub=std::array<unsigned char,60>;
inline BlobStub blob_stub(std::uint32_t at,std::uint32_t helper,std::uint32_t target) noexcept {
    BlobStub s{
        0x9c,0x60,0x8b,0xec,0x81,0xec,0x10,0x02,0,0,
        0x83,0xe4,0xf0,0x0f,0xae,0x04,0x24,0x83,0xec,0x08,
        0xff,0x75,0x18,              // saved ECX: shadow record
        0xff,0x75,0x04,              // saved ESI: character component
        0xb8,0,0,0,0,0xff,0xd0,
        0x83,0xc4,0x10,0x0f,0xae,0x0c,0x24,
        0x85,0xc0,0x74,0x07,
        0xc7,0x45,0x28,0,0,0,0,      // force native visibility argument to false
        0x8b,0xe5,0x61,0x9d,0xe9,0,0,0,0
    };
    shadow_draw_trial::put(s.data()+27,helper);
    shadow_draw_trial::put(s.data()+56,target-(at+static_cast<std::uint32_t>(s.size())));
    return s;
}
// A short native cast missed. Retry once toward real world geometry
// using a bounded vertical cast; never invent a replacement ground plane.
using Point=std::array<float,3>;
inline bool retry_segment(Point start,Point end,Point& a,Point& b) noexcept {
    float distance2=0;
    for(unsigned i=0;i<3;++i) {
        if(!std::isfinite(start[i])||!std::isfinite(end[i])||
           std::abs(start[i])>1e6f||std::abs(end[i])>1e6f)return false;
        const float delta=end[i]-start[i];distance2+=delta*delta;
    }
    // Guard the expected native four-unit ray (with normal float error).
    if(distance2<12.0f||distance2>20.0f)return false;
    a=start;b=start;a[1]+=0.25f;b[1]-=8.0f;
    return true;
}
// During a wall-crawl the native four-unit ray points almost straight
// down, with only a small component into the facade. Recast that
// component at the actor's current height, or use a freshly hit normal.
inline bool wall_segment(Point start,Point end,Point& a,Point& b,
    const Point* hit_normal=nullptr) noexcept {
    Point ignored_a{},ignored_b{};
    if(!retry_segment(start,end,ignored_a,ignored_b))return false;
    float x=end[0]-start[0],z=end[2]-start[2];
    if(hit_normal) {
        const auto& n=*hit_normal;
        const float nn=n[0]*n[0]+n[1]*n[1]+n[2]*n[2];
        if(!std::isfinite(nn)||nn<0.25f||nn>4.0f||std::abs(n[1])>0.35f*std::sqrt(nn))return false;
        x=-n[0];z=-n[2];
    }
    const float length=std::sqrt(x*x+z*z);
    if(!std::isfinite(length)||length<0.06f)return false;
    a=start;b=start;
    b[0]+=1.5f*x/length;b[2]+=1.5f*z/length;
    return true;
}
inline bool wall_hit(Point a,Point b,Point p,Point normal) noexcept {
    using namespace shadow_projection;
    const Vec3 origin{a[0],a[1],a[2]},end{b[0],b[1],b[2]},
        hit{p[0],p[1],p[2]},n{normal[0],normal[1],normal[2]};
    const auto d=end-origin,h=hit-origin;
    const auto nn=dot(n,n),dd=dot(d,d);
    if(!finite(origin)||!finite(end)||!finite(hit)||!finite(n)||
        nn<0.25||nn>4||dd<2.0||dd>2.5||std::abs(n.y)>0.35*std::sqrt(nn))return false;
    const auto t=dot(h,d)/dd;
    const auto error=h-d*t;
    // Near, forward, on the actual ray, and on the side facing the actor.
    return t>0.01&&t<=1.01&&dot(error,error)<0.0025&&dot(n,h)<-0.02;
}
// The engine already casts along the right axis for normal wall-crawl
// gameplay. Preserve such a contact (including one at the ray origin)
// rather than unnecessarily re-querying collision. Reject the distant
// vertically displaced hits observed in the opening cutscene.
inline bool nearby_wall_contact(Point start,Point hit,Point normal) noexcept {
    using namespace shadow_projection;
    const Vec3 a{start[0],start[1],start[2]},p{hit[0],hit[1],hit[2]},
        n{normal[0],normal[1],normal[2]};
    const auto d=a-p;
    const auto nn=dot(n,n);
    return finite(a)&&finite(p)&&finite(n)&&nn>=0.25&&nn<=4&&
        std::abs(n.y)<=0.35*std::sqrt(nn)&&std::abs(d.y)<=0.15&&
        dot(d,d)<=1.5*1.5&&dot(d,n)>=-0.02*std::sqrt(nn);
}
// Final model tint: bit 0 selects RGBA at parameters +0x10.
// A zero-alpha caster must not leave a native shadow quad behind.
inline float opacity(std::uint32_t flags,std::uint32_t alpha_word) noexcept {
    float a=1.0f;
    if(flags&1)std::memcpy(&a,&alpha_word,sizeof(a));
    return std::isfinite(a)?std::clamp(a,0.0f,1.0f):1.0f;
}
inline unsigned mask_alpha(float a) noexcept {
    return static_cast<unsigned>(shadow_receiver_observation::shadow_peak_alpha*std::clamp(a,0.0f,1.0f)+0.5f);
}
// The high-detail native quad is oriented using the actor's matrix,
// not the ray-hit normal. For wall-crawl and scripted poses, rebuild on the actual
// surface plane, retaining the native receiver size and winding.
inline bool surface_stream(shadow_draw_trial::Stream& stream,Point hit,Point normal,bool wall) noexcept {
    using namespace shadow_projection;
    using namespace shadow_draw_trial;
    auto r=receiver(capture(stream));
    Vec3 n{normal[0],normal[1],normal[2]},c{hit[0],hit[1],hit[2]};
    const auto nn=dot(n,n);
    if(!finite(n)||!finite(c)||nn<0.25||nn>4)return false;
    n=n*(1/std::sqrt(nn));
    if(wall) {if(std::abs(n.y)>0.35)return false;}
    else {if(n.y<0)n=n*(-1);if(n.y<0.65)return false;}
    const auto uu=dot(r.edge_u,r.edge_u),vv=dot(r.edge_v,r.edge_v);
    if(!finite(r.origin)||!finite(r.edge_u)||!finite(r.edge_v)||uu<0.01||vv<0.01||uu>64||vv>64)return false;
    const auto delta=center(r)-c;
    if(!finite(delta)||dot(delta,delta)>0.25)return false;
    // For walls use world up as a stable tangent, not the animated pose.
    auto u=wall?cross(n,{0,1,0}):r.edge_u-n*dot(n,r.edge_u);
    if(!wall&&dot(u,u)<uu*0.01)u=cross(n,r.edge_v);
    const auto length=dot(u,u);
    if(length<1e-8||!std::isfinite(length))return false;
    u=u*(1/std::sqrt(length));
    auto v=cross(u,n)*std::sqrt(vv);
    u=u*std::sqrt(uu);
    c=c+n*0.005; // existing native receiver normal bias
    const auto a=c-(u+v)*0.5;
    const Vec3 points[4]{a,a+v,a+u,a+u+v};
    for(unsigned i=0;i<4;++i) {
        const auto p=points[i];
        if(!finite(p)||std::abs(p.x)>1e6||std::abs(p.y)>1e6||std::abs(p.z)>1e6)return false;
        const float xyz[3]{float(p.x),float(p.y),float(p.z)};
        std::memcpy(stream.data()+6*i,xyz,sizeof(xyz));
    }
    return true;
}
inline bool ground_stream(shadow_draw_trial::Stream& stream,Point hit,Point normal) noexcept {
    return surface_stream(stream,hit,normal,false);
}
inline bool replaces_blob(std::uint32_t root,std::uint32_t plan_root,bool ready,bool applied) noexcept {
    return root&&root==plan_root&&(ready||applied);
}
}
