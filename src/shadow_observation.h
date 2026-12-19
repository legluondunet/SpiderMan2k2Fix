#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cmath>

namespace shadow_observation {
// Verified PC US 1.3 RVAs. The global byte is read by the native
// high-resolution entity shadow routine; no state is written here.
inline constexpr std::uint32_t flag_rva=0x4c3e78,mode_rva=0x777a24;
inline constexpr std::uint32_t routine_rva=0xd66c0,gate_rva=0x3f95ee;
inline constexpr bool address_ok(std::uint64_t address,std::size_t bytes) noexcept {
    return address>=0x10000&&address+bytes<=0x100000000ull;
}
template<class Read> bool guarded(std::uint32_t base,Read read) noexcept {
    if(!address_ok(base,mode_rva+4))return false;
    std::array<unsigned char,16> expected{0xa0,0,0,0,0,0x81,0xec,0xe0,0,0,0,0x53,0x33,0xdb,0x56,0x57};
    const std::uint32_t flag=base+flag_rva;
    std::memcpy(expected.data()+1,&flag,4);
    std::array<unsigned char,16> actual{};
    if(!read(base+routine_rva,actual.data(),actual.size())||actual!=expected)return false;
    std::array<unsigned char,22> gate{0xa1,0,0,0,0,0x83,0xc4,0x08,0x8b,0x48,0x38,
        0x81,0xe1,0xc0,0,0,0,0x83,0xf9,0x40,0x76,0x2a};
    const std::uint32_t mode=base+mode_rva;
    std::memcpy(gate.data()+1,&mode,4);
    std::array<unsigned char,22> bytes{};
    return read(base+gate_rva,bytes.data(),bytes.size())&&bytes==gate;
}
// Count four verified native milestones without touching engine state,
// flags, registers, stack arguments or the original call/return paths.
struct Milestone {
    std::uint32_t rva,target_rva;
    std::array<unsigned char,5> original;
};
inline constexpr std::array<Milestone,4> milestones{{
    {0xd6f78,0x574f,{0xe8,0xd2,0xe7,0xf2,0xff}}, // before caller gate
    {0x411a,0xd66c0,{0xe9,0xa1,0x25,0x0d,0}},   // routine entry
    {0xd6705,0x4093,{0xe8,0x89,0xd9,0xf2,0xff}}, // past global/entity gate
    {0xd6aff,0xd193,{0xe8,0x8f,0x66,0xf3,0xff}}  // final native call
}};
template<class Read> bool milestones_guarded(std::uint32_t base,Read read) noexcept {
    if(!guarded(base,read))return false;
    for(const auto& site:milestones) {
        std::array<unsigned char,5> actual{};
        if(!read(base+site.rva,actual.data(),actual.size())||actual!=site.original)return false;
    }
    // Caller branch and native entity-bit gate are never modified.
    constexpr std::array<unsigned char,21> caller{
        0x8a,0x44,0x24,0x17,0x83,0xc4,0x0c,0x84,0xc0,0x74,0x11,
        0x8b,0x86,0x1c,0x01,0,0,0x85,0xc0,0x74,0x07
    };
    constexpr std::array<unsigned char,14> entity{
        0x8b,0x47,0x60,0xc1,0xe8,0x13,0xa8,0x01,0x0f,0x84,0x1f,0x04,0,0
    };
    std::array<unsigned char,caller.size()> a{};
    std::array<unsigned char,entity.size()> b{};
    return read(base+0xd6f7d,a.data(),a.size())&&a==caller&&
        read(base+0xd66da,b.data(),b.size())&&b==entity;
}
inline void put32(unsigned char* out,std::uint32_t v) noexcept {
    for(unsigned i=0;i<4;++i)out[i]=static_cast<unsigned char>(v>>(8*i));
}
using CounterStub=std::array<unsigned char,14>;
inline CounterStub counter_stub(std::uint32_t at,std::uint32_t counter,std::uint32_t target) noexcept {
    // pushfd; lock inc dword ptr [counter]; popfd; jmp original target.
    // The original CALL (or JMP) instruction supplies its normal stack.
    CounterStub out{0x9c,0xf0,0xff,0x05,0,0,0,0,0x9d,0xe9,0,0,0,0};
    put32(out.data()+4,counter);
    put32(out.data()+10,target-(at+static_cast<std::uint32_t>(out.size())));
    return out;
}
// A candidate player-model root is assigned from the same +0x134 field
// used by the native player ground query, and used in named bone lookups.
// This only counts pointer identity, not ownership of child mesh entities.
inline constexpr std::uint32_t player_root_rva=0x50b480;
inline constexpr std::array<unsigned char,18> player_assign{
    0x8b,0x85,0x34,0x01,0,0,0x8d,0x9d,0xd4,0,0,0,0x52,0xa3,0x80,0xb4,0x90,0
};
inline constexpr std::array<unsigned char,16> player_lookup{
    0x8b,0x0d,0x80,0xb4,0x90,0,0x8d,0x44,0x24,0x04,0x50,0xe8,0xa3,0x45,0xf5,0xff
};
inline constexpr std::array<unsigned char,14> mesh_submit{
    0x8b,0xce,0xe8,0xf0,0x2a,0xf3,0xff,0x8d,0x4c,0x24,0x40,0x51,0x50,0x57
};
template<class Read> bool player_guarded(std::uint32_t base,Read read) noexcept {
    if(base!=0x400000u||!milestones_guarded(base,read))return false;
    std::array<unsigned char,player_assign.size()> a{};
    std::array<unsigned char,player_lookup.size()> b{};
    std::array<unsigned char,mesh_submit.size()> c{};
    return read(base+0x225ca9,a.data(),a.size())&&a==player_assign&&
        read(base+0xad565,b.data(),b.size())&&b==player_lookup&&
        read(base+0xd6f6a,c.data(),c.size())&&c==mesh_submit;
}
using PlayerCounterStub=std::array<unsigned char,29>;
inline PlayerCounterStub player_counter_stub(std::uint32_t at,std::uint32_t counter,
    std::uint32_t match_counter,std::uint32_t player_root,bool routine,std::uint32_t target) noexcept {
    // Preserve EFLAGS; count total; cmp ESI (mesh) or ECX (quad) against
    // the native player root; count only equal pointers; restore and jump.
    PlayerCounterStub out{0x9c,0xf0,0xff,0x05,0,0,0,0,
        0x3b,static_cast<unsigned char>(routine?0x0d:0x35),0,0,0,0,
        0x75,0x07,0xf0,0xff,0x05,0,0,0,0,0x9d,0xe9,0,0,0,0};
    put32(out.data()+4,counter);put32(out.data()+10,player_root);
    put32(out.data()+19,match_counter);
    put32(out.data()+25,target-(at+static_cast<std::uint32_t>(out.size())));
    return out;
}
// Read-only capture of the native CPU-skinned vertex stream. All copied
// records have already been produced by the engine (24 bytes per record).
inline constexpr std::uint32_t skin_rva=0x409d43,skin_source=0x11c3b90,skin_max_vertices=8192;
inline constexpr std::array<unsigned char,33> skin_parameter_signature{
    0x8b,0x44,0x24,0x40,0x0c,0x06,0x89,0x44,0x24,0x40,0x8b,0x86,0x1c,0x01,0,0,
    0x8b,0x50,0x0c,0x89,0x54,0x24,0x7c,0x8b,0x40,0x08,0x89,0x84,0x24,0x80,0,0,0
};
inline constexpr std::array<unsigned char,35> skin_matrix_signature{
    0x8b,0x54,0x24,0x34,0x8d,0x8c,0x24,0x84,0,0,0,0x8b,0x82,0x04,0x01,0,0,
    0x03,0xc7,0x50,0x8b,0x85,0xe8,0,0,0,0x03,0xc7,0x50,0x51,0xe8,0x78,0x7a,0xbf,0xff
};
inline constexpr std::array<unsigned char,15> skin_completion_signature{
    0x8b,0x74,0x24,0x24,0x8b,0x44,0x24,0x1c,0x33,0xc9,0x83,0x38,0,0x76,0x48
};
inline constexpr std::array<unsigned char,37> skin_vertex_signature{
    0x85,0xc0,0x76,0x5a,0x8b,0x54,0x24,0x20,0x89,0x44,0x24,0x14,0x8d,0x72,0x18,
    0x8d,0x46,0x08,0x50,0x8b,0x44,0x24,0x24,0x56,0x68,0x18,0x5c,0x3f,0x01,
    0x50,0x57,0xe8,0xc0,0x21,0xc0,0xff,0x8d
};
template<class Read> bool skin_guarded(std::uint32_t base,Read read) noexcept {
    if(base!=0x400000u)return false;
    const auto match=[&](std::uint32_t rva,const auto& expected) {
        auto actual=expected;
        return read(base+rva,actual.data(),actual.size())&&actual==expected;
    };
    return match(0xd6f49,skin_parameter_signature)&&match(0x409c86,skin_matrix_signature)&&
        match(0x409ce5,skin_vertex_signature)&&match(skin_rva-4,skin_completion_signature);
}
using SkinSubmitStub=std::array<unsigned char,53>;
inline SkinSubmitStub skin_submit_stub(std::uint32_t at,std::uint32_t total,std::uint32_t root,
    std::uint32_t matches,std::uint32_t mesh,std::uint32_t pose,std::uint32_t target) noexcept {
    // Match root, record EDI mesh and ECX+0x40 pose only if its flag is set.
    // Save EDX and EFLAGS, preserve the original CALL stack.
    SkinSubmitStub s{
        0x9c,0xf0,0xff,0x05,0x00,0x00,0x00,0x00,0x3b,0x35,0x00,0x00,0x00,0x00,0x75,0x1f,
        0xf0,0xff,0x05,0x00,0x00,0x00,0x00,0x89,0x3d,0x00,0x00,0x00,0x00,0x52,0x31,0xd2,
        0xf6,0x01,0x04,0x74,0x03,0x8b,0x51,0x40,0x89,0x15,0x00,0x00,0x00,0x00,0x5a,0x9d,
        0xe9,0x00,0x00,0x00,0x00
    };
    put32(s.data()+4,total);
    put32(s.data()+10,root);
    put32(s.data()+19,matches);
    put32(s.data()+25,mesh);
    put32(s.data()+42,pose);
    put32(s.data()+49,target-(at+static_cast<std::uint32_t>(s.size())));
    return s;
}
using SkinCaptureStub=std::array<unsigned char,113>;
inline SkinCaptureStub skin_capture_stub(std::uint32_t at,std::uint32_t mesh,std::uint32_t pose,
    std::uint32_t vertex_count,std::uint32_t bone_count,std::uint32_t dest,std::uint32_t completed_mesh,std::uint32_t count,
    std::uint32_t target) noexcept {
    // Match both native queued mesh and pose pointer, bound count to 8192
    // and bone count to 256, copy the engine's completed CPU skin buffer
    // using integer instructions only, restore all registers and flags.
    // Replay the displaced MOV/XOR before returning to the original code.
    SkinCaptureStub s{
        0x9c,0x60,0x3b,0x2d,0x00,0x00,0x00,0x00,0x75,0x5a,0x8b,0x86,0x04,0x01,0x00,0x00,
        0x85,0xc0,0x74,0x50,0x3b,0x05,0x00,0x00,0x00,0x00,0x75,0x48,0x8b,0x4d,0x04,0x85,
        0xc9,0x74,0x41,0x81,0xf9,0x00,0x20,0x00,0x00,0x77,0x39,0x8b,0x85,0xe4,0x00,0x00,
        0x00,0x85,0xc0,0x74,0x2f,0x3d,0x00,0x01,0x00,0x00,0x77,0x28,0x89,0x0d,0x00,0x00,
        0x00,0x00,0xa3,0x00,0x00,0x00,0x00,0x6b,0xc9,0x06,0xfc,0xbe,0x00,0x00,0x00,0x00,
        0xbf,0x00,0x00,0x00,0x00,0xf3,0xa5,0x89,0x2d,0x00,0x00,0x00,0x00,0xf0,0xff,0x05,
        0x00,0x00,0x00,0x00,0x61,0x9d,0x8b,0x44,0x24,0x1c,0x33,0xc9,0xe9,0x00,0x00,0x00,
        0x00
    };
    put32(s.data()+4,mesh);
    put32(s.data()+22,pose);
    put32(s.data()+62,vertex_count);
    put32(s.data()+67,bone_count);
    put32(s.data()+76,skin_source);
    put32(s.data()+81,dest);
    put32(s.data()+89,completed_mesh);
    put32(s.data()+96,count);
    put32(s.data()+109,target-(at+static_cast<std::uint32_t>(s.size())));
    return s;
}
inline std::array<unsigned char,6> skin_redirect(std::uint32_t at,std::uint32_t target) noexcept {
    std::array<unsigned char,6> out{0xe9,0,0,0,0,0x90};
    put32(out.data()+1,target-(at+5));return out;
}
struct SkinSummary {
    std::uint32_t finite=0,hash=2166136261u;
    std::array<float,3> lo{},hi{};
};
inline SkinSummary summarize_skin(const std::uint32_t* words,std::uint32_t vertices) noexcept {
    SkinSummary s{};
    if(!words||vertices>skin_max_vertices)return s;
    for(std::uint32_t i=0;i<vertices;++i) {
        float v[3]{};
        std::memcpy(v,words+i*6,12);
        bool valid=true;
        for(unsigned j=0;j<3;++j) {
            if(!std::isfinite(v[j]))valid=false;
            s.hash=(s.hash^words[i*6+j])*16777619u;
        }
        if(!valid)continue;
        for(unsigned j=0;j<3;++j) {
            if(!s.finite||v[j]<s.lo[j])s.lo[j]=v[j];
            if(!s.finite||v[j]>s.hi[j])s.hi[j]=v[j];
        }
        ++s.finite;
    }
    return s;
}
// Optional A/B: count the void, no-stack-argument quad routine entry
// then return to its original CALL site. Only enable after validating
// the exact caller continuation and the routine's plain RET epilogue.
template<class Read> bool quad_skip_guarded(std::uint32_t base,Read read) noexcept {
    constexpr std::array<unsigned char,16> caller{
        0x8b,0xce,0xe8,0x81,0xd1,0xf2,0xff,0x8b,0x16,0x8b,0xce,0xff,0x92,0xdc,0,0
    };
    constexpr std::array<unsigned char,10> epilogue{
        0x5f,0x5e,0x5b,0x81,0xc4,0xe0,0,0,0,0xc3
    };
    constexpr std::array<unsigned char,10> texture{'l','t','i','s','h','a','d','o','w',0};
    std::array<unsigned char,caller.size()> a{};
    std::array<unsigned char,epilogue.size()> b{};
    std::array<unsigned char,texture.size()> c{};
    return read(base+0xd6f92,a.data(),a.size())&&a==caller&&
        read(base+0xd6b07,b.data(),b.size())&&b==epilogue&&
        read(base+0x4c41bc,c.data(),c.size())&&c==texture;
}
// Exact argument setup and cleanup for the player-owned original quad.
// The position stream is the output at original body stack +0x14;
// at the final CALL stub entry, the 0x30 pending argument bytes and
// CALL return address put its pointer at +0x48 (+0x6c after saves).
inline constexpr std::array<unsigned char,26> receiver_alloc_signature{
    0x8d,0x4c,0x24,0x10,0x8d,0x54,0x24,0x14,0x51,0x8d,0x44,0x24,0x10,0x52,0x50,0x6a,
    0x04,0x6a,0x04,0x6a,0x06,0xe8,0xc5,0x84,0xf3,0xff
};
inline constexpr std::array<unsigned char,26> receiver_vertex_signature{
    0x8b,0x4c,0x24,0x2c,0xd8,0x44,0x24,0x3c,0xd9,0x19,0xd9,0x44,0x24,0x34,0xd8,0x64,
    0x24,0x4c,0x8b,0x54,0x24,0x2c,0xd8,0x44,0x24,0x40
};
inline constexpr std::array<unsigned char,24> receiver_final_signature{
    0xe8,0x69,0x84,0xf3,0xff,0x53,0x68,0x98,0xf1,0x90,0,0x56,0xe8,0x8f,0x66,0xf3,0xff,
    0x83,0xc4,0x30,0x5f,0x5e,0x5b,0x81
};
inline constexpr std::array<unsigned char,50> receiver_mapping_signature{
    0x8b,0x44,0x24,0x1c,0x33,0xc9,0x83,0x38,0,0x76,0x48,0x8b,0x54,0x24,0x40,0x33,
    0xc0,0x83,0xc3,0x40,0x66,0x8b,0x04,0x8a,0x41,0x8d,0x04,0x40,0x8b,0x3c,0xc5,0x90,
    0x3b,0x1c,0x01,0x8d,0x04,0xc5,0x90,0x3b,0x1c,0x01,0x89,0x7b,0xc0,0x8b,0x78,0x04,0x89,0x7b
};
template<class Read> bool receiver_guarded(std::uint32_t base,Read read) noexcept {
    if(base!=0x400000u||!skin_guarded(base,read)||!quad_skip_guarded(base,read))return false;
    const auto match=[&](std::uint32_t rva,const auto& expected){
        auto actual=expected;return read(base+rva,actual.data(),actual.size())&&actual==expected;
    };
    return match(0xd690b,receiver_alloc_signature)&&match(0xd692d,receiver_vertex_signature)&&
        match(0xd6af3,receiver_final_signature)&&match(skin_rva,receiver_mapping_signature);
}
using ReceiverCounterStub=std::array<unsigned char,58>;
inline ReceiverCounterStub receiver_counter_stub(std::uint32_t at,std::uint32_t total,
    std::uint32_t root,std::uint32_t dest,std::uint32_t count,std::uint32_t target) noexcept {
    // Match EDI against player root; copy only XYZ (12 bytes) from
    // four 24-byte native records. Preserve all registers/flags/call stack.
    ReceiverCounterStub s{
        0x9c,0xf0,0xff,0x05,0x00,0x00,0x00,0x00,0x3b,0x3d,0x00,0x00,0x00,0x00,0x75,0x24,
        0x60,0x8b,0x74,0x24,0x6c,0x85,0xf6,0x74,0x1a,0xbf,0x00,0x00,0x00,0x00,0xb9,0x04,
        0x00,0x00,0x00,0xfc,0xa5,0xa5,0xa5,0x83,0xc6,0x0c,0xe2,0xf8,0xf0,0xff,0x05,0x00,
        0x00,0x00,0x00,0x61,0x9d,0xe9,0x00,0x00,0x00,0x00
    };
    put32(s.data()+4,total);
    put32(s.data()+10,root);
    put32(s.data()+26,dest);
    put32(s.data()+47,count);
    put32(s.data()+54,target-(at+static_cast<std::uint32_t>(s.size())));
    return s;
}
inline CounterStub skip_quad_stub(std::uint32_t at,std::uint32_t counter) noexcept {
    auto out=counter_stub(at,counter,0);
    out[9]=0xc3;
    for(unsigned i=10;i<out.size();++i)out[i]=0x90;
    return out;
}
inline std::array<unsigned char,5> redirect(const Milestone& site,std::uint32_t base,
                                            std::uint32_t target) noexcept {
    auto out=site.original;
    put32(out.data()+1,target-(base+site.rva+5));
    return out;
}
// D3D8 target switches at the two verified native device call sites.
// At each location, depth is already pushed and EDX/EAX are the target/device.
// The stub replays the two pushes, calls a stdcall observer, and resumes
// immediately after the original indirect SetRenderTarget call.
inline constexpr std::array<std::uint32_t,2> pass_rvas{0x402302,0x402604};
inline constexpr std::array<unsigned char,40> offscreen_signature{
    0x8b,0x15,0x50,0x5e,0x0a,0x01,0xa1,0x18,0x7a,0xb7,0x00,0x52,0x8b,0x15,0xec,0x31,0x8f,0x00,
    0x8b,0x08,0x8b,0x92,0x90,0x01,0x00,0x00,0x8b,0x52,0x1c,0x52,0x50,0xff,0x51,0x7c,
    0x8b,0x35,0xec,0x31,0x8f,0x00
};
inline constexpr std::array<unsigned char,47> restore_signature{
    0x8b,0x15,0x50,0x5e,0x0a,0x01,0xa1,0x18,0x7a,0xb7,0x00,0x83,0xc4,0x04,0xc7,0x05,0xec,0x31,
    0x8f,0x00,0xe0,0x1a,0xf9,0x00,0x8b,0x08,0x52,0x8b,0x15,0x70,0x1c,0xf9,0x00,0x8b,0x52,
    0x1c,0x52,0x50,0xff,0x51,0x7c,0x8b,0x35,0xec,0x31,0x8f,0x00
};
template<class Read> bool passes_guarded(std::uint32_t base,Read read) noexcept {
    // All absolute operands in these signatures refer to the US 1.3 image.
    if(base!=0x400000u)return false;
    std::array<unsigned char,offscreen_signature.size()> a{};
    std::array<unsigned char,restore_signature.size()> b{};
    return read(base+0x4022e5,a.data(),a.size())&&a==offscreen_signature&&
        read(base+0x4025e0,b.data(),b.size())&&b==restore_signature;
}
using PassStub=std::array<unsigned char,12>;
inline PassStub pass_stub(std::uint32_t at,std::uint32_t observer,std::uint32_t continuation) noexcept {
    PassStub out{0x52,0x50,0xe8,0,0,0,0,0xe9,0,0,0,0};
    put32(out.data()+3,observer-(at+7));
    put32(out.data()+8,continuation-(at+static_cast<std::uint32_t>(out.size())));
    return out;
}
inline std::array<unsigned char,5> pass_redirect(std::uint32_t at,std::uint32_t stub) noexcept {
    std::array<unsigned char,5> out{0xe9,0,0,0,0};
    put32(out.data()+1,stub-(at+5));
    return out;
}
struct Sample {
    bool flag_known=false,mode_known=false,entry_known=false;
    unsigned flag=0,detail=0,engine_w=0,engine_h=0,depth_format=0;
    unsigned mode_index=0,mode_count=0,mode_w=0,mode_h=0,mode_color=0,mode_texture=0,windowed_texture=0;
};
template<class Read> Sample sample(std::uint32_t base,Read read) noexcept {
    Sample s{};
    if(!address_ok(base,mode_rva+4))return s;
    unsigned char flag=0;
    if(read(base+flag_rva,&flag,1)){s.flag_known=true;s.flag=flag;}
    std::uint32_t p=0;
    if(!read(base+mode_rva,&p,4)||!address_ok(p,0x45c))return s;
    std::array<std::uint32_t,15> prefix{};
    std::array<std::uint32_t,8> tail{};
    if(!read(p,prefix.data(),sizeof(prefix))||
       !read(p+0x43c,tail.data(),sizeof(tail)))return s;
    s.mode_known=true;s.engine_w=prefix[0];s.engine_h=prefix[1];
    s.depth_format=prefix[0x24/4];s.detail=(prefix[0x38/4]>>6)&3;
    s.windowed_texture=tail[4];s.mode_index=tail[5];s.mode_count=tail[6];
    const std::uint64_t entry=std::uint64_t(tail[0])+16ull*s.mode_index;
    if(tail[0]>=0x10000&&s.mode_index<s.mode_count&&s.mode_count<=65536&&address_ok(entry,16)) {
        std::array<std::uint32_t,4> m{};
        if(read(static_cast<std::uint32_t>(entry),m.data(),sizeof(m))) {
            s.entry_known=true;s.mode_w=m[0];s.mode_h=m[1];s.mode_color=m[2];s.mode_texture=m[3];
        }
    }
    return s;
}
}
