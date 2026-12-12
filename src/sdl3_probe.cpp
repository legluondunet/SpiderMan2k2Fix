// Standalone SDL3 diagnostic. No native game inputs, global keyboard hooks,
// synthetic events or engine actions. SDL3 is initialized and shut down on
// this thread, never in DllMain. The loaded file is the verified staged copy.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "sdl3_probe.h"
#include "sdl3_ownership.h"
#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <stdexcept>
#include "sdl3_api.h"
namespace {
using namespace sdl3_api;
int bucket(int v) {return std::abs(v)<4096?0:v/4096;}
}
int run_sdl3_probe(const std::filesystem::path& dll,bool smoke) {
    Api api;
    std::cout<<"sdl3_probe_schema=1 scope=standalone game_process_started=0 engine_input_writes=0\n";
    const bool background=api.start(dll);
    std::cout<<"sdl3_version=3.4.18 init=ok background_probe_hint="<<background<<"\n";
    const auto start=GetTickCount64();
    ULONGLONG next_scan=0;
    sdl3_ownership::Policy owner_policy;
    sdl3_ownership::Result previous_owner{};
    unsigned owner_changes=0,owner_reports=0;
    unsigned scans=0,errors=0,added=0,removed=0,changes=0,reports=0;
    std::size_t last_raw=static_cast<std::size_t>(-1),last_mapped=last_raw;
    if(!smoke)std::cout<<"Connect a controller, test buttons and sticks, disconnect and reconnect. 45 second test.\n"<<std::flush;
    do {
        api.pump();api.update();api.flush(0,0xffff);
        const auto elapsed=GetTickCount64()-start;
        if(elapsed>=next_scan) {
            next_scan=elapsed+250;++scans;
            bool raw_ok=false,mapped_ok=false;
            const auto raw=api.enumerate(api.joysticks,raw_ok);
            const auto mapped=api.enumerate(api.gamepads,mapped_ok);
            if(!raw_ok||!mapped_ok)++errors;
            if(raw_ok&&mapped_ok&&(raw.size()!=last_raw||mapped.size()!=last_mapped)) {
                last_raw=raw.size();last_mapped=mapped.size();
                std::cout<<"scan_ms="<<elapsed<<" joysticks="<<raw.size()<<" mapped_gamepads="<<mapped.size()<<"\n";
            }
            if(mapped_ok) {
                for(auto it=api.pads.begin();it!=api.pads.end();) {
                    if(!mapped.count(it->first)||!api.connected(it->second.handle)) {
                        std::cout<<"gamepad_removed id="<<it->first<<" ms="<<elapsed<<"\n";
                        api.close(it->second.handle);it=api.pads.erase(it);++removed;
                    }else ++it;
                }
                for(auto id:mapped) {
                    if(api.pads.count(id)||api.pads.size()>=16)continue;
                    auto inserted=api.pads.emplace(id,Pad{});
                    auto& pad=inserted.first->second;
                    pad.handle=api.open(id);
                    if(!pad.handle){api.pads.erase(inserted.first);++errors;continue;}
                    ++added;
                    std::cout<<"gamepad_added id="<<id<<" vid="<<std::hex<<api.vendor(id)
                        <<" pid="<<api.product(id)<<std::dec<<" name="<<safe_name(api.name(id))<<" ms="<<elapsed<<"\n";
                }
            }
        }
        sdl3_ownership::Samples samples;
        for(auto& entry:api.pads) {
            auto& pad=entry.second;
            if(!api.connected(pad.handle))continue;
            std::uint32_t buttons=0;std::array<int,axis_count> axes{};
            for(unsigned i=0;i<button_count;++i)if(api.button(pad.handle,int(i)))buttons|=std::uint32_t(1)<<i;
            for(unsigned i=0;i<axis_count;++i)axes[i]=api.axis(pad.handle,int(i));
            bool changed=!pad.sampled||buttons!=pad.buttons;
            for(unsigned i=0;i<axis_count;++i)changed=changed||bucket(axes[i])!=bucket(pad.axes[i]);
            if(changed) {
                ++changes;
                if(reports<400) {
                    ++reports;
                    std::cout<<"gamepad_sample id="<<entry.first<<" ms="<<elapsed<<" buttons=0x"<<std::hex<<buttons<<std::dec
                        <<" lx="<<axes[0]<<" ly="<<axes[1]<<" rx="<<axes[2]<<" ry="<<axes[3]
                        <<" lt="<<axes[4]<<" rt="<<axes[5]<<"\n";
                }
            }
            pad.sampled=true;pad.buttons=buttons;pad.axes=axes;
            samples.emplace(entry.first,sdl3_ownership::Sample{buttons,axes});
        }
        const auto selection=owner_policy.update(samples);
        if(selection.owner!=previous_owner.owner)++owner_changes;
        if(selection.owner!=previous_owner.owner||selection.ready!=previous_owner.ready||
           selection.ambiguous!=previous_owner.ambiguous) {
            if(owner_reports<200) {
                ++owner_reports;
                std::cout<<"gamepad_owner ms="<<elapsed<<" id="<<selection.owner
                    <<" neutral_armed="<<selection.ready<<" ambiguous="<<selection.ambiguous
                    <<" effective_buttons=0x"<<std::hex<<sdl3_ownership::selected_sample(samples,selection).buttons
                    <<std::dec<<"\n";
            }
        }
        previous_owner=selection;
        if(smoke)break;
        std::cout<<std::flush;
        Sleep(20);
    }while(GetTickCount64()-start<45000);
    std::cout<<"sdl3_probe_result=complete scans="<<scans<<" errors="<<errors
        <<" opened="<<added<<" disconnected="<<removed<<" sample_changes="<<changes<<" sample_reports="<<reports
        <<" owner_changes="<<owner_changes<<" final_owner="<<previous_owner.owner<<"\n";
    return errors?1:0;
}
