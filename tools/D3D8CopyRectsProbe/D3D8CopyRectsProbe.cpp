// D3D8 CopyRects compatibility reproducer, derived from the tested
// standalone SpiderMan2k2Fix --probe-movie-copy. No game code or assets.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
namespace {
// Minimal x86 D3D8 public COM ABI. No legacy SDK or D3D9 headers required.
struct Present8 {
    UINT width,height,format,count,multisample,swap;
    HWND window;
    BOOL windowed,auto_depth;
    UINT depth_format;
    DWORD flags;
    UINT refresh,interval;
};
struct ClearRect {LONG left,top,right,bottom;};
static_assert(sizeof(void*)==4 && sizeof(Present8)==52 && sizeof(ClearRect)==16);
enum : unsigned {Sdk8=220, Hal=1, SoftwareVertex=0x20, ClearTarget=1};
template<class F> F method(void* obj,unsigned index) {
    return reinterpret_cast<F>((*static_cast<void***>(obj))[index]);
}
using Factory=void* (WINAPI*)(UINT);
using Release=ULONG (WINAPI*)(void*);
using CreateDevice=HRESULT (WINAPI*)(void*,UINT,UINT,HWND,DWORD,Present8*,void**);
using Clear=HRESULT (WINAPI*)(void*,DWORD,const ClearRect*,DWORD,DWORD,float,DWORD);
using Present=HRESULT (WINAPI*)(void*,const RECT*,const RECT*,HWND,const RGNDATA*);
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
bool messages() {
    MSG msg{};
    while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
        if(msg.message==WM_QUIT)return false;
        TranslateMessage(&msg);DispatchMessageW(&msg);
    }
    return true;
}
}
static int run_probe(const wchar_t* dll_path) {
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
    Module dll;
    if(dll_path) {
        const auto absolute=std::filesystem::absolute(dll_path);
        dll.value=LoadLibraryExW(absolute.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
    } else {
        dll.value=LoadLibraryExW(L"d3d8.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    }
    std::cout<<"d3d8_provider="<<(dll_path?"explicit_dll":"system")<<"\n";
    if(!dll.value) {
        std::cout<<"load_error="<<GetLastError()<<"\n";
        throw std::runtime_error("Direct3D8 unavailable");
    }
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

int wmain(int argc,wchar_t** argv) {
    if(argc==2 && std::wstring(argv[1])==L"--help") {
        std::cout<<"D3D8CopyRectsProbe.exe [--dll <path-to-x86-d3d8.dll>]\n";
        return 0;
    }
    if(argc!=1 && !(argc==3 && std::wstring(argv[1])==L"--dll")) {
        std::cerr<<"Invalid arguments; use --help\n";return 2;
    }
    std::cout<<"D3D8CopyRectsProbe schema=1\n"
             <<"environment="<<(GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"wine_get_version")?"Wine":"Windows native")<<"\n";
    try {
        const int result=run_probe(argc==3?argv[2]:nullptr);
        std::cout<<"exit_code="<<result<<"\n";return result;
    } catch(const std::exception& e) {
        std::cerr<<e.what()<<"\n";std::cout<<"exit_code=1\n";return 1;
    }
}
