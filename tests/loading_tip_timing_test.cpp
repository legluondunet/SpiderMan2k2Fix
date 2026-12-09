#include "loading_tip_timing.h"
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
    return 0;
}
