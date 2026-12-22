#pragma once
#include "screenshot_toast.h"
#include "video_mode_observation.h"
#include "screenshot_font_asset.h"
#include "movie_scene.h"
#include <windows.h>
#include <cstring>
#include <utility>
#include <filesystem>
#include <fstream>

namespace screenshot_toast {
namespace d3d8 {
// D3D8 interfaces via the same vtable ABI as the verified engine hooks.
// No external overlay window, D3DX dependency or packaged game artwork.
template<class F> F method(void* p,unsigned slot) noexcept {
    return reinterpret_cast<F>((*static_cast<void***>(p))[slot]);
}
using Release=ULONG (WINAPI*)(void*);
struct Ref {
    void* p=nullptr;
    Ref()=default;
    Ref(const Ref&)=delete;
    Ref& operator=(const Ref&)=delete;
    ~Ref(){reset();}
    void reset() noexcept {if(p)method<Release>(p,2)(p);p=nullptr;}
};
using GetTexture=HRESULT (WINAPI*)(void*,DWORD,void**);
using GetLevelDesc=HRESULT (WINAPI*)(void*,UINT,video_mode_observation::Surface*);
using GetType=DWORD (WINAPI*)(void*);
using CreateTexture=HRESULT (WINAPI*)(void*,UINT,UINT,UINT,DWORD,DWORD,DWORD,void**);
using LockTexture=HRESULT (WINAPI*)(void*,UINT,void*,const RECT*,DWORD);
using UnlockTexture=HRESULT (WINAPI*)(void*,UINT);
struct Locked {INT pitch;void* bits;};

inline bool texture_rows(DWORD format,unsigned& rows,unsigned& bytes) noexcept {
    const unsigned bits=video_mode_observation::storage_bits(format);
    rows=512;
    if(bits){bytes=512*bits/8;return true;}
    if(format==28||format==50){bytes=512;return true;} // A8, L8
    if(format==51){bytes=1024;return true;} // A8L8
    if(format==0x31545844u){rows=128;bytes=128*8;return true;} // DXT1
    if(format>=0x32545844u&&format<=0x35545844u&&
       (format&0x00ffffffu)==0x00545844u){rows=128;bytes=128*16;return true;}
    return false;
}
// Cache only CPU pixels. A persistent COM reference (even a managed
// texture) can keep the game's D3D device alive and cause a Release under
// DLL_PROCESS_DETACH's loader lock. GPU resources belong to one Present.
struct Font {
    void* device=nullptr; // non-owning identity only
    std::vector<unsigned char> pixels;
    void* candidate=nullptr;
    unsigned glyphs=0,format=0;
    bool ready() const noexcept {return !pixels.empty();}
    void end_frame() noexcept {candidate=nullptr;glyphs=0;}
    void reset() noexcept {pixels.clear();device=nullptr;format=0;end_frame();}
    void on_device(void* d) noexcept {if(device!=d){reset();device=d;}}
    bool read_native(void* native,DWORD native_format) noexcept {
        unsigned rows=0,bytes=0;
        if(!texture_rows(native_format,rows,bytes))return false;
        try {
            std::vector<unsigned char> data(std::size_t(rows)*bytes);
            Locked from{};
            if(FAILED(method<LockTexture>(native,16)(native,0,&from,nullptr,0x10)))return false;
            const bool ok=from.bits&&from.pitch>=INT(bytes);
            if(ok)for(unsigned y=0;y<rows;++y)
                std::memcpy(data.data()+std::size_t(y)*bytes,
                    static_cast<const unsigned char*>(from.bits)+std::size_t(y)*from.pitch,bytes);
            if(FAILED(method<UnlockTexture>(native,17)(native,0))||!ok)return false;
            pixels.swap(data);format=native_format;return true;
        }catch(...){return false;}
    }
    // Early Bink videos precede frontend texture creation. Reuse the
    // locally installed atlas, in memory only, with the same UV metrics.
    bool load_installed(void* d) noexcept {
        on_device(d);
        if(ready())return true;
        try {
            wchar_t path[32768]{};
            const DWORD n=GetModuleFileNameW(nullptr,path,32768);
            if(!n||n>=32768)return false;
            const auto file=std::filesystem::path(path).parent_path()/L"data"/L"bonus"/L"MENU.pkg";
            std::ifstream in(file,std::ios::binary|std::ios::ate);
            if(!in)return false;
            const auto end=in.tellg();
            if(end<0)return false;
            auto data=screenshot_font_asset::read_atlas(in,static_cast<std::uint64_t>(end));
            if(data.size()!=screenshot_font_asset::pixel_bytes)return false;
            pixels.swap(data);format=21;return true;
        }catch(...){return false;}
    }
    // The caller owns a local Ref that is released after native Present
    // and restoration. Never save the device or texture as an owning ref.
    bool upload(void* d,Ref& copy) const noexcept {
        unsigned rows=0,bytes=0;
        if(device!=d||!texture_rows(format,rows,bytes)||
           pixels.size()!=std::size_t(rows)*bytes||copy.p)return false;
        if(FAILED(method<CreateTexture>(d,20)(d,512,512,1,0,format,1,&copy.p))||!copy.p)return false;
        Locked to{};
        if(FAILED(method<LockTexture>(copy.p,16)(copy.p,0,&to,nullptr,0)))return false;
        const bool ok=to.bits&&to.pitch>=INT(bytes);
        if(ok)for(unsigned y=0;y<rows;++y)
            std::memcpy(static_cast<unsigned char*>(to.bits)+std::size_t(y)*to.pitch,
                pixels.data()+std::size_t(y)*bytes,bytes);
        return SUCCEEDED(method<UnlockTexture>(copy.p,17)(copy.p,0))&&ok;
    }
    bool observe(void* d,const ui_quad::Quad& q) noexcept {
        on_device(d);
        if(ready())return false;
        const unsigned bit=glyph_bit(q);
        if(!bit)return false;
        Ref texture;
        if(FAILED(method<GetTexture>(d,60)(d,0,&texture.p))||!texture.p)return false;
        video_mode_observation::Surface desc{};
        if(method<GetType>(texture.p,10)(texture.p)!=3||
           FAILED(method<GetLevelDesc>(texture.p,14)(texture.p,0,&desc))||
           desc.width!=512||desc.height!=512)return false;
        if(candidate!=texture.p){candidate=texture.p;glyphs=0;}
        glyphs|=bit;
        if(!distinct_glyphs(glyphs))return false;
        const bool ok=read_native(texture.p,desc.format);
        end_frame();return ok;
    }
};
using GetBack=HRESULT (WINAPI*)(void*,UINT,UINT,void**);
using GetSurface=HRESULT (WINAPI*)(void*,void**);
using GetDesc=HRESULT (WINAPI*)(void*,video_mode_observation::Surface*);
using CreateImage=HRESULT (WINAPI*)(void*,UINT,UINT,DWORD,void**);
using CopyRects=HRESULT (WINAPI*)(void*,void*,const RECT*,UINT,void*,const POINT*);
using StateBlock=HRESULT (WINAPI*)(void*,DWORD);
using CreateStateBlock=HRESULT (WINAPI*)(void*,DWORD,DWORD*);
using Scene=HRESULT (WINAPI*)(void*);
using SetState=HRESULT (WINAPI*)(void*,DWORD,DWORD);
using SetStage=HRESULT (WINAPI*)(void*,DWORD,DWORD,DWORD);
using SetTexture=HRESULT (WINAPI*)(void*,DWORD,void*);
using Shader=HRESULT (WINAPI*)(void*,DWORD);
using SetView=HRESULT (WINAPI*)(void*,const void*);
using GetView=HRESULT (WINAPI*)(void*,void*);
using GetStream=HRESULT (WINAPI*)(void*,UINT,void**,UINT*);
using SetStream=HRESULT (WINAPI*)(void*,UINT,void*,UINT);
using Draw=HRESULT (WINAPI*)(void*,UINT,UINT,const void*,UINT);
struct View {DWORD x,y,width,height;float minz,maxz;};

struct StateGuard {
    void* d;
    DWORD token=0;
    View viewport{};
    Ref stream;
    UINT stride=0;
    bool saved=false,scene=false;
    explicit StateGuard(void* device):d(device) {}
    bool begin(bool movie_frame) noexcept {
        if(FAILED(method<GetView>(d,41)(d,&viewport))||
           FAILED(method<GetStream>(d,84)(d,0,&stream.p,&stride)))return false;
        if(FAILED(method<CreateStateBlock>(d,57)(d,1,&token)))return false; // ALL
        saved=true;
        const auto hr=method<Scene>(d,34)(d);
        scene=SUCCEEDED(hr);
        if(scene)return true;
        // Bink draws into the engine's active scene. Never EndScene
        // unless our own BeginScene succeeded.
        if(!movie_frame||static_cast<std::uint32_t>(hr)!=movie_scene::invalid_call)return false;
        return movie_scene::classify(static_cast<std::uint32_t>(hr),
            static_cast<std::uint32_t>(method<Scene>(d,3)(d)))==
            movie_scene::Ownership::existing_candidate;
    }
    bool finish() noexcept {
        bool ok=true;
        if(scene){ok=SUCCEEDED(method<Scene>(d,35)(d));scene=false;}
        if(saved) {
            if(FAILED(method<StateBlock>(d,54)(d,token)))ok=false;
            // Keep the viewport and stream 0 explicit: DrawPrimitiveUP
            // clears stream 0, and state-block coverage varies by driver.
            if(FAILED(method<SetView>(d,40)(d,&viewport)))ok=false;
            if(FAILED(method<SetStream>(d,83)(d,0,stream.p,stride)))ok=false;
            if(FAILED(method<StateBlock>(d,56)(d,token)))ok=false;
            saved=false;
        }
        return ok;
    }
    ~StateGuard(){finish();}
};
inline bool draw_panel(void* d,void* atlas,const Layout& p,Result result,
                       DWORD width,DWORD height,bool movie_frame) {
    std::vector<ui_quad::Quad> glyphs;
    const ui_quad::Vertex basis{0,0,0,1,0xffffffff,0,0};
    video_information_render::text(glyphs,message(result),float(p.left+p.padding+p.border),
        (p.top+p.bottom)*.5f,p.scale,basis);
    StateGuard guard(d);
    if(!guard.begin(movie_frame))return false;
    const View full{0,0,width,height,0,1};
    const auto rs=method<SetState>(d,50);
    const auto stage=method<SetStage>(d,63);
    const auto texture=method<SetTexture>(d,61);
    const auto draw=method<Draw>(d,72);
    const auto submit=[&](const ui_quad::Quad& q) {
        return SUCCEEDED(draw(d,5,2,q.data(),sizeof(ui_quad::Vertex)));
    };
    bool ok=SUCCEEDED(method<SetView>(d,40)(d,&full))&&
        SUCCEEDED(method<Shader>(d,76)(d,0x144))&&
        SUCCEEDED(method<Shader>(d,88)(d,0));
    // Depth, alpha test, fog, stencil, lighting and culling off.
    const std::pair<DWORD,DWORD> states[]={{7,0},{14,0},{15,0},{22,1},{27,0},{28,0},
        {52,0},{137,0},{168,15},{171,1},{19,5},{20,6}};
    for(auto state:states)if(FAILED(rs(d,state.first,state.second)))ok=false;
    if(!ok||FAILED(texture(d,0,nullptr))||
       FAILED(stage(d,1,1,1))||FAILED(stage(d,1,4,1))||
       FAILED(stage(d,0,1,2))||FAILED(stage(d,0,2,0))|| // SELECTARG1 DIFFUSE
       FAILED(stage(d,0,4,2))||FAILED(stage(d,0,5,0)))return false;
    const float l=float(p.left),t=float(p.top),r=float(p.right),b=float(p.bottom),s=float(p.border);
    if(!submit(rectangle(l,t,r,b,background))||
       !submit(rectangle(l,t,r,t+s,outline))||
       !submit(rectangle(r-s,t+s,r,b-s,outline))||
       !submit(rectangle(l,b-s,r,b,outline)))return false;
    // Native glyph alpha over black, with linear sampling of level zero.
    if(FAILED(texture(d,0,atlas))||FAILED(rs(d,27,1))||
       FAILED(stage(d,0,1,4))||FAILED(stage(d,0,2,2))||FAILED(stage(d,0,3,0))||
       FAILED(stage(d,0,4,4))||FAILED(stage(d,0,5,2))||FAILED(stage(d,0,6,0))||
       FAILED(stage(d,0,11,0))||FAILED(stage(d,0,13,3))||FAILED(stage(d,0,14,3))||
       FAILED(stage(d,0,16,2))||FAILED(stage(d,0,17,2))||FAILED(stage(d,0,18,0))||
       FAILED(stage(d,0,20,0))||FAILED(stage(d,0,24,0)))return false;
    for(const auto& q:glyphs)if(!submit(q))return false;
    return guard.finish();
}
enum class DrawResult {none,drawn,no_font,upload_failed,unsupported,backup_failed,draw_failed,restore_failed};
// Per-Present backup. Store only the changed rectangle in a private
// system-memory surface, not a second full screenshot. Restore it after
// Present if the same backbuffer is still current (COPY/single-buffer).
// Never leave default-pool resources alive across frames or Reset.
struct Frame {
    void* device=nullptr;
    Ref back,backup,atlas;
    RECT rect{};
    bool changed=false;
    DrawResult render(void* d,Font& font,Result result,const RECT* source,bool movie_frame=false) noexcept {
        if(result==Result::none)return DrawResult::none;
        font.on_device(d);
        if(!font.ready())return DrawResult::no_font;
        device=d;
        Ref target;
        video_mode_observation::Surface desc{};
        if(FAILED(method<GetBack>(d,16)(d,0,0,&back.p))||!back.p||
           FAILED(method<GetSurface>(d,32)(d,&target.p))||target.p!=back.p||
           FAILED(method<GetDesc>(back.p,8)(back.p,&desc))||
           !desc.width||!desc.height||desc.width>8192||desc.height>8192)return DrawResult::unsupported;
        const RECT viewport=source?*source:RECT{0,0,LONG(desc.width),LONG(desc.height)};
        if(viewport.left<0||viewport.top<0||viewport.right>LONG(desc.width)||
           viewport.bottom>LONG(desc.height)||viewport.right<=viewport.left||
           viewport.bottom<=viewport.top)return DrawResult::unsupported;
        auto p=layout(int(viewport.right-viewport.left),int(viewport.bottom-viewport.top),result);
        if(!p.scale)return DrawResult::unsupported;
        p.left+=viewport.left;p.right+=viewport.left;p.top+=viewport.top;p.bottom+=viewport.top;
        rect={p.left,p.top,p.right,p.bottom};
        const POINT origin{0,0};
        const auto copy=method<CopyRects>(d,28);
        // First back up the pristine region. If the driver cannot copy
        // it, keep the game's original state rather than paint stale UI.
        if(FAILED(method<CreateImage>(d,27)(d,UINT(rect.right-rect.left),
            UINT(rect.bottom-rect.top),desc.format,&backup.p))||!backup.p||
           FAILED(copy(d,back.p,&rect,1,backup.p,&origin)))return DrawResult::backup_failed;
        if(!font.upload(d,atlas))return DrawResult::upload_failed;
        changed=true;
        try {
            if(draw_panel(d,atlas.p,p,result,desc.width,desc.height,movie_frame))return DrawResult::drawn;
        }catch(...) {}
        // Undo a partial draw before native Present.
        if(!restore_back(back.p))return DrawResult::restore_failed;
        changed=false;
        return DrawResult::draw_failed;
    }
    bool restore_back(void* surface) noexcept {
        const RECT from{0,0,rect.right-rect.left,rect.bottom-rect.top};
        const POINT to{rect.left,rect.top};
        return SUCCEEDED(method<CopyRects>(device,28)(device,backup.p,&from,1,surface,&to));
    }
    bool finish() noexcept {
        if(!changed)return true;
        changed=false;
        Ref current;
        if(FAILED(method<GetBack>(device,16)(device,0,0,&current.p))||!current.p)return false;
        if(current.p!=back.p)return true; // flip: don't copy old scene onto a different buffer
        return restore_back(current.p);
    }
};
inline const char* name(DrawResult result) noexcept {
    switch(result) {
        case DrawResult::drawn:return "drawn";
        case DrawResult::no_font:return "font_not_ready";
        case DrawResult::upload_failed:return "font_upload_failed";
        case DrawResult::unsupported:return "unsupported_target";
        case DrawResult::backup_failed:return "backup_failed";
        case DrawResult::draw_failed:return "draw_failed";
        case DrawResult::restore_failed:return "restore_failed";
        default:return "none";
    }
}
}
}
