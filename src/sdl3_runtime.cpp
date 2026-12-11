#include "sdl3_runtime.h"
#include "sdl3_api.h"
#include "sdl3_ownership.h"
#include "sdl3_normalized.h"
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
    bool focused=false,sampled=false;
    unsigned reports=0;
};
// Explicit lifecycle on the native GUI thread. Never run SDL shutdown
// in a static destructor (DLL_PROCESS_DETACH holds the loader lock).
Session* session=nullptr;
DWORD owner_thread=0;
bool failed=false,busy=false;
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
    s.focused=false;s.sampled=false;s.previous={};s.previous_sample={};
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
            s.policy.update({},false);s.previous={};s.sampled=false;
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
void observe(bool focused,Reporter report) noexcept {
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
        const auto now=GetTickCount64();
        if(!s.focused) {
            s.focused=true;s.next_scan=0;s.next_poll=0;s.settle_until=now+150;
            report("sdl3_runtime_focus=active neutral_gate=required\n");
        }
        if(now<s.next_poll)return;
        s.next_poll=now+20;
        sample(s,now,report);
    }catch(...) {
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
    auto old=session;session=nullptr;delete old;owner_thread=0;
    if(report)report("sdl3_runtime=shutdown native_input_unchanged=1\n");
}
}
