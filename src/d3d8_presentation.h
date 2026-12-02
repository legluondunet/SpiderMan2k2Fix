#pragma once
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "graphics_plan.h"

// The x86 D3D8 presentation ABI, distinct from D3D9. Use only in a local
// caller owning the D3D device and its window.
namespace graphics {
struct Present8 {
    UINT width,height,format,count;
    UINT multisample,swap;
    HWND window;
    BOOL windowed,auto_depth;
    UINT depth_format;
    DWORD flags;
    UINT refresh,interval;
};
static_assert(sizeof(void*)==4 && sizeof(Present8)==52,"Expected x86 D3D8 presentation ABI");
// This changes a *copy* of presentation parameters. A caller must confirm
// adapter/device support for the resulting format, depth and multisampling
// before attempting CreateDevice/Reset; it owns all resource lifetimes.
inline Present8 windowed_parameters(Present8 original,const PlanV1& p,HWND window,UINT desktop_format) {
    if(p.size!=sizeof(PlanV1)||p.width<4||p.height<3||!window||!desktop_format)
        throw std::runtime_error("Invalid windowed presentation plan");
    original.width=static_cast<UINT>(p.width);
    original.height=static_cast<UINT>(p.height);
    original.format=desktop_format;
    original.window=window;
    original.windowed=TRUE;
    original.refresh=0;
    original.interval=0;
    if(!original.count)original.count=1;
    // Preserve auto depth/stencil, flags and multisampling for the caller's
    // subsequent capability validation. Discard is the DX8 swap effect used
    // by the probe; game-specific copy semantics are not validated yet.
    original.swap=1;
    return original;
}
}
