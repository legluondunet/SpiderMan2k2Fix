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
    return 0;
}
