#include "sdl3_runtime.h"
#include "sdl3_api.h"
#include "sdl3_ownership.h"
#include "sdl3_normalized.h"
#include "sdl3_menu_events.h"
#include <cstring>
#include <memory>
#include <sstream>
#include <cwchar>
namespace sdl3_runtime {
namespace {
using namespace sdl3_api;
struct Session {
    Api api;
    sdl3_ownership::Policy policy;
    sdl3_ownership::Result previous{};
    sdl3_ownership::Sample previous_sample{};
    ULONGLONG next_scan=0,next_poll=0,settle_until=0;
    bool focused=false,sampled=false,menu_visible=false;
    HWND window=nullptr;
    Reporter reporter=nullptr;
    sdl3_menu_events::Policy menu;
    unsigned reports=0,menu_reports=0;
};
// Explicit lifecycle on the native GUI thread. Never run SDL shutdown
// in a static destructor (DLL_PROCESS_DETACH holds the loader lock).
Session* session=nullptr;
DWORD owner_thread=0;
bool failed=false,busy=false;
bool menu_hook_installed=false,menu_hook_attempted=false,menu_dispatching=false;
constexpr std::uintptr_t controller_table=0x899f48,controller_array=0x9143b8;
constexpr std::uintptr_t update_original=0x405f33,dispatch_original=0x405e48;
using NativeUpdate=void(__thiscall*)(void*);
using NativeDispatch=void(__thiscall*)(void*,int);
bool menu_trial() noexcept {
    static const bool result=[] {
        wchar_t value[8]{};
        return GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_SDL3_MENU_TRIAL",value,8)==2&&
            std::wcscmp(value,L"on")==0;
    }();
    return result;
}
bool native_menu_allowed(void* self) noexcept {
    // Constructor allocates two 0x14-byte script controllers at this
    // global. Only controller 1 receives SDL events. Preserve the native
    // script enable/disable and direct-vs-arbitrated dispatch gates.
    const auto first=*reinterpret_cast<void* const*>(controller_array);
    if(!first||self!=first||*reinterpret_cast<std::uintptr_t const*>(self)!=controller_table)return false;
    const auto flags=*reinterpret_cast<const unsigned char* const*>(0x920690);
    return flags&&flags[8]&&!flags[9]&&!flags[16]&&
        !(*reinterpret_cast<const unsigned char*>(0x8c8ba1))&&
        !(static_cast<const unsigned char*>(self)[4]&1);
}
void __fastcall menu_update(void* self,void*) {
    // This shim replaces only vtable slot 7, with the original thiscall
    // (no stack parameters). Native keyboard and existing events run first.
    reinterpret_cast<NativeUpdate>(update_original)(self);
    if(menu_dispatching||!session||owner_thread!=GetCurrentThreadId())return;
    auto& s=*session;
    if(!s.focused||!s.menu_visible||!s.window||GetForegroundWindow()!=s.window||
       !s.sampled||GetTickCount64()>s.next_poll+100||!native_menu_allowed(self)) {
        // Do not let a second script-controller instance reset player 1.
        if(self==*reinterpret_cast<void* const*>(controller_array))s.menu.reset();
        return;
    }
    const auto id=s.menu.update(sdl3_normalized::convert(s.previous_sample),
        s.previous.ready?s.previous.owner:0,true);
    if(id<0)return;
    menu_dispatching=true;
    reinterpret_cast<NativeDispatch>(dispatch_original)(self,id);
    menu_dispatching=false;
    // Native callbacks can change the scene, so do not dereference self
    // or assume another event is valid after this dispatch.
    if(session==&s&&s.reporter&&s.menu_reports<96) {
        ++s.menu_reports;
        try{s.reporter("sdl3_menu_event id="+std::to_string(id)+" scope=frontend native_dispatch=1\n");}catch(...){}
    }
}
void install_menu_hook(Reporter report) noexcept {
    if(menu_hook_attempted||!menu_trial())return;
    menu_hook_attempted=true;
    if(reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))!=0x400000) {
        report("sdl3_menu_hook=rejected reason=image_base\n");return;
    }
    constexpr std::array<std::uint32_t,8> expected{0x408832,0x409fd4,0x40deea,0x407cf2,
        0x405e48,0x4087a1,0x40decc,0x405f33};
    constexpr unsigned char update_jump[]{0xe9,0x98,0x99,0x12,0x00};
    constexpr unsigned char dispatch_jump[]{0xe9,0x83,0xab,0x09,0x00};
    if(std::memcmp(reinterpret_cast<const void*>(controller_table),expected.data(),sizeof(expected))||
       std::memcmp(reinterpret_cast<const void*>(update_original),update_jump,sizeof(update_jump))||
       std::memcmp(reinterpret_cast<const void*>(dispatch_original),dispatch_jump,sizeof(dispatch_jump))) {
        report("sdl3_menu_hook=rejected reason=signature\n");return;
    }
    auto slot=reinterpret_cast<void**>(controller_table+7*4);
    DWORD protection=0,ignored=0;
    if(!VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&protection)){
        report("sdl3_menu_hook=rejected reason=protection\n");return;
    }
    *slot=reinterpret_cast<void*>(&menu_update);
    menu_hook_installed=true;
    const bool restored=VirtualProtect(slot,sizeof(void*),protection,&ignored)!=FALSE;
    report(restored?"sdl3_menu_hook=installed scope=frontend_script_controller_1\n":
        "sdl3_menu_hook=installed warning=page_protection_restore_failed\n");
}
void remove_menu_hook() noexcept {
    if(!menu_hook_installed)return;
    auto slot=reinterpret_cast<void**>(controller_table+7*4);
    DWORD protection=0,ignored=0;
    if(*slot==reinterpret_cast<void*>(&menu_update)&&
        VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&protection)){
        *slot=reinterpret_cast<void*>(update_original);
        VirtualProtect(slot,sizeof(void*),protection,&ignored);
        menu_hook_installed=false;
    }
}
bool enabled() noexcept {
    static const bool result=[] {
        wchar_t value[8]{};
        return GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_SDL3_TRIAL",value,8)==2&&
            std::wcscmp(value,L"on")==0;
    }();
    return result;
}
struct Busy {Busy(){busy=true;}~Busy(){busy=false;}};
std::filesystem::path bundled_dll() {
    std::wstring path(32768,L'\0');
    const auto n=GetModuleFileNameW(nullptr,path.data(),static_cast<DWORD>(path.size()));
    if(!n||n>=path.size())throw std::runtime_error("Cannot resolve game path");
    path.resize(n);
    auto dll=std::filesystem::path(path).parent_path()/L"SDL3.dll";
    const auto attrs=GetFileAttributesW(dll.c_str());
    if(attrs==INVALID_FILE_ATTRIBUTES||(attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))
        throw std::runtime_error("Missing or unsafe SDL3.dll");
    return dll;
}
void reset_focus(Session& s,Reporter report) {
    if(!s.focused)return;
    s.focused=false;s.sampled=false;s.menu_visible=false;s.menu.reset();s.previous={};s.previous_sample={};
    s.policy.update({},false);
    report("sdl3_runtime_focus=lost owner=0 effective_buttons=0x0 effective_axes=neutral\n");
}
void sample(Session& s,ULONGLONG now,Reporter report) {
    // SDL events are disabled. Update only SDL gamepad state explicitly,
    // never pump or consume the native game's Win32 message queue.
    s.api.update();
    if(now>=s.next_scan) {
        s.next_scan=now+250;
        bool ok=false;
        const auto mapped=s.api.enumerate(s.api.gamepads,ok);
        if(!ok) {
            s.policy.update({},false);s.previous={};s.previous_sample={};s.sampled=false;s.menu.reset();
            report("sdl3_runtime_scan=failed effective_input=neutral\n");
            return;
        }
        for(auto it=s.api.pads.begin();it!=s.api.pads.end();) {
            if(!mapped.count(it->first)||!s.api.connected(it->second.handle)) {
                report("sdl3_runtime_removed id="+std::to_string(it->first)+"\n");
                s.api.close(it->second.handle);it=s.api.pads.erase(it);
            }else ++it;
        }
        for(auto id:mapped) {
            if(s.api.pads.count(id)||s.api.pads.size()>=16)continue;
            auto inserted=s.api.pads.emplace(id,Pad{});
            auto& pad=inserted.first->second;
            pad.handle=s.api.open(id);
            if(!pad.handle){s.api.pads.erase(inserted.first);report("sdl3_runtime_open=failed\n");continue;}
            pad.opened_ms=now;
            std::ostringstream line;
            line<<"sdl3_runtime_added id="<<id<<" vid="<<std::hex<<s.api.vendor(id)
                <<" pid="<<s.api.product(id)<<std::dec<<" name="<<safe_name(s.api.name(id))<<"\n";
            report(line.str());
        }
    }
    sdl3_ownership::Samples samples;
    for(auto& entry:s.api.pads) {
        auto& pad=entry.second;
        if(!s.api.connected(pad.handle)||now-pad.opened_ms<150||now<s.settle_until)continue;
        sdl3_ownership::Sample state;
        for(unsigned i=0;i<button_count;++i)if(s.api.button(pad.handle,int(i)))state.buttons|=1u<<i;
        for(unsigned i=0;i<axis_count;++i)state.axes[i]=s.api.axis(pad.handle,int(i));
        samples.emplace(entry.first,state);
    }
    const auto owner=s.policy.update(samples);
    const auto effective=sdl3_ownership::selected_sample(samples,owner);
    bool changed=!s.sampled||owner.owner!=s.previous.owner||owner.ready!=s.previous.ready||
        owner.ambiguous!=s.previous.ambiguous||effective.buttons!=s.previous_sample.buttons;
    for(unsigned i=0;i<axis_count;++i)
        changed=changed||effective.axes[i]/8192!=s.previous_sample.axes[i]/8192;
    if(changed&&s.reports<240) {
        ++s.reports;
        const auto normalized=sdl3_normalized::selected(samples,owner);
        std::ostringstream line;
        line<<"sdl3_runtime_sample tick_ms="<<now<<" owner="<<owner.owner
            <<" neutral_armed="<<owner.ready<<" ambiguous="<<owner.ambiguous
            <<" buttons=0x"<<std::hex<<effective.buttons<<std::dec
            <<" lx="<<effective.axes[0]<<" ly="<<effective.axes[1]
            <<" rx="<<effective.axes[2]<<" ry="<<effective.axes[3]
            <<" lt="<<effective.axes[4]<<" rt="<<effective.axes[5]
            <<" normalized_lx="<<normalized.axes[0]<<" normalized_ly="<<normalized.axes[1]
            <<" normalized_rx="<<normalized.axes[2]<<" normalized_ry="<<normalized.axes[3]
            <<" normalized_lt="<<normalized.axes[4]<<" normalized_rt="<<normalized.axes[5]
            <<" engine_input_writes=0\n";
        report(line.str());
    }
    s.previous=owner;s.previous_sample=effective;s.sampled=true;
}
}
void observe(bool focused,bool frontend,Reporter report) noexcept {
    if(!enabled()||failed||busy||!report)return;
    if(owner_thread&&owner_thread!=GetCurrentThreadId())return;
    if(!focused&&!session)return;
    Busy guard;
    try {
        if(!session) {
            owner_thread=GetCurrentThreadId();
            auto candidate=std::make_unique<Session>();
            const auto background=candidate->api.start(bundled_dll());
            session=candidate.release();
            report(background?"sdl3_runtime=initialized version=3.4.18 scope=read_only background_hint=1\n":
                "sdl3_runtime=initialized version=3.4.18 scope=read_only background_hint=0\n");
        }
        auto& s=*session;
        if(!focused){reset_focus(s,report);return;}
        s.reporter=report;s.window=GetForegroundWindow();
        if(s.menu_visible!=frontend&&menu_trial()) {
            s.menu.reset();
            report(frontend?"sdl3_menu_context=active\n":"sdl3_menu_context=inactive\n");
        }
        s.menu_visible=frontend;
        install_menu_hook(report);
        const auto now=GetTickCount64();
        if(!s.focused) {
            s.focused=true;s.next_scan=0;s.next_poll=0;s.settle_until=now+150;
            report("sdl3_runtime_focus=active neutral_gate=required\n");
        }
        if(now<s.next_poll)return;
        s.next_poll=now+20;
        sample(s,now,report);
    }catch(...) {
        remove_menu_hook();
        auto old=session;session=nullptr;delete old;failed=true;
        report("sdl3_runtime=disabled reason=initialization_or_sampling_failure native_input_unchanged=1\n");
    }
}
void focus_lost(Reporter report) noexcept {
    if(!session||busy||owner_thread!=GetCurrentThreadId()||!report)return;
    try{reset_focus(*session,report);}catch(...){}
}
void shutdown(Reporter report) noexcept {
    if(!session||busy||owner_thread!=GetCurrentThreadId())return;
    Busy guard;
    remove_menu_hook();
    auto old=session;session=nullptr;delete old;owner_thread=0;
    if(report)report("sdl3_runtime=shutdown native_input_unchanged=1\n");
}
}
