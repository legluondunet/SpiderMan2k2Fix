#include "video_mode_observation.h"
int main() {
    using namespace video_mode_observation;
    if(storage_bits(20)!=24||storage_bits(21)!=32||storage_bits(22)!=32||
       storage_bits(23)!=16||storage_bits(24)!=16||storage_bits(25)!=16||
       storage_bits(26)!=16||storage_bits(0)!=0||storage_bits(75)!=0)return 1;
    Observer o;
    Sample s{};s.available=true;s.surface.format=22;s.surface.width=1920;s.surface.height=1080;
    s.viewport_w=1920;s.viewport_h=1080;
    if(!o.due(100,0)||!o.record(100,0,s)||o.due(1099,0))return 2;
    if(!o.due(1100,0)||o.record(1100,0,s)||o.due(1101,0))return 3;
    if(!o.due(1101,1)||!o.record(1101,1,s)||o.due(1102,1))return 4;
    s.surface.height=1200;
    if(!o.record(2101,1,s))return 5;
    s.available=false;s.query_result=0x88760868u;s.surface={};
    if(!o.record(3101,1,s)||o.record(4101,1,s))return 6;
    if(!o.due(1,1)||o.record(1,1,s))return 7;
    // Explicit F7 samples are bounded independently of ordinary HUD logs.
    for(unsigned i=2;i<=29;++i)if(!o.record(i,i,s))return 8;
    if(o.due(99999,30))return 9;
    return 0;
}
