#include "graphics_plan.h"
#include <iostream>
using namespace graphics;
int main() {
    auto check=[](bool b){if(!b)throw std::runtime_error("Presentation plan test failed");};
    auto p=make_plan(1920,1080,{Aspect::automatic,60});
    check(p.size==sizeof(PlanV1)&&p.width==1920&&p.height==1080);
    check(p.scene_x==0&&p.scene_w==1920&&p.hud_x==240&&p.hud_w==1440);
    check(p.interval_ns==16666667&&p.projection_x_multiplier==0.75);
    p=make_plan(3440,1440,{Aspect::classic,0});
    check(p.scene_x==760&&p.scene_y==0&&p.scene_w==1920&&p.scene_h==1440);
    check(p.hud_x==760&&p.hud_w==1920&&p.fps==0&&p.interval_ns==0&&p.projection_x_multiplier==1);
    bool rejected=false;try{make_plan(0,1080,{Aspect::automatic,60});}catch(const std::runtime_error&){rejected=true;}
    check(rejected);
    rejected=false;try{make_plan(1920,1080,{Aspect::automatic,120});}catch(const std::runtime_error&){rejected=true;}
    check(rejected);
    std::cout<<"Shared versioned presentation plan passed\n";
}
