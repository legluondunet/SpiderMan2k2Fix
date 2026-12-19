#include "shadow_actor_trial.h"
#include <cstring>
using namespace shadow_actor_trial;
int main() {
    FrameIndex f;
    if(f.submit({1,10,20})!=0||f.submit({2,10,21})!=1||f.root(1)!=0||
        f.skin(10,20)!=0||f.skin(10,21)!=1||f.skin(10,22)!=missing)return 1;
    f[0].receivers=1;f[0].skins=1;
    if(!f[0].paired()||f[1].paired())return 2;
    f.submit({3,10,20});
    if(f.skin(10,20)!=missing||f.skin(10,21)!=1)return 3;
    f.submit({2,11,30});
    if(f.root(2)!=missing||f.skin(10,21)!=missing||f.skin(11,30)!=missing)return 4;
    f.reset();
    if(f.size()||f.skin(10,20)!=missing||f.submit({1,0,20})!=missing)return 5;
    for(unsigned i=0;i<max_candidates;++i)
        if(f.submit({100+i,1000+i,2000+i})!=i)return 6;
    if(f.submit({10000,10001,10002})!=missing||!f.overflow()||f.root(100)!=missing)return 7;
    f.reset();
    if(f.overflow()||f.submit({1,10,20})!=0)return 8;
    for(bool submit:{false,true}) {
        const auto s=observer_stub(0x70000000,0x71000000,0x70000100,submit);
        auto u32=[&](unsigned i){std::uint32_t n=0;std::memcpy(&n,s.data()+i,4);return n;};
        if(s[22]!=(submit?24:0)||s[25]!=(submit?0:4)||s[28]!=(submit?4:8)||
            u32(30)!=0x71000000||s[46]!=0x9d||s[47]!=0xe9||
            std::uint32_t(0x70000000+s.size()+u32(48))!=0x70000100)return 9;
    }
    const auto all=shadow_draw_trial::material_stub(0x70000000,0x90b480,0x71000000,0x4015cd,true);
    for(unsigned i=1;i<9;++i)if(all[i]!=0x90)return 10;
    return 0;
}
