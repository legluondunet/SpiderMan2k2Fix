#include "shadow_draw_trial.h"
#include <cstring>
using namespace shadow_draw_trial;
int main() {
    Stream stream{};
    const float xyz[4][3]{{0,0,0},{0,0,1},{1,0,0},{1,0,1}};
    for(unsigned i=0;i<4;++i) {
        std::memcpy(stream.data()+6*i,xyz[i],12);
        for(unsigned j=3;j<6;++j)stream[6*i+j]=0x12345678u+i+j;
    }
    const auto old=capture(stream);
    auto adjusted=stream;
    if(!reshape(adjusted,old,{-0.25,0},{1.25,1}))return 1;
    const auto a=position(adjusted.data()),d=position(adjusted.data()+18);
    if(a.x!=-0.25||a.y||a.z||d.x!=1.25||d.y||d.z!=1)return 2;
    for(unsigned i=0;i<4;++i)for(unsigned j=3;j<6;++j)
        if(adjusted[6*i+j]!=stream[6*i+j])return 3;
    auto stale=stream;
    for(unsigned i=0;i<4;++i) {
        const float x=xyz[i][0]+2;
        std::memcpy(stale.data()+6*i,&x,4);
    }
    const auto before=stale;
    if(reshape(stale,old,{0,0},{1,1})||stale!=before)return 4;
    if(reshape(stream,old,{-3,0},{2,1}))return 5;
    const auto stub=material_stub(0x70000000,0x90b480,0x71000000,0x4015cd);
    auto read32=[&](unsigned i){std::uint32_t x=0;std::memcpy(&x,stub.data()+i,4);return x;};
    if(stub[0]!=0x9c||stub[7]!=0x75||9+stub[8]!=61||stub[61]!=0x9d||
        stub[62]!=0xe9||read32(3)!=0x90b480||read32(38)!=0x71000000||
        std::uint32_t(0x70000000+stub.size()+read32(63))!=0x4015cd)return 6;
    if(stub[30]!=0x28||stub[33]!=0x58||stub[36]!=0x00)return 7;
    return 0;
}
