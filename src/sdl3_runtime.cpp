#include "sdl3_runtime.h"
#include "sdl3_api.h"
#include "sdl3_ownership.h"
#include "sdl3_normalized.h"
#include "sdl3_menu_events.h"
#include "sdl3_gameplay_axes.h"
#include "sdl3_gameplay_buttons.h"
#include "sdl3_rumble.h"
#include "keyboard_capture.h"
#include <cstring>
#include <utility>
#include <intrin.h>
#include <atomic>
#include <memory>
#include <sstream>
#include <cwchar>
namespace sdl3_runtime {
namespace {
using namespace sdl3_api;
struct Session {
    Api api;
    sdl3_rumble::State rumble;
    unsigned rumble_reports=0;
    sdl3_ownership::Policy policy;
    sdl3_ownership::PromptSource prompt_source;
    sdl3_ownership::Result previous{};
    sdl3_ownership::Sample previous_sample{};
    ULONGLONG next_scan=0,next_poll=0,settle_until=0;
    bool focused=false,sampled=false;
    MenuContext menu_context=MenuContext::none;
    HWND window=nullptr;
    Reporter reporter=nullptr;
    sdl3_menu_events::Policy menu;
    keyboard_capture::Policy key_capture;
    bool key_capture_release=false;
    sdl3_menu_events::StartPolicy start;
    sdl3_gameplay_axes::Policy movement;
    sdl3_gameplay_buttons::Policy buttons;
    std::array<float,sdl3_gameplay_buttons::action_count> last_buttons{},last_button_delta{};
    sdl3_gameplay_buttons::LoadingConfirm loading_confirm;
    sdl3_gameplay_buttons::MovieConfirm movie_confirm,cinematic_confirm;
    unsigned cinematic_skip_reports=0;
    unsigned movie_skip_reports=0;
    bool cinematic_bands=false;
    unsigned cinematic_reports=0,action_query_reports=0,cinematic_input_reports=0;
    ULONGLONG action_query_next=0;
    float previous_action_query=0;
    bool cinematic_south=false;
    std::array<std::pair<std::uintptr_t,int>,64> cinematic_queries{};
    unsigned cinematic_query_count=0;
    unsigned button_reports=0;
    std::array<float,4> last_movement{};
    std::array<unsigned,2> axis_reports{};
    unsigned reports=0,menu_reports=0,gate_reports=0,pause_reports=0;
    unsigned keyboard_arrow_mask=0,keyboard_arrow_reports=0,keyboard_scan_reports=0;
    bool keyboard_arrow_sampled=false;
    std::array<float,4> keyboard_native_delta{};
    unsigned keyboard_native_seen=0,keyboard_native_physical=0;
    ULONGLONG next_gate_report=0;
    const char* gate="not_called";
    unsigned native_enable=0,native_disable=0,native_arbitration=0,native_abort=0,native_block=0;
};
// Explicit lifecycle on the native GUI thread. Never run SDL shutdown
// in a static destructor (DLL_PROCESS_DETACH holds the loader lock).
Session* session=nullptr;
std::atomic<DWORD> owner_thread{0};
std::atomic<unsigned> menu_calls{0},menu_foreign_calls{0};
bool failed=false,busy=false;
bool menu_hook_installed=false,menu_hook_attempted=false,menu_dispatching=false;
bool movement_hook_installed=false,movement_hook_attempted=false;
bool button_hook_installed=false,button_hook_attempted=false;
bool cinematic_hook_installed=false,cinematic_hook_attempted=false;
constexpr std::uintptr_t controller_table=0x899f48,controller_array=0x9143b8;
constexpr std::uintptr_t update_original=0x405f33,dispatch_original=0x405e48;
using NativeUpdate=void(__thiscall*)(void*);
using NativeDispatch=void(__thiscall*)(void*,int);
using NativePause=void(__thiscall*)(void*);
constexpr std::uintptr_t pause_on=0x40ff92,pause_off=0x404ae3;
constexpr unsigned char pause_on_sig[]{0xe9,0xa9,0x5c,0x1b,0x00};
constexpr unsigned char pause_off_sig[]{0xe9,0x38,0x13,0x1c,0x00};
bool menu_trial() noexcept {
    static const bool result=[] {
        wchar_t value[8]{};
        return GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_SDL3_MENU_TRIAL",value,8)==2&&
            std::wcscmp(value,L"on")==0;
    }();
    return result;
}
const char* native_menu_gate(Session& s,void* self) noexcept {
    const auto first=*reinterpret_cast<void* const*>(controller_array);
    if(!first||self!=first)return "not_controller_1";
    if(*reinterpret_cast<std::uintptr_t const*>(self)!=controller_table)return "wrong_vtable";
    const auto flags=*reinterpret_cast<const unsigned char* const*>(0x920690);
    if(!flags)return "no_native_context";
    s.native_enable=flags[8];s.native_disable=flags[9];s.native_arbitration=flags[16];
    s.native_abort=*reinterpret_cast<const unsigned char*>(0x8c8ba1);
    s.native_block=static_cast<const unsigned char*>(self)[4]&1;
    // 0x8c8ba1 starts at 1 in the original image. It terminates the
    // device scan, not dispatch: the native tail at 0x53140d still
    // flushes its event list and the dispatcher at 0x4a09d0 does not
    // test this byte. Keep it as diagnostic data only.
    // The original update has already completed before this query.
    return sdl3_menu_events::native_dispatch_gate(s.native_enable!=0,
        s.native_disable!=0,s.native_block!=0);
}
// The native jump thunk is shared by logical current-value consumers.
// Always call its unmodified body, and augment only the four verified
// player-one joystick axes. The native keyboard path remains intact.
constexpr std::uintptr_t current_thunk=0x401c94,current_body=0x7c43c0;
constexpr unsigned char current_sig[]{0xe9,0x27,0x27,0x3c,0x00};
std::array<unsigned char,5> movement_jump{};
using NativeCurrent=float(__thiscall*)(void*,int);
bool gameplay_eligible(const Session& s) noexcept {
    if(!s.focused||!s.window||GetForegroundWindow()!=s.window||!s.sampled||
       GetTickCount64()>s.next_poll+100||s.menu_context!=MenuContext::gameplay||
       !s.previous.ready||!s.previous.owner||menu_dispatching)return false;
    const auto game=*reinterpret_cast<const unsigned char* const*>(0x920690);
    return game&&game[8]&&!game[9]&&!game[16]&&!game[0x18b];
}
void report_button(Session& s,int action,bool delta,float native,float pad,float result) noexcept {
    const auto i=static_cast<unsigned>(sdl3_gameplay_buttons::index(action));
    auto& last=delta?s.last_button_delta[i]:s.last_buttons[i];
    if(last==pad||s.button_reports>=96)return;
    last=pad;++s.button_reports;
    try {
        if(s.reporter)s.reporter("sdl3_button_query action="+std::to_string(action)+
            " mode="+(delta?"delta":"current")+" native="+std::to_string(native)+
            " pad="+std::to_string(pad)+" result="+std::to_string(result)+"\n");
    }catch(...){}
}
float __fastcall movement_current(void* manager,void*,int action) {
    const float native=reinterpret_cast<NativeCurrent>(current_body)(manager,action);
    const int axis=sdl3_gameplay_axes::axis_index(action);
    const int button=sdl3_gameplay_buttons::index(action);
    if(axis<0&&(!button_hook_installed||button<0))return native;
    if(owner_thread.load(std::memory_order_relaxed)!=GetCurrentThreadId()||!session)return native;
    auto& s=*session;
    if(manager!=*reinterpret_cast<void* const*>(0x9473a8)||
       *reinterpret_cast<void* const*>(static_cast<unsigned char*>(manager)+0x28)||
       !gameplay_eligible(s))return native;
    if(button>=0) {
        const float pad=s.buttons.current(action);
        const float result=sdl3_gameplay_axes::combine(native,pad);
        report_button(s,action,false,native,pad,result);
        return result;
    }
    const float pad=s.movement.read(action);
    const float result=sdl3_gameplay_axes::combine(native,pad);
    const auto i=static_cast<unsigned>(axis);
    auto& count=s.axis_reports[i/2];
    if(count<80&&(std::fabs(pad-s.last_movement[i])>.12f||
       (pad==0.f&&s.last_movement[i]!=0.f))) {
        ++count;s.last_movement[i]=pad;
        try {
            if(s.reporter)s.reporter(std::string(i<2?"sdl3_movement_query":"sdl3_camera_query")+" action="+std::to_string(action)+
                " native="+std::to_string(native)+" pad="+std::to_string(pad)+
                " result="+std::to_string(result)+" scope=gameplay\n");
        }catch(...){}
    }
    return result;
}
constexpr std::uintptr_t delta_thunk=0x40a371,delta_body=0x7c4620;
constexpr unsigned char delta_sig[]{0xe9,0xaa,0xa2,0x3b,0x00};
std::array<unsigned char,5> button_jump{};
constexpr std::uintptr_t movie_confirm_return=0x5ca053;
constexpr unsigned char movie_confirm_sig[]{0x68,0xa8,0,0,0,0x8b,0xcd,0xe8,0x1e,0x03,0xe4,0xff,
    0xd8,0x1d,0x24,0xff,0x89,0,0xdf,0xe0,0xf6,0xc4,0x44,0x7b,0x5d};
float __fastcall button_delta(void* manager,void*,int action) {
    const auto caller=reinterpret_cast<std::uintptr_t>(_ReturnAddress());
    const float native=reinterpret_cast<NativeCurrent>(delta_body)(manager,action);
    // Observe original script input queries without changing their result.
    // 0x51fb6b is the verified is_action_button_down() caller.
    if(owner_thread.load(std::memory_order_relaxed)==GetCurrentThreadId()&&session) {
        auto& s=*session;
        if(s.reporter&&s.focused&&s.window&&GetForegroundWindow()==s.window&&
           manager==*reinterpret_cast<void* const*>(0x9473a8)) {
            const auto now=GetTickCount64();
            if(action==0x22&&caller==0x51fb70&&s.action_query_reports<64&&
               (now>=s.action_query_next||native!=s.previous_action_query)) {
                ++s.action_query_reports;s.action_query_next=now+1000;s.previous_action_query=native;
                try {
                    s.reporter("sdl3_script_action_query tick_ms="+std::to_string(now)+
                        " native="+std::to_string(native)+" bands="+std::to_string(s.cinematic_bands)+
                        " south="+std::to_string((s.previous_sample.buttons&1u)!=0)+"\n");
                }catch(...){}
            }
            if(s.cinematic_bands&&s.cinematic_query_count<s.cinematic_queries.size()) {
                const auto key=std::make_pair(caller,action);
                const auto end=s.cinematic_queries.begin()+s.cinematic_query_count;
                if(std::find(s.cinematic_queries.begin(),end,key)==end) {
                    s.cinematic_queries[s.cinematic_query_count++]=key;
                    try {
                        std::ostringstream line;
                        line<<"sdl3_cinematic_delta_query caller=0x"<<std::hex<<caller<<std::dec
                            <<" action="<<action<<" native="<<native<<" tick_ms="<<now<<"\n";
                        s.reporter(line.str());
                    }catch(...){}
                }
            }
        }
    }
    // Exact native Bink loop query: 1.0 takes the original close/cleanup
    // branch at 0x5ca0bd. Do not alter action a8 anywhere else.
    if(action==0xa8&&caller==movie_confirm_return&&
       owner_thread.load(std::memory_order_relaxed)==GetCurrentThreadId()&&session&&
       movie_active()) {
        auto& s=*session;
        if(s.menu_context==MenuContext::movie&&s.focused&&s.window&&
           GetForegroundWindow()==s.window&&!IsIconic(s.window)&&s.sampled&&
           GetTickCount64()<=s.next_poll+100&&s.previous.ready&&s.previous.owner&&
           manager==*reinterpret_cast<void* const*>(0x9473a8)&&
           !*reinterpret_cast<void* const*>(static_cast<unsigned char*>(manager)+0x2c)&&
           !menu_dispatching&&s.movie_confirm.take()) {
            if(native==0.f) {
                if(s.reporter&&s.movie_skip_reports<32) {
                    ++s.movie_skip_reports;
                    s.reporter("sdl3_movie_skip=confirmed action=168 native_cleanup=1\n");
                }
                return 1.f;
            }
        }
        return native;
    }
    if(sdl3_gameplay_buttons::index(action)<0||
       owner_thread.load(std::memory_order_relaxed)!=GetCurrentThreadId()||!session)return native;
    auto& s=*session;
    if(manager!=*reinterpret_cast<void* const*>(0x9473a8)||
       *reinterpret_cast<void* const*>(static_cast<unsigned char*>(manager)+0x2c)||
       !gameplay_eligible(s))return native;
    const float pad=s.buttons.delta(action);
    const float result=sdl3_gameplay_axes::combine(native,pad);
    report_button(s,action,true,native,pad,result);
    return result;
}
bool write_input_thunk(std::uintptr_t address,const unsigned char* bytes) noexcept {
    auto* at=reinterpret_cast<void*>(address);
    DWORD protection=0,ignored=0;
    if(!VirtualProtect(at,5,PAGE_EXECUTE_READWRITE,&protection))return false;
    std::memcpy(at,bytes,5);
    FlushInstructionCache(GetCurrentProcess(),at,5);
    VirtualProtect(at,5,protection,&ignored);
    return true;
}
void install_movement_hook(Reporter report) noexcept {
    if(movement_hook_attempted||!menu_hook_installed)return;
    movement_hook_attempted=true;
    // The existing menu hook already verifies image base and profile.
    constexpr unsigned char body_sig[]{0x83,0xec,0x18,0x8b,0x41,0x28,0x55,0x85,0xc0};
    if(std::memcmp(reinterpret_cast<const void*>(current_thunk),current_sig,sizeof(current_sig))||
       std::memcmp(reinterpret_cast<const void*>(current_body),body_sig,sizeof(body_sig))) {
        report("sdl3_movement_hook=rejected reason=signature\n");return;
    }
    movement_jump[0]=0xe9;
    const auto displacement=static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(&movement_current)-(current_thunk+5));
    std::memcpy(movement_jump.data()+1,&displacement,4);
    movement_hook_installed=write_input_thunk(current_thunk,movement_jump.data());
    report(movement_hook_installed?"sdl3_movement_hook=installed actions=194,195,196,197 native_current=preserved\n":
        "sdl3_movement_hook=rejected reason=protection\n");
}
void remove_movement_hook() noexcept {
    if(movement_hook_installed&&
       !std::memcmp(reinterpret_cast<const void*>(current_thunk),movement_jump.data(),5)&&
       write_input_thunk(current_thunk,current_sig))movement_hook_installed=false;
}
void install_button_hook(Reporter report) noexcept {
    if(button_hook_attempted||!movement_hook_installed)return;
    button_hook_attempted=true;
    constexpr unsigned char body_sig[]{0x83,0xec,0x0c,0x8b,0x41,0x2c,0x53,0x85,0xc0};
    if(std::memcmp(reinterpret_cast<const void*>(delta_thunk),delta_sig,sizeof(delta_sig))||
       std::memcmp(reinterpret_cast<const void*>(delta_body),body_sig,sizeof(body_sig))) {
        report("sdl3_button_hook=rejected reason=signature\n");return;
    }
    button_jump[0]=0xe9;
    const auto displacement=static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(&button_delta)-(delta_thunk+5));
    std::memcpy(button_jump.data()+1,&displacement,4);
    button_hook_installed=write_input_thunk(delta_thunk,button_jump.data());
    report(button_hook_installed?"sdl3_button_hook=installed actions=184-193 native_delta=preserved\n":
        "sdl3_button_hook=rejected reason=protection\n");
}
void remove_button_hook() noexcept {
    if(button_hook_installed&&
       !std::memcmp(reinterpret_cast<const void*>(delta_thunk),button_jump.data(),5)&&
       write_input_thunk(delta_thunk,delta_sig))button_hook_installed=false;
}
// The PC script keyboard scans native device delta values, separately
// from the logical pause action. Only the two positive-edge reads in
// that scan may see the virtual Escape press. All actual device state
// and other callers remain unchanged.
constexpr std::uintptr_t key_delta_thunk=0x404985,key_delta_body=0x8223e0;
constexpr unsigned char key_delta_sig[]{0xe9,0x56,0xda,0x41,0x00};
std::array<unsigned char,5> cinematic_jump{};
using NativeDeviceDelta=float(__thiscall*)(void*,int,int);
// Only these four fixed menu keys are observed. No general key logging,
// no changes to native input, no polling outside the focused game.
constexpr std::array<int,4> arrow_logical{84,83,86,85};
constexpr std::array<int,4> arrow_vk{VK_LEFT,VK_RIGHT,VK_UP,VK_DOWN};
constexpr std::array<unsigned char,4> arrow_dik{0xcb,0xcd,0xc8,0xd0};
bool arrow_probe_enabled() noexcept {
    static const bool result=[] {
        wchar_t value[8]{};
        return GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_MENU_KEYBOARD_PROBE",value,8)==2&&
            std::wcscmp(value,L"on")==0;
    }();
    return result;
}
bool arrow_probe_context(const Session& s) noexcept {
    return arrow_probe_enabled()&&s.focused&&s.window&&GetForegroundWindow()==s.window&&
        (s.menu_context==MenuContext::frontend||s.menu_context==MenuContext::pause||
         s.menu_context==MenuContext::exit_dialog||s.menu_context==MenuContext::bonus);
}
bool arrow_probe_verified() noexcept {
    for(unsigned i=0;i<arrow_logical.size();++i)
        if(*reinterpret_cast<const unsigned char*>(0x8a9d88+arrow_logical[i])!=arrow_dik[i])return false;
    return true;
}
void observe_physical_arrows(Session& s) noexcept {
    if(!arrow_probe_context(s)) {
        s.keyboard_arrow_sampled=false;s.keyboard_native_delta.fill(0.f);s.keyboard_native_seen=0;return;
    }
    unsigned mask=0;
    for(unsigned i=0;i<arrow_vk.size();++i)
        if(GetAsyncKeyState(arrow_vk[i])&0x8000)mask|=1u<<i;
    if((!s.keyboard_arrow_sampled||mask!=s.keyboard_arrow_mask)&&s.keyboard_arrow_reports<128) {
        ++s.keyboard_arrow_reports;
        try {
            if(s.reporter)s.reporter("menu_keyboard_physical tick_ms="+std::to_string(GetTickCount64())+
                " mask="+std::to_string(mask)+" owner="+std::to_string(s.previous.owner)+
                " armed="+std::to_string(s.previous.ready)+" context="+
                std::to_string(static_cast<int>(s.menu_context))+"\n");
        }catch(...){}
    }
    s.keyboard_arrow_mask=mask;s.keyboard_arrow_sampled=true;
}
void observe_native_arrow(Session& s,int key,int object,float native,std::uintptr_t caller) noexcept {
    if(!arrow_probe_context(s)||s.keyboard_scan_reports>=192)return;
    for(unsigned i=0;i<arrow_logical.size();++i)if(key==arrow_logical[i]) {
        const unsigned bit=1u<<i;
        const bool down=(GetAsyncKeyState(arrow_vk[i])&0x8000)!=0;
        const bool seen=(s.keyboard_native_seen&bit)!=0;
        const bool previous_down=(s.keyboard_native_physical&bit)!=0;
        if(seen&&native==s.keyboard_native_delta[i]&&down==previous_down)return;
        s.keyboard_native_seen|=bit;
        if(down)s.keyboard_native_physical|=bit;
        else s.keyboard_native_physical&=~bit;
        s.keyboard_native_delta[i]=native;
        ++s.keyboard_scan_reports;
        try {
            if(s.reporter)s.reporter("menu_keyboard_native tick_ms="+std::to_string(GetTickCount64())+
                " logical="+std::to_string(key)+" object="+std::to_string(object)+
                " delta="+std::to_string(native)+" physical_down="+
                std::to_string(down)+
                " scan="+(caller==0x54ad49?"direct":"arbitrated")+
                " owner="+std::to_string(s.previous.owner)+"\n");
        }catch(...){}
        return;
    }
}
float __fastcall cinematic_key_delta(void* device,void*,int object,int key) {
    const auto caller=reinterpret_cast<std::uintptr_t>(_ReturnAddress());
    const float native=reinterpret_cast<NativeDeviceDelta>(key_delta_body)(device,object,key);
    if((caller!=0x54ad49&&caller!=0x54ada4)||
       owner_thread.load(std::memory_order_relaxed)!=GetCurrentThreadId()||!session)return native;
    auto& s=*session;
    const auto* manager=*reinterpret_cast<const unsigned char* const*>(0x9473a8);
    if(!manager||device!=*reinterpret_cast<void* const*>(manager+0x50)||
       *reinterpret_cast<std::uintptr_t const*>(device)!=0x8a9e48||
       static_cast<const unsigned char*>(device)[0x40]!=3)return native;
    if(native==1.f&&object>=0&&s.focused&&s.window&&GetForegroundWindow()==s.window&&
       (s.menu_context==MenuContext::frontend||s.menu_context==MenuContext::pause||
        s.menu_context==MenuContext::exit_dialog||s.menu_context==MenuContext::bonus||s.menu_context==MenuContext::gameplay))
        s.prompt_source.keyboard();
    if(arrow_probe_enabled()&&arrow_probe_verified())observe_native_arrow(s,key,object,native,caller);
    if(s.key_capture.active&&key==0x2e&&object>=0) {
        if(!s.focused||!s.window||GetForegroundWindow()!=s.window||!s.sampled||
           GetTickCount64()>s.next_poll+100||!s.previous.ready||!s.previous.owner)
            return native;
        if(native==1.f) {s.key_capture.take();return native;}
        using DeviceCurrent=float(__thiscall*)(void*,int,int);
        if(native!=0.f||reinterpret_cast<DeviceCurrent>(0x822180)(device,object,key)!=0.f||
           !s.key_capture.take())return native;
        // The script's native Escape branch clears the waiting flag without
        // applying a binding. Suppress the held pad button after cancellation.
        s.key_capture_release=true;
        if(s.reporter)s.reporter("keyboard_capture_cancel=gamepad native_escape=1\n");
        return 1.f;
    }
    if(key!=0x2e||object<0||!s.cinematic_bands||!gameplay_eligible(s)||movie_active())return native;
    if(native==1.f) {
        // A genuine keyboard press wins over a simultaneous pad press.
        s.cinematic_confirm.take();
        if(s.reporter&&s.cinematic_skip_reports<32) {
            ++s.cinematic_skip_reports;
            s.reporter("sdl3_cinematic_escape=physical native_script_keyboard=1\n");
        }
        return native;
    }
    if(native!=0.f)return native;
    // Do not generate another press while physical Escape is held.
    using DeviceCurrent=float(__thiscall*)(void*,int,int);
    if(reinterpret_cast<DeviceCurrent>(0x822180)(device,object,key)!=0.f||
       !s.cinematic_confirm.take())return native;
    s.buttons.suppress_south();
    if(s.reporter&&s.cinematic_skip_reports<32) {
        ++s.cinematic_skip_reports;
        s.reporter("sdl3_cinematic_escape=gamepad native_script_keyboard=1 pause_action_unchanged=1 jump_suppressed=1\n");
    }
    return 1.f;
}
void install_cinematic_hook(Reporter report) noexcept {
    if(cinematic_hook_attempted||!button_hook_installed)return;
    cinematic_hook_attempted=true;
    constexpr unsigned char body_sig[]{0x8b,0x51,0x10,0x56,0x8b,0x71,0x0c,0xb8,0x31,0x0c,0xc3,0x30};
    constexpr unsigned char scan_a[]{0x57,0x57,0x8b,0xce,0xff,0x53,0x10,0x50,0x8b,0xce,0xff,0x53,0x1c};
    constexpr unsigned char scan_b[]{0x53,0x53,0x8b,0xce,0xff,0x57,0x10,0x50,0x8b,0xce,0xff,0x57,0x1c};
    if(std::memcmp(reinterpret_cast<const void*>(key_delta_thunk),key_delta_sig,5)||
       std::memcmp(reinterpret_cast<const void*>(key_delta_body),body_sig,sizeof(body_sig))||
       std::memcmp(reinterpret_cast<const void*>(0x54ad3c),scan_a,sizeof(scan_a))||
       std::memcmp(reinterpret_cast<const void*>(0x54ad97),scan_b,sizeof(scan_b))||
       *reinterpret_cast<const unsigned char*>(0x8a9d88+0x2e)!=1||
       *reinterpret_cast<const std::uintptr_t*>(0x8a9e48+7*4)!=key_delta_thunk) {
        report("sdl3_cinematic_hook=rejected reason=signature\n");return;
    }
    cinematic_jump[0]=0xe9;
    const auto displacement=static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(&cinematic_key_delta)-(key_delta_thunk+5));
    std::memcpy(cinematic_jump.data()+1,&displacement,4);
    cinematic_hook_installed=write_input_thunk(key_delta_thunk,cinematic_jump.data());
    report(cinematic_hook_installed?"sdl3_cinematic_hook=installed scope=script_keyboard_escape\n":
        "sdl3_cinematic_hook=rejected reason=protection\n");
    if(cinematic_hook_installed&&arrow_probe_enabled())report(arrow_probe_verified()?"menu_keyboard_probe=installed scope=four_arrows_read_only\n":"menu_keyboard_probe=rejected reason=key_table\n");
}
void remove_cinematic_hook() noexcept {
    if(cinematic_hook_installed&&
       !std::memcmp(reinterpret_cast<const void*>(key_delta_thunk),cinematic_jump.data(),5)&&
       write_input_thunk(key_delta_thunk,key_delta_sig))cinematic_hook_installed=false;
}
void handle_start_press(Session& s) noexcept {
    // The global script pause_game(num) calls these exact no-argument
    // thiscall methods on the current game object. is_paused() reads
    // byte +0x18b. Require the rendered context to agree with it; do
    // not toggle an unknown or transitional state.
    if(std::memcmp(reinterpret_cast<const void*>(pause_on),pause_on_sig,sizeof(pause_on_sig))||
       std::memcmp(reinterpret_cast<const void*>(pause_off),pause_off_sig,sizeof(pause_off_sig))) {
        if(s.reporter)s.reporter("sdl3_pause_action=rejected reason=signature\n");
        return;
    }
    auto* game=*reinterpret_cast<unsigned char**>(0x920690);
    if(!game)return;
    const auto paused=game[0x18b]!=0;
    const auto action=sdl3_menu_events::pause_action(
        s.menu_context==MenuContext::gameplay,s.menu_context==MenuContext::pause,paused);
    if(action==sdl3_menu_events::PauseAction::none) {
        if(s.reporter)s.reporter("sdl3_pause_action=rejected reason=context_state_mismatch\n");
        return;
    }
    const bool opening=action==sdl3_menu_events::PauseAction::open;
    s.movement.reset();s.buttons.reset();s.loading_confirm.reset();s.movie_confirm.reset();s.cinematic_confirm.reset();
    menu_dispatching=true;
    reinterpret_cast<NativePause>(opening?pause_on:pause_off)(game);
    menu_dispatching=false;
    // The native method may have changed the scene. Only read state
    // again if the original game object is still current.
    if(session==&s&&s.reporter&&s.pause_reports<48) {
        ++s.pause_reports;
        const auto current=*reinterpret_cast<unsigned char**>(0x920690);
        try {
            s.reporter(std::string("sdl3_pause_action=")+(opening?"open":"resume")+
                " native_call=1 paused_before="+std::to_string(paused)+
                " paused_after="+(current==game?std::to_string(current[0x18b]!=0):"unknown")+"\n");
        }catch(...){}
    }
}
void __fastcall menu_update(void* self,void*) {
    menu_calls.fetch_add(1,std::memory_order_relaxed);
    // Native polling precedes this player-one update. Publish one
    // coherent SDL button snapshot per update, before script consumers.
    if(button_hook_installed&&owner_thread.load(std::memory_order_relaxed)==GetCurrentThreadId()&&
       session&&self==*reinterpret_cast<void* const*>(controller_array)&&!menu_dispatching) {
        auto& s=*session;
        s.buttons.tick(sdl3_normalized::convert(s.previous_sample),s.previous.owner,
            gameplay_eligible(s),cinematic_hook_installed&&s.cinematic_bands);
    }
    if(owner_thread.load(std::memory_order_relaxed)==GetCurrentThreadId()&&session&&
       self==*reinterpret_cast<void* const*>(controller_array)&&!menu_dispatching)
        observe_physical_arrows(*session);
    // Original update, including keyboard dispatch/arbitration, runs first.
    reinterpret_cast<NativeUpdate>(update_original)(self);
    if(owner_thread.load(std::memory_order_relaxed)!=GetCurrentThreadId()){
        menu_foreign_calls.fetch_add(1,std::memory_order_relaxed);return;
    }
    if(menu_dispatching||!session)return;
    auto& s=*session;
    if(self!=*reinterpret_cast<void* const*>(controller_array)){
        return; // A second instance must never reset player 1.
    }
    // Snapshot the actual native gate even outside the frontend to help
    // distinguish a missing tick from context/dispatch gating.
    const auto native_gate=native_menu_gate(s,self);
    if(!s.focused||!s.window||GetForegroundWindow()!=s.window)s.gate="not_focused";
    else if(!s.sampled||GetTickCount64()>s.next_poll+100)s.gate="stale_sample";
    else if(!s.previous.ready||!s.previous.owner)s.gate="no_armed_owner";
    else s.gate=native_gate;
    if(std::strcmp(s.gate,"ready")!=0){s.menu.reset();s.start.reset();return;}
    if(s.key_capture.active||s.key_capture_release) {
        s.menu.reset();s.start.reset();return;
    }
    const auto normalized=sdl3_normalized::convert(s.previous_sample);
    const bool start_allowed=s.menu_context==MenuContext::pause||
        (s.menu_context==MenuContext::gameplay&&!s.native_arbitration);
    const bool menu_allowed=s.menu_context==MenuContext::frontend||s.menu_context==MenuContext::pause||
        s.menu_context==MenuContext::exit_dialog||s.menu_context==MenuContext::bonus;
    const int start_id=s.start.update(normalized,s.previous.owner,start_allowed);
    int id=-1;
    if(start_id>=0){
        // Start press calls the PC pause method; release only clears
        // the latch. Do not send the ignored script Start events too.
        s.menu.reset();
        if(start_id==28)handle_start_press(s);
        return;
    }else if(menu_allowed) {
        id=s.menu.update(normalized,s.previous.owner,true);
    }else s.menu.reset();
    if(!menu_allowed&&!start_allowed)s.gate="no_menu";
    if(id<0)return;
    const auto arbitration=s.native_arbitration;
    const auto scope=s.menu_context==MenuContext::pause?"pause":
        s.menu_context==MenuContext::exit_dialog?"exit":s.menu_context==MenuContext::bonus?"bonus":"frontend";
    menu_dispatching=true;
    reinterpret_cast<NativeDispatch>(dispatch_original)(self,id);
    menu_dispatching=false;
    // Native callbacks may change the scene. Do not reuse the object.
    if(session==&s&&s.reporter&&s.menu_reports<96) {
        ++s.menu_reports;
        try{s.reporter("sdl3_menu_event id="+std::to_string(id)+" scope="+scope+" native_dispatch=1 arbitration="+
            std::to_string(arbitration)+"\n");}catch(...){}
    }
}
const char* context_name(MenuContext c) noexcept {
    switch(c) {
        case MenuContext::frontend:return "frontend";
        case MenuContext::pause:return "pause";
        case MenuContext::gameplay:return "gameplay";
        case MenuContext::exit_dialog:return "exit";
        case MenuContext::bonus:return "bonus";
        case MenuContext::loading:return "loading";
        case MenuContext::movie:return "movie";
        default:return "none";
    }
}
void report_menu_gate(Session& s,ULONGLONG now,Reporter report) {
    if(!menu_trial()||s.gate_reports>=64||now<s.next_gate_report)return;
    s.next_gate_report=now+1000;
    ++s.gate_reports;
    std::ostringstream line;
    line<<"sdl3_menu_gate tick_ms="<<now<<" calls="<<menu_calls.load(std::memory_order_relaxed)
        <<" foreign_calls="<<menu_foreign_calls.load(std::memory_order_relaxed)
        <<" context="<<(s.menu_context==MenuContext::frontend||s.menu_context==MenuContext::pause||s.menu_context==MenuContext::exit_dialog||s.menu_context==MenuContext::bonus)<<" context_kind="<<context_name(s.menu_context)<<" gate="<<s.gate<<" native_enable="<<s.native_enable
        <<" native_disable="<<s.native_disable<<" native_arbitration="<<s.native_arbitration
        <<" native_abort="<<s.native_abort<<" native_block="<<s.native_block
        <<" owner="<<s.previous.owner<<" armed="<<s.previous.ready
        <<" mask="<<sdl3_menu_events::mask(sdl3_normalized::convert(s.previous_sample))
        <<" events="<<s.menu_reports<<" pause_calls="<<s.pause_reports<<"\n";
    report(line.str());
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
// All rumble is confined to the same GUI thread and the selected SDL pad.
void send_rumble(Session& s,Id id,std::uint16_t strength,std::uint32_t duration) noexcept {
    const auto it=s.api.pads.find(id);
    if(it==s.api.pads.end()||!s.api.rumble||!s.api.connected(it->second.handle))return;
    const bool ok=s.api.rumble(it->second.handle,strength,strength,duration);
    try {
        if(s.reporter&&s.rumble_reports<128) {
            ++s.rumble_reports;
            std::ostringstream line;
            line<<"sdl3_vibration tick_ms="<<GetTickCount64()<<" id="<<id<<" strength="<<strength<<" duration_ms="<<duration
                <<" ok="<<ok;
            if(!ok)line<<" error="<<safe_name(s.api.error());
            line<<"\n";s.reporter(line.str());
        }
    }catch(...){}
}
void stop_rumble(Session& s) noexcept {
    const auto id=s.rumble.owner;
    s.rumble.clear();
    if(id)send_rumble(s,id,0,0);
}
Id rumble_owner(const Session& s,bool preview=false) noexcept {
    // Real-time cinematics can render as gameplay or have no menu evidence.
    const bool context_ok=s.menu_context==MenuContext::none||
        (preview?(s.menu_context==MenuContext::frontend||s.menu_context==MenuContext::pause):
            s.menu_context==MenuContext::gameplay);
    if(!s.api.rumble||!s.focused||!s.window||GetForegroundWindow()!=s.window||!s.sampled||
       GetTickCount64()>s.next_poll+100||!s.previous.ready||!s.previous.owner||!context_ok)return 0;
    const auto it=s.api.pads.find(s.previous.owner);
    return it!=s.api.pads.end()&&s.api.connected(it->second.handle)?s.previous.owner:0;
}
void refresh_rumble(Session& s) noexcept {
    if(!s.rumble.owner)return;
    if(rumble_owner(s,s.rumble.preview)!=s.rumble.owner){stop_rumble(s);return;}
    const auto now=GetTickCount64();
    if(s.rumble.expired(now)){stop_rumble(s);return;}
    if(s.rumble.due(now)) {
        s.rumble.mark(now);
        send_rumble(s,s.rumble.owner,s.rumble.desired,sdl3_rumble::duration_ms);
    }
}
void reset_focus(Session& s,Reporter report) {
    stop_rumble(s);
    s.key_capture.reset_input();
    if(!s.focused)return;
    s.cinematic_bands=false;s.cinematic_south=false;
    s.keyboard_arrow_sampled=false;s.keyboard_native_delta.fill(0.f);s.keyboard_native_seen=0;
    s.focused=false;s.sampled=false;s.menu_context=MenuContext::none;s.menu.reset();s.start.reset();s.movement.reset();s.buttons.reset();s.loading_confirm.reset();s.movie_confirm.reset();s.cinematic_confirm.reset();s.previous={};s.previous_sample={};s.gate="not_focused";
    s.policy.update({},false);s.prompt_source.reset();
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
            stop_rumble(s);
            s.key_capture.reset_input();
            s.policy.update({},false);s.prompt_source.reset();s.previous={};s.previous_sample={};s.sampled=false;s.menu.reset();s.start.reset();s.movement.reset();s.buttons.reset();s.loading_confirm.reset();s.movie_confirm.reset();s.cinematic_confirm.reset();
            report("sdl3_runtime_scan=failed effective_input=neutral\n");
            return;
        }
        for(auto it=s.api.pads.begin();it!=s.api.pads.end();) {
            if(!mapped.count(it->first)||!s.api.connected(it->second.handle)) {
                if(s.rumble.owner==it->first)stop_rumble(s);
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
    s.prompt_source.update(owner,effective);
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
    const bool south=(effective.buttons&1u)!=0;
    if(s.cinematic_bands&&south!=s.cinematic_south&&s.cinematic_input_reports<64) {
        ++s.cinematic_input_reports;
        report("sdl3_cinematic_south="+std::to_string(south)+" tick_ms="+std::to_string(now)+"\n");
    }
    s.cinematic_south=south;
    s.previous=owner;s.previous_sample=effective;s.sampled=true;
    const bool east=(effective.buttons&(1u<<1))!=0;
    s.key_capture.update(owner.ready?owner.owner:0,east);
    if(s.key_capture_release&&!s.key_capture.active&&owner.ready&&!east)
        s.key_capture_release=false;
    if(s.rumble.owner&&rumble_owner(s,s.rumble.preview)!=s.rumble.owner)stop_rumble(s);
    const auto normalized=sdl3_normalized::convert(effective);
    s.movement.update(normalized,owner.ready?owner.owner:0,
        s.menu_context==MenuContext::gameplay);
    s.loading_confirm.update(normalized,owner.ready?owner.owner:0,
        menu_trial()&&s.menu_context==MenuContext::loading);
    s.movie_confirm.update(normalized,owner.ready?owner.owner:0,
        menu_trial()&&s.menu_context==MenuContext::movie);
    s.cinematic_confirm.update(normalized,owner.ready?owner.owner:0,
        cinematic_hook_installed&&s.cinematic_bands&&gameplay_eligible(s));
}
}
bool movie_active() noexcept {
    if(!enabled()||!menu_trial()||
       reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr))!=0x400000)return false;
    static const bool verified=!std::memcmp(reinterpret_cast<const void*>(0x5ca047),
        movie_confirm_sig,sizeof(movie_confirm_sig));
    if(!verified)return false;
    // The movie loop itself checks this object and its active byte.
    const auto* movie=*reinterpret_cast<const unsigned char* const*>(0x1484940);
    return movie&&movie[0x10]!=0&&*reinterpret_cast<void* const*>(movie+0x28)!=nullptr;
}
void observe(bool focused,MenuContext context,Reporter report,bool cinematic_bands) noexcept {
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
            report(std::string("sdl3_vibration_transport export=")+
                (session->api.rumble?"available":"missing")+"\n");
        }
        auto& s=*session;
        if(!focused){reset_focus(s,report);return;}
        s.reporter=report;s.window=GetForegroundWindow();
        if(menu_trial()&&s.cinematic_bands!=cinematic_bands) {
            s.cinematic_bands=cinematic_bands;
            s.cinematic_confirm.reset();
            if(cinematic_hook_installed&&cinematic_bands)s.buttons.suppress_south();
            s.cinematic_south=(s.previous_sample.buttons&1u)!=0;
            if(s.cinematic_reports<32) {
                ++s.cinematic_reports;
                report("sdl3_cinematic_bands="+std::to_string(cinematic_bands)+
                    " tick_ms="+std::to_string(GetTickCount64())+" diagnostic_only=1\n");
            }
        }
        if(s.menu_context!=context&&menu_trial()) {
            s.menu.reset();s.movement.reset();s.buttons.reset();s.loading_confirm.reset();s.movie_confirm.reset();s.cinematic_confirm.reset();
            if(context==MenuContext::none||context==MenuContext::frontend||context==MenuContext::exit_dialog||context==MenuContext::bonus)s.start.reset();
            // A late level-end screen needs fresh bounded native gate
            // diagnostics even after the startup trace has reached its cap.
            if(context==MenuContext::bonus){s.gate_reports=0;s.next_gate_report=0;s.menu_reports=0;}
            report(std::string("sdl3_menu_context=")+
                ((context==MenuContext::frontend||context==MenuContext::pause||context==MenuContext::exit_dialog||context==MenuContext::bonus)?"active":"inactive")+
                " kind="+context_name(context)+"\n");
        }
        s.menu_context=context;
        if(s.rumble.owner&&rumble_owner(s,s.rumble.preview)!=s.rumble.owner)stop_rumble(s);
        install_menu_hook(report);
        install_movement_hook(report);
        install_button_hook(report);
        install_cinematic_hook(report);
        const auto now=GetTickCount64();
        if(!s.focused) {
            s.focused=true;s.next_scan=0;s.next_poll=0;s.settle_until=now+150;
            report("sdl3_runtime_focus=active neutral_gate=required\n");
        }
        if(now<s.next_poll)return;
        s.next_poll=now+20;
        sample(s,now,report);
        report_menu_gate(s,now,report);
    }catch(...) {
        remove_cinematic_hook();
        remove_button_hook();
        remove_movement_hook();
        remove_menu_hook();
        if(session)stop_rumble(*session);
        auto old=session;session=nullptr;delete old;failed=true;
        report("sdl3_runtime=disabled reason=initialization_or_sampling_failure native_input_unchanged=1\n");
    }
}
void keyboard_capture_waiting(bool waiting) noexcept {
    if(!session||owner_thread!=GetCurrentThreadId()||!cinematic_hook_installed)return;
    auto& s=*session;
    if(s.key_capture.active==waiting)return;
    s.key_capture.set(waiting);
    s.menu.reset();s.start.reset();
    if(s.reporter)s.reporter(waiting?"keyboard_capture=begin\n":"keyboard_capture=end\n");
}
void vibration_output(float level,bool preview) noexcept {
    if(!session||owner_thread!=GetCurrentThreadId()||busy)return;
    auto& s=*session;
    // In real gameplay the coincidentally identical script effect stays
    // a normal native vibration; only a menu preview gets the exception.
    preview=preview&&s.menu_context!=MenuContext::gameplay;
    const auto strength=sdl3_rumble::motor(level);
    const auto id=rumble_owner(s,preview);
    if(!strength||!id){stop_rumble(s);return;}
    if(s.rumble.owner&&(s.rumble.owner!=id||s.rumble.preview!=preview))stop_rumble(s);
    s.rumble.owner=id;s.rumble.desired=strength;
    if(preview) {
        s.rumble.preview=true;
        s.rumble.preview_until=GetTickCount64()+sdl3_rumble::preview_ms;
    }
    refresh_rumble(s);
}
void vibration_stop() noexcept {
    if(session&&owner_thread==GetCurrentThreadId()&&!busy)stop_rumble(*session);
}
bool vibration_active() noexcept {
    return session&&owner_thread==GetCurrentThreadId()&&!busy&&session->rumble.owner;
}
void vibration_refresh(bool native_active) noexcept {
    if(!session||owner_thread!=GetCurrentThreadId()||busy)return;
    if(!native_active)stop_rumble(*session);
    else refresh_rumble(*session);
}
std::uint16_t selected_vendor() noexcept {
    if(!session||owner_thread!=GetCurrentThreadId()||!menu_trial())return 0;
    const auto& s=*session;
    if(!s.focused||!s.previous.ready||!s.previous.owner||!s.sampled||
       GetTickCount64()>s.next_poll+100)return 0;
    const auto it=s.api.pads.find(s.previous.owner);
    if(it==s.api.pads.end()||!s.api.connected(it->second.handle))return 0;
    return s.api.vendor(s.previous.owner);
}
combo_prompts::Style prompt_style() noexcept {
    using combo_prompts::Style;
    if(!session||owner_thread!=GetCurrentThreadId()||!menu_trial())return Style::keyboard;
    const auto& s=*session;
    if(!s.focused||!s.window||GetForegroundWindow()!=s.window||!s.sampled||
       GetTickCount64()>s.next_poll+100||!s.previous.ready||!s.previous.owner||
       s.prompt_source.owner()!=s.previous.owner)return Style::keyboard;
    const auto it=s.api.pads.find(s.previous.owner);
    if(it==s.api.pads.end()||!s.api.connected(it->second.handle))return Style::keyboard;
    return s.api.vendor(s.previous.owner)==0x054c?Style::playstation:Style::xbox;
}
bool loading_confirm_down() noexcept {
    if(!session||owner_thread!=GetCurrentThreadId()||!menu_trial())return false;
    const auto& s=*session;
    return s.focused&&s.window&&GetForegroundWindow()==s.window&&s.sampled&&
        GetTickCount64()<=s.next_poll+100&&s.previous.ready&&s.previous.owner&&
        s.menu_context==MenuContext::loading&&s.loading_confirm.down();
}
void focus_lost(Reporter report) noexcept {
    if(!session||busy||owner_thread!=GetCurrentThreadId()||!report)return;
    try{reset_focus(*session,report);}catch(...){}
}
void shutdown(Reporter report) noexcept {
    if(!session||busy||owner_thread!=GetCurrentThreadId())return;
    Busy guard;
    remove_cinematic_hook();
    remove_button_hook();
    remove_movement_hook();
    remove_menu_hook();
    stop_rumble(*session);
    auto old=session;session=nullptr;delete old;owner_thread=0;
    if(report)report("sdl3_runtime=shutdown native_input_unchanged=1\n");
}
}
