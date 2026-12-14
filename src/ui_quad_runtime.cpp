// Explicit, opt-in A/B experiment at one known engine draw call.
// No global D3D hook; no caller geometry changes when disabled.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include "ui_quad.h"
#include "script_observation.h"
#include "pause_typography.h"
#include "frontend_typography.h"
#include "loading_tip_timing.h"
#include "loading_frame_evidence.h"
#include "loading_settings.h"
#include "transition_history.h"
#include "compass_layout.h"
#include "video_mode_observation.h"
#include "video_information.h"
#include "video_menu_lock.h"
#include "video_information_render.h"
#include "sdl3_runtime.h"
#include "controller_guide.h"
#include "combo_prompts.h"
#include <bcrypt.h>
#include <vector>
#include <cstring>
#include <cwchar>
#include <array>
#include <sstream>
#include <string>

namespace {
template<class F> F method(void* p,unsigned i) {
    return reinterpret_cast<F>((*static_cast<void***>(p))[i]);
}
using Draw=HRESULT (WINAPI*)(void*,UINT,UINT,const void*,UINT);
using GetShader=HRESULT (WINAPI*)(void*,DWORD*);
using GetTexture=HRESULT (WINAPI*)(void*,DWORD,void**);
using ReleaseTexture=ULONG (WINAPI*)(void*);
struct Viewport {DWORD x,y,width,height;float minz,maxz;};
using GetView=HRESULT (WINAPI*)(void*,Viewport*);
static_assert(sizeof(Viewport)==24);
// Keep 2D and cached native widget matrices in the same coordinate
// system for the entire child lifetime. Read policy lazily, outside DllMain.
bool ui_enabled() noexcept {
    static const bool enabled=[] {
        wchar_t value[16]{};
        const auto n=GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_UI_MODE",value,16);
        return !(n==8&&std::wcscmp(value,L"original")==0);
    }();
    return enabled;
}
int widget_width=0,widget_height=0;
bool combat_geometry_enabled() noexcept;
bool frontend_geometry_enabled() noexcept;
bool typography_enabled() noexcept;
bool geometry_plan_enabled() noexcept;
bool global_font_menu_enabled() noexcept;
bool combat_contrast_enabled() noexcept;
thread_local bool combat_panel_seen=false;
// Managed D3D8 texture, owned by this rendering thread. Release when
// the panel is no longer drawn, on script change, or window teardown.
// Do not retain native texture references between draws.
thread_local void* combo_atlas=nullptr;
thread_local void* combo_atlas_device=nullptr;
thread_local combo_prompts::Style combo_atlas_style=combo_prompts::Style::keyboard;
thread_local bool combo_atlas_used=false;
thread_local unsigned combo_prompt_reports=0,combo_texture_failures=0;
void release_combo_atlas() noexcept {
    if(combo_atlas)method<ReleaseTexture>(combo_atlas,2)(combo_atlas);
    combo_atlas=nullptr;combo_atlas_device=nullptr;
    combo_atlas_style=combo_prompts::Style::keyboard;combo_atlas_used=false;
}
bool prepare_combo_atlas(void* d,combo_prompts::Style style) noexcept {
    using namespace combo_prompts;
    if(combo_atlas&&combo_atlas_device==d&&combo_atlas_style==style)return true;
    release_combo_atlas();
    if(style==Style::keyboard)return false;
    using Create=HRESULT (WINAPI*)(void*,UINT,UINT,UINT,DWORD,DWORD,DWORD,void**);
    using Lock=HRESULT (WINAPI*)(void*,UINT,void*,const RECT*,DWORD);
    using Unlock=HRESULT (WINAPI*)(void*,UINT);
    struct Locked {INT pitch;void* bits;};
    void* texture=nullptr;
    // D3DFMT_A8R8G8B8 (21), D3DPOOL_MANAGED (1), one mip level.
    if(FAILED(method<Create>(d,20)(d,atlas_w,atlas_h,1,0,21,1,&texture))||!texture)return false;
    Locked locked{};
    const auto hr=method<Lock>(texture,16)(texture,0,&locked,nullptr,0);
    if(FAILED(hr)) {method<ReleaseTexture>(texture,2)(texture);return false;}
    const bool valid=locked.bits&&locked.pitch>=INT(atlas_w*sizeof(std::uint32_t));
    if(valid) {
        static const auto xbox=make_atlas(Style::xbox);
        static const auto playstation=make_atlas(Style::playstation);
        const auto& pixels=style==Style::playstation?playstation:xbox;
        for(unsigned y=0;y<atlas_h;++y)
            std::memcpy(static_cast<unsigned char*>(locked.bits)+std::size_t(y)*locked.pitch,
                pixels.data()+std::size_t(y)*atlas_w,atlas_w*sizeof(std::uint32_t));
    }
    const auto unlocked=method<Unlock>(texture,17)(texture,0);
    if(!valid||FAILED(unlocked)) {method<ReleaseTexture>(texture,2)(texture);return false;}
    combo_atlas=texture;combo_atlas_device=d;combo_atlas_style=style;
    return true;
}
bool draw_combo_prompt(void* d,Draw draw,UINT primitive,UINT count,UINT stride,
        const ui_quad::Quad& mapped,combo_prompts::Action action,combo_prompts::Style style,
        HRESULT& result) noexcept {
    if(style==combo_prompts::Style::keyboard||action==combo_prompts::Action::none)return false;
    auto quad=mapped;
    if(!combo_prompts::remap(quad,action))return false;
    void* native=nullptr;
    if(FAILED(method<GetTexture>(d,60)(d,0,&native))||!native)return false;
    struct Release {void* p;~Release(){method<ReleaseTexture>(p,2)(p);}} release{native};
    using GetType=DWORD (WINAPI*)(void*);
    using Desc=HRESULT (WINAPI*)(void*,UINT,video_mode_observation::Surface*);
    video_mode_observation::Surface surface{};
    // Only the native wide button strip is eligible. A font or other
    // texture sharing a few UV coordinates must never be replaced.
    if(method<GetType>(native,10)(native)!=3||
       FAILED(method<Desc>(native,14)(native,0,&surface))||
       surface.width<128||surface.width>2048||surface.height<16||
       surface.width!=8*surface.height)return false;
    if(!prepare_combo_atlas(d,style))return false;
    using SetTexture=HRESULT (WINAPI*)(void*,DWORD,void*);
    const auto set=method<SetTexture>(d,61);
    if(FAILED(set(d,0,combo_atlas)))return false;
    result=draw(d,primitive,count,quad.data(),stride);
    const auto restored=set(d,0,native);
    combo_atlas_used=true;
    if(FAILED(restored)) {result=restored;return true;}
    // If submission failed, keep the original rendering path.
    return SUCCEEDED(result);
}
thread_local bool pause_confirmation_seen=false;
thread_local loading_tip_timing::Tracker loading_tip_tracker;
thread_local unsigned loading_tip_reports=0;
bool loading_trial_enabled() noexcept {
    static const bool enabled=[] {
        wchar_t value[8]{};
        return GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_LOADING_TRIAL",value,8)==2&&
               std::wcscmp(value,L"on")==0;
    }();
    return enabled;
}
bool video_lock_trial_enabled() noexcept {
    static const bool enabled=[] {
        wchar_t value[8]{};
        return GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_VIDEO_LOCK_TRIAL",value,8)==2&&
               std::wcscmp(value,L"on")==0;
    }();
    return enabled;
}
// Snapshot the validated launcher values once per game session.
const loading_settings::Settings& loading_durations() noexcept {
    static const auto durations=[] {
        loading_settings::Settings result;
        auto read=[](const wchar_t* name,unsigned& value) {
            wchar_t buffer[16]{};
            const DWORD n=GetEnvironmentVariableW(name,buffer,16);
            if(n&&n<16)loading_settings::parse(std::wstring_view(buffer,n),value);
        };
        read(L"SPIDERMAN2K2FIX_LOADING_TIPS_MS",result.tips_ms);
        read(L"SPIDERMAN2K2FIX_LOADING_WAIT_MS",result.wait_ms);
        return result;
    }();
    return durations;
}
struct LoadingFrameState {
    loading_tip_timing::ReadingSession session;
    void* device=nullptr;
    void* submitted_device=nullptr;
    HWND window=nullptr;
    ULONGLONG last=0,submitted=0;
    loading_frame_evidence::Evidence evidence;
    loading_frame_evidence::Kind kind=loading_frame_evidence::Kind::none;
    unsigned serial=0,reports=0;
    bool active=false;
    void clear() noexcept {
        session.cancel();device=nullptr;window=nullptr;active=false;
        submitted_device=nullptr;evidence.reset();kind=loading_frame_evidence::Kind::none;submitted=0;last=0;
    }
    void submit(void* d,ULONGLONG now,bool tip,bool wait,unsigned tile) noexcept {
        if(submitted_device!=d||now<submitted||now-submitted>250)evidence.reset();
        submitted_device=d;submitted=now;
        evidence.add(tip,wait,tile);
    }
};
thread_local LoadingFrameState loading_frame;
thread_local unsigned combat_geometry_samples=0;
void log_line(const std::string& line,bool capture=false,bool focus=false,bool script=false,bool history=false,bool sdl=false) noexcept {
    static unsigned regular_lines=0,capture_lines=0,focus_lines=0,script_lines=0,history_lines=0,sdl_lines=0;
    auto& lines=sdl?sdl_lines:history?history_lines:script?script_lines:focus?focus_lines:capture?capture_lines:regular_lines;
    if(lines>=(sdl?1024u:history?640u:script?160u:focus?256u:capture?2048u:128u))return;
    try {
        constexpr wchar_t key[]=L"SPIDERMAN2K2FIX_MOVIE_TRACE";
        const DWORD length=GetEnvironmentVariableW(key,nullptr,0);
        if(!length||length>32768)return;
        std::wstring path(length,L'\0');
        const DWORD written=GetEnvironmentVariableW(key,path.data(),length);
        if(!written||written>=length)return;
        path.resize(written);
        HANDLE file=CreateFileW(path.c_str(),FILE_APPEND_DATA,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(file==INVALID_HANDLE_VALUE)return;
        BY_HANDLE_FILE_INFORMATION info{};DWORD count=0;
        const bool ok=GetFileInformationByHandle(file,&info)&&
            !(info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))&&
            WriteFile(file,line.data(),static_cast<DWORD>(line.size()),&count,nullptr)&&count==line.size();
        CloseHandle(file);
        if(ok)++lines;
    } catch(...) {}
}
// Passive in-process observation on the game window's own GUI thread.
// No replacement WndProc, injected input, synthesized focus or audio action.
// The statically imported DLL lives for the child process lifetime.
struct CreationParameters {UINT adapter;DWORD type;HWND focus;DWORD flags;};
using GetCreation=HRESULT (WINAPI*)(void*,CreationParameters*);
HWND observed_focus_window=nullptr;
HHOOK focus_hook=nullptr;
unsigned focus_events=0;
// Mouse-free trial: change only the cursor of the game's own client area.
// Do not alter ShowCursor's display counter, the class cursor, capture,
// clipping, pointer position or any other window's message handling.
HWND cursor_policy_window=nullptr;
constexpr UINT_PTR cursor_subclass_id=0x534d3246u;
bool cursor_window_active(HWND window) noexcept {
    if(!window||GetForegroundWindow()!=window||IsIconic(window))return false;
    DWORD pid=0;
    return GetWindowThreadProcessId(window,&pid)==GetCurrentThreadId()&&pid==GetCurrentProcessId();
}
void hide_game_cursor(HWND window) noexcept {
    if(window!=cursor_policy_window||!cursor_window_active(window)||!GetCursor())return;
    POINT position{};
    if(!GetCursorPos(&position)||WindowFromPoint(position)!=window)return;
    RECT client{};
    if(!ScreenToClient(window,&position)||!GetClientRect(window,&client)||!PtInRect(&client,position))return;
    SetCursor(nullptr);
}
LRESULT CALLBACK mouse_cursor_subclass(HWND window,UINT message,WPARAM wp,LPARAM lp,
    UINT_PTR id,DWORD_PTR) {
    if(message==WM_SETCURSOR&&reinterpret_cast<HWND>(wp)==window&&
       LOWORD(lp)==HTCLIENT&&cursor_window_active(window)) {
        SetCursor(nullptr);
        return TRUE;
    }
    if(message==WM_NCDESTROY) {
        RemoveWindowSubclass(window,mouse_cursor_subclass,id);
        if(cursor_policy_window==window)cursor_policy_window=nullptr;
    }
    return DefSubclassProc(window,message,wp,lp);
}
void install_game_cursor_policy(HWND window) noexcept {
    if(!video_lock_trial_enabled()||!window||cursor_policy_window)return;
    DWORD pid=0;
    if(GetWindowThreadProcessId(window,&pid)!=GetCurrentThreadId()||pid!=GetCurrentProcessId())return;
    const bool installed=SetWindowSubclass(window,mouse_cursor_subclass,cursor_subclass_id,0)!=FALSE;
    if(installed) {
        cursor_policy_window=window;
        hide_game_cursor(window);
    }
    log_line(installed?"mouse_cursor_policy=installed scope=foreground_game_client showcursor_counter=unchanged\n":
        "mouse_cursor_policy=failed scope=foreground_game_client\n",false,true);
}
void sdl_report(const std::string& line) noexcept {log_line(line,false,false,false,false,true);}
const char* focus_message(UINT m) noexcept {
    switch(m) {
        case WM_ACTIVATEAPP:return "WM_ACTIVATEAPP";
        case WM_ACTIVATE:return "WM_ACTIVATE";
        case WM_KILLFOCUS:return "WM_KILLFOCUS";
        case WM_SETFOCUS:return "WM_SETFOCUS";
        case WM_NCACTIVATE:return "WM_NCACTIVATE";
        case WM_SIZE:return "WM_SIZE";
        case WM_CANCELMODE:return "WM_CANCELMODE";
        case WM_NCDESTROY:return "WM_NCDESTROY";
        default:return nullptr;
    }
}
LRESULT CALLBACK observe_focus_message(int code,WPARAM wp,LPARAM lp) {
    if(code>=0&&lp) {
        const auto& m=*reinterpret_cast<const CWPSTRUCT*>(lp);
        if(m.hwnd==observed_focus_window) {
            if(m.message==WM_KILLFOCUS||(m.message==WM_ACTIVATEAPP&&!m.wParam)||
               (m.message==WM_ACTIVATE&&LOWORD(m.wParam)==WA_INACTIVE))
                sdl3_runtime::focus_lost(sdl_report);
            if(const auto name=focus_message(m.message)) {
                if(focus_events<240) {
                    ++focus_events;
                    try {
                        DWORD pid=0;
                        GetWindowThreadProcessId(GetForegroundWindow(),&pid);
                        std::ostringstream line;
                        line<<"focus_message="<<name<<" tick_ms="<<GetTickCount64()
                            <<" foreground_game="<<(pid==GetCurrentProcessId())
                            <<" iconic="<<(IsIconic(m.hwnd)!=FALSE);
                        // Only message-specific activation/size states, never input
                        // data, window titles, or another process's identifiers.
                        if(m.message==WM_ACTIVATEAPP||m.message==WM_NCACTIVATE)
                            line<<" active="<<(m.wParam!=0);
                        else if(m.message==WM_ACTIVATE)
                            line<<" active="<<(LOWORD(m.wParam)!=WA_INACTIVE)
                                <<" activation="<<LOWORD(m.wParam)<<" minimized="<<(HIWORD(m.wParam)!=0);
                        else if(m.message==WM_SIZE)line<<" size_state="<<m.wParam;
                        line<<"\n";
                        log_line(line.str(),false,true);
                    }catch(...) {}
                }
                if(m.message==WM_NCDESTROY) {
                    release_combo_atlas();
                    sdl3_runtime::shutdown(sdl_report);
                    const HHOOK old=focus_hook;
                    focus_hook=nullptr;observed_focus_window=nullptr;
                    const auto result=CallNextHookEx(old,code,wp,lp);
                    if(old)UnhookWindowsHookEx(old);
                    return result;
                }
            }
        }
    }
    return CallNextHookEx(nullptr,code,wp,lp);
}
void ensure_focus_observer(void* d,ULONGLONG now) noexcept {
    static ULONGLONG next_attempt=0;
    static unsigned attempts=0;
    if(focus_hook||now<next_attempt||attempts>=16)return;
    next_attempt=now+1000;++attempts;
    try {
        CreationParameters p{};
        const auto hr=method<GetCreation>(d,9)(d,&p);
        DWORD pid=0;
        const DWORD tid=SUCCEEDED(hr)&&p.focus?GetWindowThreadProcessId(p.focus,&pid):0;
        // Limit installation to the same process AND current GUI thread:
        // no remote hooks, no cross-thread journal writes.
        if(!tid||pid!=GetCurrentProcessId()||tid!=GetCurrentThreadId()) {
            std::ostringstream line;
            line<<"focus_observer=not_installed reason=window_or_thread_unavailable"
                <<" creation_hr=0x"<<std::hex<<static_cast<unsigned long>(hr)<<std::dec
                <<" attempt="<<attempts<<" same_process="<<(pid==GetCurrentProcessId())
                <<" same_thread="<<(tid==GetCurrentThreadId())<<"\n";
            log_line(line.str(),false,true);return;
        }
        install_game_cursor_policy(p.focus);
        observed_focus_window=p.focus;
        focus_hook=SetWindowsHookExW(WH_CALLWNDPROC,observe_focus_message,nullptr,tid);
        const DWORD error=focus_hook?0:GetLastError();
        if(!focus_hook)observed_focus_window=nullptr;
        DWORD foreground=0;
        GetWindowThreadProcessId(GetForegroundWindow(),&foreground);
        std::ostringstream line;
        line<<"focus_observer="<<(focus_hook?"installed":"failed")
            <<" scope=game_window_thread tick_ms="<<now<<" win32_error="<<error
            <<" foreground_game="<<(foreground==GetCurrentProcessId())
            <<" iconic="<<(IsIconic(p.focus)!=FALSE)<<"\n";
        log_line(line.str(),false,true);
    }catch(...) {}
}
// Read the actual swap-chain backbuffer on the existing game rendering
// thread, using the same D3D8 API as the standalone presentation probe.
// No device state, render target, INI or menu value is modified.
thread_local video_mode_observation::Sample latest_video_sample;
thread_local video_information_render::Frame video_page_frame;
thread_local unsigned control_options_arrows=0;
thread_local controller_guide::Evidence guide_frame;
thread_local void* guide_device=nullptr;
thread_local bool previous_guide_title=false;
thread_local unsigned guide_reports=0;
thread_local unsigned compact_font_reports=0;
thread_local std::array<std::string,64> compact_font_seen{};
thread_local bool guide_native_rows_hidden=false;
thread_local unsigned guide_forward_reports=0;
thread_local std::array<std::string,48> guide_forward_seen{};
thread_local std::uintptr_t video_locked_script=0;
thread_local bool compact_mouse_menu=false;
thread_local bool controls_native_font=false;
thread_local bool previous_control_family=false;
thread_local bool video_page_owner=false;
thread_local unsigned video_page_reports=0;
thread_local bool video_signature_reported=false;
// Per-frame native title recognition is part of the actual menu fix.
struct MenuTitleEvidence {
    std::array<char,32> title{};
    unsigned title_length=0;
    void observe(const ui_quad::Quad& q,const ui_quad::Bounds& b,int w,int h) noexcept {
        if(!ui_quad::combat_layout_size(w,h))return;
        if(ui_quad::combat_depth(q,.0000816667f,81666.8f)&&
           b.t>=.04f*h&&b.b<=.18f*h&&title_length+1<title.size()) {
            char ch='?';
            for(char a='A';a<='Z';++a) {
                const auto g=video_information_render::glyph(a);
                if(std::fabs(q[0].u-g.x/512.f)<.0001f&&
                   std::fabs(q[0].v-g.y/512.f)<.0001f){ch=a;break;}
            }
            title[title_length++]=ch;
        }
    }
};
thread_local MenuTitleEvidence menu_title_evidence;
thread_local video_information_render::TitleContext menu_title_context;
void observe_video_mode(void* d,ULONGLONG now,unsigned marker,const Viewport& viewport) noexcept {
    static thread_local video_mode_observation::Observer observer;
    if(!observer.due(now,marker))return;
    using GetBackBuffer=HRESULT (WINAPI*)(void*,UINT,UINT,void**);
    using GetDesc=HRESULT (WINAPI*)(void*,video_mode_observation::Surface*);
    video_mode_observation::Sample sample{};
    sample.viewport_w=viewport.width;sample.viewport_h=viewport.height;
    void* surface=nullptr;
    const auto hr=method<GetBackBuffer>(d,16)(d,0,0,&surface);
    sample.query_result=static_cast<std::uint32_t>(hr);
    if(SUCCEEDED(hr)&&surface) {
        const auto desc_hr=method<GetDesc>(surface,8)(surface,&sample.surface);
        sample.description_result=static_cast<std::uint32_t>(desc_hr);
        sample.available=SUCCEEDED(desc_hr)&&sample.surface.width&&sample.surface.height;
    }
    if(surface)method<ReleaseTexture>(surface,2)(surface);
    if(!sample.available)sample.surface={};
    latest_video_sample=sample;
    if(!observer.record(now,marker,sample))return;
    try {
        std::ostringstream line;
        line<<"video_mode_observation="<<(sample.available?"available":"unavailable")
            <<" tick_ms="<<now<<" manual_capture="<<marker
            <<" source=d3d8_backbuffer"
            <<" get_backbuffer_hr=0x"<<std::hex<<sample.query_result
            <<" get_desc_hr=0x"<<sample.description_result<<std::dec
            <<" viewport="<<sample.viewport_w<<"x"<<sample.viewport_h;
        if(sample.available)line<<" backbuffer="<<sample.surface.width<<"x"<<sample.surface.height
            <<" format="<<sample.surface.format
            <<" storage_bits="<<video_mode_observation::storage_bits(sample.surface.format)
            <<" multisample="<<sample.surface.multisample;
        line<<"\n";
        log_line(line.str(),true);
        // Preview the approved information model without mutating the
        // original menu or claiming its native controls are locked.
        if(sample.available) {
            const auto page=video_information::rows(sample);
            const auto layout=video_information::layout(int(sample.surface.width),int(sample.surface.height));
            std::ostringstream model;
            model<<"video_information_model=prepared native_menu_locked=0"
                 <<" resolution=\""<<page[0].value<<"\" depth=\""<<page[1].value<<"\""
                 <<" left="<<layout.left<<" right="<<layout.right
                 <<" first_row_y="<<layout.row_y.front()<<" last_row_y="<<layout.row_y.back()
                 <<" back="<<layout.back_x<<","<<layout.back_y
                 <<" quality_source=requested_ini\n";
            log_line(model.str(),true);
        }
    }catch(...) {}
}
// Only the explicit loading trial collects this rolling history. Keep
// bounded metadata in RAM and write it only after the user presses F7.
struct TransitionTrace {
    transition_history::History history;
    unsigned marker=0;
    ULONGLONG marked=0,until=0,last_post_bucket=0;
    bool post_written=false;
    void emit(const transition_history::Bucket& b,const char* phase) noexcept {
        try {
            std::ostringstream line;
            line<<"transition_history=sample marker="<<marker<<" phase="<<phase
                <<" first_tick_ms="<<b.first<<" last_tick_ms="<<b.last
                <<" presents="<<b.presents<<" tip_presents="<<b.tip_presents
                <<" failed_presents="<<b.failed_presents<<" overflow="<<b.overflow;
            auto append=[&](const transition_history::Group& g) {
                line<<" group="<<(g.text?"text":"art")<<","<<g.known_loading<<","<<g.known_tip
                    <<","<<g.width<<"x"<<g.height<<","<<g.z<<","<<g.rhw
                    <<","<<g.bounds.l<<","<<g.bounds.t<<","<<g.bounds.r<<","<<g.bounds.b
                    <<","<<g.du<<","<<g.dv<<",0x"<<std::hex<<g.color<<std::dec<<","<<g.count;
            };
            for(unsigned i=0;i<b.text_count;++i)append(b.text[i]);
            for(unsigned i=0;i<b.art_count;++i)append(b.artwork[i]);
            line<<"\n";
            log_line(line.str(),false,false,false,true);
        }catch(...) {}
    }
    void flush(ULONGLONG now,bool force=false) noexcept {
        if(!until)return;
        // Write completed buckets incrementally; a later F7 closes an
        // overlapping capture cleanly before opening the next one.
        history.visit(marked,(std::min)(now,until),[&](const transition_history::Bucket& b){
            if(b.last<marked||(!force&&now/transition_history::interval_ms==b.first/transition_history::interval_ms))return;
            const auto slot=b.first/transition_history::interval_ms;
            if(post_written&&slot<=last_post_bucket)return;
            emit(b,"after");post_written=true;last_post_bucket=slot;
        });
        if(force||now>=until) {
            try{log_line("transition_history=end marker="+std::to_string(marker)+
                " tick_ms="+std::to_string(now)+"\n",false,false,false,true);}catch(...){}
            until=0;
        }
    }
    void mark(ULONGLONG now) noexcept {
        flush(now,true);++marker;marked=now;until=now+transition_history::after_ms;
        post_written=false;last_post_bucket=0;
        try {
            log_line("transition_history=mark marker="+std::to_string(marker)+
                " tick_ms="+std::to_string(now)+" before_ms=5000 after_ms=2000\n",false,false,false,true);
        }catch(...) {}
        history.visit(now>transition_history::before_ms?now-transition_history::before_ms:0,now,
                      [&](const transition_history::Bucket& b){emit(b,"before");});
    }
    void tick(ULONGLONG now,bool focused) noexcept {
        if(!focused){flush(now,true);history.reset();return;}
        // Check the previous slot only when a new bucket begins, or when
        // the post-marker interval ends.
        if(until&&(now/transition_history::interval_ms!=last_flush_slot||now>=until))flush(now);
        last_flush_slot=now/transition_history::interval_ms;
    }
    ULONGLONG last_flush_slot=0;
    void quad(ULONGLONG now,const ui_quad::Quad& q,const ui_quad::Bounds& b,
              int w,int h,bool known_loading,bool known_tip) noexcept {
        transition_history::Group group{};
        if(transition_history::describe(q,b,w,h,known_loading,known_tip,group))history.at(now).add(group);
    }
    void present(ULONGLONG now,bool success,bool tip) noexcept {
        auto& b=history.at(now);
        if(b.presents<1000000)++b.presents;
        if(tip&&b.tip_presents<1000000)++b.tip_presents;
        if(!success&&b.failed_presents<1000000)++b.failed_presents;
    }
};
thread_local TransitionTrace transition_trace;
// Separate quotas keep world draw traffic from consuming HUD observations.
struct Snapshot {
    ui_quad::ToggleKey key;
    ui_quad::CaptureBuckets quads;
    ui_quad::TextureTokens textures;
    ui_quad::CaptureSet<16> other;
    ui_quad::CaptureSet<32> combat_sequence;
    ui_quad::CaptureSet<96> pause_confirmation;
    ui_quad::CaptureSet<48> pause_confirmation_lower;
    ui_quad::CaptureSet<32> widget_samples;
    ui_quad::TextureTokens widget_tokens;
    unsigned number=0,manual_count=0,automatic_seen=0;
    ULONGLONG until=0;
    void finish() {
        if(!until)return;
        log_line("hud_capture=end id="+std::to_string(number)+
            " quad_samples="+std::to_string(quads.size())+
            " projected_samples="+std::to_string(quads.projected.size())+
            " large_samples="+std::to_string(quads.large.size())+
            " atlas_samples="+std::to_string(quads.atlas.size())+
            " small_samples="+std::to_string(quads.small.size())+
            " other_samples="+std::to_string(other.size())+
            " combat_sequence_samples="+std::to_string(combat_sequence.size())+
            " pause_confirmation_samples="+std::to_string(pause_confirmation.size())+
            " pause_confirmation_lower_samples="+std::to_string(pause_confirmation_lower.size())+
            " widget_samples="+std::to_string(widget_samples.size())+"\n",true);
        until=0;
    }
    void start(ULONGLONG now,const char* source) {
        finish();++number;quads.reset();textures.reset();other.reset();combat_sequence.reset();pause_confirmation.reset();pause_confirmation_lower.reset();widget_samples.reset();widget_tokens.reset();until=now+750;
        log_line("hud_capture=begin id="+std::to_string(number)+
            " tick_ms="+std::to_string(now)+" ui_enabled="+(ui_enabled()?"1":"0")+
            " source="+source+"\n",true);
    }
    void poll(bool focused,ULONGLONG now) {
        if(loading_trial_enabled())transition_trace.tick(now,focused);
        if(until&&(!focused||now>=until))finish();
        if(key.sample(focused,(GetAsyncKeyState(VK_F7)&0x8000)!=0,now)&&manual_count<8) {
            ++manual_count;start(now,"F7");
            if(loading_trial_enabled())transition_trace.mark(now);
        }
    }
    void auto_capture(unsigned anchor,bool focused,ULONGLONG now) {
        if(!focused||active(now)||anchor<1||anchor>4)return;
        const unsigned bit=1u<<(anchor-1);
        if(automatic_seen&bit)return;
        automatic_seen|=bit;
        start(now,anchor==1?"startup_tile_1":anchor==2?"startup_tile_2":anchor==3?"frontend_dialog_backdrop":"gameplay_height_meter");
    }
    bool active(ULONGLONG now) const {return until&&now<until;}
    int texture_token(void* d) noexcept {
        void* texture=nullptr;
        const auto hr=method<GetTexture>(d,60)(d,0,&texture);
        if(FAILED(hr))return -2;
        if(!texture)return 0;
        const int token=textures.token(reinterpret_cast<std::uintptr_t>(texture));
        method<ReleaseTexture>(texture,2)(texture);
        return token;
    }
} snapshot;
ui_quad::FrontendCarouselContext frontend_carousel;
thread_local ui_quad::FrontendCarouselContext sdl_menu_frame;
thread_local void* sdl_pause_frame_device=nullptr;
thread_local void* sdl_exit_frame_device=nullptr;
thread_local unsigned sdl_exit_frame_panels=0;
thread_local void* sdl_cinematic_frame_device=nullptr;
thread_local unsigned sdl_cinematic_frame_bands=0;
}
extern "C" HRESULT __cdecl SpiderMan2k2FixDrawUiQuad(void* d,UINT primitive,UINT count,
                                                    const void* vertices,UINT stride) {
    if(!d)return E_POINTER;
    const auto draw=method<Draw>(d,72);
    if(primitive!=5||count!=2||stride!=sizeof(ui_quad::Vertex)||!vertices) {
        if(stride==64)combat_panel_seen=false;
        // The second native path is observed only while capturing.
        // Never reinterpret or transform its vertex memory.
        if(stride==64&&snapshot.active(GetTickCount64())) {
            try {
                DWORD shader=0;
                const auto hr=method<GetShader>(d,77)(d,&shader);
                ui_quad::CaptureKey key{int(primitive),int(stride),int(count>65535?65535:count),
                    int(shader&0xffffu),int(shader>>16),FAILED(hr)?1:0,0};
                if(snapshot.other.insert(key)) {
                    std::ostringstream line;
                    line<<"hud_capture=other id="<<snapshot.number<<" primitive="<<primitive
                        <<" count="<<count<<" stride="<<stride<<" vertex_shader=0x"<<std::hex<<shader
                        <<" query_hr=0x"<<static_cast<unsigned long>(hr)<<std::dec<<" forwarded=1\n";
                    log_line(line.str(),true);
                }
            }catch(...) {}
        }
        return draw(d,primitive,count,vertices,stride);
    }
    const void* chosen=vertices;
    auto combo_action=combo_prompts::Action::none;
    auto combo_style=combo_prompts::Style::keyboard;
    bool submitted_loading_tip=false,submitted_loading_wait=false,submitted_pause_backdrop=false;
    unsigned submitted_exit_panel=0,submitted_cinematic_band=0;
    unsigned submitted_guide_matte=0,submitted_guide_arrow=0;
    unsigned submitted_loading_tile=0;
    ui_quad::Quad corrected{};
    try {
        const bool enabled=ui_enabled();
        static bool first=true;
        static ULONGLONG next_sample=0;
        static unsigned samples=0;
        DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
        const bool focused=pid==GetCurrentProcessId();
        const auto now=GetTickCount64();
        ensure_focus_observer(d,now);
        snapshot.poll(focused,now);
        // F8 no longer changes the session policy: native menu models
        // may keep their transform cached until the next menu construction.
        constexpr bool toggle=false;
        DWORD fvf=0;
        Viewport v{};
        if(SUCCEEDED(method<GetShader>(d,77)(d,&fvf))&&fvf==0x144&&
           SUCCEEDED(method<GetView>(d,41)(d,&v))&&v.x==0&&v.y==0&&
           v.width<=2048&&v.height<=2048) {
            widget_width=int(v.width);widget_height=int(v.height);
            if(focused&&frontend_geometry_enabled())observe_video_mode(d,now,snapshot.manual_count,v);
            ui_quad::Quad in{};
            std::memcpy(in.data(),vertices,sizeof(in));
            ui_quad::Bounds bounds{};
            const bool valid=ui_quad::bounds(in,bounds);
            if(valid&&video_lock_trial_enabled()&&video_locked_script&&frontend_geometry_enabled())
                 menu_title_evidence.observe(in,bounds,int(v.width),int(v.height));
             const bool mapped=enabled&&ui_quad::map(in,corrected,int(v.width),int(v.height));
            auto frontend_width=ui_quad::FrontendWidth::none;
            auto frontend_menu_text=ui_quad::FrontendMenuText::none;
            bool exit_seam_centered=false;
            auto frontend_detail=ui_quad::FrontendDetailText::none;
            const bool native_font_menu=global_font_menu_enabled();
            const auto recognition_bounds=native_font_menu&&valid?
                ui_quad::native_font_reference_bounds(bounds,int(v.width),int(v.height)):bounds;
            const bool loading_text=valid&&mapped&&
                (native_font_menu?ui_quad::native_font_loading_candidate(in,bounds,int(v.width),int(v.height)):
                    typography_enabled()&&ui_quad::enlarge_loading_text(in,corrected,bounds,int(v.width),int(v.height)));
            // The existing loading hint glyph predicate supplies a passive
            // signal. Never delay a draw, alter loading state or assume that
            // elapsed draw time is the same as actual readable display time.
            const bool tip_draw=loading_text&&ui_quad::combat_depth(in,.0000499148f,499167.f);
            submitted_loading_tip=tip_draw&&loading_trial_enabled();
            if(valid&&loading_trial_enabled()) {
                submitted_loading_wait=loading_text&&!tip_draw;
                submitted_loading_tile=loading_frame_evidence::tile(in,bounds,int(v.width),int(v.height));
            }
            if(valid&&focused&&loading_trial_enabled())transition_trace.quad(now,in,bounds,int(v.width),int(v.height),loading_text,tip_draw);
            if((typography_enabled()||native_font_menu)&&loading_tip_reports<16) {
                const auto timing=loading_tip_tracker.sample(now,focused,tip_draw);
                if(timing.ended) {
                    ++loading_tip_reports;
                    log_line("loading_tip_observation=ended first_tick_ms="+std::to_string(timing.first)+
                        " last_tick_ms="+std::to_string(timing.last)+
                        " observed_span_ms="+std::to_string(timing.last-timing.first)+
                        " gap_threshold_ms=250\n",true);
                }
            }
            const bool startup_notice_text=valid&&mapped&&typography_enabled()&&
                !frontend_geometry_enabled()&&ui_quad::enlarge_startup_notice_text(in,corrected,bounds,int(v.width),int(v.height));
            if(valid&&enabled&&frontend_geometry_enabled()) {
                frontend_carousel.observe(in,bounds,int(v.width),int(v.height));
                sdl_menu_frame.observe(in,bounds,int(v.width),int(v.height));
            }else frontend_carousel.reset();
            // Returning from setup leaves the shorter native matte.
            // Capture the narrow title/body layers separately before
            // attempting any font substitution or global scaling.
            if(valid&&enabled&&frontend_geometry_enabled()&&
               frontend_carousel.compact_submenu()&&compact_font_reports<compact_font_seen.size()&&
               bounds.l>=0&&bounds.r<=v.width&&bounds.t>=.04f*v.height&&bounds.b<=.78f*v.height&&
               bounds.b-bounds.t>=.012f*v.height&&bounds.b-bounds.t<=.065f*v.height&&
               bounds.r-bounds.l<=.06f*v.width&&
               (ui_quad::detail_glyph(in,bounds,34.f/512,true)||
                ui_quad::detail_glyph(in,bounds,41.f/512,true))) {
                std::ostringstream line;
                line<<"compact_setup_font z="<<in[0].z<<" rhw="<<in[0].rhw
                    <<" bounds="<<bounds.l<<","<<bounds.t<<","<<bounds.r<<","<<bounds.b
                    <<" uv0="<<in[0].u<<","<<in[0].v<<" uv3="<<in[3].u<<","<<in[3].v
                    <<" diffuse=0x"<<std::hex<<in[0].diffuse<<std::dec;
                const auto msg=line.str();
                if(std::find(compact_font_seen.begin(),compact_font_seen.begin()+compact_font_reports,msg)==
                   compact_font_seen.begin()+compact_font_reports) {
                    compact_font_seen[compact_font_reports++]=msg;
                    log_line(msg+"\n",false,false,true);
                }
            }
            // The measured title precedes all menu body glyphs. Use the
            // last presented title, not a fully revealed native menu.
            if(enabled&&frontend_geometry_enabled()&&video_locked_script) {
                using namespace video_information_render;
                const int w=int(v.width),h=int(v.height);
                if(valid) {
                    if(backdrop(in,bounds,w,h)) {
                        video_page_frame.begin(w,h);
                        if(menu_title_context.video(frontend_carousel.submenu())&&!video_signature_reported) {
                            video_signature_reported=true;
                            log_line("video_information_signature=matched mode=previous_presented_title\n",true);
                        }
                    }
                    if(video_page_frame.width!=w||video_page_frame.height!=h)video_page_frame.reset();
                    const auto bit=arrow(in,bounds,w,h);
                    if(bit) {
                        video_page_frame.note_arrow(bit);
                        if(mapped&&menu_title_context.video(frontend_carousel.submenu())&&latest_video_sample.available&&
                           latest_video_sample.surface.width==v.width&&latest_video_sample.surface.height==v.height)
                            return S_OK;
                    }
                    video_page_frame.note_label(label_bits(in,bounds,w,h));
                    if(mapped&&menu_title_context.video(frontend_carousel.submenu())&&body_glyph(in,recognition_bounds,w,h)) {
                        if(!video_page_frame.drawn) {
                            auto quads=page(latest_video_sample,w,h,in[0]);
                            if(!quads.empty()) {
                                bool ok=true;
                                for(const auto& quad:quads)
                                    if(FAILED(draw(d,primitive,count,quad.data(),stride))){ok=false;break;}
                                video_page_frame.drawn=ok;
                                if(ok&&video_page_reports<4) {
                                    ++video_page_reports;
                                    log_line("video_information_render=drawn rows=7 viewport="+
                                        std::to_string(w)+"x"+std::to_string(h)+" glyphs="+
                                        std::to_string(quads.size())+" back=escape native_atlas=1\n",true);
                                }
                            }
                        }
                        if(video_page_frame.drawn)return S_OK;
                    }
                }
            }else video_page_frame.reset();
            if(valid&&enabled&&frontend_geometry_enabled()&&compact_mouse_menu&&video_locked_script&&
               guide_native_rows_hidden) {
                const int w=int(v.width),h=int(v.height);
                if(guide_device!=d){guide_frame.reset();guide_device=d;}
                submitted_guide_matte=controller_guide::matte(in,bounds,w,h);
                submitted_guide_arrow=controller_guide::selector_arrow(in,bounds,w,h);
                const std::string_view title(menu_title_evidence.title.data());
                constexpr std::string_view controller_title="CONTROLLER?SETUP";
                const bool current_guide=title==controller_title;
                const bool title_continuing=previous_guide_title&&
                    title.size()<=controller_title.size()&&controller_title.substr(0,title.size())==title;
                // The exact controller selector arrows are obsolete in
                // automatic mode. Retain their recognition as evidence,
                // but do not submit the decorative arrow draw.
                if(native_font_menu&&submitted_guide_arrow&&
                   (guide_frame.mattes==3||current_guide||title_continuing)) {
                    guide_frame.arrows|=submitted_guide_arrow;
                    return S_OK;
                }
                // In the global profile the selector's show() calls
                // are disabled in the authenticated script. Draw from
                // the last verified title glyph instead: the title uses
                // the same native 512x512 atlas, and remains present
                // even though the old footer is no longer submitted.
                if(native_font_menu&&!guide_frame.drawn&&current_guide&&
                   ui_quad::combat_depth(in,.0000816667f,81666.8f)) {
                    const auto family=controller_guide::family(sdl3_runtime::selected_vendor());
                    const auto body=controller_guide::page(family,w,h,in[0]);
                    const auto footer=controller_guide::footer_page(family,w,h,in[0],true);
                    if(!body.empty()&&!footer.empty()) {
                        bool ok=true;
                        for(const auto& q:body)if(FAILED(draw(d,primitive,count,q.data(),stride))){ok=false;break;}
                        if(ok)for(const auto& q:footer)if(FAILED(draw(d,primitive,count,q.data(),stride))){ok=false;break;}
                        guide_frame.drawn=ok;
                        if(ok&&guide_reports<12) {
                            ++guide_reports;
                            log_line(std::string("controller_guide_render=drawn family=")+controller_guide::name(family)+
                                " rows=13 native_atlas=1 footer_arrows=hidden source=title_atlas\n",false,false,true);
                        }
                    }
                }
                // Legacy trial still uses the original footer as its
                // atlas trigger. Keep that reference path unchanged.
                const bool guide_owned=guide_frame.ready()||
                    (native_font_menu&&guide_frame.mattes==3&&(current_guide||title_continuing));
                if(guide_owned) {
                    if(controller_guide::footer_glyph(in,recognition_bounds,w,h)) {
                        if(!guide_frame.drawn) {
                            const auto family=controller_guide::family(sdl3_runtime::selected_vendor());
                            auto body=controller_guide::page(family,w,h,in[0]);
                            auto footer=controller_guide::footer_page(family,w,h,in[0],native_font_menu);
                            if(!body.empty()&&!footer.empty()) {
                                bool ok=true;
                                for(const auto& q:body)if(FAILED(draw(d,primitive,count,q.data(),stride))){ok=false;break;}
                                if(ok)for(const auto& q:footer)if(FAILED(draw(d,primitive,count,q.data(),stride))){ok=false;break;}
                                guide_frame.drawn=ok;
                                if(ok&&guide_reports<12) {
                                    ++guide_reports;
                                    log_line(std::string("controller_guide_render=drawn family=")+controller_guide::name(family)+
                                        " rows=13 native_atlas=1 footer_arrows="+(native_font_menu?"hidden":"preserved")+"\n",false,false,true);
                                }
                            }
                        }
                        if(guide_frame.drawn)return S_OK;
                    }
                    // Native rows are hidden at the script's controller
                    // entry. Do not mask central glyphs by geometry:
                    // any unexpected draws are reported, not discarded.
                    if(bounds.t>=.20f*h&&bounds.b<=.78f*h&&
                       bounds.b-bounds.t>=.008f*h&&bounds.b-bounds.t<=.045f*h&&
                       bounds.r-bounds.l<=.09f*w&&guide_forward_reports<guide_forward_seen.size()) {
                        std::ostringstream line;
                        line<<"controller_guide_forwarded_glyph drawn="<<guide_frame.drawn
                            <<" z="<<in[0].z<<" rhw="<<in[0].rhw
                            <<" bounds="<<bounds.l<<","<<bounds.t<<","<<bounds.r<<","<<bounds.b
                            <<" uv0="<<in[0].u<<","<<in[0].v<<" uv3="<<in[3].u<<","<<in[3].v
                            <<" diffuse=0x"<<std::hex<<in[0].diffuse<<std::dec;
                        const auto msg=line.str();
                        if(std::find(guide_forward_seen.begin(),guide_forward_seen.begin()+guide_forward_reports,msg)==
                           guide_forward_seen.begin()+guide_forward_reports) {
                            guide_forward_seen[guide_forward_reports++]=msg;
                            log_line(msg+"\n",false,false,true);
                        }
                    }
                }
            }
            if(valid&&enabled&&frontend_geometry_enabled()) {
                submitted_exit_panel=ui_quad::exit_dialog_panel(in,bounds,int(v.width),int(v.height));
                if(video_information_render::backdrop(in,bounds,int(v.width),int(v.height)))control_options_arrows=0;
                control_options_arrows|=ui_quad::control_options_arrow(in,bounds,int(v.width),int(v.height));
            }else if(!frontend_geometry_enabled())control_options_arrows=0;
            if(valid&&mapped&&frontend_geometry_enabled()) {
                const auto current_title=std::string_view(menu_title_evidence.title.data());
                // Never run the generic per-glyph body enlargement over
                // the shared Keyboard/Controller Setup widgets. In the
                // parent page the native source already scales the whole
                // text widget, before any glyph is submitted.
                const bool control_family=guide_native_rows_hidden&&
                    video_information_render::control_family_guard(current_title,previous_control_family,
                        frontend_carousel.compact_submenu(),frontend_carousel.seen());
                const bool native_body=control_family&&
                    (controls_native_font||current_title!="CONTROL?OPTIONS");
                const bool title_quad=ui_quad::combat_depth(in,.0000816667f,81666.8f);
                // The native global font path already compensates the canvas.
                // Do not reapply any legacy per-glyph transforms in this mode.
                if(typography_enabled()) {
                frontend_width=ui_quad::restore_frontend_width(in,corrected,bounds,int(v.width),int(v.height));
                if(frontend_width==ui_quad::FrontendWidth::none&&(!native_body||title_quad)) {
                    if(!native_body&&ui_quad::enlarge_compact_vibration(in,corrected,bounds,int(v.width),int(v.height),
                            compact_mouse_menu&&menu_title_context.controls(frontend_carousel.submenu()))) {
                        frontend_menu_text=ui_quad::FrontendMenuText::entry;
                    }
                    else if(!native_body&&ui_quad::enlarge_control_options_label(in,corrected,bounds,int(v.width),int(v.height),
                            menu_title_context.controls(frontend_carousel.submenu())?3u:control_options_arrows,
                            !frontend_carousel.seen())) {
                        frontend_menu_text=ui_quad::FrontendMenuText::entry;
                    }
                    else frontend_menu_text=ui_quad::enlarge_frontend_menu_text(in,corrected,bounds,int(v.width),int(v.height),
                        frontend_carousel.seen(),frontend_carousel.legacy_submenu());
                }
                if(!native_body&&frontend_width==ui_quad::FrontendWidth::none&&frontend_menu_text==ui_quad::FrontendMenuText::none)
                    frontend_detail=ui_quad::enlarge_frontend_detail(in,corrected,bounds,int(v.width),int(v.height),frontend_carousel.legacy_submenu());
                }
                exit_seam_centered=ui_quad::center_exit_seam(in,corrected,bounds,int(v.width),int(v.height));
            }
            if(valid&&enabled&&typography_enabled()) {
                const auto anchor=ui_quad::frontend_capture_anchor(in,bounds,int(v.width),int(v.height));
                if(anchor!=3||frontend_geometry_enabled())snapshot.auto_capture(anchor,focused,now);
            }
            const bool gameplay_objective_text=valid&&mapped&&typography_enabled()&&
                !frontend_geometry_enabled()&&ui_quad::enlarge_gameplay_objective(in,corrected,bounds,int(v.width),int(v.height));
            if(valid&&enabled&&typography_enabled()&&!frontend_geometry_enabled()&&
               ui_quad::gameplay_capture_anchor(in,bounds,int(v.width),int(v.height)))
                snapshot.auto_capture(4,focused,now);
            const bool pause_confirmation_border=valid&&mapped&&combat_geometry_enabled()&&
                !frontend_geometry_enabled()&&ui_quad::pause_confirmation_vertical(in,corrected,bounds,int(v.width),int(v.height));
            if(valid&&enabled&&combat_geometry_enabled()&&!frontend_geometry_enabled()) {
                submitted_cinematic_band=ui_quad::cinematic_band(in,bounds,int(v.width),int(v.height));
                if(ui_quad::combat_pause_backdrop(in,bounds,int(v.width),int(v.height))) {
                    pause_confirmation_seen=false;
                    submitted_pause_backdrop=true;
                }
                if(ui_quad::pause_confirmation_panel(in,bounds,int(v.width),int(v.height)))
                    pause_confirmation_seen=true;
            }else pause_confirmation_seen=false;
            const bool pause_confirmation_text=valid&&mapped&&pause_confirmation_seen&&typography_enabled()&&
                ui_quad::enlarge_pause_confirmation_text(in,corrected,bounds,int(v.width),int(v.height));
            const bool pause_confirmation_buttons=valid&&mapped&&pause_confirmation_seen&&typography_enabled()&&
                ui_quad::enlarge_pause_confirmation_buttons(in,corrected,bounds,int(v.width),int(v.height));
            bool combat_width_restored=false,combat_spacing_applied=false,combat_brightened=false;
            if(valid&&enabled&&combat_geometry_enabled()) {
                if(ui_quad::combat_pause_backdrop(in,bounds,int(v.width),int(v.height)))
                    combat_panel_seen=false;
                if(ui_quad::combat_panel(in,bounds,int(v.width),int(v.height)))
                    combat_panel_seen=true;
                if(mapped&&combat_panel_seen&&native_font_menu&&!frontend_geometry_enabled()) {
                    combo_action=combo_prompts::recognize(in,bounds,int(v.width),int(v.height));
                    combo_prompts::align_sequence(in,corrected,bounds,int(v.width),int(v.height));
                    if(combo_action!=combo_prompts::Action::none)combo_style=sdl3_runtime::prompt_style();
                }
                if(mapped&&combat_panel_seen&&typography_enabled()) {
                    combat_width_restored=ui_quad::restore_combat_button_width(in,corrected,bounds,int(v.width),int(v.height));
                    combat_spacing_applied=ui_quad::spread_combat_sequence(in,corrected,bounds,int(v.width),int(v.height));
                    if(combat_contrast_enabled())
                        combat_brightened=ui_quad::brighten_combat_available(in,corrected,bounds,int(v.width),int(v.height));
                }
                if(combat_width_restored&&combat_geometry_samples<8) {
                    ++combat_geometry_samples;
                    ui_quad::Bounds output{};
                    ui_quad::bounds(corrected,output);
                    std::ostringstream line;
                    line<<"combat_icon_geometry=restored viewport="<<v.width<<"x"<<v.height
                        <<" native_size="<<bounds.r-bounds.l<<","<<bounds.b-bounds.t
                        <<" output_size="<<output.r-output.l<<","<<output.b-output.t<<"\n";
                    log_line(line.str(),false,false,true);
                }
            }else combat_panel_seen=false;
            if(mapped)chosen=corrected.data();
            if(snapshot.active(now)&&valid) {
                const auto family=ui_quad::capture_family(in,bounds,int(v.width),int(v.height));
                const int texture=snapshot.texture_token(d);
                const auto key=ui_quad::capture_key(in,bounds,mapped,texture);
                // Independent quota: the ordinary atlas capture can fill
                // with attack label glyphs before punctuation is reached.
                float column_anchor=0;
                if(combat_panel_seen&&ui_quad::combat_sequence_column(in,bounds,int(v.width),int(v.height),column_anchor)&&
                   snapshot.combat_sequence.insert(key)) {
                    ui_quad::Bounds output=bounds;
                    if(mapped)ui_quad::bounds(corrected,output);
                    std::ostringstream line;
                    line<<"combat_sequence_sample=quad id="<<snapshot.number<<" texture="<<texture
                        <<" input="<<bounds.l<<","<<bounds.t<<","<<bounds.r<<","<<bounds.b
                        <<" output="<<output.l<<","<<output.t<<","<<output.r<<","<<output.b
                        <<" uv0="<<in[0].u<<","<<in[0].v<<" uv3="<<in[3].u<<","<<in[3].v
                        <<" spacing="<<combat_spacing_applied<<" width_restored="<<combat_width_restored
                        <<" diffuse_in=0x"<<std::hex<<in[0].diffuse<<" diffuse_out=0x"
                        <<(mapped?corrected[0].diffuse:in[0].diffuse)<<std::dec<<"\n";
                    log_line(line.str(),true);
                }
                const bool confirmation_atlas=combat_geometry_enabled()&&!frontend_geometry_enabled()&&
                    ui_quad::pause_confirmation_atlas(in,bounds,int(v.width),int(v.height));
                const bool lower_atlas=confirmation_atlas&&ui_quad::pause_confirmation_lower_atlas(in,bounds,int(v.width),int(v.height));
                if(lower_atlas?snapshot.pause_confirmation_lower.insert(key):
                   confirmation_atlas?snapshot.pause_confirmation.insert(key):snapshot.quads.insert(family,key)) {
                ui_quad::Bounds output=bounds;
                if(mapped)ui_quad::bounds(corrected,output);
                std::ostringstream line;
                line<<"hud_capture=quad id="<<snapshot.number<<" viewport="<<v.width<<"x"<<v.height
                    <<" family="<<(lower_atlas?"pause_confirmation_lower_atlas":confirmation_atlas?"pause_confirmation_atlas":ui_quad::family_name(family))<<" texture="<<texture
                    <<" mapped="<<mapped<<" projected="<<ui_quad::protected_projection_candidate(in)
                    <<" z="<<in[0].z<<" rhw="<<in[0].rhw
                    <<" input="<<bounds.l<<","<<bounds.t<<","<<bounds.r<<","<<bounds.b
                    <<" output="<<output.l<<","<<output.t<<","<<output.r<<","<<output.b
                    <<" uv0="<<in[0].u<<","<<in[0].v<<" uv3="<<in[3].u<<","<<in[3].v
                    <<" aspect_in="<<(bounds.r-bounds.l)/(bounds.b-bounds.t)
                    <<" aspect_out="<<((output.b>output.t)?(output.r-output.l)/(output.b-output.t):0.f)
                    <<" diffuse=0x"<<std::hex<<in[0].diffuse<<std::dec
                    <<" frontend_width="<<(frontend_width==ui_quad::FrontendWidth::glyph?"glyph":frontend_width==ui_quad::FrontendWidth::frame?"frame":"none")
                    <<" frontend_menu_text="<<(frontend_menu_text==ui_quad::FrontendMenuText::title?"title":frontend_menu_text==ui_quad::FrontendMenuText::entry?"entry":"none")
                    <<" pause_confirmation_buttons="<<pause_confirmation_buttons
                    <<" pause_confirmation_text="<<pause_confirmation_text
                    <<" pause_confirmation_border="<<pause_confirmation_border
                    <<" loading_text="<<loading_text
                    <<" frontend_detail="<<(frontend_detail==ui_quad::FrontendDetailText::prompt?"prompt":frontend_detail==ui_quad::FrontendDetailText::statistic?"statistic":"none")
                    <<" gameplay_objective_text="<<gameplay_objective_text
                    <<" startup_notice_text="<<startup_notice_text
                    <<" frontend_carousel="<<frontend_carousel.seen()
                    <<" frontend_stable_submenu="<<frontend_carousel.submenu()
                    <<" exit_seam_centered="<<exit_seam_centered
                    <<" combat_width_restored="<<combat_width_restored
                    <<" combat_spacing_applied="<<combat_spacing_applied<<" combat_brightened="<<combat_brightened
                    <<" diffuse_out=0x"<<std::hex<<(mapped?corrected[0].diffuse:in[0].diffuse)<<std::dec<<"\n";
                log_line(line.str(),true);
                }
            }
            if(now>=next_sample||toggle) {samples=0;next_sample=now+8000;}
            if(first||samples<4) {
                std::ostringstream line;
                line<<"ui_quad_test=sample enabled="<<enabled<<" toggle="<<toggle
                    <<" viewport="<<v.width<<"x"<<v.height<<" fvf=0x"<<std::hex<<fvf<<std::dec
                    <<" mapped="<<mapped<<" valid="<<valid
                    <<" protected_projection_candidate="<<ui_quad::protected_projection_candidate(in)
                    <<" z="<<in[0].z
                    <<" rhw="<<in[0].rhw<<" bounds="<<bounds.l<<","<<bounds.t<<","<<bounds.r<<","<<bounds.b<<"\n";
                log_line(line.str());first=false;++samples;
            }
        }
    }catch(...) {chosen=vertices;combo_action=combo_prompts::Action::none;submitted_loading_tip=false;submitted_loading_wait=false;submitted_loading_tile=0;submitted_pause_backdrop=false;submitted_exit_panel=0;submitted_cinematic_band=0;submitted_guide_matte=0;submitted_guide_arrow=0;}
    HRESULT result=E_FAIL;
    bool combo_drawn=false;
    if(combo_action!=combo_prompts::Action::none&&combo_style!=combo_prompts::Style::keyboard&&chosen!=vertices) {
        combo_drawn=draw_combo_prompt(d,draw,primitive,count,stride,corrected,combo_action,combo_style,result);
        if(combo_drawn&&SUCCEEDED(result)&&combo_prompt_reports<40) {
            ++combo_prompt_reports;
            try {log_line(std::string("combat_prompt=drawn family=")+combo_prompts::name(combo_style)+
                " action="+std::to_string(static_cast<unsigned>(combo_action))+
                " native_sequence=preserved native_tint=preserved\n",false,false,true);}catch(...){}
        } else if(!combo_drawn&&combo_texture_failures<8) {
            ++combo_texture_failures;
            try {log_line("combat_prompt=fallback reason=texture_or_draw_guard\n",false,false,true);}catch(...){}
        }
    }
    if(!combo_drawn)result=draw(d,primitive,count,chosen,stride);
    if(SUCCEEDED(result)&&guide_device==d) {
        guide_frame.mattes|=submitted_guide_matte;
        guide_frame.arrows|=submitted_guide_arrow;
    }
    if(submitted_pause_backdrop&&SUCCEEDED(result))sdl_pause_frame_device=d;
    if(submitted_cinematic_band&&SUCCEEDED(result)) {
        if(sdl_cinematic_frame_device!=d)sdl_cinematic_frame_bands=0;
        sdl_cinematic_frame_device=d;
        sdl_cinematic_frame_bands|=submitted_cinematic_band;
    }
    if(submitted_exit_panel&&SUCCEEDED(result)) {
        if(sdl_exit_frame_device!=d)sdl_exit_frame_panels=0;
        sdl_exit_frame_device=d;
        sdl_exit_frame_panels|=submitted_exit_panel;
    }
    if((submitted_loading_tip||submitted_loading_wait||submitted_loading_tile)&&SUCCEEDED(result))
        loading_frame.submit(d,GetTickCount64(),submitted_loading_tip,submitted_loading_wait,submitted_loading_tile);
    return result;
}

// Keep title ownership tied to a successfully presented native frame.
void observe_presented_menu_title(bool presented) noexcept {
    // Identify native submenu ownership before hiding any legacy
    // setup rows. Use a separate bounded, deduplicated trace.
    if(presented&&video_locked_script&&compact_mouse_menu&&frontend_carousel.submenu()) {
        try {
            static std::array<std::string,32> seen{};
            static unsigned used=0;
            const std::string title=menu_title_evidence.title.data();
            if(title.size()>=4&&used<seen.size()&&
               std::find(seen.begin(),seen.begin()+used,title)==seen.begin()+used) {
                seen[used++]=title;
                log_line("controller_guide_title="+title+" family="+
                    controller_guide::name(controller_guide::family(sdl3_runtime::selected_vendor()))+
                    " native_ui_unchanged=1\n",false,false,true);
            }
        }catch(...){}
    }
    if(presented&&guide_native_rows_hidden&&
       std::string_view(menu_title_evidence.title.data())=="KEYBOARD?SETUP") {
        try {
            static thread_local std::array<std::uint32_t,19> previous{};
            static thread_local bool seen=false;
            static thread_local unsigned reports=0;
            const auto base=reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
            std::array<std::uint32_t,19> live{};
            SIZE_T got=0;
            if(base==0x400000u&&reports<12&&ReadProcessMemory(GetCurrentProcess(),
               reinterpret_cast<const void*>(base+0x4fb868),live.data(),sizeof(live),&got)&&got==sizeof(live)&&
               std::all_of(live.begin(),live.end(),[](auto id){return id<=105;})) {
                if(!seen||live!=previous) {
                    seen=true;previous=live;++reports;
                    std::ostringstream line;line<<"keyboard_live_bindings=";
                    for(std::size_t i=0;i<live.size();++i)line<<(i?",":"")<<live[i];
                    line<<"\n";log_line(line.str(),false,false,true);
                }
            }
        }catch(...){}
    }
    previous_guide_title=presented&&guide_native_rows_hidden&&
        std::string_view(menu_title_evidence.title.data())=="CONTROLLER?SETUP";
    previous_control_family=presented&&guide_native_rows_hidden&&!frontend_carousel.seen()&&
        video_information_render::control_family_guard(menu_title_evidence.title.data(),false,
            frontend_carousel.compact_submenu(),false);
    menu_title_context.present(menu_title_evidence.title.data(),frontend_carousel.submenu(),
        presented&&video_lock_trial_enabled()&&video_locked_script);
    menu_title_evidence={};
}

// Explicit loading-screen trial. Observe the native Present result;
// hold its last frame before teardown without replaying loader operations.
// Release to native message handling on focus/device loss or queued events.
namespace {
using LoadingPresent=HRESULT (WINAPI*)(void*,const RECT*,const RECT*,HWND,const RGNDATA*);
using LoadingCooperative=HRESULT (WINAPI*)(void*);
bool loading_window_focused(HWND window) noexcept {
    if(!window||!IsWindow(window)||IsIconic(window)||GetForegroundWindow()!=window)return false;
    DWORD pid=0;
    return GetWindowThreadProcessId(window,&pid)==GetCurrentThreadId()&&pid==GetCurrentProcessId();
}
}
// Movie-specific draws may precede the ordinary UI Present observer.
void sdl3_runtime::observe_movie_draw(void* device) noexcept {
    if(!device||!movie_active())return;
    ensure_focus_observer(device,GetTickCount64());
    observe(loading_window_focused(observed_focus_window),MenuContext::movie,sdl_report);
}
extern "C" HRESULT __cdecl SpiderMan2k2FixLoadingPresent(void* d,const RECT* source,
    const RECT* dest,HWND override_window,const RGNDATA* dirty) {
    if(!d)return E_POINTER;
    const HRESULT result=method<LoadingPresent>(d,15)(d,source,dest,override_window,dirty);
    observe_presented_menu_title(result==S_OK);
    if(!combo_atlas_used||result!=S_OK||combo_atlas_device!=d)release_combo_atlas();
    combo_atlas_used=false;
    // Require current-frame combat panel evidence in the new profile.
    if(global_font_menu_enabled())combat_panel_seen=false;
    guide_frame.reset();guide_device=nullptr;
    // Also cover native SetCursor calls between window messages.
    if(cursor_policy_window&&result==S_OK)hide_game_cursor(cursor_policy_window);
    if(!loading_trial_enabled())return result;
    auto& state=loading_frame;
    ++state.serial;
    const auto now=GetTickCount64();
    const auto window=observed_focus_window;
    using loading_frame_evidence::Kind;
    const bool focused=loading_window_focused(window);
    const bool sdl_frontend=result==S_OK&&(sdl_menu_frame.seen()||sdl_menu_frame.submenu());
    const bool sdl_pause=result==S_OK&&sdl_pause_frame_device==d;
    const bool sdl_exit=result==S_OK&&sdl_exit_frame_device==d&&sdl_exit_frame_panels==3&&
        frontend_geometry_enabled();
    const bool cinematic_bands=result==S_OK&&focused&&sdl_cinematic_frame_device==d&&sdl_cinematic_frame_bands==3;
    sdl_cinematic_frame_device=nullptr;sdl_cinematic_frame_bands=0;
    sdl_exit_frame_device=nullptr;sdl_exit_frame_panels=0;
    sdl_menu_frame.reset();
    sdl_pause_frame_device=nullptr;
    const bool valid=result==S_OK&&state.submitted_device==d&&
        now>=state.submitted&&now-state.submitted<=250&&
        (!override_window||override_window==window)&&focused;
    const auto kind=valid?state.evidence.kind():Kind::none;
    // A verified gameplay script plan is necessary for Start outside
    // menus. Suppress Start during recognized loading frames and
    // their active hold. The native runtime additionally requires
    // the non-arbitrated controller update for gameplay.
    const bool sdl_gameplay=result==S_OK&&combat_geometry_enabled()&&
        !frontend_geometry_enabled()&&kind==Kind::none&&!state.active;
    const auto sdl_context=sdl3_runtime::movie_active()?sdl3_runtime::MenuContext::movie:
        kind!=Kind::none?sdl3_runtime::MenuContext::loading:
        sdl_exit?sdl3_runtime::MenuContext::exit_dialog:
        sdl_frontend?sdl3_runtime::MenuContext::frontend:
        sdl_pause?sdl3_runtime::MenuContext::pause:
        sdl_gameplay?sdl3_runtime::MenuContext::gameplay:sdl3_runtime::MenuContext::none;
    sdl3_runtime::observe(focused&&result==S_OK,sdl_context,sdl_report,
        cinematic_bands&&kind==Kind::none&&!sdl_frontend&&!sdl_pause&&!sdl_exit&&
        sdl_context!=sdl3_runtime::MenuContext::movie);
    try{snapshot.poll(focused,now);}catch(...){}
    if(focused)transition_trace.present(now,result==S_OK,kind==Kind::tip);
    state.evidence.reset();state.submitted_device=nullptr;
    if(kind==Kind::none){state.clear();return result;}
    // Do not count illustration-only time toward a newly appearing tip.
    if(!state.active||state.kind!=kind||state.device!=d||state.window!=window||now<state.last||now-state.last>250) {
        state.session.begin(loading_durations().duration(kind==Kind::tip));state.active=true;state.device=d;state.window=window;
    }
    state.kind=kind;
    state.last=now;
    state.session.sample(now,true,true,false,false);
    return result;
}
extern "C" void __cdecl SpiderMan2k2FixLoadingFinal(void* owner) {
    using Refresh=void (__thiscall*)(void*);
    const auto image=reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    const auto refresh=reinterpret_cast<Refresh>(image+0x1c2050);
    auto& state=loading_frame;
    const auto previous_serial=state.serial;
    refresh(owner);
    if(!loading_trial_enabled())return;
    const auto started=GetTickCount64();
    const auto prior=state.session.readable_ms();
    using loading_frame_evidence::Kind;
    const auto minimum=state.kind==Kind::none?0u:loading_durations().duration(state.kind==Kind::tip);
    const char* reason="no_presented_loading_frame";
    // The verified last native refresh is followed by teardown. Subsequent
    // finalization runs normally; a confirmation only ends our reading hold.
    if(state.active&&state.serial!=previous_serial&&state.device&&
       started>=state.last&&started-state.last<=250) {
        reason=minimum==0?"disabled":"deadline";
        while(minimum!=0) {
            const auto now=GetTickCount64();
            const bool focused=loading_window_focused(state.window);
            try{snapshot.poll(focused,now);}catch(...){}
            if(!focused){reason="focus_lost";break;}
            if(method<LoadingCooperative>(state.device,3)(state.device)!=S_OK){reason="device_unavailable";break;}
            // No Present calls occur during the bounded final hold.
            // Poll the selected gamepad here, without pumping messages.
            sdl3_runtime::observe(true,sdl3_runtime::MenuContext::loading,sdl_report);
            const bool pad_confirm=sdl3_runtime::loading_confirm_down();
            const bool confirm=(GetAsyncKeyState(VK_RETURN)&0x8000)||(GetAsyncKeyState(VK_SPACE)&0x8000)||pad_confirm;
            const auto decision=state.session.sample(now,true,true,true,confirm);
            if(decision==loading_tip_timing::Decision::continue_automatic){reason="minimum_reached";break;}
            if(decision==loading_tip_timing::Decision::continue_confirmed){reason=pad_confirm?"confirmed_gamepad":"confirmed";break;}
            if(now<started||now-started>=minimum)break;
            // Do not swallow WM_CLOSE/WM_QUIT or dispatch callbacks
            // reentrantly while the game is still in its native loader.
            if(HIWORD(GetQueueStatus(QS_ALLINPUT))!=0){reason="pending_messages";break;}
            const auto wait=MsgWaitForMultipleObjectsEx(0,nullptr,20,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
            if(wait==WAIT_FAILED){reason="wait_failed";break;}
        }
    }
    if(state.reports<16) {
        ++state.reports;
        try {
            log_line("loading_read_hold="+std::string(reason)+
                " target_ms="+std::to_string(minimum)+
                " prior_presented_ms="+std::to_string(prior)+
                " readable_ms="+std::to_string(state.session.readable_ms())+
                " held_ms="+std::to_string(GetTickCount64()-started)+
                " mode=last_presented_frame content="+(state.kind==Kind::tip?"tip":state.kind==Kind::illustrated?"illustrated":"none")+
                " tick_ms="+std::to_string(GetTickCount64())+"\n",true);
        }catch(...) {}
    }
    state.clear();
}

// The original widget transform at RVA 0x3c0720 reads only normalized x/y
// (+0x3c/+0x40) and two depth fields (+0x158/+0x15c) from its first argument.
// It never writes to the widget. Supply a private aligned copy of precisely
// those inputs; keep the original orientation matrix and destination intact.
extern "C" void __cdecl SpiderMan2k2FixWidgetTransform(const void* widget,const void* rotation,void* output) {
    using Transform=void (__cdecl*)(const void*,const void*,void*);
    const auto image=reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    const auto original=reinterpret_cast<Transform>(image+0x3c0720);
    if(!widget||!rotation||!output) {original(widget,rotation,output);return;}
    const auto* bytes=static_cast<const unsigned char*>(widget);
    alignas(4) std::array<unsigned char,0x160> copy{};
    std::memcpy(copy.data()+0x3c,bytes+0x3c,8);
    std::memcpy(copy.data()+0x158,bytes+0x158,8);
    float x=0,y=0,ox=0,oy=0;
    std::memcpy(&x,copy.data()+0x3c,4);std::memcpy(&y,copy.data()+0x40,4);
    const bool mapped=ui_enabled()&&ui_quad::map_anchor(x,y,widget_width,widget_height,ox,oy);
    if(mapped) {
        std::memcpy(copy.data()+0x3c,&ox,4);std::memcpy(copy.data()+0x40,&oy,4);
    }
    original(mapped?static_cast<const void*>(copy.data()):widget,rotation,output);
    // Verified US 1.3 compass constructor creates a child entity widget
    // named interface-compass_shell. Require its exact parent relationship,
    // both native types and the observed HUD anchor before the trial.
    // Read only the small object fields identified in the constructors.
    bool compass_owned=false,compass_narrowed=false;
    if(mapped&&combat_geometry_enabled()&&!frontend_geometry_enabled()&&
       ui_quad::combat_layout_size(widget_width,widget_height)&&
       std::fabs(x-.794375f)<.0002f&&std::fabs(y-.845f)<.0002f) {
        const auto read_word=[](std::uintptr_t address,std::uint32_t& word) noexcept {
            SIZE_T got=0;
            return address&&ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(address),
                &word,sizeof(word),&got)&&got==sizeof(word);
        };
        std::uint32_t type=0,parent=0,parent_type=0,child=0;
        const auto address=reinterpret_cast<std::uintptr_t>(widget);
        compass_owned=read_word(address,type)&&type==image+0x4a4740u&&
            read_word(address+0x10,parent)&&parent&&
            read_word(parent,parent_type)&&parent_type==image+0x4a08d8u&&
            read_word(std::uintptr_t(parent)+0x160,child)&&child==address;
        if(compass_owned) {
            compass_layout::Matrix matrix{};
            std::memcpy(matrix.data(),output,sizeof(matrix));
            const auto canvas=graphics::fit_4_3(widget_width,widget_height);
            compass_narrowed=compass_layout::narrow_horizontal(matrix,widget_width,canvas.w);
            if(compass_narrowed)std::memcpy(output,matrix.data(),sizeof(matrix));
        }
        static bool reported=false;
        if(!reported&&compass_owned) {
            reported=true;
            log_line("compass_layout=identified narrowed="+std::to_string(compass_narrowed)+
                " viewport="+std::to_string(widget_width)+"x"+std::to_string(widget_height)+"\n",true);
        }
    }
    // Independent F7 observations of the already verified widget inputs.
    // No new reads outside the four fields used by the existing transform,
    // no matrix-layout assumption and no change to rendering.
    if(snapshot.active(GetTickCount64())&&std::isfinite(x)&&std::isfinite(y)) {
        try {
            // The previous float interpretation produced denormals
            // corresponding to raw words 2 and 5. Their meaning is unknown.
            std::uint32_t raw0=0,raw1=0;
            std::memcpy(&raw0,copy.data()+0x158,4);
            std::memcpy(&raw1,copy.data()+0x15c,4);
            const int token=snapshot.widget_tokens.token(reinterpret_cast<std::uintptr_t>(widget));
            const ui_quad::CaptureKey key{token,ui_quad::uv_bin(x),ui_quad::uv_bin(y),
                int(raw0&0xffffu),int(raw1&0xffffu),mapped?1:0,int((raw0>>16)^(raw1>>16))};
            if(token>0&&snapshot.widget_samples.insert(key)) {
                std::ostringstream line;
                line<<"hud_capture=widget id="<<snapshot.number<<" token="<<token
                    <<" viewport="<<widget_width<<"x"<<widget_height
                    <<" anchor="<<x<<","<<y<<" mapped_anchor="<<(mapped?ox:x)<<","<<(mapped?oy:y)
                    <<" widget_raw_words=0x"<<std::hex<<raw0<<",0x"<<raw1<<std::dec
                    <<" frontend="<<frontend_geometry_enabled()<<" gameplay="<<combat_geometry_enabled()
                    <<" compass_owned="<<compass_owned<<" compass_narrowed="<<compass_narrowed<<"\n";
                log_line(line.str(),true);
            }
        }catch(...) {}
    }
    // Separate bounded first observations, plus samples when anchor/mode changes.
    static unsigned samples=0;static float last_x=-10,last_y=-10;static bool last_mapped=false;
    if(samples<24&&(samples==0||x!=last_x||y!=last_y||mapped!=last_mapped)) {
        try {
            std::ostringstream line;
            line<<"ui_widget_transform=sample enabled="<<ui_enabled()<<" mapped="<<mapped
                <<" viewport="<<widget_width<<"x"<<widget_height
                <<" original_anchor="<<x<<","<<y<<" output_anchor="<<(mapped?ox:x)<<","<<(mapped?oy:y)<<"\n";
            log_line(line.str());++samples;last_x=x;last_y=y;last_mapped=mapped;
        }catch(...) {}
    }
}


namespace {
// Thread-local registration: only the most recent SXL load on this thread
// can authorize substitutions. New loads revoke the previous plan first.
thread_local pause_typography::Plan typography_plan{};
thread_local frontend_typography::Plan frontend_plan{};
thread_local std::array<bool,frontend_typography::targets.size()> frontend_logged{};
thread_local std::array<bool,pause_typography::rules.size()> typography_logged{};
bool typography_enabled() noexcept {
    static const bool enabled=[] {
        wchar_t value[16]{};
        return GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_TYPOGRAPHY",value,16)==5&&std::wcscmp(value,L"trial")==0;
    }();
    return enabled;
}
bool geometry_plan_enabled() noexcept {
    static const bool global=[] {
        wchar_t value[8]{};
        return GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_GLOBAL_FONT_GEOMETRY",value,8)==2&&std::wcscmp(value,L"on")==0;
    }();
    return typography_enabled()||global;
}
bool global_font_menu_enabled() noexcept {
    return geometry_plan_enabled()&&!typography_enabled()&&video_lock_trial_enabled()&&loading_trial_enabled();
}
bool frontend_geometry_enabled() noexcept {
    return geometry_plan_enabled()&&frontend_plan.armed;
}
bool combat_geometry_enabled() noexcept {
    return geometry_plan_enabled()&&typography_plan.combat_armed;
}
bool combat_contrast_enabled() noexcept {
    return typography_enabled()&&typography_plan.contrast_armed;
}
std::string script_sha(const unsigned char* bytes,std::size_t size) {
    BCRYPT_ALG_HANDLE alg=nullptr;
    BCRYPT_HASH_HANDLE hash=nullptr;
    struct Handles {
        BCRYPT_ALG_HANDLE& a;BCRYPT_HASH_HANDLE& h;
        ~Handles(){if(h)BCryptDestroyHash(h);if(a)BCryptCloseAlgorithmProvider(a,0);}
    } handles{alg,hash};
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return {};
    DWORD object_size=0,got=0;
    if(BCryptGetProperty(alg,BCRYPT_OBJECT_LENGTH,reinterpret_cast<PUCHAR>(&object_size),sizeof(object_size),&got,0)<0||
       got!=sizeof(object_size)||!object_size||object_size>1024*1024)return {};
    std::vector<unsigned char> object(object_size);
    // Hash object buffer must outlive the native hash handle.
    struct HashCleanup {BCRYPT_HASH_HANDLE& h;~HashCleanup(){if(h){BCryptDestroyHash(h);h=nullptr;}}} cleanup{hash};
    unsigned char digest[32]{};
    if(BCryptCreateHash(alg,&hash,object.data(),object_size,nullptr,0,0)<0||
       BCryptHashData(hash,const_cast<PUCHAR>(bytes),static_cast<ULONG>(size),0)<0||
       BCryptFinishHash(hash,digest,sizeof(digest),0)<0)return {};
    constexpr char hex[]="0123456789abcdef";
    std::string out;out.reserve(64);
    for(auto byte:digest){out.push_back(hex[byte>>4]);out.push_back(hex[byte&15]);}
    return out;
}
}
extern "C" void* __cdecl SpiderMan2k2FixObserveScript(void* manager,const void* filename,unsigned* length) {
    // The verified native loader is called exactly once, with its original
    // this pointer and arguments. Inspect a private snapshot first; only
    // the explicit typography experiment may adjust two verified dialog
    // resource operands in the original loader's writable buffer.
    using Loader=void* (__thiscall*)(void*,const void*,unsigned*);
    const auto base=reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    release_combo_atlas();
    typography_plan.clear();
    typography_logged.fill(false);
    frontend_plan.clear();
    frontend_logged.fill(false);
    guide_native_rows_hidden=false;guide_frame.reset();guide_device=nullptr;previous_guide_title=false;
    controls_native_font=false;previous_control_family=false;
    video_locked_script=0;compact_mouse_menu=false;video_page_owner=false;video_page_frame.reset();control_options_arrows=0;menu_title_evidence={};menu_title_context.reset();
    combat_panel_seen=false;
    combat_geometry_samples=0;
    pause_confirmation_seen=false;
    auto result=reinterpret_cast<Loader>(base+0x3ef4f0)(manager,filename,length);
    try {
        static unsigned samples=0;
        if(samples>=48)return result;
        ++samples;
        unsigned size=0;SIZE_T got=0;
        const bool length_ok=length&&ReadProcessMemory(GetCurrentProcess(),length,&size,sizeof(size),&got)&&got==sizeof(size);
        std::ostringstream line;
        line<<"script_observer=load tick_ms="<<GetTickCount64()<<" bytes="<<size
            <<" length_ok="<<length_ok<<" returned="<<(result!=nullptr);
        bool dialog_modified=false;
        if(result&&length_ok&&size>0&&size<=2*1024*1024) {
            MEMORY_BASIC_INFORMATION region{};
            const bool region_ok=VirtualQuery(result,&region,sizeof(region))==sizeof(region);
            std::vector<unsigned char> copy(size);
            got=0;
            const bool read_ok=ReadProcessMemory(GetCurrentProcess(),result,copy.data(),copy.size(),&got)&&got==copy.size();
            line<<" read_ok="<<read_ok<<" region_ok="<<region_ok;
            if(region_ok)line<<" memory_type="<<region.Type<<" protect="<<region.Protect;
            if(read_ok) {
                const auto matches=script_observation::find(copy.data(),copy.size(),script_sha);
                unsigned unique=0,combat_unique=0,contrast_unique=0;
                for(std::size_t i=0;i<matches.size();++i) {
                    const auto& m=matches[i];
                    if(m.count==1) {if(i<script_observation::pause_count)++unique;else if(i<script_observation::combat_end)++combat_unique;else ++contrast_unique;}
                    line<<" "<<script_observation::signatures[i].name<<"="<<m.count;
                    if(m.count==1)line<<"@"<<m.offset;
                }
                const auto digest=script_sha(copy.data(),copy.size());
                // Separate transactional path for the native-font mode.
                // No legacy dialog/Control Options font operands or VM
                // substitutions may be published in this experiment.
                if(global_font_menu_enabled()&&size==frontend_typography::script_size) {
                    std::vector<unsigned char> baseline,candidate;
                    const bool recognized=video_menu_lock::global_font_menu::prepare(copy,baseline,candidate,script_sha);
                    const bool armed=recognized&&frontend_plan.prepare(baseline.data(),baseline.size(),
                        reinterpret_cast<std::uintptr_t>(result),frontend_typography::script_sha,script_sha);
                    const auto address=reinterpret_cast<std::uintptr_t>(result);
                    const auto region_base=reinterpret_cast<std::uintptr_t>(region.BaseAddress);
                    const bool writable=region_ok&&region.State==MEM_COMMIT&&
                        (region.Protect==PAGE_READWRITE||region.Protect==PAGE_WRITECOPY)&&
                        address>=region_base&&address-region_base<=region.RegionSize&&
                        size<=region.RegionSize-(address-region_base);
                    const char* status="guard_rejected";
                    if(armed) {
                        auto* live=static_cast<unsigned char*>(result);
                        if(!writable)status="buffer_not_writable";
                        else if(std::memcmp(live,copy.data(),size)!=0)status="live_image_changed";
                        else {
                            if(copy==candidate)status="already_applied";
                            else {
                                video_menu_lock::global_font_menu::copy_edits(live,true);
                                status="applied";dialog_modified=true;
                            }
                            video_locked_script=address;
                            compact_mouse_menu=true;
                            guide_native_rows_hidden=true;
                        }
                    }
                    line<<" sha256="<<digest<<" global_font_menu="<<status
                        <<" frontend_plan="<<(armed?"armed":"not_armed")
                        <<" legacy_font_operands=unchanged frontend_literals=0"
                        <<" video_menu_lock="<<status<<" mouse_menu_trial="<<status
                        <<" controller_reference="<<status<<" controller_selector="<<status
                        <<" video_reveal_timing="<<status
                        <<" modified="<<dialog_modified<<"\n";
                    log_line(line.str(),false,false,true);
                    return result;
                }
                auto resource_digest=digest;
                auto plan_digest=digest;
                const bool dialog_trial=typography_enabled()&&ui_enabled();
                bool video_already_locked=false;
                // Normalize only the private snapshot, and require the complete
                // known locked digest after reversing both independent edits.
                bool control_font_already_applied=false;
                if(dialog_trial&&video_lock_trial_enabled()&&
                   video_menu_lock::control_font::verify(copy.data(),copy.size(),true,script_sha)) {
                    video_menu_lock::control_font::copy_edits(copy.data(),false);
                    control_font_already_applied=true;
                }
                bool controller_already_applied=false;
                if(dialog_trial&&video_lock_trial_enabled()&&
                   video_menu_lock::controller_reference::verify(copy.data(),copy.size(),true,script_sha)) {
                    video_menu_lock::controller_reference::copy_edit(copy.data(),false);
                    controller_already_applied=true;
                }
                bool mouse_already_applied=false;
                if(dialog_trial&&video_lock_trial_enabled()&&
                   video_menu_lock::mouse_menu::matches(copy.data(),copy.size(),true)) {
                    auto normalized=copy;
                    video_menu_lock::mouse_menu::copy_edits(normalized.data(),false);
                    if(video_menu_lock::reveal_timing::normalize(normalized.data(),normalized.size(),script_sha)) {
                        video_menu_lock::mouse_menu::copy_edits(copy.data(),false);
                        mouse_already_applied=true;
                    }
                }
                const bool reveal_already_fast=dialog_trial&&video_lock_trial_enabled()&&
                    video_menu_lock::reveal_timing::normalize(copy.data(),copy.size(),script_sha);
                if(reveal_already_fast)resource_digest=std::string(video_menu_lock::combined_sha);
                if(dialog_trial&&video_lock_trial_enabled()&&resource_digest==video_menu_lock::combined_sha) {
                    video_already_locked=video_menu_lock::transform(copy.data(),copy.size(),resource_digest,false,script_sha);
                    if(video_already_locked)resource_digest=std::string(frontend_typography::dialog_scaled_sha);
                }
                bool dialog_already_scaled=false;
                if(dialog_trial&&resource_digest==frontend_typography::dialog_scaled_sha) {
                    dialog_already_scaled=frontend_typography::normalize_dialog_copy(copy.data(),copy.size(),resource_digest,script_sha);
                    if(dialog_already_scaled)plan_digest=std::string(frontend_typography::script_sha);
                }
                line<<" unique_pause_functions="<<unique<<" unique_combat_functions="<<combat_unique<<" unique_contrast_functions="<<contrast_unique<<" sha256="<<digest;
                if(geometry_plan_enabled()) {
                    line<<" geometry_plan_mode="<<(typography_enabled()?"legacy_typography":"native_font_read_only");
                    const bool armed=unique==script_observation::pause_count&&typography_plan.prepare(copy.data(),copy.size(),reinterpret_cast<std::uintptr_t>(result),matches);
                    line<<" typography_plan="<<(armed?"armed":"not_armed")
                        <<" typography_literals="<<(armed&&typography_enabled()?pause_typography::pause_rules:0)
                        <<" combat_plan="<<(typography_plan.combat_armed?"armed":"not_armed")
                        <<" combat_literals="<<(typography_plan.combat_armed&&typography_enabled()?pause_typography::combat_rules:0)
                        <<" contrast_plan="<<(typography_plan.contrast_armed?"armed":"not_armed")
                        <<" contrast_literals="<<(typography_plan.contrast_armed&&typography_enabled()?pause_typography::contrast_rules:0);
                    // A known frontend image and a gameplay plan are mutually exclusive.
                    const bool frontend_armed=!armed&&frontend_plan.prepare(copy.data(),copy.size(),reinterpret_cast<std::uintptr_t>(result),plan_digest,script_sha);
                    line<<" frontend_plan="<<(frontend_armed?"armed":"not_armed")
                        <<" frontend_literals="<<(frontend_armed&&typography_enabled()?frontend_typography::targets.size():0);
                    if(frontend_armed&&dialog_trial) {
                        const char* status="guard_rejected";
                        if(dialog_already_scaled) {
                            status="already_scaled";dialog_modified=true;
                        } else {
                            const auto address=reinterpret_cast<std::uintptr_t>(result);
                            const auto region_base=reinterpret_cast<std::uintptr_t>(region.BaseAddress);
                            const bool writable=region_ok&&region.State==MEM_COMMIT&&
                                (region.Protect==PAGE_READWRITE||region.Protect==PAGE_WRITECOPY)&&
                                address>=region_base&&address-region_base<=region.RegionSize&&
                                size<=region.RegionSize-(address-region_base);
                            if(!writable)status="buffer_not_writable";
                            else if(frontend_typography::scale_dialog_copy(copy.data(),copy.size(),digest,script_sha)) {
                                auto* live=static_cast<unsigned char*>(result);
                                // Recheck the live original operands before committing
                                // either of the two same-length data replacements.
                                if(frontend_typography::dialog_operands_match(live,size,false)) {
                                    for(const auto& operand:frontend_typography::dialog_operands)
                                        std::memcpy(live+operand.offset+2,copy.data()+operand.offset+2,4);
                                    status="applied";dialog_modified=true;
                                } else status="live_operand_mismatch";
                            }
                        }
                        line<<" frontend_dialog_scale="<<status;
                        if(dialog_modified)line<<" dialog_scale_normal=1.5 dialog_scale_selected=2.1";
                        if(video_lock_trial_enabled()) {
                            const char* lock_status="guard_rejected";
                            if(video_already_locked&&dialog_already_scaled)lock_status="already_applied";
                            else if(dialog_modified) {
                                // The loader buffer is still owned by the original
                                // script loader; verify the exact scaled resource
                                // before committing the eight menu-specific edits.
                                const auto address=reinterpret_cast<std::uintptr_t>(result);
                                const auto region_base=reinterpret_cast<std::uintptr_t>(region.BaseAddress);
                                const bool writable=region_ok&&region.State==MEM_COMMIT&&
                                    (region.Protect==PAGE_READWRITE||region.Protect==PAGE_WRITECOPY)&&
                                    address>=region_base&&address-region_base<=region.RegionSize&&
                                    size<=region.RegionSize-(address-region_base);
                                if(!writable)lock_status="buffer_not_writable";
                                else {
                                    auto* live=static_cast<unsigned char*>(result);
                                    if(std::string_view(script_sha(live,size))==frontend_typography::dialog_scaled_sha) {
                                        std::vector<unsigned char> candidate(live,live+size);
                                        if(video_menu_lock::transform(candidate.data(),candidate.size(),
                                                frontend_typography::dialog_scaled_sha,true,script_sha)&&
                                           video_menu_lock::operands_match(live,size,false)) {
                                            for(const auto& edit:video_menu_lock::edits)
                                                std::memcpy(live+edit.offset,candidate.data()+edit.offset,edit.length);
                                            lock_status="applied";
                                        }
                                    }
                                }
                            }
                            if(std::strcmp(lock_status,"applied")==0||std::strcmp(lock_status,"already_applied")==0) {
                                video_locked_script=reinterpret_cast<std::uintptr_t>(result);
                                const char* reveal_status="guard_rejected";
                                const auto address=reinterpret_cast<std::uintptr_t>(result);
                                const auto region_base=reinterpret_cast<std::uintptr_t>(region.BaseAddress);
                                const bool writable=region_ok&&region.State==MEM_COMMIT&&
                                    (region.Protect==PAGE_READWRITE||region.Protect==PAGE_WRITECOPY)&&
                                    address>=region_base&&address-region_base<=region.RegionSize&&
                                    size<=region.RegionSize-(address-region_base);
                                auto* live=static_cast<unsigned char*>(result);
                                if(reveal_already_fast)reveal_status="already_applied";
                                else if(!writable)reveal_status="buffer_not_writable";
                                else if(video_menu_lock::reveal_timing::matches(live,size,false)&&
                                        std::string_view(script_sha(live,size))==video_menu_lock::combined_sha) {
                                    std::vector<unsigned char> candidate(live,live+size);
                                    if(video_menu_lock::reveal_timing::prepare(candidate.data(),candidate.size(),script_sha)) {
                                        // Only literal values change, never the VM calls.
                                        for(auto at:video_menu_lock::reveal_timing::offsets)
                                            std::memcpy(live+at+2,candidate.data()+at+2,4);
                                        reveal_status="applied";
                                    }
                                }
                                line<<" video_reveal_timing="<<reveal_status
                                    <<" native_delay_calls_preserved=1 target_wait_ms=0";
                                const char* mouse_status="guard_rejected";
                                if(mouse_already_applied)mouse_status="already_applied";
                                else if(!writable)mouse_status="buffer_not_writable";
                                else if(video_menu_lock::mouse_menu::matches(live,size,false)) {
                                    std::vector<unsigned char> candidate(live,live+size);
                                    if(video_menu_lock::reveal_timing::normalize(candidate.data(),candidate.size(),script_sha)) {
                                        // Exact full image verified, with reveal edits reversed
                                        // only on the private copy. Publish menu-specific bytes.
                                        for(const auto& edit:video_menu_lock::mouse_menu::edits)
                                            std::memcpy(live+edit.offset,edit.trial.data(),edit.length);
                                        mouse_status="applied";
                                    }
                                }
                                compact_mouse_menu=std::strcmp(mouse_status,"applied")==0||
                                    std::strcmp(mouse_status,"already_applied")==0;
                                line<<" mouse_menu_trial="<<mouse_status
                                    <<" scope=control_options_only entries=3";
                                const char* guide_status="disabled";
                                wchar_t guide_env[8]{};
                                const auto guide_n=GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_SDL3_MENU_TRIAL",guide_env,8);
                                if(guide_n==2&&std::wcscmp(guide_env,L"on")==0&&compact_mouse_menu) {
                                    guide_status="guard_rejected";
                                    if(controller_already_applied)guide_status="already_applied";
                                    else if(!writable)guide_status="buffer_not_writable";
                                    else if(video_menu_lock::controller_reference::verify(live,size,false,script_sha)) {
                                        video_menu_lock::controller_reference::copy_edit(live,true);
                                        guide_status="applied";
                                    }
                                    guide_native_rows_hidden=std::strcmp(guide_status,"applied")==0||
                                        std::strcmp(guide_status,"already_applied")==0;
                                }
                                line<<" controller_reference="<<guide_status
                                    <<" scope=controller_entry_only keyboard_show_unchanged=1";
                                const char* font_status="disabled";
                                if(guide_native_rows_hidden) {
                                    font_status="guard_rejected";
                                    if(control_font_already_applied)font_status="already_applied";
                                    else if(!writable)font_status="buffer_not_writable";
                                    else if(video_menu_lock::control_font::verify(live,size,false,script_sha)) {
                                        video_menu_lock::control_font::copy_edits(live,true);
                                        font_status="applied";
                                    }
                                    controls_native_font=std::strcmp(font_status,"applied")==0||
                                        std::strcmp(font_status,"already_applied")==0;
                                }
                                line<<" control_options_native_font="<<font_status
                                    <<" normal_scale=1.4 selected_scale=1.96";
                            }
                            line<<" video_menu_lock="<<lock_status<<" visual_redesign=trial";
                        }
                    }
                }
            }
        }
        line<<" modified="<<dialog_modified<<"\n";
        log_line(line.str(),false,false,true);
    }catch(...) {}
    return result;
}


extern "C" std::uint32_t __cdecl SpiderMan2k2FixPauseLiteral(const void* instruction,std::uint32_t bits) noexcept {
    // The native handler still pushes one float and advances its own stack.
    // Only its scalar input is substituted, never the source script buffer.
    if(!geometry_plan_enabled()||(!typography_plan.armed&&!frontend_plan.armed))return bits;
    const auto read=[](std::uintptr_t address,unsigned char* output,std::size_t size) noexcept {
        SIZE_T got=0;
        return ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(address),output,size,&got)&&got==size;
    };
    if(frontend_plan.armed) {
        if(video_locked_script) {
            const auto ip=reinterpret_cast<std::uintptr_t>(instruction);
            // Original ascreen_settings::position_buttons / show_buttons
            // literals. Scope to the already verified locked script only;
            // this observation never changes the VM value or dispatch.
            if((ip==video_locked_script+57574&&bits==0x41100000u)||
               (ip==video_locked_script+59658&&bits==0u)) {
                if(!video_page_owner) {
                    video_page_owner=true;video_page_frame.reset();
                    log_line("video_information_owner=entered\n",true);
                }
            }
            // Native return's retained final float, or a new script load.
            if(ip==video_locked_script+62686&&bits==0x40000000u) {
                video_page_owner=false;video_page_frame.reset();
            }
        }
        if(!typography_enabled())return bits;
        using frontend_typography::Status;
        const auto decision=frontend_plan.choose(reinterpret_cast<std::uintptr_t>(instruction),bits,read);
        if(decision.status!=Status::unrelated&&!frontend_logged[decision.target]) {
            frontend_logged[decision.target]=true;
            try {
                std::ostringstream line;
                line<<"frontend_typography="<<(decision.status==Status::applied?"applied":"rejected")
                    <<" function="<<frontend_typography::targets[decision.target].name
                    <<" old_bits=0x"<<std::hex<<bits<<" result_bits=0x"<<decision.bits
                    <<" literal_substitution_only=1";
                if(decision.status!=Status::applied)
                    line<<" reason="<<(decision.status==Status::original_value?"original_value":
                        decision.status==Status::unreadable?"unreadable":"function_changed");
                line<<"\n";
                log_line(line.str(),false,false,true);
            }catch(...) {}
        }
        return decision.bits;
    }
    if(!typography_enabled())return bits;
    const auto decision=typography_plan.choose(reinterpret_cast<std::uintptr_t>(instruction),bits,read);
    if(decision.status!=pause_typography::Status::unrelated&&!typography_logged[decision.rule]) {
        typography_logged[decision.rule]=true;
        try {
            const auto& rule=pause_typography::rules[decision.rule];
            std::ostringstream line;
            line<<"pause_typography="<<(decision.status==pause_typography::Status::applied?"applied":"rejected")
                <<" function="<<script_observation::signatures[rule.fn].name<<" offset="<<rule.offset
                <<" old_bits=0x"<<std::hex<<bits<<" result_bits=0x"<<decision.bits
                <<" script_modified=0";
            if(decision.status==pause_typography::Status::rejected) {
                using pause_typography::Reason;
                line<<" reason="<<(decision.reason==Reason::original_value?"original_value":
                    decision.reason==Reason::unreadable?"unreadable":
                    decision.reason==Reason::function_changed?"function_changed":"unknown");
                if(decision.reason==Reason::function_changed) {
                    const auto& diff=decision.difference;
                    line<<std::dec<<" fixed_byte_differences="<<diff.count
                        <<" first_difference_offset="<<diff.first
                        <<" expected_byte=0x"<<std::hex<<unsigned(diff.expected)
                        <<" actual_byte=0x"<<unsigned(diff.actual);
                }
            }
            line<<"\n";
            log_line(line.str(),false,false,true);
        }catch(...) {}
    }
    return decision.bits;
}
