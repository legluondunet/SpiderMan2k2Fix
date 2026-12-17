#include "sdl3_ownership.h"
using namespace sdl3_ownership;
int main() {
    Policy p;
    Samples s;
    if(p.update(s).owner)return 1;
    s[1].buttons=1;
    auto r=p.update(s);
    if(r.owner!=1||r.ready)return 2; // initially held, no action
    s[1]={};
    if(!p.update(s).ready)return 3;
    s[2]={};
    if(p.update(s).owner!=1)return 4;
    s[2].axes[0]=128;
    if(p.update(s).owner!=1)return 5;
    s[2].buttons=1u<<6; // Start
    if(p.update(s).owner!=1)return 6;
    s[2].buttons=1u<<5; // Guide
    if(p.update(s).owner!=1)return 7;
    s[2]={};p.update(s);
    s[2].axes[0]=11999;
    if(p.update(s).owner!=1)return 8;
    s[2].axes[0]=12000;
    if(p.update(s).owner!=2)return 9;
    s[1].buttons=1;
    if(p.update(s).owner!=1)return 10;
    s[2].axes[0]=13000;
    if(p.update(s).owner!=1)return 11; // held stick cannot steal back
    s[2].axes[0]=9000;p.update(s);
    s[2].axes[0]=12000;
    if(p.update(s).owner!=1)return 12; // hysteresis
    s[2].axes[0]=7999;p.update(s);
    s[2].axes[0]=12000;
    if(p.update(s).owner!=2)return 13;
    s.erase(2);
    r=p.update(s);
    if(r.owner!=1||r.ready||selected_sample(s,r).buttons)return 14;
    if(p.update(s,false).owner)return 15;
    r=p.update(s);
    if(r.owner!=1||r.ready)return 16; // focus regain, held button blocked
    s[1]={};
    if(!p.update(s).ready)return 17;
    s.clear();p.update(s);
    s[3].buttons=1;
    r=p.update(s);
    if(r.owner!=3||r.ready)return 18; // new instance must release
    s.clear();p.update(s);
    s[3]={};s[4]={};
    if(p.update(s).owner)return 19;
    s[3].buttons=1;s[4].buttons=2;
    r=p.update(s);
    if(r.owner||!r.ambiguous)return 20;
    s[3]={};s[4]={};p.update(s);
    s[4].axes[5]=12000;
    if(p.update(s).owner!=4)return 21;
    // An inactive pad can still have a held command when the current
    // owner disconnects. Neither held buttons nor axes may leak through.
    Policy fallback;Samples f;
    f[10]={};fallback.update(f);
    f[20]={};fallback.update(f);
    f[20].buttons=1;fallback.update(f);
    f[10].buttons=2;fallback.update(f);
    f[20].axes[0]=20000;
    if(fallback.update(f).owner!=20)return 22;
    f.erase(20);
    r=fallback.update(f);
    if(r.owner!=10||r.ready||selected_sample(f,r).buttons)return 23;
    f[10].axes[0]=20000;f[10].buttons=0;
    r=fallback.update(f);
    if(r.ready||selected_sample(f,r).axes[0])return 24;
    f[10]={};r=fallback.update(f);
    if(!r.ready)return 25;
    f[10].buttons=1;r=fallback.update(f);
    if(selected_sample(f,r).buttons!=1)return 26;
    // Focus loss and a stale selection both expose a neutral snapshot.
    if(selected_sample(f,fallback.update(f,false)).buttons)return 27;
    f.clear();if(selected_sample(f,r).buttons)return 28;
    // A surviving pair must not inherit stale claims from a third pad.
    Policy multi;Samples g;
    g[1]={};multi.update(g);
    g[2]={};g[3]={};multi.update(g);
    g[2].buttons=1;multi.update(g);
    g[3].buttons=2;multi.update(g);
    g[1].buttons=4;
    if(multi.update(g).owner!=1)return 29;
    g.erase(1);
    r=multi.update(g);
    if(r.owner||r.ready)return 30;
    g[2]={};multi.update(g);
    g[2].buttons=1;
    if(multi.update(g).owner!=2)return 31;
    // Prompt ownership does not follow an idle connected pad, and
    // switching to keyboard does not change the actual gameplay owner.
    PromptSource prompts;Result ready{1,true,false};Sample input{};
    prompts.update(ready,input);
    if(prompts.owner())return 32;
    input.buttons=1;prompts.update(ready,input);
    if(prompts.owner()!=1)return 33;
    prompts.keyboard();prompts.update(ready,input);
    if(prompts.owner())return 34; // held button does not reclaim
    input={};prompts.update(ready,input);
    input.buttons=1u<<6;prompts.update(ready,input);
    if(prompts.owner()!=1)return 35; // actual Start switches prompts
    input={};prompts.update(ready,input);
    input.axes[0]=20000;prompts.update({2,true,true},input);
    if(prompts.owner())return 36; // ambiguous claim not accepted
    prompts.update({2,true,false},{});
    prompts.update({2,true,false},input);
    if(prompts.owner()!=2)return 37;
    prompts.update({2,false,false},{});
    if(prompts.owner())return 38;
    prompts.update({2,true,false},{});
    if(prompts.owner())return 39;
    return 0;
}
