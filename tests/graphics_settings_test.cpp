#include "graphics_settings.h"
#include <iostream>
using namespace graphics;
int main() {
    auto check=[](bool b){if(!b)throw std::runtime_error("Graphics geometry or timing assertion failed");};
    auto eq=[&](Rect r,int x,int y,int w,int h){check(r.x==x&&r.y==y&&r.w==w&&r.h==h);};
    eq(scene(1920,1080,Aspect::classic),240,0,1440,1080);
    eq(scene(1920,1080,Aspect::automatic),0,0,1920,1080);
    eq(scene(3440,1440,Aspect::classic),760,0,1920,1440);
    eq(scene(1280,960,Aspect::classic),0,0,1280,960);
    eq(scene(1080,1920,Aspect::classic),0,555,1080,810);
    eq(scene(1366,768,Aspect::classic),171,0,1024,768);
    check(parse("auto","60").fps==60);
    check(parse("4:3","30").aspect==Aspect::classic);
    check(frame_offset(60,60).count()==1000000000LL);
    check(frame_offset(3600,60).count()==60000000000LL);
    check(frame_offset(144,144).count()==1000000000LL);
    for(auto fps:{"","0","-1","241","1a"}) {
        bool rejected=false;try{parse("auto",fps);}catch(const std::runtime_error&){rejected=true;}
        check(rejected);
    }
    check(horizontal_projection_multiplier(1440,1080)==1.0);
    check(horizontal_projection_multiplier(1920,1080)==0.75);
    using namespace std::chrono;
    FrameCap cap(60);
    check(cap.ready(nanoseconds(0)));cap.start(nanoseconds(0));
    check(cap.next()==nanoseconds(16666667));
    check(!cap.ready(nanoseconds(16666666)));
    check(cap.ready(milliseconds(100)));cap.start(milliseconds(100));
    check(cap.next()==nanoseconds(116666667));
    check(!cap.ready(milliseconds(101))); // no catch-up burst after a stall
    FrameCap slow(1);slow.start(nanoseconds(0));
    check(slow.next()==seconds(1));
    std::cout<<"Graphics settings, exact aspect fitting, projection and pacing math passed\n";
}
