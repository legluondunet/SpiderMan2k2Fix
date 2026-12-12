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
    p.reset();s={};p.tick(s,1,true);
    s.buttons=(1u<<9)|(1u<<7)|(1u<<10)|(1u<<8)|1u;
    s.axes[4]=.7f;s.axes[5]=.8f;p.tick(s,1,true);
    for(int a=188;a<=193;++a)if(p.current(a)!=1||p.delta(a)!=1)return 13;
    if(p.current(184)!=1||p.delta(184)!=1||p.current(194)!=0)return 14;
    s.axes[4]=s.axes[5]=.45f;p.tick(s,1,true);
    if(p.current(188)!=1||p.current(192)!=1||p.delta(188)!=0)return 15;
    s.axes[4]=.2f;s.axes[5]=.2f;p.tick(s,1,true);
    if(p.delta(188)!=-1||p.delta(192)!=-1||p.current(189)!=1)return 16;
    s={};p.tick(s,1,true);
    for(int a:{189,190,191,193})if(p.delta(a)!=-1)return 17;
    p.reset();s.axes[4]=1.f;p.tick(s,1,true);p.tick(s,1,true);
    if(p.current(188)!=0)return 18;
    s.axes[4]=0.f;p.tick(s,1,true);s.axes[4]=1.f;p.tick(s,1,true);
    if(p.current(188)!=1)return 19;
    LoadingConfirm confirm;s={};s.buttons=1;
    confirm.update(s,1,true);if(confirm.down())return 20;
    s.buttons=0;confirm.update(s,1,true);if(confirm.down())return 21;
    s.buttons=1;confirm.update(s,1,true);if(!confirm.down())return 22;
    confirm.update(s,2,true);if(confirm.down())return 23;
    s.buttons=0;confirm.update(s,2,true);
    s.buttons=1;confirm.update(s,2,true);if(!confirm.down())return 24;
    confirm.update(s,2,false);if(confirm.down())return 25;
    confirm.update(s,2,true);if(confirm.down())return 26;
    MovieConfirm movie;s={};s.buttons=1;
    movie.update(s,1,true);if(movie.take())return 27;
    s.buttons=0;movie.update(s,1,true);if(movie.take())return 28;
    s.buttons=1;movie.update(s,1,true);if(!movie.take()||movie.take())return 29;
    movie.update(s,1,true);if(movie.take())return 30;
    movie.update(s,2,true);if(movie.take())return 31;
    s.buttons=0;movie.update(s,2,true);
    s.buttons=1;movie.update(s,2,true);if(!movie.take())return 32;
    movie.update(s,2,false);movie.update(s,2,true);
    if(movie.take())return 33;
    s.buttons=0;movie.update(s,2,true);
    s.buttons=2;movie.update(s,2,true);if(movie.take())return 34;
    s.buttons=1;movie.update(s,2,true);
    s.buttons=0;movie.update(s,2,true);if(movie.take())return 35;
    // Cinematic owns South from its first recognized frame through
    // exit. A held skip cannot become a jump; other buttons stay live.
    p.reset();s={};p.tick(s,1,true);
    s.buttons=3;p.tick(s,1,true);
    if(p.current(184)!=1||p.delta(184)!=1)return 36;
    p.suppress_south();
    if(p.current(184)!=0||p.delta(184)!=0||p.current(185)!=1||p.delta(185)!=1)return 37;
    p.tick(s,1,true,true);
    if(p.current(184)!=0||p.delta(184)!=0||p.current(185)!=1)return 38;
    p.tick(s,1,true);
    if(p.current(184)!=0||p.delta(184)!=0||p.current(185)!=1)return 39;
    s.buttons=2;p.tick(s,1,true);
    if(p.delta(184)!=0)return 40;
    s.buttons=3;p.tick(s,1,true);
    if(p.current(184)!=1||p.delta(184)!=1||p.delta(185)!=0)return 41;
    // Even a release during the cinematic must not arm a future jump.
    s.buttons=0;p.tick(s,1,true,true);
    s.buttons=1;p.tick(s,1,true,true);
    if(p.current(184)!=0||p.delta(184)!=0)return 42;
    p.tick(s,1,true);
    if(p.current(184)!=0||p.delta(184)!=0)return 43;
    p.tick(s,2,true);
    if(p.current(184)!=0||p.delta(184)!=0)return 44;
    s.buttons=0;p.tick(s,2,true);s.buttons=1;p.tick(s,2,true);
    if(p.current(184)!=1||p.delta(184)!=1)return 45;
    return 0;
}
