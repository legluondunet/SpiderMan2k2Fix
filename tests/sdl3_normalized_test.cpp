#include "sdl3_normalized.h"
#include <limits>
using namespace sdl3_normalized;
int main() {
    if(stick(0)!=0||stick(128)!=0||stick(-129)!=0||
       stick(8000)!=0||stick(-8000)!=0)return 1;
    if(stick(8001)<=0||stick(-8001)>=0||
       stick(32767)!=1||stick(-32768)!=-1)return 2;
    if(stick(std::numeric_limits<int>::max())!=1||
       stick(std::numeric_limits<int>::min())!=-1)return 3;
    if(trigger(0)!=0||trigger(-32768)!=0||trigger(4000)!=0||
       trigger(4001)<=0||trigger(32767)!=1||
       trigger(std::numeric_limits<int>::max())!=1)return 4;
    for(int v=-32768;v<32767;++v)
        if(stick(v)>stick(v+1)||stick(v)<-1||stick(v)>1)return 5;
    for(int v=0;v<32767;++v)
        if(trigger(v)>trigger(v+1)||trigger(v)<0||trigger(v)>1)return 6;
    sdl3_ownership::Samples samples;
    samples[1]={1,{32767,-32768,128,-129,32767,0}};
    auto state=selected(samples,{1,true,false});
    if(state.buttons!=1||state.axes!=std::array<float,6>{1,-1,0,0,1,0})return 7;
    for(auto owner:{sdl3_ownership::Result{1,false,false},
                    sdl3_ownership::Result{0,false,false},
                    sdl3_ownership::Result{2,true,false}}) {
        state=selected(samples,owner);
        if(state.buttons||state.axes!=std::array<float,6>{})return 8;
    }
    // A sample accepted as neutral by the existing policy must produce
    // exact zeros, including both endpoint values of the neutral bands.
    samples[1]={0,{8000,-8000,128,-129,4000,0}};
    sdl3_ownership::Policy policy;
    auto owner=policy.update(samples);
    if(!owner.ready||selected(samples,owner).axes!=std::array<float,6>{})return 9;
    samples[1]={1,{20000,-24000,32767,-32768,20000,16000}};
    owner=policy.update(samples);
    if(selected(samples,owner).buttons!=1)return 10;
    owner=policy.update(samples,false);
    if(selected(samples,owner).buttons||selected(samples,owner).axes!=std::array<float,6>{})return 11;
    return 0;
}
