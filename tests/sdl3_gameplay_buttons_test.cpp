#include "sdl3_gameplay_buttons.h"
using namespace sdl3_gameplay_buttons;
int main() {
    Policy p;State s{};
    s.buttons=1;p.tick(s,1,true);
    if(p.current(184)!=0||p.delta(184)!=0)return 1;
    s.buttons=6;p.tick(s,1,true);
    if(p.current(185)!=1||p.current(186)!=1||
       p.delta(185)!=1||p.delta(186)!=1||p.current(184)!=0)return 2;
    if(p.delta(185)!=1)return 3; // repeated reads in same tick
    p.tick(s,1,true);
    if(p.current(185)!=1||p.delta(185)!=0||p.delta(186)!=0)return 4;
    s.buttons=9;p.tick(s,1,true);
    if(p.delta(185)!=-1||p.delta(186)!=-1||p.delta(184)!=1||
       p.delta(187)!=1||p.current(187)!=1)return 5;
    s.buttons=0x70;p.tick(s,1,true);
    if(p.delta(184)!=-1||p.delta(187)!=-1||p.current(188)!=0||
       p.delta(194)!=0)return 6;
    s.buttons=15;p.tick(s,1,true);
    p.tick(s,2,true);
    if(p.current(184)!=0||p.delta(184)!=0)return 7;
    s.buttons=0;p.tick(s,2,true);s.buttons=15;p.tick(s,2,true);
    for(int a=184;a<=187;++a)if(p.current(a)!=1||p.delta(a)!=1)return 8;
    p.tick(s,2,false);
    for(int a=184;a<=187;++a)if(p.current(a)!=0||p.delta(a)!=0)return 9;
    p.tick(s,2,true);
    if(p.current(184)!=0)return 10;
    s.buttons=0;p.tick(s,2,true);s.buttons=1;p.tick(s,2,true);
    if(p.delta(184)!=1)return 11;
    p.tick(s,0,true);
    if(p.current(184)!=0||p.delta(184)!=0)return 12;
    return 0;
}
