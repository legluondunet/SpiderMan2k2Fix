#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include "audio_focus_probe.h"

namespace {
template<class T> struct Com {
    T* p=nullptr;
    ~Com(){if(p)p->Release();}
};
struct Module {HMODULE p=nullptr;~Module(){if(p)FreeLibrary(p);}};
struct Window {HWND p=nullptr;~Window(){if(p)DestroyWindow(p);}};
bool quit=false,advance=false;
LRESULT CALLBACK procedure(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_CLOSE||(msg==WM_KEYDOWN&&wp==VK_ESCAPE)){quit=true;return 0;}
    if(msg==WM_KEYDOWN&&wp==VK_F2){advance=true;return 0;}
    return DefWindowProcW(w,msg,wp,lp);
}
void check(HRESULT hr,const char* op) {
    if(FAILED(hr)){
        std::cout<<op<<"_hr=0x"<<std::hex<<static_cast<unsigned long>(hr)<<std::dec<<"\n";
        throw std::runtime_error(std::string("DirectSound probe: ")+op);
    }
}
void pump() {
    MSG msg{};
    while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
        if(msg.message==WM_QUIT){quit=true;return;}
        TranslateMessage(&msg);DispatchMessageW(&msg);
    }
}
}
int run_audio_focus_probe() {
    quit=false;advance=false;
    Module dll;dll.p=LoadLibraryExW(L"dsound.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!dll.p)throw std::runtime_error("System DirectSound unavailable");
    using Create=HRESULT (WINAPI*)(LPCGUID,LPDIRECTSOUND*,LPUNKNOWN);
    auto factory=reinterpret_cast<Create>(GetProcAddress(dll.p,"DirectSoundCreate"));
    if(!factory)throw std::runtime_error("DirectSoundCreate unavailable");
    WNDCLASSW cls{};cls.hInstance=GetModuleHandleW(nullptr);cls.lpfnWndProc=procedure;
    cls.lpszClassName=L"SpiderMan2k2FixAudioFocusProbe";
    cls.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);
    if(!RegisterClassW(&cls))throw std::runtime_error("Cannot register audio probe");
    Window w;w.p=CreateWindowExW(0,cls.lpszClassName,L"DirectSound focus test",
        WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,740,240,nullptr,nullptr,cls.hInstance,nullptr);
    if(!w.p)throw std::runtime_error("Cannot create audio probe window");
    HWND instructions=CreateWindowExW(0,L"STATIC",
        L"Low-volume test tone. Alt+Tab away, wait 3 seconds, then return.\r\n"
        L"Press F2 for the next phase; Esc closes the probe.",
        WS_CHILD|WS_VISIBLE|SS_LEFT,20,20,680,90,w.p,nullptr,cls.hInstance,nullptr);
    if(!instructions)throw std::runtime_error("Cannot create probe instructions");
    ShowWindow(w.p,SW_SHOW);UpdateWindow(w.p);
    Com<IDirectSound> sound;
    check(factory(nullptr,&sound.p,nullptr),"create");
    check(sound.p->SetCooperativeLevel(w.p,DSSCL_EXCLUSIVE),"cooperative_exclusive");
    // Match the reference engine's primary buffer flags. Synthetic secondary
    // PCM buffers test focus policy, not the original Bink streaming logic.
    Com<IDirectSoundBuffer> primary;
    DSBUFFERDESC desc{};desc.dwSize=sizeof(desc);desc.dwFlags=DSBCAPS_PRIMARYBUFFER|DSBCAPS_CTRLVOLUME;
    check(sound.p->CreateSoundBuffer(&desc,&primary.p,nullptr),"primary_buffer");
    WAVEFORMATEX fmt{};fmt.wFormatTag=WAVE_FORMAT_PCM;fmt.nChannels=1;
    fmt.nSamplesPerSec=44100;fmt.wBitsPerSample=16;fmt.nBlockAlign=2;
    fmt.nAvgBytesPerSec=fmt.nSamplesPerSec*fmt.nBlockAlign;
    constexpr unsigned samples=88200;
    std::vector<std::int16_t> pcm(samples);
    for(unsigned i=0;i<samples;++i)
        pcm[i]=static_cast<std::int16_t>(1800.0*std::sin(6.283185307179586*440.0*i/44100.0));
    std::cout<<"audio_focus_probe=synthetic_pcm\ngame_process_started=0\ncooperative_level=exclusive\n";
    for(bool global:{false,true}) {
        if(quit)break;
        advance=false;
        SetWindowTextW(w.p,global?L"Phase 2/2 - GLOBALFOCUS - Alt+Tab, then return":L"Phase 1/2 - normal focus - Alt+Tab, then return");
        Com<IDirectSoundBuffer> buffer;
        DSBUFFERDESC bd{};bd.dwSize=sizeof(bd);bd.dwFlags=DSBCAPS_GETCURRENTPOSITION2|
            DSBCAPS_CTRLVOLUME|(global?DSBCAPS_GLOBALFOCUS:0);
        bd.dwBufferBytes=static_cast<DWORD>(pcm.size()*sizeof(pcm[0]));bd.lpwfxFormat=&fmt;
        check(sound.p->CreateSoundBuffer(&bd,&buffer.p,nullptr),"secondary_buffer");
        void *a=nullptr,*b=nullptr;DWORD na=0,nb=0;
        check(buffer.p->Lock(0,bd.dwBufferBytes,&a,&na,&b,&nb,0),"lock");
        if(na+nb!=bd.dwBufferBytes||(!a&&na)||(!b&&nb)){
            buffer.p->Unlock(a,na,b,nb);throw std::runtime_error("Unexpected audio lock extent");
        }
        const auto* bytes=reinterpret_cast<const unsigned char*>(pcm.data());
        if(na)std::memcpy(a,bytes,na);
        if(nb)std::memcpy(b,bytes+na,nb);
        check(buffer.p->Unlock(a,na,b,nb),"unlock");
        check(buffer.p->Play(0,0,DSBPLAY_LOOPING),"play");
        std::cout<<"phase="<<(global?"global_focus":"normal_focus")<<"\n";
        auto start=GetTickCount64();auto last= start;
        bool focused=GetForegroundWindow()==w.p,away=false,returned=false;
        unsigned losses=0,returns=0,stopped_after_return=0,query_errors=0;
        DWORD previous=0;bool have_previous=false;
        while(!quit&&!advance&&GetTickCount64()-start<45000){
            pump();
            const auto now=GetTickCount64();
            const bool focus=GetForegroundWindow()==w.p;
            const bool transition=focus!=focused;
            if(transition){
                if(focus){++returns;if(away)returned=true;}else{++losses;away=true;}
                focused=focus;
            }
            DWORD status=0,play=0,write=0;
            const auto hs=buffer.p->GetStatus(&status);
            const auto hp=buffer.p->GetCurrentPosition(&play,&write);
            if(FAILED(hs)||FAILED(hp))++query_errors;
            if(returned&&focus&&SUCCEEDED(hs)&&!(status&DSBSTATUS_PLAYING))++stopped_after_return;
            if(transition||now-last>=1000||now==start){
                std::cout<<"sample_ms="<<now-start<<" focused="<<focus
                         <<" status_hr=0x"<<std::hex<<static_cast<unsigned long>(hs)
                         <<" cursor_hr=0x"<<static_cast<unsigned long>(hp)
                         <<" status=0x"<<status<<std::dec
                         <<" playing="<<bool(status&DSBSTATUS_PLAYING)
                         <<" lost="<<bool(status&DSBSTATUS_BUFFERLOST)
                         <<" play_cursor="<<play<<" write_cursor="<<write
                         <<" cursor_changed="<<(have_previous&&SUCCEEDED(hp)&&play!=previous)<<"\n";
                last=now;
            }
            if(SUCCEEDED(hp)){previous=play;have_previous=true;}
            MsgWaitForMultipleObjectsEx(0,nullptr,100,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
        }
        const auto stop=buffer.p->Stop();
        std::cout<<"phase_focus_losses="<<losses<<" phase_focus_returns="<<returns
                 <<" phase_return_observed="<<returned
                 <<" phase_stopped_samples_after_return="<<stopped_after_return
                 <<" phase_query_errors="<<query_errors
                 <<" phase_stop_hr=0x"<<std::hex<<static_cast<unsigned long>(stop)<<std::dec<<"\n";
    }
    std::cout<<"audio_focus_probe_result="<<(quit?"cancelled":"completed")<<"\n";
    return quit?1:0;
}
