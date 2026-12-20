#include "shadow_actor_trial.h"
#include "shadow_actor_skin.h"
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
    using namespace shadow_actor_skin;
    Matrix I{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    Matrix bind=I,pose=I;
    bind[12]=2;pose[0]=0;pose[1]=1;pose[4]=-1;pose[5]=0;pose[12]=10;
    auto combined=multiply(bind,pose);
    Vertex v{{1,0,0},{0,1,0},{0,-1,-1,-1},{1,0,0,0}};
    std::array<float,3> result{};
    if(!position(v,&combined,1,result)||result!=std::array<float,3>{10,3,0})return 11;
    std::array<Matrix,2> m{combined,I};
    v.bones[1]=1;v.weights={0.25f,0.75f,0,0};
    if(!position(v,m.data(),2,result)||result!=std::array<float,3>{3.25f,0.75f,0})return 12;
    v.bones[1]=2;if(position(v,m.data(),2,result))return 13;
    v.bones[1]=1;v.weights[1]=0.5f;if(position(v,m.data(),2,result))return 14;
    v.weights={1,0,0,0};
    std::array<std::uint32_t,0xec/4> header{};
    header[1]=1;header[2]=0x20000;header[0xe4/4]=1;header[0xe8/4]=0x30000;
    auto read=[&](std::uint32_t a,void* out,std::size_t n) {
        const void* src=nullptr;std::size_t size=0;
        switch(a) {
            case 0x10000:src=header.data();size=sizeof(header);break;
            case 0x20000:src=&v;size=sizeof(v);break;
            case 0x30000:src=bind.data();size=sizeof(bind);break;
            case 0x40000:src=pose.data();size=sizeof(pose);break;
        }
        if(!src||size!=n)return false;
        std::memcpy(out,src,n);return true;
    };
    unsigned budget=1,count=0;std::vector<std::uint32_t> skin;
    if(expand(0x10000,0x40000,read,budget,skin,count)!=Result::ok||
       count!=1||skin.size()!=6||budget!=0)return 15;
    std::memcpy(result.data(),skin.data(),sizeof(result));
    if(result!=std::array<float,3>{10,3,0})return 16;
    if(expand(0x10000,0x40000,read,budget,skin,count)!=Result::budget||count||!skin.empty())return 17;
    budget=1;
    if(expand(0x10000,0x50000,read,budget,skin,count)!=Result::read_failed)return 18;
    header[1]=max_vertices+1;
    if(expand(0x10000,0x40000,read,budget,skin,count)!=Result::unsupported)return 19;
    return 0;
}
