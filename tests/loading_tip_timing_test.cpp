#include "loading_tip_timing.h"
#include <initializer_list>
int main() {
    loading_tip_timing::Tracker track;
    if(track.sample(100,true,false).ended||track.sample(200,true,true).ended||
       track.sample(210,true,true).ended||track.sample(300,true,false).ended||
       track.sample(440,true,true).ended||track.sample(690,true,false).ended)return 1;
    auto run=track.sample(691,true,false);
    if(!run.ended||run.first!=200||run.last!=440)return 2;
    if(track.sample(700,true,true).ended||track.sample(710,true,true).ended)return 3;
    run=track.sample(715,false,true);
    if(!run.ended||run.first!=700||run.last!=710||track.sample(900,false,true).ended)return 4;
    if(track.sample(1000,true,true).ended)return 5;
    run=track.sample(1500,true,true);
    if(!run.ended||run.first!=1000||run.last!=1000)return 6;
    run=track.sample(1400,true,false);
    if(!run.ended||run.first!=1500||run.last!=1500)return 7;
    using loading_tip_timing::Decision;
    loading_tip_timing::ReadingGate gate;
    // No action, even a fresh confirm or elapsed deadline, may advance a load.
    if(gate.sample(false,9000,true,false)!=Decision::loading||
       gate.sample(false,9000,true,true)!=Decision::loading)return 8;
    // Reproduce the measured 781ms tip: holding a key across completion
    // must not skip the reading period, but a new focused press may.
    if(gate.sample(true,781,true,true)!=Decision::reading||
       gate.sample(true,800,true,false)!=Decision::reading||
       gate.sample(true,810,true,true)!=Decision::continue_confirmed||
       gate.sample(true,820,true,true)!=Decision::reading)return 9;
    gate.reset();
    if(gate.sample(true,4999,true,false)!=Decision::reading||
       gate.sample(true,5000,true,false)!=Decision::continue_automatic)return 10;
    // Already readable for long enough during load: no extra wait.
    gate.reset();
    if(gate.sample(false,7000,true,false)!=Decision::loading||
       gate.sample(true,7000,true,false)!=Decision::continue_automatic)return 11;
    // Future configuration value: zero disables only the extra reading wait.
    if(gate.sample(false,0,true,true,0)!=Decision::loading||
       gate.sample(true,0,true,true,0)!=Decision::continue_automatic||
       gate.sample(true,1499,true,false,1500)!=Decision::reading||
       gate.sample(true,1500,true,false,1500)!=Decision::continue_automatic)return 12;
    gate.reset();
    if(gate.sample(true,100,true,false)!=Decision::reading||
       gate.sample(true,100,false,true)!=Decision::reading||
       gate.sample(true,100,true,true)!=Decision::reading||
       gate.sample(true,100,true,false)!=Decision::reading||
       gate.sample(true,100,true,true)!=Decision::continue_confirmed)return 13;
    // A canceled/new load disarms the previous transition's confirm.
    gate.reset();
    if(gate.sample(true,100,true,false)!=Decision::reading||
       gate.sample(false,100,true,false)!=Decision::loading||
       gate.sample(true,100,true,true)!=Decision::reading)return 14;
    using loading_tip_timing::ReadingSession;
    ReadingSession session;
    if(session.sample(0,true,true,true,true)!=Decision::loading)return 15;
    session.begin();
    // A native load may spend most of its time without displaying tips.
    if(session.sample(0,false,true,false,false)!=Decision::loading||
       session.sample(5000,false,true,false,false)!=Decision::loading||
       session.readable_ms()!=0)return 16;
    // Reproduce a 703 ms observed visible interval with regular frames.
    for(std::uint64_t ms:{5000ull,5100ull,5200ull,5300ull,5400ull,5500ull,5600ull,5703ull})
        if(session.sample(ms,true,true,false,false)!=Decision::loading)return 17;
    if(session.readable_ms()!=703||
       session.sample(5703,true,true,true,false)!=Decision::reading)return 18;
    // Focus loss, hidden tip, and a long observation gap earn no time.
    session.sample(5800,true,false,true,false);
    session.sample(9000,true,false,true,true);
    session.sample(9100,true,true,true,true);
    session.sample(9200,false,true,true,false);
    session.sample(9300,true,true,true,true);
    session.sample(9800,true,true,true,true);
    if(session.readable_ms()!=703||session.finished())return 19;
    // Need fresh release/press while the tip is visible and load complete.
    if(session.sample(9810,true,true,true,false)!=Decision::reading||
       session.sample(9820,true,true,true,true)!=Decision::continue_confirmed||
       !session.finished()||
       session.sample(9830,true,true,true,false)!=Decision::continue_confirmed)return 20;
    session.cancel();
    if(session.finished()||session.readable_ms()!=0||
       session.sample(9900,true,true,true,true)!=Decision::loading)return 21;
    session.begin(5000);
    for(std::uint64_t ms=0;ms<=7000;ms+=100)
        if(session.sample(ms,true,true,false,true)!=Decision::loading)return 22;
    if(session.readable_ms()!=5000||
       session.sample(7000,true,true,true,true)!=Decision::continue_automatic)return 23;
    session.begin(1500);
    session.sample(100,true,true,true,false);
    for(std::uint64_t ms=200;ms<1600;ms+=100)
        if(session.sample(ms,true,true,true,false)!=Decision::reading)return 24;
    if(session.sample(1600,true,true,true,false)!=Decision::continue_automatic||
       session.readable_ms()!=1500)return 25;
    session.begin(0);
    if(session.sample(0,false,false,false,true)!=Decision::loading||
       session.sample(1,false,false,true,true)!=Decision::continue_automatic)return 26;
    session.begin(5000);
    session.sample(1000,true,true,true,false);
    session.sample(1100,true,true,true,false);
    if(session.sample(900,true,true,true,true)!=Decision::reading||
       session.readable_ms()!=100)return 27;
    session.cancel();
    session.begin();
    if(session.sample(1,true,true,true,true)!=Decision::reading||
       session.readable_ms()!=0)return 28;
    return 0;
}
