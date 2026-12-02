// Normal, explicit runtime API; no initialization in the loader lock.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "graphics_plan.h"
#include "d3d8_presentation.h"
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
BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID) { return TRUE; }
