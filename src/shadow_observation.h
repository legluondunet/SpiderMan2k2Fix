#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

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
