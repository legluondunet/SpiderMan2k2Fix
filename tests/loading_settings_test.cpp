#include "loading_settings.h"
#include "loading_tip_timing.h"
#include <initializer_list>
int main() {
    using namespace loading_settings;
    Settings s;
    if(s.duration(true)!=5000||s.duration(false)!=2500)return 1;
    unsigned v=9;
    for(auto invalid:{L"",L"-1",L"30001",L"99999",L"100000",L"2.5",L"1x",L" 5"}) {
        if(parse(invalid,v)||v!=9)return 2;
    }
    if(!parse(L"0",s.wait_ms)||s.duration(false)!=0||s.duration(true)!=5000)return 3;
    if(!parse(L"30000",v)||v!=30000)return 4;
    if(!parse(L"2500",s.wait_ms)||!parse(L"6000",s.tips_ms))return 5;
    using loading_tip_timing::Decision;
    loading_tip_timing::ReadingSession session;
    session.begin(s.duration(false));
    for(unsigned now=0;now<=3000;now+=100)
        if(session.sample(now,true,true,false,false)!=Decision::loading)return 6;
    if(session.sample(3000,true,true,true,false)!=Decision::continue_automatic||
       session.readable_ms()!=2500)return 7;
    // A new tip after an illustration starts a separate reading budget.
    session.begin(s.duration(true));
    if(session.sample(3000,true,true,true,false)!=Decision::reading||
       session.readable_ms()!=0)return 8;
    for(unsigned now=3100;now<9000;now+=100)
        if(session.sample(now,true,true,true,false)!=Decision::reading)return 9;
    if(session.sample(9000,true,true,true,false)!=Decision::continue_automatic||
       session.readable_ms()!=6000)return 10;
    session.begin(0);
    if(session.sample(0,true,true,false,false)!=Decision::loading||
       session.sample(1,true,true,true,false)!=Decision::continue_automatic)return 11;
    return 0;
}
