#include "vibration_observation.h"
#include <cstring>
using namespace vibration_observation;
static std::uint32_t get(const std::uint8_t* p) {
    return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|
        (std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
}
int main() {
    // Synthetic reader: only the thunk and native signature ranges exist.
    unsigned reads=0;bool corrupt=false;
    const auto read=[&](std::uint32_t a,void* out,std::size_t n) {
        ++reads;
        for(const auto& site:sites) {
            if(a==site.thunk&&n==5) {
                auto original=jump(site.thunk,site.body);
                if(corrupt&&site.kind==Kind::timed)original[0]=0xcc;
                std::memcpy(out,original.data(),n);return true;
            }
            if(a==site.body&&n==site.signature.size()) {
                std::memcpy(out,site.signature.data(),n);return true;
            }
        }
        return false;
    };
    if(guarded(0x500000,read)||reads)return 1;
    if(!guarded(0x400000,read)||reads!=2*sites.size())return 2;
    corrupt=true;if(guarded(0x400000,read)||guard_mask(0x400000,read)!=0x3e)return 3;
    constexpr std::uint32_t address=0x10000000,helper=0x12345678;
    for(const auto& site:sites) {
        const auto j=jump(site.thunk,site.body);
        if(j[0]!=0xe9||site.thunk+5+get(j.data()+1)!=site.body)return 4;
        const auto s=stub(address,helper,site);
        if(s[0]!=0x9c||s[1]!=0x60||s[13]!=0x0f||s[14]!=0xae||
           s[23]!=0x8d||s[25]!=0x24||s[29]!=0x18||
           s[30]!=0x6a||s[31]!=static_cast<unsigned>(site.kind)||
           s[32]!=0xb8||get(s.data()+33)!=helper||s[37]!=0xff||
           s[39]!=0x83||s[41]!=0x10||s[42]!=0x0f||s[43]!=0xae||
           s[48]!=0x61||s[49]!=0x9d||s[50]!=0xe9||
           address+55+get(s.data()+51)!=site.body)return 5;
    }
    if(as_float(0x3f800000)!=1.0f||as_float(0x3f000000)!=0.5f)return 6;
    return 0;
}
