#include "shadow_receiver_observation.h"
#include <array>
using namespace shadow_receiver_observation;
int main() {
    // All objects are artificial native-layout bytes, no original resources.
    constexpr std::uint32_t base=0x10000,mesh=base+0x100,stream=base+0x200,
        mapping=base+0x300,sections=base+0x400;
    std::array<unsigned char,0x500> memory{};
    auto put=[&](std::uint32_t address,std::uint32_t value){
        std::memcpy(memory.data()+address-base,&value,4);
    };
    auto read=[&](std::uint32_t address,void* out,std::size_t size){
        if(address<base||std::uint64_t(address-base)+size>memory.size())return false;
        std::memcpy(out,memory.data()+address-base,size);return true;
    };
    put(mesh,stream);put(mesh+4,4);put(mesh+0x18,mapping);put(mesh+0xec,1);put(mesh+0xf0,sections);
    put(stream,4);put(sections,0);put(sections+4,4);
    for(unsigned i=0;i<4;++i)put(mapping+4*i,0x80000000u+i); // ignore high word
    std::array<std::uint32_t,24> skin{};
    const float s[4][3]{{0.25f,1,0.25f},{0.25f,2,0.75f},{0.75f,1,0.25f},{0.75f,2,0.75f}};
    for(unsigned i=0;i<4;++i)std::memcpy(skin.data()+6*i,s[i],12);
    const float q[12]{0,0,0,0,0,1,1,0,0,1,0,1};
    std::array<std::uint32_t,12> quad{};
    std::memcpy(quad.data(),q,sizeof(q));
    auto r=observe(mesh,skin.data(),4,quad.data(),read);
    if(!r.receiver_valid||!r.topology_known||!r.mask_valid||r.pixels!=4096||
        r.strips!=1||r.triangles!=2||r.projected_vertices!=4||r.outside_vertices)return 1;
    put(mapping+12,100);
    r=observe(mesh,skin.data(),4,quad.data(),read);
    if(!r.topology_known||r.mask_valid||r.bad_strips!=1)return 2;
    put(mapping+12,3);put(sections+4,5);
    r=observe(mesh,skin.data(),4,quad.data(),read);
    if(!r.topology_known||r.mask_valid||!r.bad_strips)return 3;
    put(sections+4,4);put(mesh+4,5);
    if(observe(mesh,skin.data(),4,quad.data(),read).topology_known)return 4;
    put(mesh+4,4);put(mesh+0x18,0xfffffffcu);
    if(observe(mesh,skin.data(),4,quad.data(),read).topology_known)return 5;
    const float displaced=2;
    std::memcpy(quad.data()+9,&displaced,4);
    if(observe(mesh,skin.data(),4,quad.data(),read).receiver_valid)return 6;
    return 0;
}
