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
    if(p.update(s).owner!=1)return 14;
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
    return 0;
}
