#pragma once
#include "movie_scale_patch.h"

namespace ui_quad_patch {
// Optional diagnostic/visual A/B hook, after the verified HD movie import.
// Replace ONLY the known four-vertex D3D8 XYZRHW/TEX1 draw call.
// All original imports and the movie entry remain in their original slots.
inline constexpr std::size_t call_at=0x40aaa4, cave=0x40aae0;
inline constexpr std::array<unsigned char,6> original{0xff,0x91,0x20,0x01,0,0};
inline constexpr std::array<unsigned char,6> branch{0xe8,0x37,0,0,0,0x90};
// Original call uses stdcall (5 arguments including device).
// Copy arguments for the cdecl export; retain original callee cleanup.
// Local call/pop and image-relative import reference need no relocations.
inline constexpr std::array<unsigned char,38> thunk{
    0xff,0x74,0x24,0x14,0xff,0x74,0x24,0x14,0xff,0x74,0x24,0x14,
    0xff,0x74,0x24,0x14,0xff,0x74,0x24,0x14,
    0xe8,0,0,0,0,0x58,0xff,0x90,0x6b,0x06,0x0a,0x01,
    0x83,0xc4,0x14,0xc2,0x14,0
};
// Second, distinct D3D8 DrawPrimitiveUP path observed in the original
// engine at VA 0x80a041. Its stride is 64; route through the same ABI
// bridge for diagnostics ONLY. Runtime forwards every such draw unchanged.
inline constexpr std::size_t other_call=0x40a041;
inline constexpr std::array<unsigned char,6> other_original{0xff,0x92,0x20,0x01,0,0};
inline constexpr std::array<unsigned char,6> other_branch{0xe8,0x9a,0x0a,0,0,0x90};
// The same native mesh routine has a separate DrawPrimitive path
// (vertex buffer). Adapt its four stdcall arguments to the existing
// five-argument export with a private sentinel stride. The runtime
// forwards to vtable slot 70, never treating start_vertex as memory.
inline constexpr std::size_t buffered_call=0x409fdd,buffered_cave=0x40a060;
inline constexpr std::array<unsigned char,6> buffered_original{0xff,0x91,0x18,0x01,0,0};
inline constexpr std::array<unsigned char,6> buffered_branch{0xe8,0x7e,0,0,0,0x90};
inline constexpr std::array<unsigned char,39> buffered_thunk{
    0x68,0x40,0,0,0x80,
    0xff,0x74,0x24,0x10,0xff,0x74,0x24,0x18,
    0xff,0x74,0x24,0x14,0xff,0x74,0x24,0x14,
    0xe8,0,0,0,0,0x58,0xff,0x90,0xea,0x10,0x0a,0x01,
    0x83,0xc4,0x14,0xc2,0x10,0
};
static_assert(buffered_cave+26+0x010a10ea==cave+25+0x010a066b);
// The seven original entity_widget transform callsites share this thunk.
inline constexpr std::size_t widget_call=0x5033,widget_cave=0x3c0830;
inline constexpr std::array<unsigned char,5> widget_original{0xe9,0xe8,0xb6,0x3b,0};
inline constexpr std::array<unsigned char,5> widget_branch{0xe9,0xf8,0xb7,0x3b,0};
inline constexpr std::array<unsigned char,12> widget_thunk{
    0xe8,0,0,0,0,0x58,0xff,0xa0,0x33,0xa9,0x0e,0x01
};
inline void apply(std::vector<unsigned char>& b) {
    using namespace movie_scale_patch;
    if(b.size()!=movie_fix::image_size||get32(b,0x1a8)!=extra_rva||
       get32(b,extra+240)!=extra_rva+0x128||
       get32(b,extra+0x120)!=extra_rva+0x140||
       get32(b,extra+0x124)!=0||get32(b,extra+0x128)!=extra_rva+0x140||
       get32(b,extra+0x12c)!=0||
       !std::all_of(b.begin()+extra+0x170,b.begin()+extra+0x200,[](unsigned char v){return v==0;})||
       !std::equal(widget_original.begin(),widget_original.end(),b.begin()+widget_call)||
       !std::all_of(b.begin()+widget_cave,b.begin()+widget_cave+widget_thunk.size(),[](unsigned char v){return v==0xcc;})||
       !std::equal(buffered_original.begin(),buffered_original.end(),b.begin()+buffered_call)||
       !std::all_of(b.begin()+buffered_cave,b.begin()+buffered_cave+buffered_thunk.size(),
                   [](unsigned char v){return v==0xcc;})||
       !std::equal(other_original.begin(),other_original.end(),b.begin()+other_call)||
       !std::equal(original.begin(),original.end(),b.begin()+call_at)||
       !std::all_of(b.begin()+cave,b.begin()+cave+thunk.size(),[](unsigned char v){return v==0xcc;}))
        throw std::runtime_error("US 1.3 UI quad diagnostic layout mismatch");
    put32(b,extra+240,extra_rva+0x170); // move ILT, extend IAT by one slot
    put32(b,extra+0x124,extra_rva+0x180);
    put32(b,extra+0x128,extra_rva+0x1a0);
    put32(b,extra+0x12c,0);
    put32(b,extra+0x170,extra_rva+0x140);
    put32(b,extra+0x174,extra_rva+0x180);
    put32(b,extra+0x178,extra_rva+0x1a0);
    constexpr char name[]="SpiderMan2k2FixDrawUiQuad";
    std::memcpy(b.data()+extra+0x182,name,sizeof(name));
    constexpr char widget_name[]="SpiderMan2k2FixWidgetTransform";
    std::memcpy(b.data()+extra+0x1a2,widget_name,sizeof(widget_name));
    put32(b,0x204,extra_rva+0x130-0x14a9734);
    std::copy(widget_branch.begin(),widget_branch.end(),b.begin()+widget_call);
    std::copy(widget_thunk.begin(),widget_thunk.end(),b.begin()+widget_cave);
    std::copy(buffered_branch.begin(),buffered_branch.end(),b.begin()+buffered_call);
    std::copy(buffered_thunk.begin(),buffered_thunk.end(),b.begin()+buffered_cave);
    std::copy(other_branch.begin(),other_branch.end(),b.begin()+other_call);
    std::copy(branch.begin(),branch.end(),b.begin()+call_at);
    std::copy(thunk.begin(),thunk.end(),b.begin()+cave);
}
}
