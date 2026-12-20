#pragma once
#include "shadow_receiver_observation.h"
#include <array>
#include <cstring>

namespace shadow_draw_trial {
using namespace shadow_projection;
using RawQuad=std::array<std::uint32_t,12>;
using Stream=std::array<std::uint32_t,24>;
using namespace shadow_receiver_observation;

inline RawQuad capture(const Stream& stream) noexcept {
    RawQuad q{};
    for(unsigned i=0;i<4;++i)std::memcpy(q.data()+3*i,stream.data()+6*i,12);
    return q;
}
inline Receiver receiver(const RawQuad& q) noexcept {
    const auto a=position(q.data());
    return {a,position(q.data()+6)-a,position(q.data()+3)-a};
}
inline Vec3 center(const Receiver& r) noexcept {
    return r.origin+(r.edge_u+r.edge_v)*0.5;
}
inline bool similar_axis(Vec3 a,Vec3 b) noexcept {
    const auto aa=dot(a,a),bb=dot(b,b);
    return finite(a)&&finite(b)&&aa>1e-8&&bb>1e-8&&
        bb>=aa*0.9&&bb<=aa*1.1&&dot(a,b)>=0.97*std::sqrt(aa*bb);
}
// Only reuse the immediately preceding animation mask on a comparable
// current receiver. Never stretch a stale mask across a new wall or floor.
inline bool reshape(Stream& stream,const RawQuad& old,Vec2 lo,Vec2 hi) noexcept {
    const auto current=receiver(capture(stream)),previous=receiver(old);
    const auto delta=center(current)-center(previous);
    if(!finite(lo)||!finite(hi)||lo.x>0||lo.y>0||hi.x<1||hi.y<1||
        hi.x-lo.x>4||hi.y-lo.y>4||!finite(delta)||dot(delta,delta)>0.25||
        !similar_axis(previous.edge_u,current.edge_u)||!similar_axis(previous.edge_v,current.edge_v))return false;
    const auto actual=position(stream.data()+18);
    const auto err=actual-(current.origin+current.edge_u+current.edge_v);
    if(!finite(err)||dot(err,err)>1e-6)return false;
    const auto a=current.origin+current.edge_u*lo.x+current.edge_v*lo.y;
    const auto u=current.edge_u*(hi.x-lo.x),v=current.edge_v*(hi.y-lo.y);
    const Vec3 points[4]{a,a+v,a+u,a+u+v};
    for(auto p:points)if(!finite(p)||std::abs(p.x)>1e6||std::abs(p.y)>1e6||std::abs(p.z)>1e6)return false;
    for(unsigned i=0;i<4;++i) {
        const float xyz[3]{float(points[i].x),float(points[i].y),float(points[i].z)};
        std::memcpy(stream.data()+6*i,xyz,12);
    }
    return true;
}
// Stub entry follows the native call at 0x4d6abf. Save GPRs, flags and
// x87/SSE state; pass root, original vertex stream, material pointer to
// a cdecl helper. Only a nonzero result replaces the caller's material
// argument. Tail jump to the original native material-copy routine.
using MaterialStub=std::array<unsigned char,67>;
inline void put(std::uint8_t* d,std::uint32_t v) noexcept { std::memcpy(d,&v,4); }
inline MaterialStub material_stub(std::uint32_t at,std::uint32_t root,
    std::uint32_t helper,std::uint32_t target,bool all_actors=false) noexcept {
    MaterialStub s{
        0x9c,                         // pushfd
        0x3b,0x3d,0,0,0,0,          // cmp edi,[root]
        0x75,0x34,                   // jne restore flags (61)
        0x60,                         // pushad
        0x8b,0xec,                   // mov ebp,esp
        0x81,0xec,0x10,0x02,0,0,    // sub esp,0x210
        0x83,0xe4,0xf0,              // and esp,-16
        0x0f,0xae,0x04,0x24,        // fxsave [esp]
        0x83,0xec,0x04,              // ABI alignment padding
        0xff,0x75,0x28,              // push [ebp+40] material
        0xff,0x75,0x58,              // push [ebp+88] position stream
        0xff,0x75,0x00,              // push [ebp] saved EDI root
        0xb8,0,0,0,0,               // mov eax,helper
        0xff,0xd0,                   // call eax
        0x83,0xc4,0x10,              // add esp,16
        0x0f,0xae,0x0c,0x24,        // fxrstor [esp]
        0x85,0xc0,                   // test eax,eax
        0x74,0x03,                   // jz skip
        0x89,0x45,0x28,              // mov [ebp+40],eax
        0x8b,0xe5,                   // mov esp,ebp
        0x61,                         // popad
        0x9d,                         // popfd
        0xe9,0,0,0,0                // jmp target
    };
    put(s.data()+3,root);
    if(all_actors)for(unsigned i=1;i<9;++i)s[i]=0x90;
    put(s.data()+38,helper);
    put(s.data()+63,target-(at+static_cast<std::uint32_t>(s.size())));
    return s;
}
}
