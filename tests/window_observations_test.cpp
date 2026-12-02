#include "window_observations.h"
#include <iostream>
#include <stdexcept>
using namespace graphics;
int main() {
    auto check=[](bool b){if(!b)throw std::runtime_error("Window observation policy test failed");};
    WindowGeometry full{0,0,1920,1080,1920,1080,0x80000000u};
    check(covers_monitor(full,0,0,1920,1080));
    WindowGeometry negative{-1920,0,0,1080,1920,1080,0x80000000u};
    check(covers_monitor(negative,-1920,0,0,1080));
    auto caption=full;caption.style|=0x00c00000u;
    check(!covers_monitor(caption,0,0,1920,1080));
    auto mismatch=full;mismatch.client_w=640;
    check(!covers_monitor(mismatch,0,0,1920,1080));
    WindowObservations obs;
    obs.sample(full,true);obs.sample(full,false);obs.sample(full,true);
    obs.sample(mismatch,true);obs.missing();obs.sample(full,false);
    check(obs.samples==5&&obs.absent==1&&obs.changes==1);
    check(obs.focus_losses==1&&obs.focus_returns==1);
    std::cout<<"Window geometry and observed focus transition tests passed\n";
}
