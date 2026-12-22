#pragma once
#include "movie_scale_patch.h"
#include "frame_pacing.h"
#include <cstdint>
#include <cstring>
#include <limits>

namespace native_fps_patch {
// US 1.3 native outer-loop wait: timeGetTime elapsed seconds are
// compared to the minimum frame duration. Do not change FRAME_LOCK,
// which instead overrides the engine's simulation delta.
inline constexpr size_t loop_at=0x42ee47, threshold_at=0x4a9fc0;
inline constexpr std::array<unsigned char,56> loop{
    0x8d,0x4c,0x24,0x14,0xe8,0x06,0xb2,0xbd,0xff,
    0x8b,0xce,0xe8,0xe9,0x90,0xbd,0xff,
    0x8d,0x4c,0x24,0x14,0xe8,0x56,0xd9,0xbd,0xff,
    0xd8,0x1d,0xc0,0x9f,0x8a,0x00,0xdf,0xe0,0xf6,0xc4,0x05,0x7b,0xea,
    0x8b,0x76,0x18,0x8d,0x4c,0x24,0x14,0xe8,0x3d,0xd9,0xbd,0xff,
    0xd9,0x9e,0xa4,0x02,0x00,0x00
};
inline constexpr std::array<unsigned char,4> original{0x89,0x88,0x08,0x3c};
using frame_pacing::supported;
// Keep the native wait comparison and its timer as a fallback; replace
// only its three stopwatch calls. The outer loop's final delta store is
// unchanged. All new references are image-relative (no new relocations).
inline constexpr size_t start_call=0x42ee4b,wait_call=0x42ee5b,final_call=0x42ee74;
inline constexpr size_t start_cave=0x42efe0,wait_cave=0x42f020,final_cave=0x42f060;
inline constexpr size_t native_start=0xa056,native_elapsed=0xc7b6;
inline constexpr std::array<unsigned char,31> start_bridge{
    0x51,0x6a,0,0x68,0,0,0,0,             // save ECX; native seconds=0; command
    0xe8,0,0,0,0,0x58,0xff,0x90,0,0,0,0, // call/pop; call runtime IAT
    0x83,0xc4,0x08,0xdd,0xd8,0x59,       // cdecl cleanup; discard ST0; restore ECX
    0xe9,0,0,0,0                         // tail call original timer reset
};
inline constexpr std::array<unsigned char,32> sample_bridge{
    0xe8,0,0,0,0,                         // obtain native elapsed ST0
    0x83,0xec,0x04,0xd9,0x1c,0x24,       // float argument on stack
    0x68,0,0,0,0,                        // command
    0xe8,0,0,0,0,0x58,0xff,0x90,0,0,0,0,// call/pop; call runtime IAT
    0x83,0xc4,0x08,0xc3                  // cdecl cleanup; return elapsed ST0
};
inline constexpr char movie_name[]="SpiderMan2k2FixDrawMovie";
inline constexpr char pace_name[]="SpiderMan2k2FixFramePace";
inline constexpr std::array<unsigned,7> names{0x140,0x180,0x1a0,0x1e0,0x218,0x320,0x360};
inline constexpr unsigned iat_slot=0x13c,lookup=0x260,moved_movie=0x380,pace=0x3a0;
static_assert(moved_movie+2+sizeof(movie_name)<=pace);
static_assert(pace+2+sizeof(pace_name)<=0x3c0);
static_assert(lookup+9*4<=0x2c0); // independent audio flag
inline bool matches(const std::vector<unsigned char>& b) {
    using namespace movie_scale_patch;
    if(b.size()!=movie_fix::image_size)return false;
    const auto empty=[&](size_t at,size_t n,unsigned char v) {
        return std::all_of(b.begin()+at,b.begin()+at+n,[=](unsigned char x){return x==v;});
    };
    if(!std::equal(loop.begin(),loop.end(),b.begin()+loop_at)||
       !std::equal(original.begin(),original.end(),b.begin()+threshold_at)||
       get32(b,0x1a8)!=extra_rva||get32(b,0x1ac)!=280||
       get32(b,0x2a0)!=0x2400||get32(b,0x2a4)!=0x14a9000||
       get32(b,0x2a8)!=0x3000||get32(b,0x2ac)!=old_import||
       get32(b,extra+240)!=extra_rva+0x300||get32(b,extra+252)!=extra_rva+0x1d8||
       get32(b,extra+256)!=extra_rva+0x120||
       get32(b,0x204)!=extra_rva+0x140-0x14a9734||
       get32(b,extra+iat_slot)!=0||get32(b,extra+0x31c)!=0||
       !empty(extra+lookup,9*4,0)||!empty(extra+moved_movie,0x40,0)||
       !empty(extra+0x140,2,0)||
       std::memcmp(b.data()+extra+0x142,movie_name,sizeof(movie_name))!=0||
       !empty(start_cave,start_bridge.size(),0xcc)||
       !empty(wait_cave,sample_bridge.size(),0xcc)||
       !empty(final_cave,sample_bridge.size(),0xcc))return false;
    for(unsigned i=0;i<names.size();++i)
        if(get32(b,extra+0x120+4*i)!=extra_rva+names[i]||
           get32(b,extra+0x300+4*i)!=extra_rva+names[i])return false;
    return true;
}
// Zero means the launcher must not touch any pacing bytes or imports.
inline bool apply(std::vector<unsigned char>& b,unsigned fps) {
    if(!fps)return false;
    using namespace movie_scale_patch;
    static_assert(sizeof(float)==4&&std::numeric_limits<float>::is_iec559);
    if(!supported(fps))throw std::runtime_error("Native FPS patch requires FPSLimit=60");
    if(!matches(b))throw std::runtime_error("US 1.3 precise FPS patch layout mismatch");
    // Make room for one more IAT entry without changing any existing slot
    // address. Move the first hint/name and the lookup table into checked
    // unused .idata space, preserving the independent audio flag.
    std::copy_n(b.begin()+extra+0x140,2+sizeof(movie_name),b.begin()+extra+moved_movie);
    put32(b,extra+0x120,extra_rva+moved_movie);
    put32(b,extra+iat_slot,extra_rva+pace);
    put32(b,extra+0x140,0);
    std::memcpy(b.data()+extra+pace+2,pace_name,sizeof(pace_name));
    put32(b,extra+240,extra_rva+lookup);
    for(unsigned i=0;i<8;++i)put32(b,extra+lookup+4*i,get32(b,extra+0x120+4*i));
    put32(b,0x204,extra_rva+0x144-0x14a9734);
    // Fallback uses the tested millisecond threshold if QPC fails.
    const float seconds=1.0f/static_cast<float>(fps);
    std::uint32_t bits=0;std::memcpy(&bits,&seconds,sizeof(bits));
    put32(b,threshold_at,bits);
    const auto rel=[&](size_t call,size_t target) {
        put32(b,call+1,static_cast<std::uint32_t>(target-call-5));
    };
    std::copy(start_bridge.begin(),start_bridge.end(),b.begin()+start_cave);
    put32(b,start_cave+4,fps*4);
    put32(b,start_cave+16,extra_rva+iat_slot-static_cast<std::uint32_t>(start_cave+13));
    rel(start_cave+26,native_start);
    rel(start_call,start_cave);
    for(unsigned phase=1;phase<=2;++phase) {
        const auto cave=phase==1?wait_cave:final_cave;
        std::copy(sample_bridge.begin(),sample_bridge.end(),b.begin()+cave);
        rel(cave,native_elapsed);
        put32(b,cave+12,fps*4+phase);
        put32(b,cave+24,extra_rva+iat_slot-static_cast<std::uint32_t>(cave+21));
        rel(phase==1?wait_call:final_call,cave);
    }
    return true;
}
}
