#include "native_fps_patch.h"
#include "loading_screen_patch.h"
#include <fstream>
#include <iterator>
#include <cmath>

using namespace native_fps_patch;
using frame_pacing::Tick;
static int clock_test() {
    frame_pacing::State state;
    constexpr Tick hz=1000000;
    {
        constexpr unsigned fps=graphics::limited_fps;
        Tick now=100000,begin=now;
        state.begin(fps,hz,begin);
        now+=3000;
        unsigned sleep_calls=0,pauses=0;
        auto clock=[&](Tick& out){out=now;return true;};
        auto sleep=[&](unsigned ms){++sleep_calls;now+=Tick(ms)*1000;};
        auto pause=[&]{++pauses;now+=17;};
        const auto elapsed=state.sample(fps,0.003f,true,clock,sleep,pause);
        if(!state.valid||!state.slept||!sleep_calls||!pauses||
           elapsed<1.0f/static_cast<float>(fps)||elapsed>1.0f/static_cast<float>(fps)+0.00005f)return 1;
        now+=23;
        if(state.sample(fps,0.003f,false,clock,sleep,pause)<=elapsed)return 2;
        state.begin(fps,hz,now);
        now+=70000;
        const auto old_calls=sleep_calls,old_pauses=pauses;
        if(std::fabs(state.sample(fps,0.07f,true,clock,sleep,pause)-0.07f)>0.00001f||
           sleep_calls!=old_calls||pauses!=old_pauses||state.slept)return 3;
        // A slow frame does not create a catch-up burst on the next one.
        state.begin(fps,hz,now);
        now+=3000;
        if(state.sample(fps,0.003f,true,clock,sleep,pause)<1.0f/static_cast<float>(fps))return 4;
        // Backwards or inaccessible QPC uses the original timer instead.
        state.begin(fps,hz,now);
        --now;
        if(state.sample(fps,0.017f,true,clock,sleep,pause)!=0.017f||state.valid)return 5;
        state.begin(fps,hz,now);
        if(state.sample(fps,0.017f,true,[](Tick&){return false;},sleep,pause)!=0.017f||state.valid)return 6;
        state.begin(fps,0,now);
        if(state.sample(fps,0.017f,true,clock,sleep,pause)!=0.017f)return 7;
    }
    return 0;
}
static int present_clock_test() {
    frame_pacing::NativePresentState pacing;
    constexpr Tick hz=1000000,interval=16667;
    Tick now=100000;
    int device=0,other=0;
    unsigned reads=0,waits=0;
    auto clock=[&](Tick& out){++reads;out=now;return true;};
    auto sleep=[&](unsigned ms){++waits;now+=Tick(ms)*1000;};
    auto pause=[&]{++waits;now+=17;};
    auto present=[&](unsigned rate,bool native_frame,const void* d){
        return pacing.before_present(rate,native_frame,d,hz,clock,sleep,pause);
    };
    // Native mode (uncapped) and Bink never query or wait on QPC.
    if(present(0,true,&device)||present(60,false,&device)||reads||waits)return 30;
    if(present(60,true,&device)||waits)return 31;
    // A duplicate swap without new loading geometry is also native.
    const auto first=now;
    now+=8300;
    if(!present(60,true,&device)||now-first<interval||now-first>interval+17||!waits)return 32;
    const auto old_waits=waits;
    now+=40000;
    if(!present(60,true,&device)||waits!=old_waits)return 33;
    // No catch-up after slow frames. A new device or movie resets.
    const auto slow=now;
    now+=8300;
    if(!present(60,true,&device)||now-slow<interval)return 34;
    const auto old=waits;
    if(present(60,true,&other)||waits!=old||present(60,false,&other)||present(60,true,&other)||waits!=old)return 35;
    if(present(0,true,&other)||present(60,true,&other)||waits!=old)return 36;
    // Combining the outer limiter with Present does not add a full second
    // wait: if Present takes time, the loop uses measured elapsed time.
    frame_pacing::State outer;
    outer.begin(60,hz,now);
    now+=8300;
    if(!present(60,true,&other))return 37;
    const auto after_present=waits;
    if(outer.sample(60,0.0083f,true,clock,sleep,pause)<1.0f/60||waits!=after_present)return 38;
    return 0;
}
static std::vector<unsigned char> synthetic() {
    using namespace movie_scale_patch;
    std::vector<unsigned char> b(movie_fix::image_size,0xcc);
    std::fill_n(b.begin()+extra,0x3c0,0);
    put32(b,0x1a8,extra_rva);put32(b,0x1ac,280);
    put32(b,0x2a0,0x2400);put32(b,0x2a4,0x14a9000);
    put32(b,0x2a8,0x3000);put32(b,0x2ac,old_import);
    put32(b,extra+240,extra_rva+0x300);put32(b,extra+252,extra_rva+0x1d8);
    put32(b,extra+256,extra_rva+0x120);put32(b,0x204,extra_rva+0x140-0x14a9734);
    for(unsigned i=0;i<names.size();++i) {
        put32(b,extra+0x120+4*i,extra_rva+names[i]);
        put32(b,extra+0x300+4*i,extra_rva+names[i]);
    }
    std::memcpy(b.data()+extra+0x142,movie_name,sizeof(movie_name));
    b[extra+0x2c0]=0x5a; // independent audio flag
    std::copy(loop.begin(),loop.end(),b.begin()+loop_at);
    std::copy(native_fps_patch::original.begin(),native_fps_patch::original.end(),b.begin()+threshold_at);
    return b;
}
int main(int argc,char** argv) {
    using namespace movie_scale_patch;
    static_assert(!supported(0)&&!supported(30)&&supported(60)&&!supported(120));
    if(const int failure=clock_test())return failure;
    if(const int failure=present_clock_test())return failure;
    auto baseline=synthetic();
    if(argc==2) {
        std::ifstream in(argv[1],std::ios::binary);
        baseline.assign(std::istreambuf_iterator<char>(in),{});
        if(baseline.size()!=movie_fix::image_size)return 8;
        movie_fix::apply(baseline);
        // Recreate the verified import chain. The audio patch only requires
        // this mapped extent; its actual executable code is independent.
        put32(baseline,0x2a0,0x2400);
        movie_scale_patch::apply(baseline,true);
        ui_quad_patch::apply(baseline);
        script_observer_patch::apply(baseline);
        pause_typography_patch::apply(baseline);
        loading_screen_patch::apply(baseline);
    }
    if(!matches(baseline))return 9;
    // The disabled path must be a strict no-op, even on a native image
    // without the integrated import layout.
    {
        auto image=baseline;
        if(native_fps_patch::apply(image,0)||image!=baseline)return 23;
        std::vector<unsigned char> unpatched{1,2,3};
        if(native_fps_patch::apply(unpatched,0)||unpatched!=std::vector<unsigned char>{1,2,3})return 24;
    }
    {
        constexpr unsigned fps=graphics::limited_fps;
        auto image=baseline;
        if(!native_fps_patch::apply(image,fps))return 25;
        const auto target=[&](size_t call){
            return std::int64_t(call)+5+static_cast<std::int32_t>(get32(image,call+1));
        };
        if(target(start_call)!=start_cave||target(wait_call)!=wait_cave||target(final_call)!=final_cave||
           target(start_cave+26)!=native_start||target(wait_cave)!=native_elapsed||target(final_cave)!=native_elapsed)return 10;
        if(get32(image,start_cave+4)!=fps*4||get32(image,wait_cave+12)!=fps*4+1||
           get32(image,final_cave+12)!=fps*4+2)return 11;
        if(start_cave+13+get32(image,start_cave+16)!=extra_rva+iat_slot||
           wait_cave+21+get32(image,wait_cave+24)!=extra_rva+iat_slot||
           final_cave+21+get32(image,final_cave+24)!=extra_rva+iat_slot)return 12;
        if(get32(image,extra+240)!=extra_rva+lookup||get32(image,extra+0x120)!=extra_rva+moved_movie||
           get32(image,extra+iat_slot)!=extra_rva+pace||get32(image,extra+0x140)!=0||
           get32(image,extra+lookup+32)!=0||get32(image,0x204)!=extra_rva+0x144-0x14a9734||
           std::strcmp(reinterpret_cast<const char*>(image.data()+extra+moved_movie+2),movie_name)!=0||
           std::strcmp(reinterpret_cast<const char*>(image.data()+extra+pace+2),pace_name)!=0)return 13;
        for(unsigned i=0;i<8;++i)
            if(get32(image,extra+lookup+i*4)!=get32(image,extra+0x120+i*4)||
               (i>0&&i<7&&get32(image,extra+0x120+i*4)!=get32(baseline,extra+0x120+i*4)))return 14;
        const std::uint32_t expected=0x3c888889u;
        if(get32(image,threshold_at)!=expected||image[extra+0x2c0]!=baseline[extra+0x2c0])return 15;
        // Keep all non-call instructions in the outer loop, including the
        // fallback branch, its relocation, the native update and delta store.
        for(size_t i=loop_at;i<loop_at+loop.size();++i)
            if(image[i]!=baseline[i]&&!(i>=start_call&&i<start_call+5)&&
               !(i>=wait_call&&i<wait_call+5)&&!(i>=final_call&&i<final_call+5))return 16;
        // All changes must be in the declared regions.
        for(size_t i=0;i<image.size();++i)if(image[i]!=baseline[i]) {
            const auto in=[=](size_t at,size_t size){return i>=at&&i<at+size;};
            if(!in(start_call,5)&&!in(wait_call,5)&&!in(final_call,5)&&
               !in(start_cave,start_bridge.size())&&!in(wait_cave,sample_bridge.size())&&
               !in(final_cave,sample_bridge.size())&&!in(threshold_at,4)&&!in(extra+240,4)&&
               !in(extra+0x120,4)&&!in(extra+iat_slot,8)&&!in(extra+lookup,36)&&
               !in(extra+moved_movie,0x40)&&!in(0x204,4))return 17;
        }
        try{native_fps_patch::apply(image,fps);return 18;}catch(const std::runtime_error&){}
    }
    for(unsigned fps:{30u,120u,240u}) {
        auto image=baseline;
        try{native_fps_patch::apply(image,fps);return 19;}catch(const std::runtime_error&){}
        if(image!=baseline)return 20;
    }
    for(size_t offset:{loop_at,loop_at+25,threshold_at,start_cave,wait_cave,final_cave,
                       extra+lookup,extra+moved_movie,extra+pace,extra+0x120,extra+0x300,
                       extra+0x140,size_t(0x204)}) {
        auto image=baseline;
        image[offset]^=1;
        auto expected=image;
        try{native_fps_patch::apply(image,60);return 21;}catch(const std::runtime_error&){}
        if(image!=expected)return 22;
    }
    return 0;
}
