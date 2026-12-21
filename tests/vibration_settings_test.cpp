#include "vibration_settings.h"
using namespace vibration_settings;
static std::uint32_t get(const std::uint8_t* p) {
    return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|
        (std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
}
int main() {
    unsigned v=9;
    if(!parse(L"0",v)||v||!parse(L"1",v)||v!=1||parse(L"2",v)||parse(L"",v)||parse(L"10",v))return 1;
    Preference p;unsigned writes=0,last=9;
    auto save=[&](unsigned value){++writes;last=value;return true;};
    if(p.assign(true,0,100,save)!=0||writes)return 2;
    p.ready=true;p.value=0;
    if(p.assign(false,1,100,save)||writes)return 3;
    if(p.assign(true,1,100,save)||writes)return 4;
    p.arm(200);
    if(p.assign(true,1,201,save)!=1||writes!=1||last!=1)return 5;
    if(p.assign(false,0,202,save)!=1||writes!=1)return 6;
    p.arm(300);
    if(p.assign(true,0,301,save)||writes!=2||last)return 7;
    p.arm(400);if(p.assign(true,1,2401,save)||writes!=2)return 8;
    p.arm(2500);p.cancel();if(p.assign(true,1,2501,save)||writes!=2)return 9;
    p.arm(2600);if(p.assign(true,1,2601,[](unsigned){return false;})||p.value)return 10;
    p.arm(2700);if(p.assign(false,1,2701,save)||writes!=2)return 11;
    constexpr std::uint32_t at=0x10000000,helper=0x12345678;
    for(const auto& s:stores) {
        const auto b=store_stub(at,helper,s);
        if(b[0]!=0x9c||b[1]!=0x60||b[23]!=0xff||
           b[25]!=(s.kind?0x1c:0x14)||b[27]!=s.kind||b[28]!=0xb8||
           get(b.data()+29)!=helper||b[37]!=(s.kind?0:8)||
           b[38]!=0x89||b[39]!=0x81||get(b.data()+40)!=0x14dc||
           b[53]!=0x61||b[54]!=0x9d||b[55]!=0xe9||std::uint32_t(at+b.size()+get(b.data()+56))!=s.address+6)return 12;
    }
    return 0;
}
