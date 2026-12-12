#include "sdl3_menu_events.h"
#include <cstring>
using namespace sdl3_menu_events;
int main(){
    Policy p;State s{};
    s.buttons=1;if(p.update(s,1,true)!=-1)return 1;
    s={};if(p.update(s,1,true)!=-1)return 2;
    s.buttons=1;if(p.update(s,1,true)!=0||p.update(s,1,true)!=-1)return 3;
    s={};if(p.update(s,1,true)!=1)return 4;
    s.buttons=2;if(p.update(s,1,true)!=6)return 5;
    s={};if(p.update(s,1,true)!=7)return 6;
    for(unsigned i=0;i<4;++i){
        s={};s.buttons=1u<<std::array<unsigned,4>{13,14,11,12}[i];
        if(p.update(s,1,true)!=pressed_ids[i])return 7;
        s={};if(p.update(s,1,true)!=pressed_ids[i]+1)return 8;
    }
    s.axes[0]=.66f;if(p.update(s,1,true)!=22)return 9;
    s.axes[0]=.50f;if(p.update(s,1,true)!=-1)return 10;
    s.axes[0]=.39f;if(p.update(s,1,true)!=23)return 11;
    s={};p.update(s,1,true);
    s.buttons=(1u<<11)|(1u<<12);if(p.update(s,1,true)!=-1)return 12;
    s={};p.update(s,1,true);
    s.buttons=3;if(p.update(s,1,true)!=-1)return 13;
    s={};p.update(s,1,true);
    s.buttons=1;if(p.update(s,2,true)!=-1)return 14;
    if(p.update(s,2,false)!=-1||p.update(s,2,true)!=-1)return 15;
    s={};p.update(s,2,true);s.buttons=2;
    if(p.update(s,2,true)!=6)return 16;
    if(p.update(s,0,true)!=-1)return 17;
    if(std::strcmp(native_dispatch_gate(true,false,false),"ready")!=0||
       std::strcmp(native_dispatch_gate(false,false,false),"native_disabled")!=0||
       std::strcmp(native_dispatch_gate(true,true,false),"native_disabled")!=0||
       std::strcmp(native_dispatch_gate(true,false,true),"controller_disabled")!=0)return 18;
    StartPolicy start;
    s={};s.buttons=1u<<6;
    if(start.update(s,1,true)!=-1)return 19;
    s={};if(start.update(s,1,true)!=-1)return 20;
    s.buttons=1u<<6;
    if(start.update(s,1,true)!=28)return 21;
    // The pause frame arrives while the same press is still held.
    for(int i=0;i<20;++i)if(start.update(s,1,true)!=-1)return 22;
    s={};if(start.update(s,1,true)!=29)return 23;
    s.buttons=1u<<6;if(start.update(s,1,true)!=28)return 24;
    if(start.update(s,1,false)!=-1||start.update(s,1,true)!=-1)return 25;
    s={};if(start.update(s,1,true)!=-1)return 26;
    s.buttons=1u<<6;if(start.update(s,1,true)!=28)return 27;
    if(start.update(s,2,true)!=-1)return 28;
    s={};if(start.update(s,2,true)!=-1)return 29;
    s.buttons=1u<<6;if(start.update(s,2,true)!=28)return 30;
    if(start.update(s,0,true)!=-1||start.update(s,2,true)!=-1)return 31;
    if(pause_action(true,false,false)!=PauseAction::open||
       pause_action(false,true,true)!=PauseAction::resume||
       pause_action(true,false,true)!=PauseAction::none||
       pause_action(false,true,false)!=PauseAction::none||
       pause_action(false,false,false)!=PauseAction::none||
       pause_action(true,true,true)!=PauseAction::none)return 32;
    return 0;
}
