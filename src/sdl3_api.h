#pragma once
// Shared pinned SDL3 ABI subset. No static SDL3 import or loader-lock work.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <stdexcept>
namespace sdl3_api {
using Id=std::uint32_t;
constexpr std::uint32_t gamepad_init=0x2000;
constexpr unsigned button_count=26,axis_count=6;
struct Pad {
    void* handle=nullptr;
    std::uint32_t buttons=0;
    std::array<int,axis_count> axes{};
    bool sampled=false;
    ULONGLONG opened_ms=0;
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
    void (__cdecl *joystick_events)(bool)=nullptr;
    Id* (__cdecl *gamepads)(int*)=nullptr;
    Id* (__cdecl *joysticks)(int*)=nullptr;
    void (__cdecl *free_ids)(void*)=nullptr;
    void* (__cdecl *open)(Id)=nullptr;
    void (__cdecl *close)(void*)=nullptr;
    bool (__cdecl *connected)(void*)=nullptr;
    bool (__cdecl *button)(void*,int)=nullptr;
    bool (__cdecl *rumble)(void*,std::uint16_t,std::uint16_t,std::uint32_t)=nullptr;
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
    bool start(const std::filesystem::path& dll) {
        module=LoadLibraryExW(dll.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!module)throw std::runtime_error("Cannot load bundled SDL3.dll: "+std::to_string(GetLastError()));
        load(init,"SDL_InitSubSystem");load(quit,"SDL_QuitSubSystem");
        load(main_ready,"SDL_SetMainReady");load(version,"SDL_GetVersion");
        load(hint,"SDL_SetHint");load(error,"SDL_GetError");
        load(pump,"SDL_PumpEvents");load(update,"SDL_UpdateGamepads");
        load(flush,"SDL_FlushEvents");load(events,"SDL_SetGamepadEventsEnabled");
        load(joystick_events,"SDL_SetJoystickEventsEnabled");
        load(gamepads,"SDL_GetGamepads");load(joysticks,"SDL_GetJoysticks");
        load(free_ids,"SDL_free");load(open,"SDL_OpenGamepad");load(close,"SDL_CloseGamepad");
        load(connected,"SDL_GamepadConnected");load(button,"SDL_GetGamepadButton");
        rumble=reinterpret_cast<decltype(rumble)>(GetProcAddress(module,"SDL_RumbleGamepad"));
        load(axis,"SDL_GetGamepadAxis");load(name,"SDL_GetGamepadNameForID");
        load(vendor,"SDL_GetGamepadVendorForID");load(product,"SDL_GetGamepadProductForID");
        if(version()!=3004018)throw std::runtime_error("Unexpected SDL3 runtime version");
        main_ready();
        // This is a console-only test, not the eventual game focus policy.
        const bool background=hint("SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS","1");
        if(!init(gamepad_init))throw std::runtime_error(std::string("SDL3 init failed: ")+error());
        initialized=true;
        events(false);joystick_events(false);
        return background;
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
inline std::string safe_name(const char* name) {
    std::string result;
    if(name)for(;*name&&result.size()<120;++name) {
        const auto ch=static_cast<unsigned char>(*name);
        result+=ch<32||ch==127?'?':*name;
    }
    return result;
}
}

