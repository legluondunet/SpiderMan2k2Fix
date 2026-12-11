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
namespace {
using Id=std::uint32_t;
constexpr std::uint32_t gamepad_init=0x2000;
constexpr unsigned button_count=26,axis_count=6;
struct Pad {
    void* handle=nullptr;
    std::uint32_t buttons=0;
    std::array<int,axis_count> axes{};
    bool sampled=false;
};
struct Api {
    HMODULE module=nullptr;
    bool initialized=false;
    std::map<Id,Pad> pads;
    bool (__cdecl *init)(std::uint32_t)=nullptr;
    void (__cdecl *quit)(std::uint32_t)=nullptr;
    void (__cdecl *main_ready)()=nullptr;
    int (__cdecl *version)()=nullptr;
    bool (__cdecl *hint)(const char*,const char*)=nullptr;
    const char* (__cdecl *error)()=nullptr;
    void (__cdecl *pump)()=nullptr;
    void (__cdecl *update)()=nullptr;
    void (__cdecl *flush)(std::uint32_t,std::uint32_t)=nullptr;
    void (__cdecl *events)(bool)=nullptr;
    Id* (__cdecl *gamepads)(int*)=nullptr;
    Id* (__cdecl *joysticks)(int*)=nullptr;
    void (__cdecl *free_ids)(void*)=nullptr;
    void* (__cdecl *open)(Id)=nullptr;
    void (__cdecl *close)(void*)=nullptr;
    bool (__cdecl *connected)(void*)=nullptr;
    bool (__cdecl *button)(void*,int)=nullptr;
    std::int16_t (__cdecl *axis)(void*,int)=nullptr;
    const char* (__cdecl *name)(Id)=nullptr;
    std::uint16_t (__cdecl *vendor)(Id)=nullptr;
    std::uint16_t (__cdecl *product)(Id)=nullptr;
    Api()=default;
    Api(const Api&)=delete;
    ~Api() {
        for(auto& entry:pads)if(entry.second.handle&&close)close(entry.second.handle);
        if(initialized&&quit)quit(gamepad_init);
        if(module)FreeLibrary(module);
    }
    template<class T> void load(T& fn,const char* symbol) {
        fn=reinterpret_cast<T>(GetProcAddress(module,symbol));
        if(!fn)throw std::runtime_error(std::string("SDL3 missing export: ")+symbol);
    }
    void start(const std::filesystem::path& dll) {
        module=LoadLibraryExW(dll.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!module)throw std::runtime_error("Cannot load bundled SDL3.dll: "+std::to_string(GetLastError()));
        load(init,"SDL_InitSubSystem");load(quit,"SDL_QuitSubSystem");
        load(main_ready,"SDL_SetMainReady");load(version,"SDL_GetVersion");
        load(hint,"SDL_SetHint");load(error,"SDL_GetError");
        load(pump,"SDL_PumpEvents");load(update,"SDL_UpdateGamepads");
        load(flush,"SDL_FlushEvents");load(events,"SDL_SetGamepadEventsEnabled");
        load(gamepads,"SDL_GetGamepads");load(joysticks,"SDL_GetJoysticks");
        load(free_ids,"SDL_free");load(open,"SDL_OpenGamepad");load(close,"SDL_CloseGamepad");
        load(connected,"SDL_GamepadConnected");load(button,"SDL_GetGamepadButton");
        load(axis,"SDL_GetGamepadAxis");load(name,"SDL_GetGamepadNameForID");
        load(vendor,"SDL_GetGamepadVendorForID");load(product,"SDL_GetGamepadProductForID");
        if(version()!=3004018)throw std::runtime_error("Unexpected SDL3 runtime version");
        main_ready();
        // This is a console-only test, not the eventual game focus policy.
        const bool background=hint("SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS","1");
        if(!init(gamepad_init))throw std::runtime_error(std::string("SDL3 init failed: ")+error());
        initialized=true;
        events(false);
        std::cout<<"sdl3_version=3.4.18 init=ok background_probe_hint="<<background<<"\n";
    }
    std::set<Id> enumerate(Id* (__cdecl *fn)(int*),bool& ok) {
        int count=0;
        Id* list=fn(&count);
        struct Guard {Id* p;void (__cdecl *f)(void*);~Guard(){if(p)f(p);}} guard{list,free_ids};
        ok=list&&count>=0&&count<=1024;
        if(!ok)return {};
        std::set<Id> ids;
        for(int i=0;i<count;++i)if(list[i])ids.insert(list[i]);
        return ids;
    }
};
std::string safe_name(const char* name) {
    std::string result;
    if(name)for(;*name&&result.size()<120;++name) {
        const auto ch=static_cast<unsigned char>(*name);
        result+=ch<32||ch==127?'?':*name;
    }
    return result;
}
int bucket(int v) {return std::abs(v)<4096?0:v/4096;}
}
int run_sdl3_probe(const std::filesystem::path& dll,bool smoke) {
    Api api;
    std::cout<<"sdl3_probe_schema=1 scope=standalone game_process_started=0 engine_input_writes=0\n";
    api.start(dll);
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
