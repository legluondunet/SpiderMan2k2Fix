// A standalone, disposable Direct3D8 scene in the launcher's own process.
// No original game code, process access, imports modification or media changes.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "d3d8_probe.h"
#include "presentation_lifecycle.h"
#include "d3d8_presentation.h"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using Clock=std::chrono::steady_clock;
using Ns=std::chrono::nanoseconds;
// Minimal x86 Direct3D 8 binary interface for the methods this probe calls.
// API layout checked against the public Wine d3d8.h and d3d8types.h declarations.
// Do not use D3D9 presentation structures here: their layout differs.
struct DisplayMode {UINT width,height,refresh,format;};
using graphics::Present8;
struct ClearRect {LONG left,top,right,bottom;};
static_assert(sizeof(void*)==4 && sizeof(Present8)==52 && sizeof(DisplayMode)==16 && sizeof(ClearRect)==16,
              "Expected x86 Direct3D8 ABI");
enum : unsigned {Sdk8=220, Hal=1, SoftwareVertex=0x20, Discard=1, ClearTarget=1};
template<class F> F method(void* obj,unsigned index) {
    return reinterpret_cast<F>((*static_cast<void***>(obj))[index]);
}
using Factory=void* (WINAPI*)(UINT);
using Release=ULONG (WINAPI*)(void*);
using GetMode=HRESULT (WINAPI*)(void*,UINT,DisplayMode*);
using GetMonitor=HMONITOR (WINAPI*)(void*,UINT);
using CreateDevice=HRESULT (WINAPI*)(void*,UINT,UINT,HWND,DWORD,Present8*,void**);
using Clear=HRESULT (WINAPI*)(void*,DWORD,const ClearRect*,DWORD,DWORD,float,DWORD);
using Present=HRESULT (WINAPI*)(void*,const RECT*,const RECT*,HWND,const RGNDATA*);
using Cooperative=HRESULT (WINAPI*)(void*);
using Reset=HRESULT (WINAPI*)(void*,Present8*);
struct DeviceInterrupted {};
struct Events {bool active=true;unsigned activations=0,deactivations=0;bool reset_requested=false;};
Events events;
struct Module {
    HMODULE value=nullptr;
    ~Module(){if(value)FreeLibrary(value);}
};
struct Com {
    void* value=nullptr;
    ~Com(){if(value)method<Release>(value,2)(value);}
};
struct Window {
    HWND value=nullptr;
    ~Window(){if(value && IsWindow(value))DestroyWindow(value);}
};
void hr_check(HRESULT hr,const char* operation) {
    if(FAILED(hr)) {
        std::cout<<operation<<"_hresult=0x"<<std::hex<<static_cast<unsigned long>(hr)<<std::dec<<"\n";
        throw std::runtime_error(std::string("D3D8 probe failed: ")+operation);
    }
}
LRESULT CALLBACK wndproc(HWND window,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_CLOSE || (msg==WM_KEYDOWN && wp==VK_ESCAPE)) {
        // Preserve the HWND until the Direct3D device is released.
        PostQuitMessage(0);return 0;
    }
    if(msg==WM_ACTIVATEAPP) {
        bool active=wp!=0;
        if(active!=events.active) {
            events.active=active;
            if(active)++events.activations;else ++events.deactivations;
        }
    }
    // Explicit, local reset test; no exclusive mode or global display change.
    if(msg==WM_KEYDOWN && wp==VK_F5 && !(lp&(1L<<30))) {
        events.reset_requested=true;return 0;
    }
    if(msg==WM_ERASEBKGND)return 1;
    return DefWindowProcW(window,msg,wp,lp);
}
bool messages() {
    MSG msg{};
    while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
        if(msg.message==WM_QUIT)return false;
        TranslateMessage(&msg);DispatchMessageW(&msg);
    }
    return true;
}
ClearRect rect(graphics::Rect r) {
    return {r.x,r.y,r.x+r.w,r.y+r.h};
}
void frame_check(HRESULT hr,const char* operation) {
    if(graphics::recoverable(static_cast<std::uint32_t>(hr)))throw DeviceInterrupted{};
    hr_check(hr,operation);
}
void clear_rect(void* device,const ClearRect& area,DWORD color) {
    frame_check(method<Clear>(device,36)(device,1,&area,ClearTarget,color,1.0f,0),"clear_rectangle");
}
void wait_messages(DWORD ms) {
    if(MsgWaitForMultipleObjectsEx(0,nullptr,ms,QS_ALLINPUT,MWMO_INPUTAVAILABLE)==WAIT_FAILED)
        throw std::runtime_error("Probe message wait failed");
}
}

int run_d3d8_probe(const graphics::Settings& settings) {
    events=Events{};
    std::cout<<"d3d8_probe_scope=standalone_test_window\n"
             <<"graphics_applied_in_game=0\ngame_process_started=0\n"
             <<"graphics_aspect_ratio="<<(settings.aspect==graphics::Aspect::automatic?"auto":"4:3")<<"\n"
             <<"graphics_fps_limit_requested="<<settings.fps<<"\n";
    // No application-local provider or custom DLL is loaded by this probe.
    Module dll;dll.value=LoadLibraryExW(L"d3d8.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!dll.value)throw std::runtime_error("System Direct3D8 unavailable");
    auto factory=reinterpret_cast<Factory>(GetProcAddress(dll.value,"Direct3DCreate8"));
    if(!factory)throw std::runtime_error("System Direct3DCreate8 unavailable");
    Com api;api.value=factory(Sdk8);
    if(!api.value)throw std::runtime_error("Direct3DCreate8 returned null");
    std::cout<<"d3d8_factory_created=1\n";
    DisplayMode mode{};
    hr_check(method<GetMode>(api.value,8)(api.value,0,&mode),"get_adapter_mode");
    auto monitor=method<GetMonitor>(api.value,14)(api.value,0);
    if(!monitor || mode.width<4 || mode.height<3 || mode.width>65535 || mode.height>65535)
        throw std::runtime_error("Invalid default D3D8 adapter display mode");
    SetProcessDPIAware();
    MONITORINFO info{};info.cbSize=sizeof(info);
    if(!GetMonitorInfoW(monitor,&info))throw std::runtime_error("Cannot determine D3D8 adapter monitor bounds");
    const auto& m=info.rcMonitor;
    int width=m.right-m.left,height=m.bottom-m.top;
    if(width<4||height<3||width>65535||height>65535)throw std::runtime_error("Invalid monitor bounds");
    const auto plan=graphics::make_plan(width,height,settings);
    const graphics::Rect scene{plan.scene_x,plan.scene_y,plan.scene_w,plan.scene_h};
    const graphics::Rect hud{plan.hud_x,plan.hud_y,plan.hud_w,plan.hud_h};
    WNDCLASSW cls{};cls.lpfnWndProc=wndproc;cls.hInstance=GetModuleHandleW(nullptr);
    cls.lpszClassName=L"SpiderMan2k2FixD3D8Probe";
    cls.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    if(!RegisterClassW(&cls))throw std::runtime_error("Cannot register D3D8 probe window");
    Window window;window.value=CreateWindowExW(0,cls.lpszClassName,L"SpiderMan2k2Fix - D3D8 probe (F5 reset, Esc exit)",
        WS_POPUP,m.left,m.top,width,height,nullptr,nullptr,cls.hInstance,nullptr);
    if(!window.value)throw std::runtime_error("Cannot create D3D8 probe window");
    RECT client{};
    if(!GetClientRect(window.value,&client)||client.right!=width||client.bottom!=height)
        throw std::runtime_error("Unexpected borderless client dimensions");
    Present8 pp=graphics::windowed_parameters({},plan,window.value,mode.format);
    // No exclusive fullscreen mode, display frequency change or forced VSync.
    // DX8 requires both fullscreen-only refresh/interval fields to be zero in windowed mode.
    Com device;
    hr_check(method<CreateDevice>(api.value,15)(api.value,0,Hal,window.value,SoftwareVertex,&pp,&device.value),
             "create_device");
    if(!device.value)throw std::runtime_error("D3D8 CreateDevice returned null");
    ShowWindow(window.value,SW_SHOW);
    std::cout<<"d3d8_windowed_device_created=1\n"
             <<"d3d8_borderless_client="<<width<<"x"<<height<<"\n"
             <<"d3d8_backbuffer="<<pp.width<<"x"<<pp.height<<"\n"
             <<"d3d8_desktop_refresh_hz="<<mode.refresh<<"\n"
             <<"d3d8_scene_rect="<<scene.x<<","<<scene.y<<","<<scene.w<<","<<scene.h<<"\n"
             <<"d3d8_hud_rect="<<hud.x<<","<<hud.y<<","<<hud.w<<","<<hud.h<<"\n"
             <<"d3d8_projection_multiplier_planned="<<plan.projection_x_multiplier<<"\n";
    const auto epoch=Clock::now();
    graphics::FrameCap cap(settings.fps);
    graphics::FrameStats stats;
    unsigned reset_attempts=0,reset_success=0,lost_events=0;
    bool interrupted=false,cancelled=false;
    const auto requested=pp;
    const auto scene_rect=rect(scene);
    for(;;) {
        if(!messages()){cancelled=true;break;}
        auto now=std::chrono::duration_cast<Ns>(Clock::now()-epoch);
        if(now>=std::chrono::seconds(15))break;
        auto status=method<Cooperative>(device.value,3)(device.value);
        auto action=graphics::cooperative_action(static_cast<std::uint32_t>(status),events.active && !IsIconic(window.value));
        if(action==graphics::DeviceAction::fail)hr_check(status,"test_cooperative_level");
        if(action==graphics::DeviceAction::wait) {
            stats.discontinuity();
            if(graphics::recoverable(static_cast<std::uint32_t>(status)) && !interrupted) {
                ++lost_events;interrupted=true;
            }
            wait_messages(50);continue;
        }
        if(action==graphics::DeviceAction::reset || events.reset_requested) {
            stats.discontinuity();
            events.reset_requested=false;
            auto next=requested;
            ++reset_attempts;
            auto hr=method<Reset>(device.value,14)(device.value,&next);
            if(graphics::recoverable(static_cast<std::uint32_t>(hr))) {
                if(!interrupted){++lost_events;interrupted=true;}
                wait_messages(50);continue;
            }
            hr_check(hr,"reset_device");
            ++reset_success;
            std::cout<<"d3d8_reset_success="<<reset_success<<"\n";
            interrupted=false;continue;
        }
        interrupted=false;
        if(!cap.ready(now)) {
            auto left=cap.next()-now;
            auto wait_ms=std::chrono::duration_cast<std::chrono::milliseconds>(left+std::chrono::microseconds(999)).count();
            wait_messages(static_cast<DWORD>(wait_ms>0?wait_ms:1));
            continue;
        }
        cap.start(now);
        // Actual D3D8 clears, not a GDI mockup. Background black; blue scene;
        // green HUD reference strip; moving square based on elapsed time.
        try {
        frame_check(method<Clear>(device.value,36)(device.value,0,nullptr,ClearTarget,0xff000000,1.0f,0),
                 "clear_backbuffer");
        clear_rect(device.value,scene_rect,0xff23466c);
        int side=(std::min)(scene.w,scene.h)/10;if(side<1)side=1;
        auto phase=std::chrono::duration_cast<std::chrono::milliseconds>(now).count()%2000;
        int offset=static_cast<int>((scene.w-side)*phase/2000);
        clear_rect(device.value,rect({scene.x+offset,scene.y+(scene.h-side)/2,side,side}),0xffe6c45d);
        int strip=(std::max)(1,hud.h/40);
        clear_rect(device.value,rect({hud.x,hud.y,hud.w,strip}),0xff63b9a1);
        auto hr=method<Present>(device.value,15)(device.value,nullptr,nullptr,nullptr,nullptr);
        frame_check(hr,"present");
        stats.present(std::chrono::duration_cast<Ns>(Clock::now()-epoch));
        } catch(const DeviceInterrupted&) {
            stats.discontinuity();
            if(!interrupted){++lost_events;interrupted=true;}
            wait_messages(50);
        }
    }
    const double seconds=std::chrono::duration<double>(Clock::now()-epoch).count();
    std::cout<<"d3d8_presented_frames="<<stats.frames<<"\nd3d8_elapsed_seconds="<<seconds
             <<"\nd3d8_measured_present_fps="<<(seconds>0?stats.frames/seconds:0)
             <<"\nd3d8_active_interval_fps="<<stats.average_fps()
             <<"\nd3d8_active_intervals="<<stats.intervals
             <<"\nd3d8_min_present_interval_ms="<<(stats.intervals?stats.shortest.count()/1e6:0)
             <<"\nd3d8_max_present_interval_ms="<<(stats.intervals?stats.longest.count()/1e6:0)
             <<"\nd3d8_interval_discontinuities="<<stats.gaps
             <<"\nd3d8_focus_losses="<<events.deactivations
             <<"\nd3d8_focus_returns="<<events.activations
             <<"\nd3d8_device_lost_events="<<lost_events
             <<"\nd3d8_reset_attempts="<<reset_attempts
             <<"\nd3d8_resets_completed="<<reset_success
             <<"\nd3d8_probe_cancelled="<<cancelled<<"\n";
    if(!stats.frames)throw std::runtime_error("No D3D8 frame presented");
    std::cout<<"result=d3d8_probe_ok\n";
    return 0;
}


// Compare the game's whole-surface movie copy with an explicitly bounded
// copy. Synthetic pixels only; no original game code or assets loaded.
int run_d3d8_movie_copy_probe() {
    struct Locked {INT pitch;void* bits;};
    struct SurfaceDesc {UINT format,type,usage,pool,size,multisample,width,height;};
    static_assert(sizeof(Locked)==8 && sizeof(SurfaceDesc)==32,"D3D8 x86 surface ABI");
    using GetBackBuffer=HRESULT (WINAPI*)(void*,UINT,UINT,void**);
    using CreateTexture=HRESULT (WINAPI*)(void*,UINT,UINT,UINT,DWORD,UINT,UINT,void**);
    using GetSurface=HRESULT (WINAPI*)(void*,UINT,void**);
    using GetDesc=HRESULT (WINAPI*)(void*,SurfaceDesc*);
    using Lock=HRESULT (WINAPI*)(void*,Locked*,const RECT*,DWORD);
    using Unlock=HRESULT (WINAPI*)(void*);
    using CopyRects=HRESULT (WINAPI*)(void*,void*,const RECT*,UINT,void*,const POINT*);
    constexpr UINT X8R8G8B8=22, SystemMem=2;
    constexpr UINT movie_w=640,movie_h=427,texture_w=1024,texture_h=512;
    constexpr DWORD expected=0x00d06020, padding=0x002050d0;
    auto report=[](const char* label,HRESULT hr) {
        std::cout<<label<<"=0x"<<std::hex<<static_cast<unsigned long>(hr)<<std::dec<<"\n";
    };
    Module dll;dll.value=LoadLibraryExW(L"d3d8.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!dll.value)throw std::runtime_error("System Direct3D8 unavailable");
    auto factory=reinterpret_cast<Factory>(GetProcAddress(dll.value,"Direct3DCreate8"));
    if(!factory)throw std::runtime_error("Direct3DCreate8 unavailable");
    Com api;api.value=factory(Sdk8);
    if(!api.value)throw std::runtime_error("Direct3DCreate8 failed");
    WNDCLASSW cls{};cls.lpfnWndProc=DefWindowProcW;cls.hInstance=GetModuleHandleW(nullptr);
    cls.lpszClassName=L"SpiderMan2k2FixMovieCopyProbe";
    if(!RegisterClassW(&cls))throw std::runtime_error("Cannot register movie probe window");
    Window window;window.value=CreateWindowExW(0,cls.lpszClassName,L"D3D8 movie transfer test",
        WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,660,520,nullptr,nullptr,cls.hInstance,nullptr);
    if(!window.value)throw std::runtime_error("Cannot create movie probe window");
    ShowWindow(window.value,SW_SHOW);
    std::cout<<"movie_copy_probe=synthetic_systemmem_texture\n"
             <<"game_process_started=0\nmovie_source=1024x512\nmovie_content=640x427\n";
    for(unsigned width:{640u,1024u}) {
        const unsigned height=width==640?480:768;
        Present8 pp{};pp.width=width;pp.height=height;pp.format=X8R8G8B8;
        pp.count=1;pp.swap=1;pp.window=window.value;pp.windowed=TRUE;pp.flags=1; // lockable backbuffer
        Com device;
        std::cout<<"movie_test_backbuffer="<<width<<"x"<<height<<"\n";
        hr_check(method<CreateDevice>(api.value,15)(api.value,0,Hal,window.value,SoftwareVertex,&pp,&device.value),"movie_create_device");
        Com backbuffer,texture,surface;
        hr_check(method<GetBackBuffer>(device.value,16)(device.value,0,0,&backbuffer.value),"movie_get_backbuffer");
        SurfaceDesc desc{};
        hr_check(method<GetDesc>(backbuffer.value,8)(backbuffer.value,&desc),"movie_backbuffer_desc");
        std::cout<<"movie_actual_backbuffer="<<desc.width<<"x"<<desc.height
                 <<"\nmovie_actual_format="<<desc.format<<"\n";
        if(desc.width!=width || desc.height!=height || desc.format!=X8R8G8B8)
            throw std::runtime_error("Unexpected backbuffer dimensions or format");
        hr_check(method<CreateTexture>(device.value,20)(device.value,texture_w,texture_h,1,0,X8R8G8B8,SystemMem,&texture.value),"movie_create_texture");
        hr_check(method<GetSurface>(texture.value,15)(texture.value,0,&surface.value),"movie_get_surface");
        Locked lr{};
        hr_check(method<Lock>(surface.value,9)(surface.value,&lr,nullptr,0x800),"movie_source_lock");
        if(!lr.bits||lr.pitch<static_cast<int>(texture_w*4)) {
            method<Unlock>(surface.value,10)(surface.value);
            throw std::runtime_error("Invalid source pitch");
        }
        for(unsigned y=0;y<texture_h;++y) {
            auto* row=reinterpret_cast<DWORD*>(static_cast<unsigned char*>(lr.bits)+size_t(y)*lr.pitch);
            for(unsigned x=0;x<texture_w;++x)row[x]=(x<movie_w&&y<movie_h)?expected:padding;
        }
        hr_check(method<Unlock>(surface.value,10)(surface.value),"movie_source_unlock");
        for(bool bounded:{false,true}) {
            if(!messages())throw std::runtime_error("Movie probe cancelled");
            std::cout<<"movie_copy_mode="<<(bounded?"bounded":"whole_surface")<<"\n";
            hr_check(method<Clear>(device.value,36)(device.value,0,nullptr,ClearTarget,0xff000000,1.0f,0),"movie_clear");
            const RECT source{0,0,movie_w,movie_h};const POINT dest{0,0};
            const auto copy=method<CopyRects>(device.value,28)(device.value,surface.value,bounded?&source:nullptr,
                  bounded?1u:0u,backbuffer.value,bounded?&dest:nullptr);
            report("movie_copy_hresult",copy);
            Locked read{};
            const auto read_hr=method<Lock>(backbuffer.value,9)(backbuffer.value,&read,nullptr,0x10);
            report("movie_readback_hresult",read_hr);
            if(SUCCEEDED(read_hr)) {
                if(!read.bits||read.pitch<static_cast<int>(width*4)) {
                    method<Unlock>(backbuffer.value,10)(backbuffer.value);
                    throw std::runtime_error("Invalid readback pitch");
                }
                unsigned content=0,pad=0,black=0,other=0;
                for(unsigned y=0;y<height;++y) {
                    const auto* row=reinterpret_cast<const DWORD*>(static_cast<const unsigned char*>(read.bits)+size_t(y)*read.pitch);
                    for(unsigned x=0;x<width;++x) {
                        auto v=row[x]&0xffffffu;
                        if(v==expected)++content;
                        else if(v==padding)++pad;
                        else if(!v)++black;
                        else ++other;
                    }
                }
                hr_check(method<Unlock>(backbuffer.value,10)(backbuffer.value),"movie_readback_unlock");
                std::cout<<"movie_content_pixels="<<content<<"\nmovie_padding_pixels="<<pad
                         <<"\nmovie_black_pixels="<<black<<"\nmovie_other_pixels="<<other<<"\n";
            }
            report("movie_present_hresult",method<Present>(device.value,15)(device.value,nullptr,nullptr,nullptr,nullptr));
            std::cout<<std::flush;
        }
    }
    std::cout<<"movie_copy_probe_result=completed\n";
    return 0;
}
