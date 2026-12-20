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
    put(mesh+0x18,mapping);
    const float wide[4][3]{{-0.25f,1,0.25f},{-0.25f,2,0.75f},{1.25f,1,0.25f},{1.25f,2,0.75f}};
    for(unsigned i=0;i<4;++i)std::memcpy(skin.data()+6*i,wide[i],12);
    std::array<std::uint8_t,mask_size*mask_size> mask{};
    r=observe(mesh,skin.data(),4,quad.data(),read,true,&mask);
    if(!r.mask_valid||!r.fit_valid||r.outside_vertices!=4||r.fitted_outside||
        r.border_pixels||r.pixels==0||r.fit_min.x>=-0.25||r.fit_max.x<=1.25||
        r.fit_min.y!=0||r.fit_max.y!=1)return 7;
    ShadowMask softened{};
    soften_mask(mask,softened);
    for(unsigned i=0;i<mask_size;++i)
        if(softened[i]||softened[(mask_size-1)*mask_size+i]||
            softened[i*mask_size]||softened[i*mask_size+mask_size-1])return 13;
    unsigned pixels=0;
    for(auto x:mask)if(x)++pixels;
    if(pixels!=r.pixels)return 8;
    const float far=20;
    std::memcpy(skin.data(),&far,4);
    r=observe(mesh,skin.data(),4,quad.data(),read,true,&mask);
    if(r.fit_valid||r.mask_valid||!r.receiver_valid)return 9;
    for(auto x:mask)if(x)return 10;
    const float displaced=2;
    std::memcpy(quad.data()+9,&displaced,4);
    if(observe(mesh,skin.data(),4,quad.data(),read).receiver_valid)return 6;
    // Same topology, vertical receiver. A global downward direction is
    // parallel to the wall; its own normal must produce a valid silhouette.
    const float wall_skin[4][3]{{0.25f,0.25f,-0.5f},{0.25f,0.75f,-1},
        {0.75f,0.25f,-0.5f},{0.75f,0.75f,-1}};
    const float wall_quad[12]{0,0,0,0,1,0,1,0,0,1,1,0};
    for(unsigned i=0;i<4;++i)std::memcpy(skin.data()+6*i,wall_skin[i],12);
    std::memcpy(quad.data(),wall_quad,sizeof(wall_quad));
    if(observe(mesh,skin.data(),4,quad.data(),read).receiver_valid)return 11;
    r=observe(mesh,skin.data(),4,quad.data(),read,true,&mask,{0,0,1});
    if(!r.receiver_valid||!r.mask_valid||!r.fit_valid||r.pixels!=4096||r.border_pixels)return 12;
    // A wide, flat silhouette must retain a solid center and feather symmetrically.
    mask.fill(0);
    for(unsigned y=32;y<96;++y)for(unsigned x=32;x<96;++x)mask[y*mask_size+x]=255;
    soften_mask(mask,softened);
    const auto at=[&](unsigned x,unsigned y=64){return softened[y*mask_size+x];};
    if(at(27)!=0||at(28)==0||at(31)>=at(32)||at(32)>=at(35)||at(36)!=255||
        at(64)!=255||at(96)!=at(31)||at(99)!=at(28)||at(100)!=0||
        at(64,28)!=at(28)||at(64,32)!=at(32))return 14;
    if(coverage_alpha(255)!=96||coverage_alpha(128)!=48||coverage_alpha(0)!=0||
        coverage_alpha(255,48)!=48||coverage_alpha(255,255)!=96)return 15;
    mask.fill(0);soften_mask(mask,softened);
    for(auto x:softened)if(x)return 16;
    double lo=-1,hi=2.5;
    pad_fit_axis(-0.96,2.46,lo,hi);
    if((-0.96-lo)/(hi-lo)<double(soft_radius+2)/mask_size||
        (hi-2.46)/(hi-lo)<double(soft_radius+2)/mask_size)return 17;
    return 0;
}
