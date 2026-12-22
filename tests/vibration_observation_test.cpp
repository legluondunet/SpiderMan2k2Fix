#include "vibration_observation.h"
#include "sdl3_rumble.h"
#include <limits>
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
    corrupt=true;if(guarded(0x400000,read)||guard_mask(0x400000,read)!=((1u<<sites.size())-2u))return 3;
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
    using namespace sdl3_rumble;
    if(motor(-1.f)||motor(0.f)||motor(std::numeric_limits<float>::quiet_NaN())||
       motor(std::numeric_limits<float>::infinity())||motor(0.5f)!=32768||
       motor(1.f)!=65535||motor(10.f)!=65535)return 7;
    State state;
    if(state.due(100))return 8;
    state.owner=1;state.desired=motor(0.5f);
    if(!state.due(100))return 9;
    state.mark(100);
    if(state.due(159)||!state.due(160))return 10;
    state.desired=motor(0.25f);
    if(state.due(119)||!state.due(120))return 11;
    state.mark(120);
    if(state.sent!=motor(0.25f)||state.due(179)||!state.due(180))return 12;
    state.clear();
    if(state.owner||state.desired||state.due(1000))return 13;
    std::array<std::uint32_t,10> preview{0x520540,0x3f800000,0x3e800000,0,0,1,0};
    if(!menu_preview(preview))return 14;
    for(unsigned i=0;i<7;++i) {
        auto wrong=preview;wrong[i]^=1;
        if(menu_preview(wrong))return 15;
    }
    state.preview=true;state.preview_until=250;
    if(state.expired(249)||!state.expired(250))return 16;
    state.clear();
    if(state.preview||state.expired(250))return 17;
    return 0;
}

