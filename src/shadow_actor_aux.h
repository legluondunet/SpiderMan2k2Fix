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
// Final model tint: bit 0 selects RGBA at parameters +0x10.
// A zero-alpha caster must not leave a native shadow quad behind.
inline float opacity(std::uint32_t flags,std::uint32_t alpha_word) noexcept {
    float a=1.0f;
    if(flags&1)std::memcpy(&a,&alpha_word,sizeof(a));
    return std::isfinite(a)?std::clamp(a,0.0f,1.0f):1.0f;
}
inline unsigned mask_alpha(float a) noexcept {
    return static_cast<unsigned>(128.0f*std::clamp(a,0.0f,1.0f)+0.5f);
}
// The high-detail native quad is oriented using the actor's matrix,
// not the ray-hit normal. For scripted poses, rebuild on the actual
// floor plane, retaining the native receiver size and winding.
inline bool ground_stream(shadow_draw_trial::Stream& stream,Point hit,Point normal) noexcept {
    using namespace shadow_projection;
    using namespace shadow_draw_trial;
    auto r=receiver(capture(stream));
    Vec3 n{normal[0],normal[1],normal[2]},c{hit[0],hit[1],hit[2]};
    const auto nn=dot(n,n);
    if(!finite(n)||!finite(c)||nn<0.25||nn>4)return false;
    n=n*(1/std::sqrt(nn));
    if(n.y<0)n=n*(-1);
    if(n.y<0.65)return false; // no vertical cast onto walls
    const auto uu=dot(r.edge_u,r.edge_u),vv=dot(r.edge_v,r.edge_v);
    if(!finite(r.origin)||!finite(r.edge_u)||!finite(r.edge_v)||uu<0.01||vv<0.01||uu>64||vv>64)return false;
    const auto delta=center(r)-c;
    if(!finite(delta)||dot(delta,delta)>0.25)return false;
    auto u=r.edge_u-n*dot(n,r.edge_u);
    if(dot(u,u)<uu*0.01)u=cross(n,r.edge_v);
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
inline bool replaces_blob(std::uint32_t root,std::uint32_t plan_root,bool ready,bool applied) noexcept {
    return root&&root==plan_root&&(ready||applied);
}
}
