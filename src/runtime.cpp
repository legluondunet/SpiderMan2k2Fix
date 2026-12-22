// Normal, explicit runtime API; no initialization in the loader lock.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "graphics_plan.h"
#include "d3d8_presentation.h"
#include "frame_pacing.h"
#include <cstdio>
extern "C" unsigned __cdecl SpiderMan2k2FixRuntimeAbi() { return 1; }
extern "C" int __cdecl SpiderMan2k2FixPlanPresentation(int width,int height,
        unsigned aspect,unsigned fps,graphics::PlanV1* output,std::uint32_t bytes) {
    if(!output||bytes!=sizeof(graphics::PlanV1)||aspect>1)return 0;
    try {
        auto plan=graphics::make_plan(width,height,{aspect==0?graphics::Aspect::automatic:graphics::Aspect::classic,fps});
        *output=plan;
        return 1;
    } catch(...) {return 0;}
}
// An explicit API for a caller which already owns its D3D8 device and window.
// No DLL loader work, game executable changes or external process access.
extern "C" int __cdecl SpiderMan2k2FixWindowedParameters(
    const graphics::Present8* original,const graphics::PlanV1* plan,HWND window,
    UINT format,graphics::Present8* output,std::uint32_t bytes) {
    if(!original||!plan||!output||bytes!=sizeof(graphics::Present8))return 0;
    try {
        *output=graphics::windowed_parameters(*original,*plan,window,format);
        return 1;
    } catch(...) {return 0;}
}
namespace {
bool qpc_now(frame_pacing::Tick& out) noexcept {
    LARGE_INTEGER tick{};
    if(!QueryPerformanceCounter(&tick))return false;
    out=tick.QuadPart;
    return true;
}
frame_pacing::Tick qpc_frequency() noexcept {
    LARGE_INTEGER hz{};
    return QueryPerformanceFrequency(&hz)?hz.QuadPart:0;
}
struct PacingTrace {
    unsigned frames=0,slept=0,fallback=0,reports=0;
    double sum=0;
    float maximum=0;
    void sample(unsigned rate,const frame_pacing::State& state,float elapsed) noexcept {
        // Only the launcher's private diagnostic spool, at most 120 reports.
        static const bool tracing=GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_MOVIE_TRACE",nullptr,0)>1;
        if(!tracing||reports>=120)return;
        ++frames;
        slept+=state.slept?1u:0u;
        fallback+=state.valid?0u:1u;
        sum+=elapsed;
        if(elapsed>maximum)maximum=elapsed;
        if(frames<120)return;
        wchar_t path[4096]{};
        const DWORD length=GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_MOVIE_TRACE",path,4096);
        if(length&&length<4096) {
            char line[256]{};
            const int count=std::snprintf(line,sizeof(line),
                "native_fps_qpc_sample target=%u frames=%u loop_fps=%.3f mean_ms=%.3f max_ms=%.3f slept_frames=%u fallback_frames=%u\n",
                rate,frames,sum>0?frames/sum:0.0,1000.0*sum/frames,
                1000.0*maximum,slept,fallback);
            if(count>0&&static_cast<size_t>(count)<sizeof(line)) {
                HANDLE file=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,
                    nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
                if(file!=INVALID_HANDLE_VALUE) {
                    DWORD written=0;
                    WriteFile(file,line,static_cast<DWORD>(count),&written,nullptr);
                    CloseHandle(file);
                }
            }
        }
        ++reports;
        frames=slept=fallback=0;
        sum=0;maximum=0;
    }
};
}
extern "C" float __cdecl SpiderMan2k2FixFramePace(unsigned command,float native_elapsed) noexcept {
    const unsigned rate=command/4,phase=command%4;
    if(!frame_pacing::supported(rate)||phase>2)return native_elapsed;
    static thread_local frame_pacing::State state;
    if(phase==0) {
        static const auto frequency=qpc_frequency();
        frame_pacing::Tick now=0;
        const bool ok=qpc_now(now);
        state.begin(rate,ok?frequency:0,now);
        return 0.0f;
    }
    const float elapsed=state.sample(rate,native_elapsed,phase==1,qpc_now,
        [](unsigned ms) noexcept {Sleep(ms);},
        []() noexcept {YieldProcessor();});
    if(phase==2) {
        static thread_local PacingTrace trace;
        trace.sample(rate,state,elapsed);
    }
    return elapsed;
}
BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID) { return TRUE; }
