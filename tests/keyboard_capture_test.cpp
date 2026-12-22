#ifdef NDEBUG
#undef NDEBUG
#endif
#include "keyboard_capture.h"
#include <cassert>
#include <initializer_list>
int main() {
    using namespace keyboard_capture;
    for(auto at:{112798u,114312u}) {
        assert(marker(at,0x3f800000)==Marker::begin);
        assert(marker(at,0)==Marker::none);
    }
    for(auto at:{84734u,93186u,93560u,93890u,111684u,113906u}) {
        assert(marker(at,0)==Marker::end);
        assert(marker(at,0x3f800000)==Marker::none);
    }
    assert(marker(112799,0x3f800000)==Marker::none);
    Policy p;
    p.update(1,false);p.update(1,true);assert(!p.take());
    p.set(true);
    p.update(1,true);assert(!p.take()); // held when opening capture
    p.update(1,false);p.update(1,true);assert(p.take());assert(!p.take());
    p.update(1,true);assert(!p.take()); // no repeat
    p.set(false);p.update(1,false);p.update(1,true);assert(!p.take());
    p.set(true);p.update(1,false);p.update(1,true);
    p.set(false);assert(!p.take()); // physical assignment wins
    p.set(true);p.update(1,false);p.update(1,true);
    p.update(2,true);assert(!p.take()); // owner changed
    p.update(2,false);p.update(2,true);assert(p.take());
    p.update(2,false);p.update(2,true);p.reset_input();assert(!p.take());
    p.update(2,true);assert(!p.take()); // focus loss / rearm
    p.update(2,false);p.update(2,true);assert(p.take());
}
