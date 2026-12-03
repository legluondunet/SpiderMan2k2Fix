// Explicit, opt-in A/B experiment at one known engine draw call.
// No global D3D hook; no caller geometry changes when disabled.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "ui_quad.h"
#include <cstring>
#include <sstream>
#include <string>

namespace {
template<class F> F method(void* p,unsigned i) {
    return reinterpret_cast<F>((*static_cast<void***>(p))[i]);
}
using Draw=HRESULT (WINAPI*)(void*,UINT,UINT,const void*,UINT);
using GetShader=HRESULT (WINAPI*)(void*,DWORD*);
struct Viewport {DWORD x,y,width,height;float minz,maxz;};
using GetView=HRESULT (WINAPI*)(void*,Viewport*);
static_assert(sizeof(Viewport)==24);
void log_line(const std::string& line) noexcept {
    static unsigned lines=0;
    if(lines>=128)return;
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
}
extern "C" HRESULT __cdecl SpiderMan2k2FixDrawUiQuad(void* d,UINT primitive,UINT count,
                                                    const void* vertices,UINT stride) {
    if(!d)return E_POINTER;
    const auto draw=method<Draw>(d,72);
    if(primitive!=5||count!=2||stride!=sizeof(ui_quad::Vertex)||!vertices)
        return draw(d,primitive,count,vertices,stride);
    const void* chosen=vertices;
    ui_quad::Quad corrected{};
    try {
        static bool enabled=true,first=true;
        static ui_quad::ToggleKey key;
        static ULONGLONG next_sample=0;
        static unsigned samples=0;
        DWORD pid=0;GetWindowThreadProcessId(GetForegroundWindow(),&pid);
        const bool focused=pid==GetCurrentProcessId();
        const bool down=(GetAsyncKeyState(VK_F8)&0x8000)!=0;
        const auto now=GetTickCount64();
        const bool toggle=key.sample(focused,down,now);
        if(toggle) {
            enabled=!enabled;
            log_line(std::string("ui_quad_test=toggle enabled=")+(enabled?"1":"0")+" tick_ms="+std::to_string(now)+"\n");
        }
        DWORD fvf=0;
        Viewport v{};
        if(SUCCEEDED(method<GetShader>(d,77)(d,&fvf))&&fvf==0x144&&
           SUCCEEDED(method<GetView>(d,41)(d,&v))&&v.x==0&&v.y==0&&
           v.width<=2048&&v.height<=2048) {
            ui_quad::Quad in{};
            std::memcpy(in.data(),vertices,sizeof(in));
            ui_quad::Bounds bounds{};
            const bool valid=ui_quad::bounds(in,bounds);
            const bool mapped=enabled&&ui_quad::map(in,corrected,int(v.width),int(v.height));
            if(mapped)chosen=corrected.data();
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
    }catch(...) {chosen=vertices;}
    return draw(d,primitive,count,chosen,stride);
}
