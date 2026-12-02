// Normal, explicit runtime API; no initialization in the loader lock.
#include <windows.h>
#include "graphics_plan.h"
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
BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID) { return TRUE; }
