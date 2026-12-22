// Movie-specific Direct3D8 drawing API. Called through the normal PE import
// on the locally derived HD test image; no initialization in DllMain.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "movie_quad.h"
#include "movie_scene.h"
#include "sdl3_runtime.h"
#include <algorithm>
#include <cstring>
#include <cwchar>
#include <sstream>
#include <string>
#include <stdexcept>
namespace {
template<class F> F method(void* p,unsigned i) {
    return reinterpret_cast<F>((*static_cast<void***>(p))[i]);
}
using Release=ULONG (WINAPI*)(void*);
using DescFn=HRESULT (WINAPI*)(void*,void*);
using LockFn=HRESULT (WINAPI*)(void*,void*,const RECT*,DWORD);
using UnlockFn=HRESULT (WINAPI*)(void*);
using CreateTexture=HRESULT (WINAPI*)(void*,UINT,UINT,UINT,DWORD,UINT,UINT,void**);
using GetSurface=HRESULT (WINAPI*)(void*,UINT,void**);
using Upload=HRESULT (WINAPI*)(void*,void*,void*);
using Copy=HRESULT (WINAPI*)(void*,void*,const RECT*,UINT,void*,const POINT*);
using Scene=HRESULT (WINAPI*)(void*);
using State=HRESULT (WINAPI*)(void*,DWORD,DWORD);
using Texture=HRESULT (WINAPI*)(void*,DWORD,void*);
using Stage=HRESULT (WINAPI*)(void*,DWORD,DWORD,DWORD);
using Shader=HRESULT (WINAPI*)(void*,DWORD);
using Token=HRESULT (WINAPI*)(void*,DWORD);
using CreateBlock=HRESULT (WINAPI*)(void*,DWORD,DWORD*);
using Target=HRESULT (WINAPI*)(void*,void**);
using View=HRESULT (WINAPI*)(void*,const void*);
using Clear=HRESULT (WINAPI*)(void*,DWORD,const void*,DWORD,DWORD,float,DWORD);
using Draw=HRESULT (WINAPI*)(void*,UINT,UINT,const void*,UINT);
struct Desc {UINT format,type,usage,pool,size,multisample,width,height;};
struct Locked {INT pitch;void* bits;};
struct Viewport {DWORD x,y,width,height;float minz,maxz;};
static_assert(sizeof(Desc)==32&&sizeof(Locked)==8&&sizeof(Viewport)==24);
struct Failure {const char* operation;HRESULT result;};
void check(HRESULT h,const char* op){if(FAILED(h))throw Failure{op,h};}
struct Com {void* p=nullptr;~Com(){if(p)method<Release>(p,2)(p);}};
struct SurfaceLock {
    void* p;Locked data{};bool locked=false;
    SurfaceLock(void* s,const RECT* r,DWORD flags):p(s) {
        check(method<LockFn>(p,9)(p,&data,r,flags),"lock");locked=true;
    }
    void close(){if(locked){locked=false;check(method<UnlockFn>(p,10)(p),"unlock");}}
    ~SurfaceLock(){if(locked)method<UnlockFn>(p,10)(p);}
};
struct Block {
    void* d;DWORD token=0;bool active=false;
    explicit Block(void* device):d(device){
        check(method<CreateBlock>(d,57)(d,1,&token),"capture_all_states");active=true;
    }
    void close(){
        if(!active)return;
        auto a=method<Token>(d,54)(d,token);
        auto b=method<Token>(d,56)(d,token);active=false;
        check(a,"restore_all_states");check(b,"delete_state_block");
    }
    ~Block(){if(active){method<Token>(d,54)(d,token);method<Token>(d,56)(d,token);}}
};
struct SceneScope {
    void* d;bool active=false;
    movie_scene::Ownership ownership=movie_scene::Ownership::unavailable;
    explicit SceneScope(void* device):d(device){
        const auto begin=method<Scene>(d,34)(d);
        // INVALIDCALL is consistent with a nested BeginScene; do not assume
        // this for a lost device or other error. Leave the engine's scene
        // untouched and let the checked DrawPrimitiveUP decide if usable.
        const auto cooperative=static_cast<std::uint32_t>(begin)==movie_scene::invalid_call
            ?method<Scene>(d,3)(d):S_OK;
        ownership=movie_scene::classify(static_cast<std::uint32_t>(begin),
                                       static_cast<std::uint32_t>(cooperative));
        if(ownership==movie_scene::Ownership::unavailable)
            throw Failure{"begin_scene",begin};
        active=ownership==movie_scene::Ownership::owned;
    }
    void close(){if(active){active=false;check(method<Scene>(d,35)(d),"end_scene");}}
    ~SceneScope(){if(active)method<Scene>(d,35)(d);}
};
// The launcher passes the selected aspect policy to this child only.
graphics::Aspect movie_aspect() noexcept {
    static const auto mode=[] {
        wchar_t value[8]{};
        const DWORD n=GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_MOVIE_ASPECT",value,8);
        return n==4&&std::wcscmp(value,L"auto")==0
            ?graphics::Aspect::automatic:graphics::Aspect::classic;
    }();
    return mode;
}
// Explicit HD test only. The launcher creates an empty private spool and
// supplies its path in the child environment. Never open the public journal
// or create a persistent side log inside the game.
void note(const char* operation,HRESULT hr,const Desc& src,const Desc& dst,int w,int h,int y) noexcept {
    // The launcher fixes this environment value for the entire child lifetime.
    static const bool tracing=GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_MOVIE_TRACE",nullptr,0)>1;
    if(!tracing)return;
    static bool first=true;static const char* previous=nullptr;
    static UINT lastw=0,lasth=0;static int lastmw=0,lastmh=0;static HRESULT lastHr=0;
    static unsigned lines=0;
    if(lines>=512)return;
    if(!first&&previous==operation&&lastw==dst.width&&lasth==dst.height&&lastmw==w&&lastmh==h&&lastHr==hr)return;
    try {
        const wchar_t* key=L"SPIDERMAN2K2FIX_MOVIE_TRACE";
        const DWORD length=GetEnvironmentVariableW(key,nullptr,0);
        if(!length||length>32768)return;
        std::wstring path(length,L'\0');
        const DWORD written=GetEnvironmentVariableW(key,path.data(),length);
        if(!written||written>=length)return;
        path.resize(written);
        std::ostringstream line;
        line<<"operation="<<operation<<" hr=0x"<<std::hex<<static_cast<unsigned long>(hr)<<std::dec
            <<" source="<<src.width<<"x"<<src.height<<" format="<<src.format
            <<" backbuffer="<<dst.width<<"x"<<dst.height<<" movie="<<w<<"x"<<h<<" source_y="<<y
            <<" movie_aspect="<<(movie_aspect()==graphics::Aspect::automatic?"auto":"4:3");
        if(dst.width&&dst.height&&w>0&&w<=640&&h>0&&h<=480) {
            const auto layout=movie_layout::fit(dst.width,dst.height,w,h,movie_aspect());
            line<<" destination="<<layout.content.x<<","<<layout.content.y<<","
                <<layout.content.w<<","<<layout.content.h;
        }
        line<<"\n";
        const auto bytes=line.str();
        HANDLE file=CreateFileW(path.c_str(),FILE_APPEND_DATA,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(file==INVALID_HANDLE_VALUE)return;
        BY_HANDLE_FILE_INFORMATION info{};
        DWORD count=0;
        const bool ok=GetFileInformationByHandle(file,&info)&&
            !(info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))&&
            WriteFile(file,bytes.data(),static_cast<DWORD>(bytes.size()),&count,nullptr)&&count==bytes.size();
        CloseHandle(file);
        if(!ok)return;
    }catch(...){return;}
    ++lines;first=false;previous=operation;lastw=dst.width;lasth=dst.height;lastmw=w;lastmh=h;lastHr=hr;
}
movie_scene::Ownership draw_scaled(void* d,void* src,void* dst,const Desc& s,const Desc& b,int w,int h,int y) {
    // Only the format already observed in Wine is enabled for this first
    // game test. Other formats retain the previously validated bounded copy.
    if(s.format!=22||b.format!=22||s.pool!=2||!graphics::render_extent(b.width,b.height)||
       w<=0||h<=0||w>640||h>480||y<0||unsigned(w)>s.width||
       unsigned(y)>s.height||unsigned(h)>s.height-unsigned(y))
        throw Failure{"unsupported_movie_format_or_dimensions",E_INVALIDARG};
    Com rt;
    check(method<Target>(d,32)(d,&rt.p),"get_render_target");
    if(rt.p!=dst)throw Failure{"unexpected_render_target",E_FAIL};
    constexpr unsigned tw=1024,th=512;
    Com staging,gpu,surface;
    check(method<CreateTexture>(d,20)(d,tw,th,1,0,22,2,&staging.p),"create_staging");
    check(method<CreateTexture>(d,20)(d,tw,th,1,0,22,0,&gpu.p),"create_gpu_texture");
    check(method<GetSurface>(staging.p,15)(staging.p,0,&surface.p),"get_staging_surface");
    {
        const RECT region{0,y,w,y+h};
        SurfaceLock from(src,&region,0x10),to(surface.p,nullptr,0);
        if(!from.data.bits||!to.data.bits||from.data.pitch<w*4||to.data.pitch<int(tw*4))
            throw Failure{"invalid_pitch",E_FAIL};
        auto* base=static_cast<unsigned char*>(to.data.bits);
        for(unsigned row=0;row<th;++row)std::memset(base+size_t(row)*to.data.pitch,0,tw*4);
        for(int row=0;row<h;++row) {
            auto* in=static_cast<const unsigned char*>(from.data.bits)+size_t(row)*from.data.pitch;
            auto* out=base+size_t(row+1)*to.data.pitch;
            std::memcpy(out+4,in,size_t(w)*4);
            std::memcpy(out,out+4,4);
            std::memcpy(out+size_t(w+1)*4,out+size_t(w)*4,4);
        }
        std::memcpy(base,base+to.data.pitch,size_t(w+2)*4);
        std::memcpy(base+size_t(h+1)*to.data.pitch,base+size_t(h)*to.data.pitch,size_t(w+2)*4);
        to.close();from.close();
    }
    check(method<Upload>(d,29)(d,staging.p,gpu.p),"upload_texture");
    const auto layout=movie_layout::fit(b.width,b.height,w,h,movie_aspect());
    const auto vertices=movie_quad::make(layout.content,w,h,tw,th);
    Block saved(d);
    SceneScope scene(d);
    const Viewport viewport{0,0,b.width,b.height,0,1};
    check(method<View>(d,40)(d,&viewport),"set_viewport");
    for(auto p:std::array<std::array<DWORD,2>,12>{{{7,0},{14,0},{15,0},{22,1},{27,0},{28,0},
         {52,0},{136,0},{137,0},{152,0},{168,15},{171,1}}})
        check(method<State>(d,50)(d,p[0],p[1]),"render_state");
    check(method<Shader>(d,76)(d,0x104),"set_fvf");
    check(method<Shader>(d,88)(d,0),"set_pixel_shader");
    check(method<Texture>(d,61)(d,0,gpu.p),"bind_movie_texture");
    for(auto p:std::array<std::array<DWORD,2>,11>{{{1,2},{2,2},{4,2},{5,2},{11,0},{13,3},
         {14,3},{16,2},{17,2},{18,0},{24,0}}})
        check(method<Stage>(d,63)(d,0,p[0],p[1]),"texture_state");
    check(method<Stage>(d,63)(d,1,1,1),"disable_stage_1");
    check(method<Clear>(d,36)(d,0,nullptr,1,0xff000000,1.f,0),"clear_video_canvas");
    check(method<Draw>(d,72)(d,5,2,vertices.data(),sizeof(movie_quad::Vertex)),"draw_movie");
    scene.close();saved.close();
    return scene.ownership;
}
}
extern "C" HRESULT __cdecl SpiderMan2k2FixDrawMovie(void* d,void* src,void* dst,int w,int h,int y) {
    if(!d||!src||!dst)return E_POINTER;
    Desc s{},b{};
    if(FAILED(method<DescFn>(src,8)(src,&s))||FAILED(method<DescFn>(dst,8)(dst,&b)))return E_FAIL;
    if(b.width!=640||b.height!=480) {
        try {
            const auto ownership=draw_scaled(d,src,dst,s,b,w,h,y);
            note(ownership==movie_scene::Ownership::owned?"scaled_owned_scene":"scaled_existing_scene",S_OK,s,b,w,h,y);
            sdl3_runtime::observe_movie_draw(d);return S_OK;
        }catch(const Failure& e){note(e.operation,e.result,s,b,w,h,y);}
        catch(...){note("scale_exception",E_FAIL,s,b,w,h,y);}
    }
    // Preserve the bounded-copy correction if the new path is unavailable.
    RECT r{0,0,static_cast<LONG>((std::min)(s.width,b.width)),static_cast<LONG>((std::min)(s.height,b.height))};
    const auto result=method<Copy>(d,28)(d,src,&r,1,dst,nullptr);
    // Do not alternate failure/success lines for every fallback frame.
    if(b.width==640&&b.height==480)note("bounded_original",result,s,b,w,h,y);
    if(SUCCEEDED(result))sdl3_runtime::observe_movie_draw(d);
    return result;
}
