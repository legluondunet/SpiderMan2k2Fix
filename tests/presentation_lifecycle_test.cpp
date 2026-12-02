#include "presentation_lifecycle.h"
#include <iostream>
using namespace graphics;
int main() {
    auto check=[](bool b){if(!b)throw std::runtime_error("Presentation policy test failed");};
    check(cooperative_action(0,true)==DeviceAction::render);
    check(cooperative_action(0,false)==DeviceAction::wait);
    check(cooperative_action(device_lost,true)==DeviceAction::wait);
    check(cooperative_action(device_not_reset,false)==DeviceAction::wait);
    check(cooperative_action(device_not_reset,true)==DeviceAction::reset);
    check(cooperative_action(0x8876086c,true)==DeviceAction::fail);
    check(recoverable(device_lost)&&recoverable(device_not_reset)&&!recoverable(0x8876086c));
    using namespace std::chrono;
    FrameStats s;
    s.present(milliseconds(10));s.present(milliseconds(30));s.present(milliseconds(50));
    check(s.frames==3&&s.intervals==2&&s.average_fps()==50);
    s.discontinuity();s.discontinuity();
    s.present(milliseconds(1000));s.present(milliseconds(1030));
    check(s.frames==5&&s.intervals==3&&s.gaps==1);
    check(s.shortest==milliseconds(20)&&s.longest==milliseconds(30)&&s.total==milliseconds(70));
    check(s.average_fps()>42&&s.average_fps()<43);
    std::cout<<"Device recovery policy and discontinuity-aware presentation statistics passed\n";
}
