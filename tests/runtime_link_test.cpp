// Ordinary load-time linkage to fix.dll. No original game or graphics device required.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "d3d8_presentation.h"
#include <iostream>
#include <stdexcept>
extern "C" __declspec(dllimport) unsigned __cdecl SpiderMan2k2FixRuntimeAbi();
extern "C" __declspec(dllimport) int __cdecl SpiderMan2k2FixPlanPresentation(
    int,int,unsigned,unsigned,graphics::PlanV1*,std::uint32_t);
extern "C" __declspec(dllimport) int __cdecl SpiderMan2k2FixWindowedParameters(
    const graphics::Present8*,const graphics::PlanV1*,HWND,UINT,graphics::Present8*,std::uint32_t);
extern "C" __declspec(dllimport) float __cdecl SpiderMan2k2FixFramePace(unsigned,float) noexcept;
int main() {
    auto check=[](bool b){if(!b)throw std::runtime_error("Linked runtime contract failed");};
    check(SpiderMan2k2FixRuntimeAbi()==1);
    // Verify the ordinary cdecl float ABI without requiring the game.
    check(SpiderMan2k2FixFramePace(0,0.02f)==0.02f);
    check(SpiderMan2k2FixFramePace(60*4+2,0.02f)==0.02f);
    check(SpiderMan2k2FixFramePace(60*4,0.0f)==0.0f);
    const float paced=SpiderMan2k2FixFramePace(60*4+1,0.02f);
    check(paced>=1.0f/60.0f);
    graphics::PlanV1 p{};
    check(SpiderMan2k2FixPlanPresentation(1920,1080,1,60,&p,sizeof(p))==1);
    check(p.scene_x==240&&p.scene_w==1440&&p.hud_w==1440&&p.interval_ns==16666667);
    graphics::Present8 original{};
    original.width=640;original.height=480;original.format=23;
    original.refresh=75;original.interval=1;original.count=1;
    original.auto_depth=TRUE;original.depth_format=80;
    const auto window=reinterpret_cast<HWND>(static_cast<std::uintptr_t>(1)); // opaque fixture; never used as a HWND
    graphics::Present8 out{};
    check(SpiderMan2k2FixWindowedParameters(&original,&p,window,22,&out,sizeof(out))==1);
    check(out.width==1920&&out.height==1080&&out.windowed&&out.window==window);
    check(out.format==22&&out.refresh==0&&out.interval==0&&out.swap==1);
    check(out.auto_depth==TRUE&&out.depth_format==80);
    check(original.width==640&&original.height==480&&original.refresh==75);
    check(SpiderMan2k2FixWindowedParameters(&original,&p,nullptr,22,&out,sizeof(out))==0);
    check(SpiderMan2k2FixWindowedParameters(&original,&p,window,22,&out,0)==0);
    check(SpiderMan2k2FixPlanPresentation(1920,1080,0,60,&p,sizeof(p))==1);
    check(p.scene_w==1920&&p.hud_x==240&&p.projection_x_multiplier==0.75);
    check(SpiderMan2k2FixPlanPresentation(1920,1080,0,0,&p,sizeof(p))==1);
    check(p.fps==0&&p.interval_ns==0&&p.scene_w==1920);
    check(SpiderMan2k2FixPlanPresentation(1920,1080,0,120,&p,sizeof(p))==0);
    std::cout<<"Runtime ordinary static import and D3D8 presentation ABI passed\n";
}
