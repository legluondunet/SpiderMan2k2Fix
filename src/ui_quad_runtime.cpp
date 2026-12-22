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
#include "frame_pacing.h"
#include "transition_history.h"
#include "compass_layout.h"
#include "screenshot.h"
#include "screenshot_toast_runtime.h"
#include "video_mode_observation.h"
#include "shadow_observation.h"
#include "shadow_receiver_observation.h"
#include "shadow_draw_trial.h"
#include "shadow_actor_trial.h"
#include "shadow_actor_skin.h"
#include "shadow_actor_aux.h"
#include "vibration_observation.h"
#include "vibration_settings.h"
#include "pause_mouse_menu.h"
#include "video_information.h"
#include "video_menu_lock.h"
#include "video_information_render.h"
#include "sdl3_runtime.h"
#include "keyboard_capture.h"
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
bool script_geometry_enabled() noexcept;
bool integrated_menu_enabled() noexcept;
thread_local bool combat_panel_seen=false;
thread_local screenshot_toast::Notice screenshot_notice;
thread_local screenshot_toast::d3d8::Font screenshot_font;
thread_local screenshot_toast::d3d8::Font screenshot_package_font;
thread_local bool screenshot_package_tried=false;
thread_local void* screenshot_movie_device=nullptr;
thread_local screenshot_toast::d3d8::DrawResult screenshot_notice_reported=screenshot_toast::d3d8::DrawResult::none;
void set_screenshot_notice(screenshot_toast::Result result) noexcept {
    screenshot_notice.publish(result,GetTickCount64());
    screenshot_package_tried=false;
    screenshot_notice_reported=screenshot_toast::d3d8::DrawResult::none;
}
// Managed D3D8 texture, owned by this rendering thread. Release when
// the panel is no longer drawn, on script change, or window teardown.
// Do not retain native texture references between draws.
thread_local void* combo_atlas=nullptr;
thread_local void* combo_atlas_device=nullptr;
thread_local combo_prompts::Style combo_atlas_style=combo_prompts::Style::keyboard;
thread_local bool combo_atlas_used=false;
thread_local unsigned combo_prompt_reports=0,unlock_prompt_reports=0,combo_texture_failures=0;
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
void log_line(const std::string& line,bool capture=false,bool focus=false,bool script=false,bool history=false,bool sdl=false) noexcept {
    // The launcher fixes this environment value for the entire child lifetime.
    static const bool tracing=GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_MOVIE_TRACE",nullptr,0)>1;
    if(!tracing)return;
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
               (m.message==WM_ACTIVATE&&LOWORD(m.wParam)==WA_INACTIVE)) {
                screenshot_notice.clear();
                sdl3_runtime::focus_lost(sdl_report);
            }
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
                    screenshot_notice.clear();screenshot_font.reset();screenshot_package_font.reset();
                    screenshot_movie_device=nullptr;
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
    unsigned number=0,manual_count=0;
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
thread_local void* last_carousel_device=nullptr;
thread_local void* sdl_pause_frame_device=nullptr;
thread_local void* sdl_exit_frame_device=nullptr;
thread_local unsigned sdl_exit_frame_panels=0;
thread_local void* sdl_bonus_frame_device=nullptr;
thread_local unsigned sdl_bonus_frame_mask=0;
thread_local void* sdl_cinematic_frame_device=nullptr;
thread_local unsigned sdl_cinematic_frame_bands=0;
}
extern "C" HRESULT __cdecl SpiderMan2k2FixDrawUiQuad(void* d,UINT primitive,UINT count,
                                                    const void* vertices,UINT stride) {
    if(!d)return E_POINTER;
    const auto draw=method<Draw>(d,72);
    const bool buffered=stride==0x80000040u;
    using DrawBuffered=HRESULT (WINAPI*)(void*,UINT,UINT,UINT);
    const auto forward=[&]() {
        return buffered?method<DrawBuffered>(d,70)(d,primitive,
            static_cast<UINT>(reinterpret_cast<std::uintptr_t>(vertices)),count):
            draw(d,primitive,count,vertices,stride);
    };
    if(buffered||primitive!=5||count!=2||stride!=sizeof(ui_quad::Vertex)||!vertices) {
        if(stride==64||buffered)combat_panel_seen=false;
        // Reject unrelated meshes before querying any device state.
        const bool candidate=compass_layout::carousel_mesh_signature(buffered,vertices!=nullptr,
            primitive,count,stride);
        if(candidate&&ui_enabled()&&frontend_geometry_enabled()&&!combat_geometry_enabled()&&
           (sdl_menu_frame.seen()||last_carousel_device==d)) {
            DWORD shader=0;
            const auto shader_hr=method<GetShader>(d,77)(d,&shader);
            if(SUCCEEDED(shader_hr)&&shader==0x4d2) {
                Viewport native{};
                using SetView=HRESULT (WINAPI*)(void*,const Viewport*);
                compass_layout::CarouselViewport corrected{};
                if(SUCCEEDED(method<GetView>(d,41)(d,&native))&&native.x==0&&native.y==0&&
                   native.width==unsigned(widget_width)&&native.height==unsigned(widget_height)&&
                   compass_layout::carousel_viewport(int(native.width),int(native.height),corrected)) {
                    auto narrowed=native;
                    narrowed.x=DWORD(corrected.x);narrowed.width=DWORD(corrected.width);
                    const auto set=method<SetView>(d,40);
                    if(SUCCEEDED(set(d,&narrowed))) {
                        const auto drawn=forward();
                        const auto restored=set(d,&native);
                        static unsigned reports[2]{};
                        auto& n=reports[buffered?1:0];
                        if(n<4||FAILED(restored)) {
                            ++n;
                            try{std::ostringstream line;line<<"menu_spider_render=corrected"
                                <<" path="<<(buffered?"buffered":"up")<<" count="<<count
                                <<" original="<<native.width<<"x"<<native.height
                                <<" corrected_x="<<narrowed.x<<" corrected_width="<<narrowed.width
                                <<" draw_hr=0x"<<std::hex<<static_cast<unsigned long>(drawn)
                                <<" restore_hr=0x"<<static_cast<unsigned long>(restored)<<std::dec<<"\n";
                                log_line(line.str(),true);}catch(...){}
                        }
                        return FAILED(restored)&&SUCCEEDED(drawn)?restored:drawn;
                    }
                }
            }
        }
        // Never reinterpret the buffered start vertex as a pointer.
        if(!buffered&&stride==64&&snapshot.active(GetTickCount64())) {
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
        return forward();
    }
    const void* chosen=vertices;
    auto combo_action=combo_prompts::Action::none;
    auto combo_style=combo_prompts::Style::keyboard;
    bool unlock_combo=false;
    bool submitted_loading_tip=false,submitted_loading_wait=false,submitted_pause_backdrop=false;
    unsigned submitted_exit_panel=0,submitted_cinematic_band=0,submitted_bonus=0;
    unsigned submitted_exit_outline=0;
    bool submitted_exit_mirror=false;
    ui_quad::Quad exit_mirror{};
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
           graphics::render_extent(v.width,v.height)) {
            widget_width=int(v.width);widget_height=int(v.height);
            if(focused&&frontend_geometry_enabled())observe_video_mode(d,now,snapshot.manual_count,v);
            ui_quad::Quad in{};
            std::memcpy(in.data(),vertices,sizeof(in));
            ui_quad::Bounds bounds{};
            const bool valid=ui_quad::bounds(in,bounds);
            // Capture a private native font texture while the game itself
            // submits a verified frontend glyph, before any UI remapping.
            if(valid&&integrated_menu_enabled()&&frontend_geometry_enabled()&&
               screenshot_font.observe(d,in)) {
                screenshot_package_font.reset();
                try{log_line("screenshot_toast_font=ready format="+
                    std::to_string(screenshot_font.format)+" native_atlas=1 cache=cpu_only\n",true);}catch(...){}
            }
            if(valid&&video_lock_trial_enabled()&&video_locked_script&&frontend_geometry_enabled())
                 menu_title_evidence.observe(in,bounds,int(v.width),int(v.height));
             const bool mapped=enabled&&ui_quad::map(in,corrected,int(v.width),int(v.height));
            bool exit_seam_centered=false;
            const bool native_font_menu=integrated_menu_enabled();
            // Functional UI replacement is independent of aspect mapping.
            const bool identity=enabled&&valid&&native_font_menu&&ui_quad::identity_layout(int(v.width),int(v.height));
            const bool functional_layout=mapped||identity;
            if(identity)corrected=in;
            bool combo_aligned=false;
            const auto recognition_bounds=native_font_menu&&valid?
                ui_quad::native_font_reference_bounds(bounds,int(v.width),int(v.height)):bounds;
            const bool loading_text=valid&&functional_layout&&native_font_menu&&
                ui_quad::native_font_loading_candidate(in,bounds,int(v.width),int(v.height));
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
            if(native_font_menu&&loading_tip_reports<16) {
                const auto timing=loading_tip_tracker.sample(now,focused,tip_draw);
                if(timing.ended) {
                    ++loading_tip_reports;
                    log_line("loading_tip_observation=ended first_tick_ms="+std::to_string(timing.first)+
                        " last_tick_ms="+std::to_string(timing.last)+
                        " observed_span_ms="+std::to_string(timing.last-timing.first)+
                        " gap_threshold_ms=250\n",true);
                }
            }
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
                        if(functional_layout&&menu_title_context.video(frontend_carousel.submenu())&&latest_video_sample.available&&
                           latest_video_sample.surface.width==v.width&&latest_video_sample.surface.height==v.height)
                            return S_OK;
                    }
                    video_page_frame.note_label(label_bits(in,bounds,w,h));
                    if(functional_layout&&menu_title_context.video(frontend_carousel.submenu())&&body_glyph(in,recognition_bounds,w,h)) {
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
            if(valid&&enabled&&frontend_geometry_enabled())
                submitted_exit_panel=ui_quad::exit_dialog_panel(in,bounds,int(v.width),int(v.height));
            if(valid&&mapped&&frontend_geometry_enabled())
                exit_seam_centered=ui_quad::center_exit_seam(in,corrected,bounds,int(v.width),int(v.height));
            const bool frontend_pixel_border=valid&&mapped&&frontend_geometry_enabled()&&
                ui_quad::frontend_vertical_pixel_border(in,corrected,bounds,int(v.width),int(v.height));
            if(frontend_pixel_border) {
                submitted_exit_outline=ui_quad::frontend_exit_border_side(in,bounds,int(v.width),int(v.height));
                submitted_exit_mirror=ui_quad::frontend_exit_mirror(corrected,submitted_exit_outline,
                    int(v.width),exit_mirror);
            }
            const bool pause_confirmation_border=valid&&mapped&&combat_geometry_enabled()&&
                !frontend_geometry_enabled()&&ui_quad::pause_confirmation_vertical(in,corrected,bounds,int(v.width),int(v.height));
            if(valid&&enabled&&native_font_menu&&combat_geometry_enabled()&&!frontend_geometry_enabled())
                submitted_bonus=ui_quad::bonus_evidence(in,bounds,int(v.width),int(v.height));
            if(valid&&enabled&&combat_geometry_enabled()&&!frontend_geometry_enabled()) {
                submitted_cinematic_band=ui_quad::cinematic_band(in,bounds,int(v.width),int(v.height));
                if(ui_quad::combat_pause_backdrop(in,bounds,int(v.width),int(v.height)))
                    submitted_pause_backdrop=true;
            }
            if(valid&&enabled&&combat_geometry_enabled()) {
                if(ui_quad::combat_pause_backdrop(in,bounds,int(v.width),int(v.height)))
                    combat_panel_seen=false;
                if(ui_quad::combat_panel(in,bounds,int(v.width),int(v.height)))
                    combat_panel_seen=true;
                if(functional_layout&&native_font_menu&&!frontend_geometry_enabled()) {
                    if(combat_panel_seen) {
                        combo_action=combo_prompts::recognize(in,bounds,int(v.width),int(v.height));
                        combo_aligned=combo_prompts::align_sequence(in,corrected,bounds,int(v.width),int(v.height));
                    }else {
                        // New combo toast is emitted during gameplay, not
                        // inside the pause combat panel; do not align it as
                        // though it were a row of the menu's combo list.
                        combo_action=combo_prompts::recognize_unlock(in,bounds,int(v.width),int(v.height));
                        unlock_combo=combo_action!=combo_prompts::Action::none;
                    }
                    if(combo_action!=combo_prompts::Action::none)combo_style=sdl3_runtime::prompt_style();
                }
            }else combat_panel_seen=false;
            if(mapped||combo_aligned||(identity&&combo_action!=combo_prompts::Action::none))chosen=corrected.data();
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
                        <<" spacing=0 width_restored=0"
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
                    <<" frontend_width=none frontend_menu_text=none pause_confirmation_buttons=0 pause_confirmation_text=0"
                    <<" frontend_pixel_border="<<frontend_pixel_border
                    <<" pause_confirmation_border="<<pause_confirmation_border
                    <<" loading_text="<<loading_text
                    <<" frontend_detail=none gameplay_objective_text=0 startup_notice_text=0"
                    <<" frontend_carousel="<<frontend_carousel.seen()
                    <<" frontend_stable_submenu="<<frontend_carousel.submenu()
                    <<" exit_seam_centered="<<exit_seam_centered
                    <<" combat_width_restored=0 combat_spacing_applied=0 combat_brightened=0"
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
    }catch(...) {chosen=vertices;combo_action=combo_prompts::Action::none;submitted_loading_tip=false;submitted_loading_wait=false;submitted_loading_tile=0;submitted_pause_backdrop=false;submitted_exit_panel=0;submitted_exit_outline=0;submitted_exit_mirror=false;submitted_cinematic_band=0;submitted_bonus=0;submitted_guide_matte=0;submitted_guide_arrow=0;}
    HRESULT result=E_FAIL;
    bool combo_drawn=false;
    if(combo_action!=combo_prompts::Action::none&&combo_style!=combo_prompts::Style::keyboard&&chosen!=vertices) {
        combo_drawn=draw_combo_prompt(d,draw,primitive,count,stride,corrected,combo_action,combo_style,result);
        auto& reports=unlock_combo?unlock_prompt_reports:combo_prompt_reports;
        if(combo_drawn&&SUCCEEDED(result)&&reports<40) {
            ++reports;
            try {log_line(std::string("combat_prompt=drawn family=")+combo_prompts::name(combo_style)+
                " action="+std::to_string(static_cast<unsigned>(combo_action))+
                " scope="+(unlock_combo?"unlock_notification":"combo_list")+
                " native_sequence=preserved native_tint=preserved\n",false,false,true);}catch(...){}
        } else if(!combo_drawn&&combo_texture_failures<8) {
            ++combo_texture_failures;
            try {log_line(std::string("combat_prompt=fallback reason=texture_or_draw_guard scope=")+
                (unlock_combo?"unlock_notification":"combo_list")+"\n",false,false,true);}catch(...){}
        }
    }
    if(!combo_drawn)result=draw(d,primitive,count,chosen,stride);
    if(submitted_exit_outline&&SUCCEEDED(result)) {
        const HRESULT mirror_hr=submitted_exit_mirror?draw(d,primitive,count,exit_mirror.data(),stride):S_FALSE;
        static unsigned outline_reports[2]{};
        if(outline_reports[submitted_exit_outline-1]<8) {
            ++outline_reports[submitted_exit_outline-1];
            try {
                log_line("exit_outline_native_side="+std::to_string(submitted_exit_outline)+
                    " mirror_submitted="+std::to_string(submitted_exit_mirror)+
                    " mirror_ok="+std::to_string(submitted_exit_mirror&&SUCCEEDED(mirror_hr))+"\n",true);
            }catch(...){}
        }
    }
    if(SUCCEEDED(result)&&guide_device==d) {
        guide_frame.mattes|=submitted_guide_matte;
        guide_frame.arrows|=submitted_guide_arrow;
    }
    if(submitted_bonus&&SUCCEEDED(result)) {
        if(sdl_bonus_frame_device!=d)sdl_bonus_frame_mask=0;
        sdl_bonus_frame_device=d;sdl_bonus_frame_mask|=submitted_bonus;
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
// F9 capture on the rendering thread before native Present discards
// its backbuffer. Read only a private system-memory image surface.
void capture_backbuffer_png(void* d,const wchar_t* root) {
    using GetBack=HRESULT (WINAPI*)(void*,UINT,UINT,void**);
    using GetDesc=HRESULT (WINAPI*)(void*,video_mode_observation::Surface*);
    using CreateImage=HRESULT (WINAPI*)(void*,UINT,UINT,DWORD,void**);
    using CopyRects=HRESULT (WINAPI*)(void*,void*,const RECT*,UINT,void*,const POINT*);
    using Lock=HRESULT (WINAPI*)(void*,void*,const RECT*,DWORD);
    using Unlock=HRESULT (WINAPI*)(void*);
    struct SurfaceRef {
        void* p=nullptr;
        ~SurfaceRef(){if(p)method<ReleaseTexture>(p,2)(p);}
    } back,copy;
    if(FAILED(method<GetBack>(d,16)(d,0,0,&back.p))||!back.p)
        throw std::runtime_error("get_backbuffer");
    video_mode_observation::Surface desc{};
    if(FAILED(method<GetDesc>(back.p,8)(back.p,&desc)))throw std::runtime_error("get_desc");
    if((desc.format!=21&&desc.format!=22)||!desc.width||!desc.height||
       desc.width>8192||desc.height>8192||std::uint64_t(desc.width)*desc.height>16777216)
        throw std::runtime_error("unsupported_backbuffer");
    if(FAILED(method<CreateImage>(d,27)(d,desc.width,desc.height,desc.format,&copy.p))||!copy.p)
        throw std::runtime_error("create_image_surface");
    if(FAILED(method<CopyRects>(d,28)(d,back.p,nullptr,0,copy.p,nullptr)))
        throw std::runtime_error("copy_rects");
    struct Locked {INT pitch;void* bits;} locked{};
    if(FAILED(method<Lock>(copy.p,9)(copy.p,&locked,nullptr,0x10)))
        throw std::runtime_error("lock_rect");
    screenshot::Bytes pixels;
    try{pixels=screenshot::pack_bgrx(locked.bits,locked.pitch,desc.width,desc.height);}
    catch(...){method<Unlock>(copy.p,10)(copy.p);throw;}
    if(FAILED(method<Unlock>(copy.p,10)(copy.p)))throw std::runtime_error("unlock_rect");
    if(screenshot::all_black(pixels.data(),desc.width,desc.height))
        throw std::runtime_error("black_frame");
    const auto png=screenshot::encode_png(pixels.data(),desc.width,desc.height);
    const std::wstring dir=std::wstring(root)+L"\\screenshots";
    if(!CreateDirectoryW(dir.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)
        throw std::runtime_error("create_directory");
    const DWORD attr=GetFileAttributesW(dir.c_str());
    if(attr==INVALID_FILE_ATTRIBUTES||!(attr&FILE_ATTRIBUTE_DIRECTORY)||(attr&FILE_ATTRIBUTE_REPARSE_POINT))
        throw std::runtime_error("invalid_screenshots_directory");
    SYSTEMTIME now{};GetLocalTime(&now);
    wchar_t name[96]{};
    for(unsigned n=0;n<100;++n) {
        std::swprintf(name,96,L"SpiderMan2k2Fix-%04u%02u%02u-%02u%02u%02u-%03u-%02u.png",
            unsigned(now.wYear),unsigned(now.wMonth),unsigned(now.wDay),
            unsigned(now.wHour),unsigned(now.wMinute),unsigned(now.wSecond),
            unsigned(now.wMilliseconds),n);
        const auto path=dir+L"\\"+name;
        HANDLE out=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(out==INVALID_HANDLE_VALUE){
            if(GetLastError()==ERROR_FILE_EXISTS||GetLastError()==ERROR_ALREADY_EXISTS)continue;
            throw std::runtime_error("create_png");
        }
        DWORD written=0;
        const bool ok=WriteFile(out,png.data(),static_cast<DWORD>(png.size()),&written,nullptr)&&written==png.size();
        CloseHandle(out);
        if(!ok){DeleteFileW(path.c_str());throw std::runtime_error("write_png");}
        set_screenshot_notice(screenshot_toast::Result::saved);
        // Diagnostics must not turn a successfully written file into an
        // error notification if logging itself runs out of memory.
        try {
            std::string ascii;for(const wchar_t* p=name;*p;++p)ascii+=char(*p);
            log_line("screenshot=saved file=screenshots/"+ascii+" size="+std::to_string(desc.width)+
                "x"+std::to_string(desc.height)+" source=d3d8_backbuffer\n",true);
        }catch(...){}
        return;
    }
    throw std::runtime_error("filename_collision");
}
void poll_backbuffer_screenshot(void* d,bool focused) noexcept {
    static thread_local screenshot::Key key;
    try {
        if(!integrated_menu_enabled())return;
        if(!key.sample(focused,(GetAsyncKeyState(VK_F9)&0x8000)!=0))return;
        wchar_t root[32768]{};
        const DWORD n=GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_SCREENSHOT_ROOT",root,32768);
        if(!n||n>=32768)throw std::runtime_error("missing_screenshot_root");
        capture_backbuffer_png(d,root);
    }catch(const std::exception& e){
        set_screenshot_notice(screenshot_toast::Result::failed);
        try{log_line("screenshot=failed reason="+std::string(e.what())+" source=d3d8_backbuffer\n",true);}catch(...){}
    }catch(...){
        set_screenshot_notice(screenshot_toast::Result::failed);
        try{log_line("screenshot=failed reason=unknown source=d3d8_backbuffer\n",true);}catch(...){}
    }
}
// The trace is installed during startup before a gameplay script is armed.
// All four sites are verified before any write. Stub code is RX, counters
// are in the DLL's own writable data. The optional A/B skips just the
// native textured-quad routine; the default trace preserves all calls.
alignas(4) volatile LONG shadow_milestones[4]{};
alignas(4) volatile LONG shadow_player_matches[2]{};
// Private diagnostic data; no original game data or rendering state is edited.
alignas(4) std::uint32_t shadow_skin_mesh=0,shadow_skin_pose=0,shadow_skin_vertices=0,shadow_skin_bones=0;
alignas(4) std::array<std::uint32_t,shadow_observation::skin_max_vertices*6> shadow_skin_words{};
alignas(4) volatile LONG shadow_skin_captures=0;
alignas(4) std::uint32_t shadow_skin_completed_mesh=0;
alignas(4) std::array<std::uint32_t,12> shadow_receiver_words{};
alignas(4) volatile LONG shadow_receiver_captures=0;
template<class T> std::uint32_t shadow_address(T* p) noexcept {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
// Explicit visual trial: one private D3D8 managed mask and a private copy
// of the player material. No global game texture or render-state edits.
struct ShadowDrawTrial {
    DWORD thread=0;
    void* device=nullptr;
    void* texture=nullptr;
    bool ready=false;
    std::uint32_t root=0,raw_root=0;
    unsigned long captures=0,previous_captures=0,applied=0,uploaded=0,rejected=0;
    shadow_draw_trial::RawQuad raw{},previous{};
    shadow_projection::Vec2 lo{},hi{};
    alignas(4) std::array<std::uint32_t,0x54/4> wrapper{};
    alignas(4) std::array<std::uint32_t,0xe8/4> material{};
    shadow_receiver_observation::Result result{};
    bool sampled=false;
};
ShadowDrawTrial shadow_draw;
bool shadow_actors_enabled=false;
bool shadow_actor_is_player(std::uint32_t root) noexcept;
bool shadow_actor_use_current(std::uint32_t root) noexcept;
std::uint32_t shadow_actor_material(std::uint32_t root,std::uint32_t vertices,std::uint32_t native_material) noexcept;
bool shadow_trial_read(std::uint32_t a,void* out,std::size_t n) noexcept {
    SIZE_T got=0;
    return a>=0x10000&&std::uint64_t(a)+n<=0x100000000ull&&
        ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(std::uintptr_t(a)),out,n,&got)&&got==n;
}
bool shadow_trial_writable(std::uint32_t a,std::size_t n) noexcept {
    MEMORY_BASIC_INFORMATION m{};
    if(!VirtualQuery(reinterpret_cast<const void*>(std::uintptr_t(a)),&m,sizeof(m))||
        m.State!=MEM_COMMIT||(m.Protect&PAGE_GUARD))return false;
    const auto p=m.Protect&0xff;
    const auto start=reinterpret_cast<std::uintptr_t>(m.BaseAddress);
    return (p==PAGE_READWRITE||p==PAGE_WRITECOPY||p==PAGE_EXECUTE_READWRITE||
        p==PAGE_EXECUTE_WRITECOPY)&&a>=start&&std::uint64_t(a)-start+n<=m.RegionSize;
}
std::uint32_t __cdecl shadow_material_trial(std::uint32_t root,std::uint32_t vertices,
    std::uint32_t native_material) noexcept {
    using namespace shadow_draw_trial;
    auto& t=shadow_draw;
    if(!root||GetCurrentThreadId()!=t.thread||native_material!=0x90f1d8)return 0;
    if(shadow_actors_enabled) {
        const bool player=shadow_actor_is_player(root);
        if(!player||shadow_actor_use_current(root)) {
            // A wall shadow uses a current-pose actor mask, not the
            // preceding ground plan. Never reuse that plan on a wall.
            if(player)t.ready=false;
            return shadow_actor_material(root,vertices,native_material);
        }
    }
    Stream stream{};
    if(!shadow_trial_read(vertices,stream.data(),sizeof(stream)))return 0;
    t.raw=capture(stream);t.raw_root=root;++t.captures;
    // At most one replacement per Present. Even multiple shadow calls
    // for the player must not overwrite data referenced by an earlier call.
    if(!t.ready)return 0;
    t.ready=false;
    if(root!=t.root||!combat_geometry_enabled()||frontend_geometry_enabled()||
        !t.texture||!reshape(stream,t.previous,t.lo,t.hi)||
        !shadow_trial_writable(vertices,sizeof(stream))) {++t.rejected;return 0;}
    std::array<std::uint32_t,0xe8/4> material{};
    std::array<std::uint32_t,0x54/4> wrapper{};
    if(!shadow_trial_read(native_material,material.data(),sizeof(material))||
        !shadow_trial_read(material[1],wrapper.data(),sizeof(wrapper))||
        wrapper[0]!=0||!wrapper[6]||!wrapper[2]||!wrapper[3]||
        wrapper[2]>4096||wrapper[3]>4096) {++t.rejected;return 0;}
    // The native renderer's type-zero texture wrapper is 0x54 bytes;
    // its width/height are +8/+12 and IDirect3DTexture8* is +0x18.
    wrapper[2]=wrapper[3]=mask_size;
    wrapper[6]=shadow_address(t.texture);
    t.wrapper=wrapper;
    material[1]=shadow_address(t.wrapper.data());
    t.material=material;
    // These are the current mesh's four private 24-byte position records,
    // before native material copy and stream finalization. Retain the
    // other three words in each record exactly as produced by the engine.
    std::memcpy(reinterpret_cast<void*>(std::uintptr_t(vertices)),stream.data(),sizeof(stream));
    ++t.applied;
    return shadow_address(t.material.data());
}
bool install_shadow_draw_trial(std::uint32_t base,bool actors) noexcept {
    using namespace shadow_draw_trial;
    if(base!=0x400000u||frontend_geometry_enabled()||combat_geometry_enabled()||
        !IsProcessorFeaturePresent(PF_XMMI_INSTRUCTIONS_AVAILABLE))return false;
    const auto match=[](std::uint32_t at,const auto& expected) {
        auto actual=expected;
        return shadow_trial_read(at,actual.data(),actual.size())&&actual==expected;
    };
    constexpr std::array<unsigned char,17> material_site{
        0xe8,0x09,0xab,0xf2,0xff,0x8b,0x54,0x24,0x34,0x8b,0x44,0x24,0x38,0x8b,0x4c,0x24,0x3c};
    constexpr std::array<unsigned char,24> material_copy{
        0xa1,0xf8,0x59,0x0a,0x01,0x56,0x8b,0x74,0x24,0x08,0x57,0x8d,
        0xb8,0x0c,0x01,0x00,0x00,0xb9,0x3a,0x00,0x00,0x00,0xf3,0xa5};
    constexpr std::array<unsigned char,19> texture_bind{
        0xa1,0x18,0x7a,0xb7,0x00,0x8b,0x57,0x18,0x52,0x53,0x8b,0x08,
        0x50,0xff,0x91,0xf4,0x00,0x00,0x00};
    constexpr std::array<unsigned char,13> wrapper_alloc{
        0x6a,0x54,0xff,0xd0,0x83,0xc4,0x08,0xeb,0x0a,0x6a,0x54,0xe8,0xf0};
    constexpr std::array<unsigned char,5> material_thunk{0xe9,0x7e,0x65,0x40,0x00};
    if(!match(0x4d6abf,material_site)||!match(0x4015cd,material_thunk)||
        !match(0x807b50,material_copy)||!match(0x80a811,texture_bind)||
        !match(0x803860,wrapper_alloc))return false;
    auto* code=static_cast<unsigned char*>(VirtualAlloc(nullptr,MaterialStub{}.size(),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if(!code)return false;
    const auto at=shadow_address(code);
    const auto s=material_stub(at,base+shadow_observation::player_root_rva,
        static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&shadow_material_trial)),0x4015cd,actors);
    std::memcpy(code,s.data(),s.size());
    DWORD old=0,ignored=0;
    if(!VirtualProtect(code,s.size(),PAGE_EXECUTE_READ,&old)||
        !FlushInstructionCache(GetCurrentProcess(),code,s.size())) {
        VirtualFree(code,0,MEM_RELEASE);return false;
    }
    auto* site=reinterpret_cast<void*>(std::uintptr_t(0x4d6abf));
    if(!VirtualProtect(site,5,PAGE_EXECUTE_READWRITE,&old)) {
        VirtualFree(code,0,MEM_RELEASE);return false;
    }
    std::array<unsigned char,5> call{0xe8};
    put(call.data()+1,at-(0x4d6abf+5u));
    shadow_draw.thread=GetCurrentThreadId();
    shadow_actors_enabled=actors;
    std::memcpy(site,call.data(),call.size());
    const bool flushed=FlushInstructionCache(GetCurrentProcess(),site,5)!=FALSE;
    const bool restored=VirtualProtect(site,5,old,&ignored)!=FALSE;
    if(!flushed||!restored) {
        try{log_line("shadow_draw_probe=warning cache_or_page_restore_failed\n",true);}catch(...){}
    }
    return true;
}
bool shadow_upload_mask_for(void* d,void*& bound_device,void*& bound_texture,const std::array<std::uint8_t,
    shadow_receiver_observation::mask_size*shadow_receiver_observation::mask_size>& mask,unsigned alpha=shadow_receiver_observation::shadow_peak_alpha) noexcept {
    using namespace shadow_receiver_observation;
    // Remain bound to the initial device for this experiment. Managed
    // textures survive Reset; a replacement device falls back to native.
    if(bound_device&&bound_device!=d)return false;
    if(!bound_texture) {
        using Create=HRESULT (WINAPI*)(void*,UINT,UINT,UINT,DWORD,DWORD,DWORD,void**);
        void* texture=nullptr;
        if(FAILED(method<Create>(d,20)(d,mask_size,mask_size,1,0,21,1,&texture))||!texture)return false;
        bound_texture=texture;bound_device=d;
    }
    using Lock=HRESULT (WINAPI*)(void*,UINT,void*,const RECT*,DWORD);
    using Unlock=HRESULT (WINAPI*)(void*,UINT);
    struct Locked {INT pitch;void* bits;};
    Locked locked{};
    if(FAILED(method<Lock>(bound_texture,16)(bound_texture,0,&locked,nullptr,0)))return false;
    const bool valid=locked.bits&&locked.pitch>=INT(mask_size*4);
    if(valid) {
        ShadowMask coverage{};
        soften_mask(mask,coverage);
        for(unsigned y=0;y<mask_size;++y) {
            std::array<std::uint32_t,mask_size> row{};
            for(unsigned x=0;x<mask_size;++x)
                row[x]=coverage_alpha(coverage[y*mask_size+x],alpha)<<24;
            std::memcpy(static_cast<unsigned char*>(locked.bits)+std::size_t(y)*locked.pitch,
                row.data(),row.size()*sizeof(row[0]));
        }
    }
    const auto hr=method<Unlock>(bound_texture,17)(bound_texture,0);
    return valid&&SUCCEEDED(hr);
}
void prepare_shadow_draw(void* d,bool pair) noexcept {
    using namespace shadow_receiver_observation;
    auto& t=shadow_draw;
    if(GetCurrentThreadId()!=t.thread)return;
    t.ready=false;t.sampled=false;
    const auto delta=t.captures-t.previous_captures;
    t.previous_captures=t.captures;
    if(!pair||delta!=1)return;
    try {
        std::array<std::uint8_t,mask_size*mask_size> mask{};
        t.result=observe(shadow_skin_completed_mesh,shadow_skin_words.data(),
            shadow_skin_vertices,t.raw.data(),shadow_trial_read,true,&mask);
        t.sampled=true;
        if(!t.result.mask_valid||!t.result.fit_valid||!t.result.pixels||t.result.border_pixels)return;
        if(!shadow_upload_mask_for(d,t.device,t.texture,mask)) {++t.rejected;return;}
        t.previous=t.raw;t.root=t.raw_root;t.lo=t.result.fit_min;t.hi=t.result.fit_max;
        ++t.uploaded;t.ready=true;
    } catch(...) {++t.rejected;}
}

// Bounded actor path for NPCs and all confirmed wall receivers. The
// validated player ground path stays unchanged. Reset at every Present.
struct ActorShadowData {
    shadow_draw_trial::RawQuad raw{};
    std::vector<std::uint32_t> skin;
    unsigned vertices=0;
    float opacity=1.0f;
    bool raw_valid=false,early=false,receiver_valid=false,wall=false;
    shadow_actor_aux::Point hit{},normal{};
};
struct ActorShadowPlan {
    shadow_actor_trial::Key key{};
    shadow_draw_trial::RawQuad previous{};
    shadow_projection::Vec2 lo{},hi{};
    bool ready=false,applied_this_frame=false,current=false,wall=false;
    void* device=nullptr;
    void* texture=nullptr;
    alignas(4) std::array<std::uint32_t,0x54/4> wrapper{};
    alignas(4) std::array<std::uint32_t,0xe8/4> material{};
};
struct ActorShadowRuntime {
    shadow_actor_trial::FrameIndex index{};
    std::array<ActorShadowData,shadow_actor_trial::max_candidates> data{};
    std::array<ActorShadowPlan,shadow_actor_trial::max_masks> plans{};
    unsigned long submits=0,raw=0,skins=0,paired=0,uploaded=0,applied=0,
        early_applied=0,rejected=0,pose_mismatch=0,overflow_frames=0,capacity_dropped=0;
    unsigned last_candidates=0,last_paired=0,last_ready=0,peak_ready=0;
    unsigned budget=shadow_actor_skin::max_frame_vertices;
    unsigned long expanded=0,expand_read_failed=0,expand_unsupported=0,expand_budget=0,
        expand_invalid_matrix=0,expand_invalid_vertex=0,native_calls=0,native_unmatched=0,native_captures=0,reference_attempts=0,reference_matches=0;
    float reference_error=-1.0f,min_opacity=1.0f;
    void* device=nullptr;
    unsigned long faded=0,invisible=0,ray_hidden=0,blob_invisible=0,early_aligned=0,early_current=0,early_rejected=0;
    unsigned long wall_retries=0,wall_hits=0,wall_applied=0,wall_rejected=0;
    unsigned long wall_native_hits=0,wall_player_hits=0,wall_player_applied=0,
        wall_expand_failed=0,wall_render_rejected=0,wall_unmatched=0;
    unsigned long blob_visits=0,blob_hidden=0,early_ray_calls=0,early_ray_misses=0,early_ray_retries=0,early_ray_hits=0;
};
ActorShadowRuntime actor_shadows;
bool shadow_actor_is_player(std::uint32_t root) noexcept {
    std::uint32_t player=0;
    return shadow_trial_read(0x90b480,&player,4)&&root==player&&combat_geometry_enabled();
}
bool shadow_actor_context() noexcept {
    return shadow_actors_enabled&&GetCurrentThreadId()==shadow_draw.thread&&
        !frontend_geometry_enabled()&&!sdl3_runtime::movie_active();
}
bool shadow_actor_use_current(std::uint32_t root) noexcept {
    if(!shadow_actor_context())return false;
    const auto i=actor_shadows.index.root(root);
    return i!=shadow_actor_trial::missing&&
        (actor_shadows.data[i].wall||actor_shadows.data[i].early);
}
bool shadow_actor_expand(unsigned i,bool count_skin) noexcept {
    auto& t=actor_shadows;
    if(i>=t.index.size())return false;
    auto& data=t.data[i];const auto key=t.index[i].key;
    if(data.vertices)return true;
    try {
        using R=shadow_actor_skin::Result;
        const auto result=shadow_actor_skin::expand(key.mesh,key.pose,shadow_trial_read,
            t.budget,data.skin,data.vertices);
        if(result==R::ok) {
            if(count_skin){t.index[i].skins=1;++t.skins;++t.expanded;}
            return true;
        } else if(result==R::read_failed)++t.expand_read_failed;
        else if(result==R::budget)++t.expand_budget;
        else if(result==R::invalid_matrix)++t.expand_invalid_matrix;
        else if(result==R::invalid_vertex)++t.expand_invalid_vertex;
        else ++t.expand_unsupported;
    } catch(...) {data.skin.clear();data.vertices=0;++t.expand_read_failed;}
    return false;
}
void __cdecl shadow_actor_submit(std::uint32_t root,std::uint32_t mesh,
    std::uint32_t params) noexcept {
    if(!shadow_actor_context()||root<0x10000||mesh<0x10000)return;
    std::array<std::uint32_t,17> words{};
    if(!shadow_trial_read(params,words.data(),sizeof(words))||!(words[0]&4)||
        words[16]<0x10000)return;
    auto& t=actor_shadows;
    ++t.submits;
    const auto i=t.index.submit({root,mesh,words[16]});
    if(i==shadow_actor_trial::missing)return;
    const bool player=shadow_actor_is_player(root);
    auto& data=t.data[i];
    data.opacity=shadow_actor_aux::opacity(words[0],words[7]);
    if(!player) {
        t.min_opacity=(std::min)(t.min_opacity,data.opacity);
        if(data.opacity<1.0f)++t.faded;
        if(!shadow_actor_aux::mask_alpha(data.opacity)){++t.invisible;return;}
    }
    // Always retain the unique mesh/pose identity above. Expand the
    // player's current vertices on demand when a wall ray is accepted;
    // on the ground the validated path uses its native CPU stream.
    if(player&&(t.reference_matches||t.reference_attempts>=120))return;
    if(player)++t.reference_attempts;
    shadow_actor_expand(i,!player);
}
void __cdecl shadow_actor_skin(std::uint32_t mesh,std::uint32_t queued,
    std::uint32_t unused) noexcept {
    (void)unused;
    if(!shadow_actor_context()||mesh<0x10000||queued<0x10000||
        std::uint64_t(queued)+0x108>0x100000000ull||
        std::uint64_t(mesh)+0xe8>0x100000000ull)return;
    std::uint32_t pose=0;
    if(!shadow_trial_read(queued+0x104,&pose,4)||!pose)return;
    auto& t=actor_shadows;
    ++t.native_calls;
    const auto i=t.index.skin(mesh,pose);
    if(i==shadow_actor_trial::missing){++t.native_unmatched;return;}
    auto& data=t.data[i];
    const bool player=shadow_actor_is_player(t.index[i].key.root);
    if(player) {
        if(!data.vertices||t.reference_matches)return;
        try {
            std::vector<std::uint32_t> native(data.skin.size());
            if(!shadow_trial_read(shadow_observation::skin_source,native.data(),native.size()*4))return;
            float max_error=0;
            for(unsigned v=0;v<data.vertices;++v)for(unsigned j=0;j<3;++j) {
                float a=0,b=0;const auto index=std::size_t(v)*6+j;
                std::memcpy(&a,&data.skin[index],4);std::memcpy(&b,&native[index],4);
                if(!std::isfinite(a)||!std::isfinite(b))return;
                max_error=(std::max)(max_error,std::fabs(a-b));
            }
            t.reference_error=max_error;
            if(max_error<0.01f)++t.reference_matches;
        }catch(...){}
        return;
    }
    if(!shadow_actor_aux::mask_alpha(data.opacity)||data.vertices)return; // no invisible caster or duplicate capture
    if(t.index[i].skins)return;
    auto& entry=t.index[i];
    std::uint32_t vertices=0,bones=0;
    if(!shadow_trial_read(mesh+4,&vertices,4)||!vertices||
        vertices>shadow_observation::skin_max_vertices||
        !shadow_trial_read(mesh+0xe4,&bones,4)||!bones||bones>256)return;
    try {
        data.skin.resize(std::size_t(vertices)*6);
        if(!shadow_trial_read(shadow_observation::skin_source,data.skin.data(),data.skin.size()*4)) {
            data.skin.clear();return;
        }
        data.vertices=vertices;entry.skins=1;++t.skins;++t.native_captures;
    } catch(...) {data.skin.clear();}
}
// Use a private native texture wrapper/material for this consumed plan.
std::uint32_t shadow_actor_apply(ActorShadowPlan& p,std::uint32_t vertices,
    std::uint32_t native_material,const shadow_draw_trial::Stream& stream) noexcept {
    using namespace shadow_draw_trial;
    if(!p.texture||!shadow_trial_writable(vertices,sizeof(stream)))return 0;
    std::array<std::uint32_t,0xe8/4> material{};
    std::array<std::uint32_t,0x54/4> wrapper{};
    if(!shadow_trial_read(native_material,material.data(),sizeof(material))||
        !shadow_trial_read(material[1],wrapper.data(),sizeof(wrapper))||
        wrapper[0]!=0||!wrapper[6]||!wrapper[2]||!wrapper[3]||
        wrapper[2]>4096||wrapper[3]>4096)return 0;
    wrapper[2]=wrapper[3]=mask_size;
    wrapper[6]=shadow_address(p.texture);
    p.wrapper=wrapper;
    material[1]=shadow_address(p.wrapper.data());
    p.material=material;
    std::memcpy(reinterpret_cast<void*>(std::uintptr_t(vertices)),stream.data(),sizeof(stream));
    p.applied_this_frame=true;
    return shadow_address(p.material.data());
}
std::uint32_t shadow_actor_material(std::uint32_t root,std::uint32_t vertices,
    std::uint32_t native_material) noexcept {
    using namespace shadow_draw_trial;
    if(!shadow_actor_context()||native_material!=0x90f1d8)return 0;
    auto& t=actor_shadows;
    const auto i=t.index.root(root);
    if(i==shadow_actor_trial::missing)return 0;
    auto& entry=t.index[i];auto& data=t.data[i];
    if(++entry.receivers!=1)return 0;
    Stream stream{};
    if(!shadow_trial_read(vertices,stream.data(),sizeof(stream)))return 0;
    data.raw=capture(stream);data.raw_valid=true;++t.raw;
    if(data.early||data.wall) {
        // Use the actual receiver plane and the CURRENT pose for every
        // wall receiver, in gameplay and scripted sequences.
        const auto reject=[&]() {
            if(data.early)++t.early_rejected;
            if(data.wall)++t.wall_render_rejected;
            return 0u;
        };
        if(!t.device||!data.receiver_valid||!data.vertices||
            !shadow_actor_aux::surface_stream(stream,data.hit,data.normal,data.wall)) {
            return reject();
        }
        if(data.early)++t.early_aligned;
        ActorShadowPlan* p=nullptr;
        for(auto& q:t.plans)if(!q.applied_this_frame&&q.key.root==root) {p=&q;break;}
        if(!p)for(auto& q:t.plans)if(!q.applied_this_frame&&!q.ready) {p=&q;break;}
        if(!p)return reject();
        p->ready=false;
        try {
            const auto aligned=capture(stream);
            std::array<std::uint8_t,mask_size*mask_size> mask{};
            const shadow_projection::Vec3 direction=data.wall?shadow_projection::Vec3{
                -data.normal[0],-data.normal[1],-data.normal[2]}:shadow_projection::Vec3{0,-1,0};
            const auto result=observe(entry.key.mesh,data.skin.data(),data.vertices,
                aligned.data(),shadow_trial_read,true,&mask,direction);
            if(!result.mask_valid||!result.fit_valid||!result.pixels||result.border_pixels||
                !reshape(stream,aligned,result.fit_min,result.fit_max)||
                !shadow_upload_mask_for(t.device,p->device,p->texture,mask,shadow_actor_aux::mask_alpha(data.opacity))) {
                return reject();
            }
            p->key=entry.key;p->previous=aligned;p->lo=result.fit_min;p->hi=result.fit_max;
            const auto material=shadow_actor_apply(*p,vertices,native_material,stream);
            if(!material)return reject();
            p->current=true;p->wall=data.wall;++t.uploaded;++t.applied;
            if(data.early){++t.early_applied;++t.early_current;}
            if(data.wall){++t.wall_applied;if(shadow_actor_is_player(root))++t.wall_player_applied;}
            return material;
        }catch(...){return reject();}
    }
    for(auto& p:t.plans) {
        if(!p.ready||p.wall||p.key.root!=root||p.key.mesh!=entry.key.mesh)continue;
        // A plan is consumed at most once in the next frame, never
        // assigned by spatial proximity or to a different root/mesh.
        p.ready=false;
        if(p.key.pose!=entry.key.pose) {++t.pose_mismatch;return 0;}
        if(!p.texture||!reshape(stream,p.previous,p.lo,p.hi)) {++t.rejected;return 0;}
        const auto material=shadow_actor_apply(p,vertices,native_material,stream);
        if(!material){++t.rejected;return 0;}
        ++t.applied;
        return material;
    }
    return 0;
}
// The root's packed tint is also available before model submission,
// when the native drop-shadow attachment is updated by the simulation.
bool shadow_actor_invisible(std::uint32_t root) noexcept {
    using namespace shadow_actor_trial;
    if(root<0x10000||root>0xffffff00u||shadow_actor_is_player(root))return false;
    auto& t=actor_shadows;
    const auto i=t.index.root(root);
    bool known=i!=missing;
    if(known&&!shadow_actor_aux::mask_alpha(t.data[i].opacity))return true;
    if(!known)for(const auto& p:t.plans)if(p.key.root==root){known=true;break;}
    if(!known)return false;
    std::uint32_t color=0,tint=0,rgba=0;
    return shadow_trial_read(root+0x94,&color,4)&&color>=0x10000&&color<=0xffffffebu&&
        shadow_trial_read(color+0x14,&tint,4)&&shadow_trial_read(tint,&rgba,4)&&(rgba>>24)==0;
}
// The standard shadow entity is a separate native path (dropshadow).
// Its update at 0x785926 receives a character component in ESI (root+4)
// and a 12-byte drop-shadow attachment in ECX (owner, shadow entity, scale).
// Only suppress native visibility when a private dynamic mask for exactly
// that character is prepared/consumed this frame; leave other actors alone.
std::uint32_t __cdecl shadow_actor_hide_blob(std::uint32_t component,std::uint32_t record) noexcept {
    if(!shadow_actor_context()||component<0x10000||record<0x10000||
        std::uint64_t(component)+8>0x100000000ull)return 0;
    auto& t=actor_shadows;
    ++t.blob_visits;
    std::uint32_t root=0;
    std::array<std::uint32_t,3> attachment{};
    if(!shadow_trial_read(component+4,&root,4)||!root||
        !shadow_trial_read(record,attachment.data(),sizeof(attachment))||
        attachment[0]<0x10000||attachment[1]<0x10000||shadow_actor_is_player(root)||
        shadow_actor_is_player(attachment[0]))return 0;
    if(shadow_actor_invisible(root)||shadow_actor_invisible(attachment[0])) {
        ++t.blob_hidden;++t.blob_invisible;return 1;
    }
    for(const auto& plan:t.plans) {
        if(shadow_actor_aux::replaces_blob(root,plan.key.root,plan.ready,plan.applied_this_frame)||
           shadow_actor_aux::replaces_blob(attachment[0],plan.key.root,plan.ready,plan.applied_this_frame)) {
            ++t.blob_hidden;return 1;
        }
    }
    return 0;
}
// The standard native drop-shadow path uses collision flags 0x2003
// (terrain + eligible static collision objects). The old four-unit
// high-detail query uses 5 and can miss the scripted scene's geometry.
std::uint32_t __cdecl shadow_actor_receiver_ray(std::uint32_t root,const std::uint32_t* args) noexcept {
    using Ray=unsigned char (__cdecl*)(std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t,
        std::uint32_t,std::uint32_t,std::uint32_t,std::uint32_t);
    const auto native=reinterpret_cast<Ray>(std::uintptr_t(0x408297));
    auto& t=actor_shadows;
    unsigned i=shadow_actor_trial::missing;
    const bool context=shadow_actor_context();
    if(context) {
        if(shadow_actor_invisible(root)){++t.ray_hidden;return 0;}
        i=t.index.root(root);
    }
    const auto native_hit=native(args[0],args[1],args[2],args[3],args[4],args[5],args[6],args[7]);
    if(!context)return native_hit;
    shadow_actor_aux::Point native_normal{},native_position{};
    const bool native_wall=native_hit&&shadow_trial_read(args[5],native_normal.data(),sizeof(native_normal))&&
        std::isfinite(native_normal[1])&&std::abs(native_normal[1])<0.35f;
    if(i==shadow_actor_trial::missing){if(native_wall)++t.wall_unmatched;return native_hit;}
    auto* data=&t.data[i];
    data->wall=false;data->receiver_valid=false;
    const bool player=shadow_actor_is_player(root);
    const bool intro=InterlockedCompareExchange(&shadow_skin_captures,0,0)==0&&
        t.index.size()==1&&!player&&data->vertices!=0;
    data->early=intro;
    if(intro) {
        ++t.early_ray_calls;
        if(!native_hit)++t.early_ray_misses;
    }
    // A native non-wall hit uses the unchanged gameplay ground path.
    if(native_hit&&!native_wall&&!intro)return native_hit;
    auto hit=native_hit;
    shadow_actor_aux::Point start{},end{},a{},b{};
    const bool segment=shadow_trial_read(args[0],start.data(),sizeof(start))&&
        shadow_trial_read(args[1],end.data(),sizeof(end));
    const auto ensure_skin=[&] {
        if(data->vertices||shadow_actor_expand(i,true))return true;
        ++t.wall_expand_failed;return false;
    };
    const auto write_hit=[&](const auto& p,const auto& n,std::uint32_t owner) {
        if(!shadow_trial_writable(args[4],sizeof(p))||!shadow_trial_writable(args[5],sizeof(n))||
            (args[7]&&!shadow_trial_writable(args[7],sizeof(owner))))return false;
        std::memcpy(reinterpret_cast<void*>(std::uintptr_t(args[4])),p.data(),sizeof(p));
        std::memcpy(reinterpret_cast<void*>(std::uintptr_t(args[5])),n.data(),sizeof(n));
        if(args[7])std::memcpy(reinterpret_cast<void*>(std::uintptr_t(args[7])),&owner,sizeof(owner));
        return true;
    };
    // A hit on a wall from the downward native ray lies several units
    // below the animated actor. Recast horizontally at the current
    // height, toward the wall. Only accept real, nearby collision.
    // A normal gameplay wall-crawl often already supplies the correct
    // contact. Reuse it; only recast on misses or displaced wall hits.
    if(native_wall&&segment&&shadow_trial_read(args[4],native_position.data(),sizeof(native_position))&&
        shadow_actor_aux::nearby_wall_contact(start,native_position,native_normal)&&ensure_skin()) {
        ++t.wall_native_hits;++t.wall_hits;data->wall=true;
    } else if((!native_hit||native_wall)&&segment&&args[3]==5&&args[2]&&
        shadow_actor_aux::wall_segment(start,end,a,b,native_wall?&native_normal:nullptr)) {
        ++t.wall_retries;
        shadow_actor_aux::Point p{},n{};
        std::uint32_t owner=0;
        const auto retry=native(shadow_address(a.data()),shadow_address(b.data()),args[2],args[3],
            shadow_address(p.data()),shadow_address(n.data()),0,shadow_address(&owner));
        if(retry&&shadow_actor_aux::wall_hit(a,b,p,n)&&ensure_skin()&&write_hit(p,n,owner)) {
            ++t.wall_hits;hit=retry;data->wall=true;
        }
    }
    // Keep the accepted intro policy: suppress a displaced native wall
    // hit when recovery fails. Elsewhere preserve native fallback for
    // this trial if the geometry or current pose could not be verified.
    if(native_wall&&!data->wall){++t.wall_rejected;if(intro)hit=0;}
    if(intro&&!native_hit&&!hit) {
        // Preserve the bounded ground-only recovery for non-wall poses.
        if(segment&&args[3]==5&&args[2]&&shadow_actor_aux::retry_segment(start,end,a,b)) {
            ++t.early_ray_retries;
            shadow_actor_aux::Point p{},n{};
            std::uint32_t owner=0;
            const auto retry=native(shadow_address(a.data()),shadow_address(b.data()),args[2],0x2003,
                shadow_address(p.data()),shadow_address(n.data()),0,shadow_address(&owner));
            if(retry&&std::isfinite(p[0])&&std::isfinite(p[1])&&std::isfinite(p[2])&&
                std::abs(p[0]-start[0])<0.1f&&std::abs(p[2]-start[2])<0.1f&&
                p[1]>=b[1]-0.01f&&p[1]<=a[1]+0.01f&&std::isfinite(n[1])&&std::abs(n[1])>=0.65f&&
                write_hit(p,n,owner)) {
                ++t.early_ray_hits;hit=retry;
            }
        }
    }
    if(data->wall&&player)++t.wall_player_hits;
    data->receiver_valid=(data->early||data->wall)&&hit&&shadow_trial_read(args[4],data->hit.data(),sizeof(data->hit))&&
        shadow_trial_read(args[5],data->normal.data(),sizeof(data->normal));
    if((intro&&(t.early_ray_calls<=1||t.early_ray_calls%100==0))||
        (player&&data->wall&&(t.wall_player_hits<=1||t.wall_player_hits%100==0)))try {
        std::ostringstream line;
        line<<(intro?"shadow_intro_receiver":"shadow_gameplay_wall_receiver")<<" call="<<(intro?t.early_ray_calls:t.wall_player_hits)
            <<" sector=0x"<<std::hex<<args[2]<<std::dec
            <<" native_hit="<<unsigned(native_hit)<<" hit="<<unsigned(hit)<<" wall="<<data->wall
            <<" start="<<start[0]<<","<<start[1]<<","<<start[2]
            <<" end="<<end[0]<<","<<end[1]<<","<<end[2];
        if(data->receiver_valid)line<<" position="<<data->hit[0]<<","<<data->hit[1]<<","<<data->hit[2]
            <<" normal="<<data->normal[0]<<","<<data->normal[1]<<","<<data->normal[2];
        line<<"\n";log_line(line.str(),true);
    }catch(...){}
    return hit;
}
template<class MakeStub>
bool shadow_install_aux_call(std::uint32_t site,MakeStub make) noexcept {
    // All call-site and destination bytes were matched before entering.
    const auto prototype=make(0);
    auto* code=static_cast<unsigned char*>(VirtualAlloc(nullptr,prototype.size(),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if(!code)return false;
    const auto at=shadow_address(code);
    const auto bytes=make(at);
    std::memcpy(code,bytes.data(),bytes.size());
    DWORD old=0,ignored=0;
    if(!VirtualProtect(code,bytes.size(),PAGE_EXECUTE_READ,&old)||
        !FlushInstructionCache(GetCurrentProcess(),code,bytes.size())) {
        VirtualFree(code,0,MEM_RELEASE);return false;
    }
    auto* call_site=reinterpret_cast<void*>(std::uintptr_t(site));
    if(!VirtualProtect(call_site,5,PAGE_EXECUTE_READWRITE,&old)) {
        VirtualFree(code,0,MEM_RELEASE);return false;
    }
    std::array<unsigned char,5> call{0xe8};
    shadow_draw_trial::put(call.data()+1,at-(site+5u));
    std::memcpy(call_site,call.data(),call.size());
    const bool flushed=FlushInstructionCache(GetCurrentProcess(),call_site,5)!=FALSE;
    const bool restored=VirtualProtect(call_site,5,old,&ignored)!=FALSE;
    if(!flushed||!restored) {
        try{log_line("shadow_actor_aux_probe=warning cache_or_page_restore_failed\n",true);}catch(...){}
    }
    return true;
}
bool install_shadow_actor_blob(std::uint32_t base) noexcept {
    if(base!=0x400000u||frontend_geometry_enabled()||combat_geometry_enabled())return false;
    const auto match=[](std::uint32_t at,const auto& expected) {
        auto actual=expected;
        return shadow_trial_read(at,actual.data(),actual.size())&&actual==expected;
    };
    constexpr std::array<unsigned char,12> site{0xe8,0x56,0x44,0xc8,0xff,0x83,0xc7,0x0c,0x3b,0xfb,0x75,0xe1};
    constexpr std::array<unsigned char,9> context{0xff,0x90,0xc0,0,0,0,0x50,0x8b,0xcf};
    constexpr std::array<unsigned char,5> thunk{0xe9,0x5a,0xcf,0x36,0};
    constexpr std::array<unsigned char,16> native{0x8a,0x44,0x24,0x04,0x81,0xec,0x90,0,0,0,0x84,0xc0,0x56,0x57,0x8b,0xf1};
    if(!match(0x785926,site)||!match(0x78591d,context)||!match(0x409d81,thunk)||!match(0x776ce0,native))return false;
    return shadow_install_aux_call(0x785926,[](std::uint32_t at) {
        return shadow_actor_aux::blob_stub(at,shadow_address(&shadow_actor_hide_blob),0x409d81);
    });
}
bool install_shadow_actor_ray(std::uint32_t base) noexcept {
    if(base!=0x400000u||frontend_geometry_enabled()||combat_geometry_enabled())return false;
    const auto match=[](std::uint32_t at,const auto& expected) {
        auto actual=expected;
        return shadow_trial_read(at,actual.data(),actual.size())&&actual==expected;
    };
    constexpr std::array<unsigned char,16> site{0xe8,0x65,0x1a,0xf3,0xff,0x83,0xc4,0x20,0x84,0xc0,0x0f,0x84,0xca,0x02,0,0};
    constexpr std::array<unsigned char,5> thunk{0xe9,0x54,0x60,0x17,0};
    constexpr std::array<unsigned char,9> native{0x8b,0x44,0x24,0x10,0x83,0xec,0x0c,0x53,0x55};
    if(!match(0x4d682d,site)||!match(0x408297,thunk)||!match(0x57e2f0,native))return false;
    return shadow_install_aux_call(0x4d682d,[](std::uint32_t) {
        return shadow_actor_aux::ray_stub(shadow_address(&shadow_actor_receiver_ray));
    });
}
void prepare_actor_shadows(void* d) noexcept {
    using namespace shadow_receiver_observation;
    using namespace shadow_actor_trial;
    auto& t=actor_shadows;
    if(GetCurrentThreadId()!=shadow_draw.thread)return;
    t.device=d;
    t.last_candidates=t.index.size();t.last_paired=0;t.last_ready=0;
    for(auto& p:t.plans){
        p.ready=p.applied_this_frame&&p.current;p.applied_this_frame=false;p.current=false;
        if(p.ready)++t.last_ready;
    }
    if(t.index.overflow())++t.overflow_frames;
    else if(shadow_actor_context())for(unsigned i=0;i<t.index.size();++i) {
        const auto& e=t.index[i];auto& data=t.data[i];
        if(data.early||data.wall||!shadow_actor_aux::mask_alpha(data.opacity)||!e.paired()||t.index.skin(e.key.mesh,e.key.pose)!=i||t.index.root(e.key.root)!=i||
            !data.raw_valid||!data.vertices||data.skin.size()!=std::size_t(data.vertices)*6||
            shadow_actor_is_player(e.key.root))continue;
        ++t.paired;++t.last_paired;
        ActorShadowPlan* plan=nullptr;
        for(auto& p:t.plans)if(!p.ready&&p.key.root==e.key.root) {plan=&p;break;}
        if(!plan)for(auto& p:t.plans)if(!p.ready&&!p.key.root) {plan=&p;break;}
        if(!plan)for(auto& p:t.plans)if(!p.ready) {plan=&p;break;}
        if(!plan) {++t.capacity_dropped;continue;}
        try {
            std::array<std::uint8_t,mask_size*mask_size> mask{};
            const auto result=observe(e.key.mesh,data.skin.data(),data.vertices,
                data.raw.data(),shadow_trial_read,true,&mask);
            if(!result.mask_valid||!result.fit_valid||!result.pixels||result.border_pixels) {++t.rejected;continue;}
            if(!shadow_upload_mask_for(d,plan->device,plan->texture,mask,shadow_actor_aux::mask_alpha(data.opacity))) {++t.rejected;continue;}
            plan->key=e.key;plan->previous=data.raw;plan->lo=result.fit_min;plan->hi=result.fit_max;
            plan->wall=false;plan->ready=true;++t.uploaded;++t.last_ready;
        }catch(...) {++t.rejected;}
    }
    t.peak_ready=(std::max)(t.peak_ready,t.last_ready);
    t.index.reset();t.budget=shadow_actor_skin::max_frame_vertices;
    // Invalidate captured geometry after every frame, including failed
    // captures and transitions. Keep allocated capacity for later frames.
    for(auto& data:t.data){data.vertices=0;data.opacity=1.0f;data.raw_valid=false;data.early=false;
        data.receiver_valid=false;data.wall=false;data.skin.clear();}
}

bool install_shadow_milestones(std::uint32_t base,bool skip_quad,bool trace_player,bool trace_skin,bool trace_receiver,bool actors) noexcept {
    using namespace shadow_observation;
    static_assert(sizeof(void*)==4);
    if(base!=0x400000u||frontend_geometry_enabled()||combat_geometry_enabled())return false;
    const auto read=[](std::uint32_t a,void* out,std::size_t n) noexcept {
        SIZE_T got=0;
        return ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(std::uintptr_t(a)),
            out,n,&got)&&got==n;
    };
    if(!milestones_guarded(base,read)||(skip_quad&&!quad_skip_guarded(base,read)))return false;
    constexpr std::size_t stride=128;
    static_assert(stride>=ReceiverCounterStub{}.size());
    static_assert(stride>=SkinSubmitStub{}.size()+shadow_actor_trial::ObserverStub{}.size());
    const auto bytes=milestones.size()*stride;
    auto* code=static_cast<unsigned char*>(VirtualAlloc(nullptr,bytes,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if(!code)return false;
    const auto code_address=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(code));
    std::array<std::array<unsigned char,5>,milestones.size()> jumps{};
    for(std::size_t i=0;i<milestones.size();++i) {
        const auto offset=static_cast<std::uint32_t>(i*stride);
        const auto counter=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&shadow_milestones[i]));
        if(trace_skin&&i==0) {
            const auto prefix=actors?shadow_actor_trial::ObserverStub{}.size():0u;
            const auto stub=skin_submit_stub(code_address+offset+static_cast<std::uint32_t>(prefix),counter,base+player_root_rva,
                shadow_address(&shadow_player_matches[0]),shadow_address(&shadow_skin_mesh),
                shadow_address(&shadow_skin_pose),base+milestones[i].target_rva);
            if(actors) {
                const auto bridge=shadow_actor_trial::observer_stub(code_address+offset,
                    static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&shadow_actor_submit)),
                    code_address+offset+static_cast<std::uint32_t>(prefix),true);
                std::memcpy(code+offset,bridge.data(),bridge.size());
            }
            std::memcpy(code+offset+prefix,stub.data(),stub.size());
        } else if(trace_receiver&&i==3) {
            const auto stub=receiver_counter_stub(code_address+offset,counter,base+player_root_rva,
                shadow_address(shadow_receiver_words.data()),shadow_address(&shadow_receiver_captures),
                base+milestones[i].target_rva);
            std::memcpy(code+offset,stub.data(),stub.size());
        } else if(trace_player&&i<2) {
            const auto match=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&shadow_player_matches[i]));
            const auto stub=player_counter_stub(code_address+offset,counter,match,
                base+player_root_rva,i==1,base+milestones[i].target_rva);
            std::memcpy(code+offset,stub.data(),stub.size());
        } else {
            const auto stub=skip_quad&&i==1?skip_quad_stub(code_address+offset,counter):
                counter_stub(code_address+offset,counter,base+milestones[i].target_rva);
            std::memcpy(code+offset,stub.data(),stub.size());
        }
        jumps[i]=redirect(milestones[i],base,code_address+offset);
    }
    DWORD old=0;
    if(!VirtualProtect(code,bytes,PAGE_EXECUTE_READ,&old)||
       !FlushInstructionCache(GetCurrentProcess(),code,bytes)) {
        VirtualFree(code,0,MEM_RELEASE);return false;
    }
    // The three function sites share the 0x4d6000 code page.
    auto* thunk=reinterpret_cast<void*>(std::uintptr_t(base+0x411a));
    auto* body=reinterpret_cast<void*>(std::uintptr_t(base+0xd6705));
    constexpr std::size_t body_size=0xd6f78+5-0xd6705;
    DWORD thunk_old=0,body_old=0,ignored=0;
    if(!VirtualProtect(thunk,5,PAGE_EXECUTE_READWRITE,&thunk_old)) {
        VirtualFree(code,0,MEM_RELEASE);return false;
    }
    if(!VirtualProtect(body,body_size,PAGE_EXECUTE_READWRITE,&body_old)) {
        VirtualProtect(thunk,5,thunk_old,&ignored);
        VirtualFree(code,0,MEM_RELEASE);return false;
    }
    for(std::size_t i=0;i<milestones.size();++i)
        std::memcpy(reinterpret_cast<void*>(std::uintptr_t(base+milestones[i].rva)),
            jumps[i].data(),jumps[i].size());
    const bool flushed=FlushInstructionCache(GetCurrentProcess(),thunk,5)&&
        FlushInstructionCache(GetCurrentProcess(),body,body_size);
    const bool restored_body=VirtualProtect(body,body_size,body_old,&ignored)!=FALSE;
    const bool restored_thunk=VirtualProtect(thunk,5,thunk_old,&ignored)!=FALSE;
    if(!flushed||!restored_body||!restored_thunk) {
        try{log_line("shadow_milestones=warning cache_or_page_restore_failed\n",true);}catch(...){}
    }
    // The stubs remain alive for the lifetime of the game process.
    return true;
}
// Install only the six-byte, independently guarded CPU-skin completion hook.
bool install_shadow_skin(std::uint32_t base,bool actors) noexcept {
    using namespace shadow_observation;
    if(base!=0x400000u||frontend_geometry_enabled()||combat_geometry_enabled())return false;
    const auto read=[](std::uint32_t a,void* out,std::size_t n) noexcept {
        SIZE_T got=0;
        return ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(std::uintptr_t(a)),
            out,n,&got)&&got==n;
    };
    if(!skin_guarded(base,read))return false;
    const auto prefix=actors?shadow_actor_trial::ObserverStub{}.size():0u;
    const auto bytes=SkinCaptureStub{}.size()+prefix;
    auto* code=static_cast<unsigned char*>(VirtualAlloc(nullptr,bytes,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if(!code)return false;
    const auto address=shadow_address(code),site=base+skin_rva;
    const auto stub=skin_capture_stub(address+static_cast<std::uint32_t>(prefix),shadow_address(&shadow_skin_mesh),shadow_address(&shadow_skin_pose),
        shadow_address(&shadow_skin_vertices),shadow_address(&shadow_skin_bones),shadow_address(shadow_skin_words.data()),
        shadow_address(&shadow_skin_completed_mesh),shadow_address(&shadow_skin_captures),site+6);
    if(actors) {
        const auto bridge=shadow_actor_trial::observer_stub(address,
            static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&shadow_actor_skin)),
            address+static_cast<std::uint32_t>(prefix),false);
        std::memcpy(code,bridge.data(),bridge.size());
    }
    std::memcpy(code+prefix,stub.data(),stub.size());
    DWORD old=0;
    if(!VirtualProtect(code,bytes,PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),code,bytes)) {
        VirtualFree(code,0,MEM_RELEASE);return false;
    }
    auto* location=reinterpret_cast<void*>(std::uintptr_t(site));
    const auto jump=skin_redirect(site,address);
    if(!VirtualProtect(location,jump.size(),PAGE_EXECUTE_READWRITE,&old)) {
        VirtualFree(code,0,MEM_RELEASE);return false;
    }
    std::memcpy(location,jump.data(),jump.size());
    const bool flushed=FlushInstructionCache(GetCurrentProcess(),location,jump.size())!=FALSE;
    DWORD ignored=0;
    const bool restored=VirtualProtect(location,jump.size(),old,&ignored)!=FALSE;
    if(!flushed||!restored) {
        try{log_line("shadow_skin_probe=warning cache_or_page_restore_failed\n",true);}catch(...){}
    }
    return true;
}
// Observe only the two verified native target switches, not the global
// D3D8 vtable. Their depth, color surface, device and return value are
// forwarded unchanged. GetDesc only reads a successfully submitted surface.
alignas(4) volatile LONG shadow_pass_attempts[2]{},shadow_pass_success[2]{};
HRESULT observe_shadow_pass(unsigned index,void* device,void* target,void* depth) noexcept {
    using SetTarget=HRESULT (WINAPI*)(void*,void*,void*);
    const HRESULT result=method<SetTarget>(device,31)(device,target,depth);
    const auto count=static_cast<unsigned long>(InterlockedIncrement(&shadow_pass_attempts[index]));
    if(SUCCEEDED(result))InterlockedIncrement(&shadow_pass_success[index]);
    // Bound the detailed log: the ordinary per-second samples carry totals.
    if(index==0&&(count<=8||(count<=4800&&count%120==0))) {
        video_mode_observation::Surface color{};
        HRESULT desc_hr=E_FAIL;
        if(SUCCEEDED(result)&&target) {
            using GetDesc=HRESULT (WINAPI*)(void*,video_mode_observation::Surface*);
            desc_hr=method<GetDesc>(target,8)(target,&color);
        }
        try {
            std::ostringstream line;
            line<<"shadow_pass_target tick_ms="<<GetTickCount64()
                <<" call="<<count<<" gameplay="<<combat_geometry_enabled()
                <<" target_hr=0x"<<std::hex<<static_cast<unsigned long>(result)
                <<" desc_hr=0x"<<static_cast<unsigned long>(desc_hr)<<std::dec;
            if(SUCCEEDED(desc_hr))line<<" size="<<color.width<<"x"<<color.height
                <<" format="<<color.format<<" usage="<<color.usage<<" pool="<<color.pool;
            line<<"\n";log_line(line.str(),true);
        }catch(...){}
    }
    return result;
}
HRESULT WINAPI shadow_pass_offscreen(void* device,void* target,void* depth) noexcept {
    return observe_shadow_pass(0,device,target,depth);
}
HRESULT WINAPI shadow_pass_restore(void* device,void* target,void* depth) noexcept {
    return observe_shadow_pass(1,device,target,depth);
}
bool install_shadow_pass_observation(std::uint32_t base) noexcept {
    using namespace shadow_observation;
    static_assert(sizeof(void*)==4);
    if(frontend_geometry_enabled()||combat_geometry_enabled())return false;
    const auto read=[](std::uint32_t a,void* out,std::size_t n) noexcept {
        SIZE_T got=0;
        return ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(std::uintptr_t(a)),
            out,n,&got)&&got==n;
    };
    if(!passes_guarded(base,read))return false;
    constexpr auto bytes=pass_rvas.size()*PassStub{}.size();
    auto* code=static_cast<unsigned char*>(VirtualAlloc(nullptr,bytes,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if(!code)return false;
    const auto code_address=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(code));
    const std::array<std::uint32_t,2> observers{
        static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&shadow_pass_offscreen)),
        static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&shadow_pass_restore))
    };
    std::array<std::array<unsigned char,5>,pass_rvas.size()> jumps{};
    for(std::size_t i=0;i<pass_rvas.size();++i) {
        const auto offset=static_cast<std::uint32_t>(i*PassStub{}.size());
        const auto address=base+pass_rvas[i];
        const auto stub=pass_stub(code_address+offset,observers[i],address+5);
        std::memcpy(code+offset,stub.data(),stub.size());
        jumps[i]=pass_redirect(address,code_address+offset);
    }
    DWORD old=0;
    if(!VirtualProtect(code,bytes,PAGE_EXECUTE_READ,&old)||
       !FlushInstructionCache(GetCurrentProcess(),code,bytes)) {
        VirtualFree(code,0,MEM_RELEASE);return false;
    }
    // Both calls inhabit the same original 0x802000 code page.
    auto* sites=reinterpret_cast<void*>(std::uintptr_t(base+pass_rvas[0]));
    constexpr std::size_t site_bytes=pass_rvas[1]+5-pass_rvas[0];
    DWORD page_old=0,ignored=0;
    if(!passes_guarded(base,read)||!VirtualProtect(sites,site_bytes,PAGE_EXECUTE_READWRITE,&page_old)) {
        VirtualFree(code,0,MEM_RELEASE);return false;
    }
    for(std::size_t i=0;i<pass_rvas.size();++i)
        std::memcpy(reinterpret_cast<void*>(std::uintptr_t(base+pass_rvas[i])),
            jumps[i].data(),jumps[i].size());
    const bool flushed=FlushInstructionCache(GetCurrentProcess(),sites,site_bytes)!=FALSE;
    const bool restored=VirtualProtect(sites,site_bytes,page_old,&ignored)!=FALSE;
    if(!flushed||!restored) {
        try{log_line("shadow_pass_probe=warning cache_or_page_restore_failed\n",true);}catch(...){}
    }
    // The stubs remain alive until process exit.
    return true;
}
// Integrated SDL transport controlled by the original game's VIBRATION
// option. Keep the scheduler and native device calls intact.
DWORD vibration_thread=0;
unsigned vibration_events=0,vibration_installed_mask=0;
std::uint32_t vibration_preview_scheduler=0;
vibration_settings::Preference vibration_preference{};
wchar_t vibration_ini_path[32768]{};
bool vibration_sync_needed=true;
constexpr unsigned vibration_preference_mask=1u<<static_cast<unsigned>(vibration_observation::Kind::disable);

bool vibration_env_one(const wchar_t* name) noexcept {
    wchar_t value[4]{};
    return GetEnvironmentVariableW(name,value,4)==1&&value[0]==L'1';
}
bool vibration_trace_enabled() noexcept {
    static const bool enabled=vibration_env_one(L"SPIDERMAN2K2FIX_VIBRATION_TRACE");
    return enabled;
}
bool vibration_transport_requested() noexcept {
    return integrated_menu_enabled();
}
bool vibration_transport_ready() noexcept {
    return vibration_transport_requested()&&
        (vibration_installed_mask&vibration_observation::transport_mask)==vibration_observation::transport_mask;
}
std::uint32_t vibration_info_address() noexcept {
    std::uint32_t game=0,info=0;
    if(shadow_trial_read(0x920690,&game,4)&&game&&game<=0xfffffee0u&&
       shadow_trial_read(game+0x11c,&info,4)&&info&&info<=0xffffeb20u)
        return info+0x14dc;
    return 0;
}
bool write_vibration_ini(unsigned value) noexcept {
    const auto* text=value?L"1":L"0";
    wchar_t readback[16]{};
    const bool written=WritePrivateProfileStringW(vibration_settings::section,vibration_settings::key,text,vibration_ini_path)!=0;
    const bool verified=written&&GetPrivateProfileStringW(vibration_settings::section,vibration_settings::key,L"",readback,16,vibration_ini_path)==1&&
        readback[0]==text[0];
    if(verified)WritePrivateProfileStringW(nullptr,nullptr,nullptr,vibration_ini_path);
    try {log_line("vibration_ini_write="+std::string(verified?"saved":"failed")+" value="+std::to_string(value)+"\n",true);}catch(...){}
    return verified;
}
std::uint32_t __cdecl vibration_store_value(std::uint32_t kind,std::uint32_t requested) noexcept {
    if(GetCurrentThreadId()!=vibration_thread)return requested;
    if(kind==0){vibration_preference.cancel();vibration_sync_needed=true;}
    return vibration_preference.assign(kind==1&&frontend_geometry_enabled(),requested,GetTickCount64(),write_vibration_ini);
}
bool install_vibration_preference() noexcept {
    using namespace vibration_settings;
    if(!vibration_transport_ready()||!(vibration_installed_mask&vibration_preference_mask))return false;
    const DWORD n=GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_VIBRATION_INI",vibration_ini_path,32768);
    if(!n||n>=32768)return false;
    const auto attrs=GetFileAttributesW(vibration_ini_path);
    if(attrs==INVALID_FILE_ATTRIBUTES||(attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return false;
    wchar_t value[16]{};
    const auto len=GetPrivateProfileStringW(section,key,L"",value,16,vibration_ini_path);
    unsigned preference=1;
    if(!parse(std::wstring_view(value,len),preference))return false;
    for(const auto& site:stores) {
        std::array<unsigned char,6> actual{};
        if(!shadow_trial_read(site.address,actual.data(),actual.size())||actual!=site.original)return false;
    }
    constexpr auto bytes=stores.size()*StoreStub{}.size();
    auto* code=static_cast<unsigned char*>(VirtualAlloc(nullptr,bytes,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if(!code)return false;
    const auto at=shadow_address(code),helper=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&vibration_store_value));
    for(unsigned i=0;i<stores.size();++i) {
        const auto offset=static_cast<std::uint32_t>(i*StoreStub{}.size());
        const auto stub=store_stub(at+offset,helper,stores[i]);
        std::memcpy(code+offset,stub.data(),stub.size());
    }
    DWORD old=0;
    if(!VirtualProtect(code,bytes,PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),code,bytes)) {
        VirtualFree(code,0,MEM_RELEASE);return false;
    }
    // Both stores are on the same thread; make both pages writable
    // before installing either branch. No partially installed policy.
    std::array<DWORD,stores.size()> protect{};
    unsigned count=0;
    for(;count<stores.size();++count) {
        auto* p=reinterpret_cast<void*>(std::uintptr_t(stores[count].address));
        if(!VirtualProtect(p,6,PAGE_EXECUTE_READWRITE,&protect[count]))break;
    }
    bool installed=count==stores.size();
    if(installed)for(unsigned i=0;i<stores.size();++i) {
        auto* p=reinterpret_cast<unsigned char*>(std::uintptr_t(stores[i].address));
        const auto j=vibration_observation::jump(stores[i].address,at+static_cast<std::uint32_t>(i*StoreStub{}.size()));
        std::memcpy(p,j.data(),j.size());p[5]=0x90;
        if(!FlushInstructionCache(GetCurrentProcess(),p,6))installed=false;
    }
    if(!installed&&count==stores.size())for(const auto& site:stores) {
        auto* p=reinterpret_cast<void*>(std::uintptr_t(site.address));
        std::memcpy(p,site.original.data(),site.original.size());FlushInstructionCache(GetCurrentProcess(),p,6);
    }
    for(unsigned i=0;i<count;++i) {
        DWORD ignored=0;VirtualProtect(reinterpret_cast<void*>(std::uintptr_t(stores[i].address)),6,protect[i],&ignored);
    }
    if(!installed){VirtualFree(code,0,MEM_RELEASE);return false;}
    vibration_preference.value=preference;vibration_preference.ready=true;
    return true;
}
struct VibrationState {
    bool manager_known=false,object_known=false;
    int option=-1; // unknown until the original game info exists
    std::uint32_t manager=0,object=0,flags=0,slot=0,selected=0,device=0,
        output=0,stop=0,selected_output=0,selected_stop=0,active=0,resume=0;
    float peak=0,duration=0,level=0,remaining=0;
};
VibrationState vibration_state(std::uint32_t object=0) noexcept {
    using namespace vibration_observation;
    VibrationState s{};
    std::uint32_t option=0;
    const auto field=vibration_info_address();
    if(field&&shadow_trial_read(field,&option,4)&&option<=1)s.option=static_cast<int>(option);
    std::array<std::uint32_t,24> manager{};
    if(shadow_trial_read(0x9473a8,&s.manager,4)&&
        shadow_trial_read(s.manager,manager.data(),sizeof(manager))) {
        s.manager_known=true;s.object=manager[1];s.flags=manager[0x20/4];
        s.slot=manager[0x58/4];
        if(s.slot>=1&&s.slot<=10)s.selected=manager[0x2c/4+s.slot];
    }
    if(object)s.object=object;
    std::array<std::uint32_t,24> state{};
    if(shadow_trial_read(s.object,state.data(),sizeof(state))) {
        s.object_known=true;s.device=state[0];s.peak=as_float(state[1]);
        s.duration=as_float(state[2]);s.level=as_float(state[0x1c/4]);
        s.remaining=as_float(state[0x4c/4]);s.active=state[0x58/4]&255u;
        s.resume=state[0x5c/4]&255u;
    }
    const auto methods=[](std::uint32_t device,std::uint32_t& output,std::uint32_t& stop) {
        std::uint32_t table=0;
        if(!shadow_trial_read(device,&table,4)||table>0xffffffb7u)return;
        if(!shadow_trial_read(table+0x3c,&output,4))output=0;
        if(!shadow_trial_read(table+0x40,&stop,4))stop=0;
    };
    methods(s.device,s.output,s.stop);methods(s.selected,s.selected_output,s.selected_stop);
    return s;
}
void synchronize_vibration_ini() noexcept {
    if(!vibration_preference.ready||!vibration_sync_needed||GetCurrentThreadId()!=vibration_thread)return;
    const auto field=vibration_info_address();
    std::uint32_t current=0;
    if(!field||!shadow_trial_read(field,&current,4))return;
    const std::uint32_t wanted=vibration_preference.value;
    SIZE_T written=0;
    if(current!=wanted&&(!WriteProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(std::uintptr_t(field)),
       &wanted,4,&written)||written!=4))return;
    const auto state=vibration_state();
    if(!state.manager_known||!state.object_known)return;
    // At startup or after reconstruction, apply Off to the genuine native
    // scheduler as well; do not override transient native pauses when On.
    if(!wanted&&!(state.flags&2u)) {
        using Disable=void (__thiscall*)(void*);
        reinterpret_cast<Disable>(0x7c7370)(reinterpret_cast<void*>(std::uintptr_t(state.object)));
        sdl3_runtime::vibration_stop();
    }
    vibration_sync_needed=false;
    try{log_line("vibration_ini_sync="+std::to_string(wanted)+"\n",true);}catch(...){}
}
void vibration_state_fields(std::ostringstream& line,const VibrationState& state) {
    line<<" manager_known="<<state.manager_known<<" object_known="<<state.object_known
        <<" option="<<state.option<<" disabled="<<((state.flags&2u)!=0)<<" resume="<<state.resume<<" active="<<state.active
        <<" slot="<<state.slot<<" peak="<<state.peak<<" duration="<<state.duration
        <<" level="<<state.level<<" remaining="<<state.remaining
        <<" selected=0x"<<std::hex<<state.selected<<" device=0x"<<state.device
        <<" output=0x"<<state.output<<" stop=0x"<<state.stop
        <<" selected_output=0x"<<state.selected_output<<" selected_stop=0x"<<state.selected_stop<<std::dec
        <<" sdl_vendor="<<sdl3_runtime::selected_vendor();
}
void __cdecl vibration_event(std::uint32_t kind,std::uint32_t object,std::uint32_t stack) noexcept {
    using namespace vibration_observation;
    if(GetCurrentThreadId()!=vibration_thread||kind>=sites.size())return;
    const auto& site=sites[kind];
    const bool hardware=site.kind==Kind::output||site.kind==Kind::device_stop;
    std::array<std::uint32_t,10> words{};
    if(!shadow_trial_read(stack,words.data(),(site.arguments+1)*4))return;
    // At device methods ECX is a device rather than the scheduler object.
    const auto state=vibration_state(hardware?0:object);
    const bool matching=hardware&&state.manager_known&&state.object_known&&
        object&&object==state.device;
    const bool ready=vibration_transport_ready();
    if(site.kind==Kind::disable&&words[0]==0x5206f1&&frontend_geometry_enabled())
        vibration_preference.arm(GetTickCount64());
    if(site.kind==Kind::timed) {
        vibration_preview_scheduler=ready&&state.option==1&&state.object_known&&
            !(state.flags&2u)&&menu_preview(words)?object:0;
    }
    const bool preview=site.kind==Kind::output&&vibration_preview_scheduler&&
        state.object==vibration_preview_scheduler&&words[0]==0x7c7d07&&
        words[1]==0x3f800000&&state.duration==0.25f;
    if(hardware)vibration_preview_scheduler=0;
    if(ready&&matching) {
        if(site.kind==Kind::device_stop)sdl3_runtime::vibration_stop();
        else if(state.selected==object&&state.active&&state.option!=0&&!(state.flags&2u)&&
                (!vibration_preference.ready||vibration_preference.value))
            sdl3_runtime::vibration_output(as_float(words[1]),preview);
        else sdl3_runtime::vibration_stop();
    }
    // Hundreds of idle stop requests are normal. Do not let them exhaust
    // the diagnostic budget before the real hardware events are observed.
    if(!vibration_trace_enabled()||vibration_events>=384||
       (site.kind==Kind::stop&&!state.active))return;
    ++vibration_events;
    try {
        std::ostringstream line;
        line<<"vibration_event tick_ms="<<GetTickCount64()<<" kind="<<site.name
            <<" caller=0x"<<std::hex<<words[0]<<" this=0x"<<object<<std::dec
            <<" gameplay="<<combat_geometry_enabled()<<" frontend="<<frontend_geometry_enabled();
        if(hardware)line<<" device_match="<<matching<<" transport="<<ready<<" preview="<<preview;
        for(unsigned i=0;i<site.arguments;++i)
            line<<" arg"<<i<<"=0x"<<std::hex<<words[i+1]<<std::dec<<":"<<as_float(words[i+1]);
        vibration_state_fields(line,state);
        line<<"\n";log_line(line.str(),true);
    }catch(...){}
}
unsigned install_vibration_observation() noexcept {
    using namespace vibration_observation;
    const auto base=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr)));
    const bool xmm=IsProcessorFeaturePresent(PF_XMMI_INSTRUCTIONS_AVAILABLE)!=FALSE;
    try {
        std::ostringstream line;line<<"vibration_guard base=0x"<<std::hex<<base<<std::dec<<" xmm="<<xmm<<"\n";
        log_line(line.str(),true);
    }catch(...){}
    if(base!=0x400000||!xmm)return 0;
    vibration_thread=GetCurrentThreadId();
    // Independently validate each thunk and target; a mismatch in an
    // unrelated stop/restore entry cannot block a verified timed entry.
    unsigned mask=0;
    for(unsigned i=0;i<sites.size();++i) {
        const auto& site=sites[i];
        if(!vibration_trace_enabled()&&!((transport_mask|vibration_preference_mask)&(1u<<i)))continue;
        const auto check=inspect(site,shadow_trial_read);
        if(check.valid())mask|=1u<<i;
        try {
            std::ostringstream line;
            line<<"vibration_guard_site kind="<<site.name<<" thunk_read="<<check.thunk_read
                <<" body_read="<<check.body_read<<" thunk_match="<<check.thunk_match
                <<" body_match="<<check.body_match;
            if(!check.valid()) {
                line<<" actual_thunk="<<std::hex;
                for(auto byte:check.original)line<<unsigned(byte)<<",";
                line<<" actual_body=";
                for(auto byte:check.body)line<<unsigned(byte)<<",";
                line<<std::dec;
            }
            line<<"\n";log_line(line.str(),true);
        }catch(...){}
    }
    if(!mask)return 0;
    constexpr auto bytes=sites.size()*Stub{}.size();
    auto* code=static_cast<unsigned char*>(VirtualAlloc(nullptr,bytes,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if(!code) {
        try{log_line("vibration_probe_alloc_failed error="+std::to_string(GetLastError())+"\n",true);}catch(...){}
        return 0;
    }
    const auto address=shadow_address(code);
    const auto helper=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&vibration_event));
    for(unsigned i=0;i<sites.size();++i) {
        const auto offset=static_cast<std::uint32_t>(i*Stub{}.size());
        const auto op=stub(address+offset,helper,sites[i]);std::memcpy(code+offset,op.data(),op.size());
    }
    DWORD old=0;
    if(!VirtualProtect(code,bytes,PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),code,bytes)) {
        const auto error=GetLastError();
        VirtualFree(code,0,MEM_RELEASE);
        try{log_line("vibration_probe_code_protect_failed error="+std::to_string(error)+"\n",true);}catch(...){}
        return 0;
    }
    unsigned installed=0;
    for(unsigned i=0;i<sites.size();++i) {
        if(!(mask&(1u<<i)))continue;
        const auto& site=sites[i];auto* place=reinterpret_cast<void*>(std::uintptr_t(site.thunk));
        if(!inspect(site,shadow_trial_read).valid()) {
            try{log_line(std::string("vibration_probe_changed kind=")+site.name+"\n",true);}catch(...){}
            continue;
        }
        if(!VirtualProtect(place,5,PAGE_EXECUTE_READWRITE,&old)) {
            const auto error=GetLastError();
            try{log_line(std::string("vibration_probe_protect_failed kind=")+site.name+
                " error="+std::to_string(error)+"\n",true);}catch(...){}
            continue;
        }
        const auto redirect=jump(site.thunk,address+static_cast<std::uint32_t>(i*Stub{}.size()));
        std::memcpy(place,redirect.data(),redirect.size());
        DWORD ignored=0;
        const bool flushed=FlushInstructionCache(GetCurrentProcess(),place,redirect.size())!=FALSE;
        const bool restored=VirtualProtect(place,redirect.size(),old,&ignored)!=FALSE;
        installed|=1u<<i;
        if(!flushed||!restored)log_line("vibration_probe=warning cache_or_page_restore_failed\n",true);
    }
    if(!installed)VirtualFree(code,0,MEM_RELEASE);
    return installed;
}
void observe_native_vibration(ULONGLONG now) noexcept {
    if(!vibration_trace_enabled()&&!vibration_transport_requested())return;
    // A native preview candidate is valid only for its synchronous output.
    vibration_preview_scheduler=0;
    static const unsigned installed=install_vibration_observation();
    vibration_installed_mask=installed;
    static const bool preference_installed=integrated_menu_enabled()&&install_vibration_preference();
    if(preference_installed)synchronize_vibration_ini();
    static bool reported=false;
    if(!reported) {
        reported=true;
        unsigned count=0;
        for(unsigned mask=installed;mask;mask>>=1)count+=mask&1u;
        try{log_line("vibration_probe="+std::to_string(count)+"/"+
            std::to_string(vibration_trace_enabled()?vibration_observation::sites.size():4)+
            " native_calls_preserved transport="+std::to_string(vibration_transport_ready())+
            " option_source="+(preference_installed?"ini":"native")+"\n",true);}catch(...){}
    }
    if(!vibration_trace_enabled()||!vibration_thread||GetCurrentThreadId()!=vibration_thread)return;
    static ULONGLONG next=0;
    static unsigned samples=0;
    if(now<next||samples>=150)return;
    next=now+1000;++samples;
    try {
        std::ostringstream line;
        line<<"vibration_state tick_ms="<<now<<" events="<<vibration_events
            <<" gameplay="<<combat_geometry_enabled()<<" frontend="<<frontend_geometry_enabled();
        vibration_state_fields(line,vibration_state());
        line<<"\n";log_line(line.str(),true);
    }catch(...){}
}
void refresh_native_vibration() noexcept {
    if(!vibration_transport_ready()||GetCurrentThreadId()!=vibration_thread||
       !sdl3_runtime::vibration_active())return;
    const auto s=vibration_state();
    // Refresh only an already observed hardware effect. The scheduler
    // remains responsible for starting, modulating, repeating and stopping.
    sdl3_runtime::vibration_refresh(s.manager_known&&s.object_known&&s.active&&s.option!=0&&(!vibration_preference.ready||vibration_preference.value)&&
        !(s.flags&2u)&&s.device&&s.device==s.selected&&s.level>0.f);
}

// The integrated standard profile uses projected shadows by default.
// Keep native eligibility/quality settings and executable guards. Detailed
// per-frame diagnostic output is still explicitly opt-in.
void observe_native_shadows(void* d,ULONGLONG now) noexcept {
    const auto env_one=[](const wchar_t* name) noexcept {
        wchar_t value[4]{};
        return GetEnvironmentVariableW(name,value,4)==1&&value[0]==L'1';
    };
    const auto env_off=[](const wchar_t* name) noexcept {
        wchar_t value[4]{};
        return GetEnvironmentVariableW(name,value,4)==3&&std::wcscmp(value,L"off")==0;
    };
    static const bool trace=env_one(L"SPIDERMAN2K2FIX_SHADOW_TRACE");
    static const bool disabled=env_off(L"SPIDERMAN2K2FIX_SHADOWS");
    // The historical native-quad bypass remains diagnostic only.
    static const bool skip_quad=trace&&env_off(L"SPIDERMAN2K2FIX_SHADOW_QUAD");
    static const bool standard=integrated_menu_enabled()&&!disabled&&!skip_quad;
    if(!trace&&!standard)return;
    const auto read=[](std::uint32_t address,void* out,std::size_t size) noexcept {
        SIZE_T got=0;
        return ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(std::uintptr_t(address)),
            out,size,&got)&&got==size;
    };
    static const auto base=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr)));
    static const bool verified=shadow_observation::guarded(base,read);
    static bool reported_guard=false;
    if(!reported_guard) {
        reported_guard=true;
        try{log_line(std::string("shadow_runtime=")+(verified?"verified_us13":"unsupported_layout")+
            " projected_default="+(standard?"1":"0")+" trace="+(trace?"1":"0")+"\n",true);}catch(...){}
    }
    if(!verified)return;
    static const bool player_requested=standard||(trace&&env_one(L"SPIDERMAN2K2FIX_SHADOW_PLAYER"));
    static const bool player_verified=player_requested&&!skip_quad&&shadow_observation::player_guarded(base,read);
    static const bool skin_requested=standard||(trace&&env_one(L"SPIDERMAN2K2FIX_SHADOW_SKIN"));
    static const bool skin_verified=skin_requested&&player_verified&&shadow_observation::skin_guarded(base,read);
    static const bool project_requested=standard||(trace&&env_one(L"SPIDERMAN2K2FIX_SHADOW_PROJECT"));
    static const bool receiver_verified=project_requested&&skin_verified&&shadow_observation::receiver_guarded(base,read);
    static const bool draw_requested=!disabled&&(standard||(trace&&env_one(L"SPIDERMAN2K2FIX_SHADOW_DRAW")));
    static const bool actors_requested=!disabled&&(standard||(trace&&env_one(L"SPIDERMAN2K2FIX_SHADOW_ACTORS")));
    static const bool actors_verified=actors_requested&&draw_requested&&receiver_verified&&
        IsProcessorFeaturePresent(PF_XMMI_INSTRUCTIONS_AVAILABLE);
    static const bool milestones_installed=install_shadow_milestones(base,skip_quad,player_verified,skin_verified,receiver_verified,actors_verified);
    static const bool skin_installed=skin_verified&&milestones_installed&&install_shadow_skin(base,actors_verified);
    static const bool project_installed=receiver_verified&&skin_installed;
    static const bool draw_installed=draw_requested&&project_installed&&install_shadow_draw_trial(base,actors_verified);
    static const bool actor_blob_installed=draw_installed&&shadow_actors_enabled&&install_shadow_actor_blob(base);
    static const bool actor_ray_installed=draw_installed&&shadow_actors_enabled&&install_shadow_actor_ray(base);
    static bool reported_actors=false;
    if(actors_requested&&!reported_actors) {
        reported_actors=true;
        try{log_line(std::string("shadow_actor_probe=")+(draw_installed&&shadow_actors_enabled?
            "installed private_actor_materials submit_pose_expansion":"rejected signature_startup_or_draw_probe")+"\n",true);
            log_line(std::string("shadow_actor_blob_probe=")+(actor_blob_installed?"installed":"rejected")+"\n",true);
            log_line(std::string("shadow_actor_ray_probe=")+(actor_ray_installed?"installed":"rejected")+"\n",true);}catch(...){}
    }
    static bool reported_draw=false;
    if(draw_requested&&!reported_draw) {
        reported_draw=true;
        try{log_line(std::string("shadow_draw_probe=")+(draw_installed?
            "installed private_player_material":"rejected signature_startup_or_project_probe")+"\n",true);}catch(...){}
    }
    static bool reported_project=false;
    if(project_requested&&!reported_project) {
        reported_project=true;
        try{log_line(std::string("shadow_project_probe=")+(project_installed?
            "installed receiver_and_skin_read_only":"rejected signature_startup_or_skin_probe")+"\n",true);}catch(...){}
    }
    static bool reported_skin=false;
    if(skin_requested&&!reported_skin) {
        reported_skin=true;
        try{log_line(std::string("shadow_skin_probe=")+(skin_installed?
            "installed cpu_skin_read_only":"rejected signature_startup_or_player_probe")+"\n",true);}catch(...){}
    }
    static bool reported_player=false;
    if(player_requested&&!reported_player) {
        reported_player=true;
        try{log_line(std::string("shadow_player_probe=")+(player_verified&&milestones_installed?
            "installed root_pointer_matches":"rejected signature_startup_or_quad_bypass")+"\n",true);}catch(...){}
    }
    static bool reported_milestones=false;
    if(!reported_milestones) {
        reported_milestones=true;
        try{log_line(std::string("shadow_milestones=")+(milestones_installed?
            (skip_quad?"installed quad_entry_bypassed":"installed original_calls_preserved"):"rejected signature_or_startup")+
            " quad_mode="+(skip_quad?(milestones_installed?"bypassed":"requested_but_rejected"):"native")+"\n",true);}catch(...){}
    }
    static const bool passes_requested=trace&&env_one(L"SPIDERMAN2K2FIX_SHADOW_PASSES");
    static const bool passes_installed=passes_requested&&install_shadow_pass_observation(base);
    static bool reported_passes=false;
    if(passes_requested&&!reported_passes) {
        reported_passes=true;
        try{log_line(std::string("shadow_pass_probe=")+(passes_installed?
            "installed native_target_switches":"rejected signature_or_startup")+"\n",true);}catch(...){}
    }
    // Require one captured player receiver and one completed skin in the
    // same Present interval; do not project stale or ambiguous snapshots.
    static thread_local unsigned long prev_receiver=0,prev_skin=0,paired_total=0;
    unsigned long receiver_now=0,skin_now=0,receiver_delta=0,skin_delta=0;
    bool pair=false;
    if(project_installed) {
        receiver_now=static_cast<unsigned long>(InterlockedCompareExchange(&shadow_receiver_captures,0,0));
        skin_now=static_cast<unsigned long>(InterlockedCompareExchange(&shadow_skin_captures,0,0));
        receiver_delta=receiver_now-prev_receiver;skin_delta=skin_now-prev_skin;
        pair=receiver_delta==1&&skin_delta==1&&combat_geometry_enabled()&&!frontend_geometry_enabled();
        if(pair)++paired_total;
        prev_receiver=receiver_now;prev_skin=skin_now;
    }
    if(draw_installed)prepare_shadow_draw(d,pair);
    if(shadow_actors_enabled)prepare_actor_shadows(d);
    if(!trace)return;
    static thread_local ULONGLONG last=0;
    static thread_local unsigned reports=0;
    if(reports>=90||(last&&now>=last&&now-last<1000))return;
    last=now;++reports;
    const auto s=shadow_observation::sample(base,read);
    void* depth=nullptr;
    using GetDepth=HRESULT (WINAPI*)(void*,void**);
    using GetDesc=HRESULT (WINAPI*)(void*,video_mode_observation::Surface*);
    video_mode_observation::Surface desc{};
    const auto hr=method<GetDepth>(d,33)(d,&depth);
    HRESULT desc_hr=E_FAIL;
    if(SUCCEEDED(hr)&&depth)desc_hr=method<GetDesc>(depth,8)(depth,&desc);
    if(depth)method<ReleaseTexture>(depth,2)(depth);
    try {
        std::ostringstream line;
        line<<"shadow_state tick_ms="<<now<<" frontend="<<frontend_geometry_enabled()
            <<" gameplay="<<combat_geometry_enabled()<<" flag_known="<<s.flag_known
            <<" hires_enabled="<<s.flag<<" mode_known="<<s.mode_known;
        if(s.mode_known)line<<" detail="<<s.detail<<" engine_size="<<s.engine_w<<"x"<<s.engine_h
            <<" requested_depth_format="<<s.depth_format<<" mode_index="<<s.mode_index
            <<" mode_count="<<s.mode_count<<" windowed_texture_format="<<s.windowed_texture;
        if(milestones_installed) {
            line<<" caller_total="<<static_cast<unsigned long>(InterlockedCompareExchange(&shadow_milestones[0],0,0))
                <<" routine_total="<<static_cast<unsigned long>(InterlockedCompareExchange(&shadow_milestones[1],0,0))
                <<" eligible_total="<<static_cast<unsigned long>(InterlockedCompareExchange(&shadow_milestones[2],0,0))
                <<" final_call_total="<<static_cast<unsigned long>(InterlockedCompareExchange(&shadow_milestones[3],0,0));
        }
        if(player_verified&&milestones_installed) {
            line<<" player_mesh_total="<<static_cast<unsigned long>(InterlockedCompareExchange(&shadow_player_matches[0],0,0))
                <<" player_quad_total="<<static_cast<unsigned long>(InterlockedCompareExchange(&shadow_player_matches[1],0,0));
        }
        if(skin_installed) {
            static LONG previous=0;
            const auto captured=InterlockedCompareExchange(&shadow_skin_captures,0,0);
            line<<" skin_total="<<static_cast<unsigned long>(captured);
            if(captured!=previous) {
                previous=captured;
                const auto vertices=shadow_skin_vertices;
                const auto summary=shadow_observation::summarize_skin(shadow_skin_words.data(),vertices);
                line<<" skin_vertices="<<vertices<<" skin_bones="<<shadow_skin_bones
                    <<" skin_finite="<<summary.finite<<" skin_hash=0x"<<std::hex<<summary.hash<<std::dec;
                if(summary.finite)line<<" skin_min="<<summary.lo[0]<<","<<summary.lo[1]<<","<<summary.lo[2]
                    <<" skin_max="<<summary.hi[0]<<","<<summary.hi[1]<<","<<summary.hi[2];
            }
        }
        if(project_installed) {
            line<<" receiver_total="<<receiver_now<<" paired_total="<<paired_total
                <<" receiver_frame="<<receiver_delta<<" skin_frame="<<skin_delta<<" receiver_pair="<<pair;
            if(pair) {
                const auto p=draw_installed&&shadow_draw.sampled?shadow_draw.result:
                    shadow_receiver_observation::observe(shadow_skin_completed_mesh,
                    shadow_skin_words.data(),shadow_skin_vertices,shadow_receiver_words.data(),read,true);
                line<<" receiver_valid="<<p.receiver_valid<<" receiver_origin="<<p.origin.x<<","<<p.origin.y<<","<<p.origin.z
                    <<" receiver_size="<<p.width<<","<<p.height<<" receiver_normal="<<p.normal.x<<","<<p.normal.y<<","<<p.normal.z
                    <<" receiver_error="<<p.quad_error<<" topology_known="<<p.topology_known
                    <<" mapped_vertices="<<p.mapped<<" mesh_sections="<<p.sections<<" strips="<<p.strips
                    <<" bad_strips="<<p.bad_strips<<" triangles="<<p.triangles<<" covered_triangles="<<p.covered
                    <<" degenerate_triangles="<<p.degenerate<<" outside_triangles="<<p.outside<<" invalid_triangles="<<p.invalid
                    <<" projected_vertices="<<p.projected_vertices<<" outside_vertices="<<p.outside_vertices
                    <<" mask_valid="<<p.mask_valid<<" mask_budget_exhausted="<<p.budget_exhausted;
                if(p.projected_vertices)line<<" uv_min="<<p.uv_min.x<<","<<p.uv_min.y
                    <<" uv_max="<<p.uv_max.x<<","<<p.uv_max.y;
                line<<" receiver_fit_valid="<<p.fit_valid<<" fitted_outside_vertices="<<p.fitted_outside;
                if(p.fit_valid)line<<" fit_min="<<p.fit_min.x<<","<<p.fit_min.y
                    <<" fit_max="<<p.fit_max.x<<","<<p.fit_max.y;
                if(p.mask_valid)line<<" mask_pixels="<<p.pixels<<" mask_hash=0x"<<std::hex<<p.hash<<std::dec
                    <<" mask_border_pixels="<<p.border_pixels;
            }
        }
        if(draw_installed)line<<" draw_raw_total="<<shadow_draw.captures
            <<" draw_upload_total="<<shadow_draw.uploaded<<" draw_applied_total="<<shadow_draw.applied
            <<" draw_rejected_total="<<shadow_draw.rejected<<" draw_ready="<<shadow_draw.ready
            <<" draw_raw_sample="<<shadow_draw.sampled;
        if(shadow_actors_enabled) {
            const auto& a=actor_shadows;
            line<<" actor_submit_total="<<a.submits<<" actor_raw_total="<<a.raw
                <<" actor_skin_total="<<a.skins<<" actor_pair_total="<<a.paired
                <<" actor_expand_total="<<a.expanded<<" actor_expand_read_failed="<<a.expand_read_failed
                <<" actor_expand_unsupported="<<a.expand_unsupported<<" actor_expand_budget="<<a.expand_budget
                <<" actor_expand_invalid_matrix="<<a.expand_invalid_matrix<<" actor_expand_invalid_vertex="<<a.expand_invalid_vertex
                <<" actor_native_calls="<<a.native_calls<<" actor_native_unmatched="<<a.native_unmatched
                <<" actor_native_captures="<<a.native_captures<<" actor_reference_matches="<<a.reference_matches
                <<" actor_reference_error="<<a.reference_error
                <<" actor_upload_total="<<a.uploaded<<" actor_applied_total="<<a.applied
                <<" actor_early_applied_total="<<a.early_applied<<" actor_rejected_total="<<a.rejected
                <<" actor_blob_visits="<<a.blob_visits<<" actor_blob_hidden="<<a.blob_hidden
                <<" actor_early_ray_calls="<<a.early_ray_calls<<" actor_early_ray_misses="<<a.early_ray_misses
                <<" actor_early_ray_retries="<<a.early_ray_retries<<" actor_early_ray_hits="<<a.early_ray_hits
                <<" actor_faded_submits="<<a.faded<<" actor_invisible_submits="<<a.invisible
                <<" actor_min_opacity="<<a.min_opacity<<" actor_ray_hidden="<<a.ray_hidden
                <<" actor_blob_invisible="<<a.blob_invisible<<" actor_early_aligned="<<a.early_aligned
                <<" actor_early_current="<<a.early_current<<" actor_early_rejected="<<a.early_rejected
                <<" actor_wall_retries="<<a.wall_retries<<" actor_wall_hits="<<a.wall_hits
                <<" actor_wall_applied="<<a.wall_applied<<" actor_wall_rejected="<<a.wall_rejected
                <<" actor_wall_native_hits="<<a.wall_native_hits<<" actor_wall_player_hits="<<a.wall_player_hits
                <<" actor_wall_player_applied="<<a.wall_player_applied<<" actor_wall_expand_failed="<<a.wall_expand_failed
                <<" actor_wall_render_rejected="<<a.wall_render_rejected<<" actor_wall_unmatched="<<a.wall_unmatched
                <<" actor_pose_mismatch_total="<<a.pose_mismatch
                <<" actor_capacity_dropped="<<a.capacity_dropped<<" actor_overflow_frames="<<a.overflow_frames
                <<" actor_candidates_frame="<<a.last_candidates<<" actor_paired_frame="<<a.last_paired
                <<" actor_ready_frame="<<a.last_ready<<" actor_peak_ready="<<a.peak_ready;
        }
        if(passes_installed) {
            const auto count=[](volatile LONG* p) {
                return static_cast<unsigned long>(InterlockedCompareExchange(p,0,0));
            };
            line<<" offscreen_total="<<count(&shadow_pass_attempts[0])
                <<" offscreen_ok="<<count(&shadow_pass_success[0])
                <<" restore_total="<<count(&shadow_pass_attempts[1])
                <<" restore_ok="<<count(&shadow_pass_success[1]);
            // Present-time snapshot only: it cannot exclude transient stencil use.
            using GetState=HRESULT (WINAPI*)(void*,DWORD,DWORD*);
            DWORD stencil=0;
            const auto state_hr=method<GetState>(d,51)(d,52,&stencil);
            line<<" stencil_present_hr=0x"<<std::hex<<static_cast<unsigned long>(state_hr)<<std::dec;
            if(SUCCEEDED(state_hr))line<<" stencil_present_enabled="<<(stencil!=0);
        }
        line<<" mode_entry_known="<<s.entry_known;
        if(s.entry_known)line<<" mode_size="<<s.mode_w<<"x"<<s.mode_h
            <<" mode_color_format="<<s.mode_color<<" mode_texture_format="<<s.mode_texture;
        line<<" depth_query_hr=0x"<<std::hex<<static_cast<unsigned long>(hr)
            <<" depth_desc_hr=0x"<<static_cast<unsigned long>(desc_hr)<<std::dec;
        if(SUCCEEDED(desc_hr))line<<" actual_depth_format="<<desc.format<<" depth_size="<<desc.width<<"x"<<desc.height;
        line<<"\n";log_line(line.str(),true);
    }catch(...){}
}
bool loading_window_focused(HWND window) noexcept {
    if(!window||!IsWindow(window)||IsIconic(window)||GetForegroundWindow()!=window)return false;
    DWORD pid=0;
    return GetWindowThreadProcessId(window,&pid)==GetCurrentThreadId()&&pid==GetCurrentProcessId();
}
}
// Movie-specific draws may precede the ordinary UI Present observer.
void sdl3_runtime::observe_movie_draw(void* device) noexcept {
    if(!device)return;
    const bool active=movie_active();
    const bool integrated=integrated_menu_enabled();
    if(integrated) {
        // This draw is followed by the separate Bink Present thunk.
        screenshot_movie_device=device;
    }
    if(!active&&!integrated)return;
    ensure_focus_observer(device,GetTickCount64());
    if(active)observe(loading_window_focused(observed_focus_window),MenuContext::movie,sdl_report);
}
namespace {
// The native renderer can Present twice without submitting any new quads.
// A geometry predicate cannot enforce a rendering cap. Keep the existing
// outer-loop stopwatch (simulation timing), then wait here only for any
// remaining time since the actual previous native Present. Movies are
// excluded; a different device or a movie resets the presentation clock.
unsigned present_rate() noexcept {
    static const unsigned rate=[] {
        wchar_t value[8]{};
        const auto n=GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_FRAME_CAP",value,8);
        return n==2&&std::wcscmp(value,L"60")==0?graphics::limited_fps:0u;
    }();
    return rate;
}
frame_pacing::Tick present_frequency() noexcept {
    static const auto frequency=[] {
        LARGE_INTEGER hz{};
        return QueryPerformanceFrequency(&hz)?hz.QuadPart:0;
    }();
    return frequency;
}
bool present_clock(frame_pacing::Tick& out) noexcept {
    LARGE_INTEGER tick{};
    if(!QueryPerformanceCounter(&tick))return false;
    out=tick.QuadPart;return true;
}
void pace_native_present(void* device,bool movie_frame) noexcept {
    const auto rate=present_rate();
    if(!rate)return;
    static thread_local frame_pacing::NativePresentState pacing;
    pacing.before_present(rate,!movie_frame,device,present_frequency(),present_clock,
        [](unsigned ms) noexcept {Sleep(ms);},[]() noexcept {YieldProcessor();});
}
// Diagnostics measure actual Present submissions (not the outer loop or
// display refresh rate). A held loading image does not count as a frame.
// Flush short runs on a path change or idle gap, and bound the log volume.
struct PresentCadenceTrace {
    const void* device=nullptr;
    bool movie=false;
    frame_pacing::Tick last=0;
    unsigned intervals=0,loading_frames=0,reports=0,short_intervals=0;
    double sum=0,minimum=0,maximum=0;
    void flush() noexcept {
        if(intervals&&reports<120) {
            ++reports;
            try{log_line("present_cadence path="+std::string(movie?"movie":"native")+
                " cap="+std::to_string(movie?0u:present_rate())+
                " intervals="+std::to_string(intervals)+
                " submission_fps="+std::to_string(sum>0?1000.0*intervals/sum:0.0)+
                " min_ms="+std::to_string(minimum)+" max_ms="+std::to_string(maximum)+
                " intervals_below_16ms="+std::to_string(short_intervals)+
                " loading_evidence_frames="+std::to_string(loading_frames)+"\n",true);}catch(...){}
        }
        intervals=loading_frames=short_intervals=0;sum=minimum=maximum=0;
    }
    void sample(const void* current,bool is_movie,frame_pacing::Tick now,bool success,bool loading) noexcept {
        if(reports>=120||!now)return;
        const auto hz=present_frequency();
        if(hz<=0)return;
        if(!success||device!=current||movie!=is_movie||now<=last||now-last>hz/4) {
            flush();device=success?current:nullptr;movie=is_movie;last=success?now:0;return;
        }
        const double ms=1000.0*static_cast<double>(now-last)/static_cast<double>(hz);
        last=now;
        if(!intervals||ms<minimum)minimum=ms;
        if(ms>maximum)maximum=ms;
        ++intervals;sum+=ms;
        loading_frames+=loading?1u:0u;
        short_intervals+=ms<16.0?1u:0u;
        if(intervals>=30)flush();
    }
};
bool trace_present_cadence() noexcept {
    static const bool enabled=GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_MOVIE_TRACE",nullptr,0)>1;
    return enabled;
}

}
extern "C" HRESULT __cdecl SpiderMan2k2FixLoadingPresent(void* d,const RECT* source,
    const RECT* dest,HWND override_window,const RGNDATA* dirty) {
    if(!d)return E_POINTER;
    const bool movie_frame=screenshot_movie_device==d;
    screenshot_movie_device=nullptr;
    static thread_local bool movie_present_reported=false;
    if(movie_frame&&!movie_present_reported) {
        movie_present_reported=true;
        try{log_line("screenshot_present_path=movie atlas_lifetime=frame_local\n",true);}catch(...){}
    }
    // The movie draw already owns input observation. Do not feed Bink
    // frames into the loading timer, shadow or normal menu observers.
    if(!movie_frame) {
        observe_native_vibration(GetTickCount64());
        observe_native_shadows(d,GetTickCount64());
    }
    const bool screenshot_focused=loading_window_focused(observed_focus_window)&&
        (!override_window||override_window==observed_focus_window);
    poll_backbuffer_screenshot(d,screenshot_focused);
    HRESULT result;
    frame_pacing::Tick present_tick=0;
    {
        // Capture PNG first, then composite only for native Present.
        // Restore the pristine region before the next game frame.
        using namespace screenshot_toast;
        screenshot_font.on_device(d);
        screenshot_font.end_frame();
        const auto visible=screenshot_notice.visible(GetTickCount64(),screenshot_focused);
        auto* font=&screenshot_font;
        if(visible!=Result::none&&!font->ready()) {
            if(screenshot_package_font.device!=d)screenshot_package_tried=false;
            screenshot_package_font.on_device(d);
            if(!screenshot_package_font.ready()&&!screenshot_package_tried) {
                screenshot_package_tried=true;
                const bool loaded=screenshot_package_font.load_installed(d);
                try{log_line(std::string("screenshot_toast_package_font=")+(loaded?"ready":"unavailable")+
                    " source=installed_menu_package cache=cpu_only\n",true);}catch(...){}
            }
            font=&screenshot_package_font;
        }
        d3d8::Frame toast;
        const auto drawn=toast.render(d,*font,visible,source,movie_frame);
        pace_native_present(d,movie_frame);
        if(trace_present_cadence())present_clock(present_tick);
        result=method<LoadingPresent>(d,15)(d,source,dest,override_window,dirty);
        const auto status=toast.finish()?drawn:d3d8::DrawResult::restore_failed;
        if(status!=d3d8::DrawResult::none&&status!=screenshot_notice_reported) {
            screenshot_notice_reported=status;
            try{log_line(std::string("screenshot_toast=")+d3d8::name(status)+
                " result="+std::string(message(visible))+" duration_ms=2000 path="+(movie_frame?"movie":"normal")+"\n",true);}catch(...){}
        }
        if(FAILED(result)||status==d3d8::DrawResult::restore_failed)screenshot_notice.clear();
    }
    if(present_tick) {
        static thread_local PresentCadenceTrace cadence;
        const bool loading=!movie_frame&&loading_frame.submitted_device==d&&
            loading_frame.evidence.kind()!=loading_frame_evidence::Kind::none;
        cadence.sample(d,movie_frame,present_tick,result==S_OK,loading);
    }
    if(movie_frame) {
        if(cursor_policy_window&&result==S_OK)hide_game_cursor(cursor_policy_window);
        return result;
    }
    last_carousel_device=result==S_OK&&frontend_geometry_enabled()&&sdl_menu_frame.seen()?d:nullptr;
    observe_presented_menu_title(result==S_OK);
    if(!combo_atlas_used||result!=S_OK||combo_atlas_device!=d)release_combo_atlas();
    combo_atlas_used=false;
    // Require current-frame combat panel evidence in the new profile.
    if(integrated_menu_enabled())combat_panel_seen=false;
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
    const bool sdl_bonus=result==S_OK&&focused&&sdl_bonus_frame_device==d&&
        ui_quad::bonus_frame_ready(sdl_bonus_frame_mask)&&combat_geometry_enabled()&&!frontend_geometry_enabled();
    sdl_bonus_frame_device=nullptr;sdl_bonus_frame_mask=0;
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
        sdl_bonus?sdl3_runtime::MenuContext::bonus:
        sdl_exit?sdl3_runtime::MenuContext::exit_dialog:
        sdl_frontend?sdl3_runtime::MenuContext::frontend:
        sdl_pause?sdl3_runtime::MenuContext::pause:
        sdl_gameplay?sdl3_runtime::MenuContext::gameplay:sdl3_runtime::MenuContext::none;
    sdl3_runtime::observe(focused&&result==S_OK,sdl_context,sdl_report,
        cinematic_bands&&kind==Kind::none&&!sdl_frontend&&!sdl_pause&&!sdl_exit&&!sdl_bonus&&
        sdl_context!=sdl3_runtime::MenuContext::movie);
    refresh_native_vibration();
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
            compass_narrowed=compass_layout::narrow_horizontal(matrix,widget_width,widget_height);
            if(compass_narrowed)std::memcpy(output,matrix.data(),sizeof(matrix));
        }
        static bool reported=false;
        if(!reported&&compass_owned) {
            reported=true;
            log_line("compass_layout=identified narrowed="+std::to_string(compass_narrowed)+
                " viewport="+std::to_string(widget_width)+"x"+std::to_string(widget_height)+"\n",true);
        }
    }
    // Scoped carousel candidate: verified native entity-widget type,
    // frontend script and disk anchor. Preserve original translation.
    bool spider_owned=false;
    if(mapped&&frontend_geometry_enabled()&&!combat_geometry_enabled()&&
       std::fabs(x-.7f)<.0002f&&std::fabs(y-.5f)<.0002f) {
        std::uint32_t type=0;SIZE_T got=0;
        const bool type_ok=ReadProcessMemory(GetCurrentProcess(),widget,&type,sizeof(type),&got)&&
            got==sizeof(type)&&type==image+0x4a4740u;
        spider_owned=compass_layout::carousel_candidate(mapped,true,false,type_ok,x,y);
        static bool reported=false;
        if(!reported&&spider_owned) {
            reported=true;
            log_line(std::string("menu_spider_layout=carousel_candidate mode=viewport")+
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
                    <<" compass_owned="<<compass_owned<<" compass_narrowed="<<compass_narrowed
                    <<" spider_owned="<<spider_owned<<"\n";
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
// Thread-local registration: only the most recent authenticated SXL
// load can authorize geometry and menu ownership. New loads revoke it.
thread_local pause_typography::Plan gameplay_script_plan{};
thread_local frontend_typography::Plan frontend_script_plan{};
bool script_geometry_enabled() noexcept {
    static const bool global=[] {
        wchar_t value[8]{};
        return GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_GLOBAL_FONT_GEOMETRY",value,8)==2&&std::wcscmp(value,L"on")==0;
    }();
    return global;
}
bool integrated_menu_enabled() noexcept {
    return script_geometry_enabled()&&video_lock_trial_enabled()&&loading_trial_enabled();
}
bool frontend_geometry_enabled() noexcept {
    return script_geometry_enabled()&&frontend_script_plan.armed;
}
bool combat_geometry_enabled() noexcept {
    return script_geometry_enabled()&&gameplay_script_plan.combat_armed;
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
    // the authenticated non-font menu edits may change the writable buffer.
    using Loader=void* (__thiscall*)(void*,const void*,unsigned*);
    const auto base=reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    release_combo_atlas();
    vibration_preference.cancel();vibration_sync_needed=true;
    sdl3_runtime::keyboard_capture_waiting(false);
    gameplay_script_plan.clear();
    frontend_script_plan.clear();
    guide_native_rows_hidden=false;guide_frame.reset();guide_device=nullptr;previous_guide_title=false;
    video_locked_script=0;compact_mouse_menu=false;video_page_owner=false;video_page_frame.reset();menu_title_evidence={};menu_title_context.reset();
    combat_panel_seen=false;
    auto result=reinterpret_cast<Loader>(base+0x3ef4f0)(manager,filename,length);
    try {
        static unsigned samples=0;
        if(samples>=48&&!integrated_menu_enabled())return result;
        if(samples<48)++samples;
        unsigned size=0;SIZE_T got=0;
        const bool length_ok=length&&ReadProcessMemory(GetCurrentProcess(),length,&size,sizeof(size),&got)&&got==sizeof(size);
        std::ostringstream line;
        line<<"script_observer=load tick_ms="<<GetTickCount64()<<" bytes="<<size
            <<" length_ok="<<length_ok<<" returned="<<(result!=nullptr);
        bool menu_resource_modified=false;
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
                // Authenticate the original menu and apply the behavioral edits
                // only. Typography remains entirely in the native font patch.
                if(integrated_menu_enabled()&&size==frontend_typography::script_size) {
                    std::vector<unsigned char> baseline,candidate;
                    const bool recognized=video_menu_lock::global_font_menu::prepare(copy,baseline,candidate,script_sha);
                    const bool armed=recognized&&frontend_script_plan.prepare(baseline.data(),baseline.size(),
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
                                status="applied";menu_resource_modified=true;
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
                        <<" vibration_menu="<<status
                        <<" video_reveal_timing="<<status
                        <<" modified="<<menu_resource_modified<<"\n";
                    log_line(line.str(),false,false,true);
                    return result;
                }
                line<<" unique_pause_functions="<<unique<<" unique_combat_functions="<<combat_unique<<" unique_contrast_functions="<<contrast_unique<<" sha256="<<digest;
                if(script_geometry_enabled()) {
                    line<<" geometry_plan_mode=native_font_read_only";
                    const bool armed=unique==script_observation::pause_count&&gameplay_script_plan.prepare(copy.data(),copy.size(),reinterpret_cast<std::uintptr_t>(result),matches);
                    line<<" typography_plan="<<(armed?"armed":"not_armed")
                        <<" typography_literals=0"
                        <<" combat_plan="<<(gameplay_script_plan.combat_armed?"armed":"not_armed")
                        <<" combat_literals=0"
                        <<" contrast_plan="<<(gameplay_script_plan.contrast_armed?"armed":"not_armed")
                        <<" contrast_literals=0";
                    const bool frontend_armed=!armed&&frontend_script_plan.prepare(copy.data(),copy.size(),reinterpret_cast<std::uintptr_t>(result),digest,script_sha);
                    line<<" frontend_plan="<<(frontend_armed?"armed":"not_armed")<<" frontend_literals=0";
                    if(integrated_menu_enabled()&&armed) {
                        std::vector<unsigned char> candidate;
                        std::string rejection;
                        const bool recognized=pause_mouse_menu::prepare(copy,matches,candidate,script_sha,&rejection);
                        const auto address=reinterpret_cast<std::uintptr_t>(result);
                        const auto region_base=reinterpret_cast<std::uintptr_t>(region.BaseAddress);
                        const bool writable=region_ok&&region.State==MEM_COMMIT&&
                            (region.Protect==PAGE_READWRITE||region.Protect==PAGE_WRITECOPY)&&
                            address>=region_base&&address-region_base<=region.RegionSize&&
                            size<=region.RegionSize-(address-region_base);
                        const char* status="guard_rejected";
                        if(recognized) {
                            if(!writable)status="buffer_not_writable";
                            else if(std::memcmp(result,copy.data(),size)!=0)status="live_image_changed";
                            else {
                                for(const auto& edit:pause_mouse_menu::edits) {
                                    const auto at=matches[0].offset+pause_mouse_menu::spans[edit.fn].offset+edit.offset;
                                    std::memcpy(static_cast<unsigned char*>(result)+at,candidate.data()+at,edit.length);
                                }
                                status="applied";menu_resource_modified=true;
                            }
                        }
                        line<<" pause_mouse_menu="<<status;
                        if(!recognized)line<<" pause_mouse_guard="<<rejection;
                    }
                }
            }
        }
        line<<" modified="<<menu_resource_modified<<"\n";
        log_line(line.str(),false,false,true);
    }catch(...) {}
    return result;
}


extern "C" std::uint32_t __cdecl SpiderMan2k2FixPauseLiteral(const void* instruction,std::uint32_t bits) noexcept {
    // Observe the verified video-menu and keyboard-capture boundaries. Never substitute
    // a scalar: native font scaling is the sole typography mechanism.
    if(!script_geometry_enabled()||!frontend_script_plan.armed||!video_locked_script)return bits;
    const auto ip=reinterpret_cast<std::uintptr_t>(instruction);
    if(ip>=video_locked_script) {
        const auto m=keyboard_capture::marker(ip-video_locked_script,bits);
        if(m!=keyboard_capture::Marker::none)
            sdl3_runtime::keyboard_capture_waiting(m==keyboard_capture::Marker::begin);
    }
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
    return bits;
}
