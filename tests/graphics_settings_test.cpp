#include "graphics_settings.h"
#include "launch_profiles.h"
#include <iostream>
using namespace graphics;
namespace lp=launch_profiles;
// Pin the old 16 positional flags (build 229) independently of the
// factory. The former five always-coincident flags share one field now.
constexpr unsigned legacy_mask(lp::Options o) {
    const bool flags[]={o.hd,o.trace_audio,o.audio_fix,o.local_media,
        o.ui_test,o.fov_trial,o.original_ui,o.force_classic,
        o.integrated,o.integrated,o.integrated,o.integrated,o.integrated,
        o.font_reference,o.global_font_trial,o.standard};
    unsigned result=0;
    for(unsigned i=0;i<16;++i)if(flags[i])result|=1u<<i;
    return result;
}
static_assert(legacy_mask(lp::make(lp::Profile::standard,lp::Variant::normal))==0x8008u);
static_assert(legacy_mask(lp::make(lp::Profile::windowed,lp::Variant::normal))==0x8u);
static_assert(legacy_mask(lp::make(lp::Profile::forced_movie,lp::Variant::normal))==0x8u);
static_assert(legacy_mask(lp::make(lp::Profile::audio_diagnostic,lp::Variant::normal))==0xau);
static_assert(legacy_mask(lp::make(lp::Profile::audio_diagnostic,lp::Variant::hd))==0xbu);
static_assert(legacy_mask(lp::make(lp::Profile::audio_fix,lp::Variant::normal))==0xeu);
static_assert(legacy_mask(lp::make(lp::Profile::audio_fix,lp::Variant::hd))==0xfu);
static_assert(legacy_mask(lp::make(lp::Profile::fov_reference,lp::Variant::normal))==0x3fu);
static_assert(legacy_mask(lp::make(lp::Profile::fov_reference,lp::Variant::original_ui))==0x7fu);
static_assert(legacy_mask(lp::make(lp::Profile::ui_reference,lp::Variant::normal))==0x1fu);
static_assert(legacy_mask(lp::make(lp::Profile::ui_reference,lp::Variant::original_ui))==0x5fu);
static_assert(legacy_mask(lp::make(lp::Profile::combined_reference,lp::Variant::normal))==0x7f3fu);
static_assert(legacy_mask(lp::make(lp::Profile::gameplay_reference,lp::Variant::normal))==0x603fu);
static_assert(legacy_mask(lp::make(lp::Profile::font_ui_reference,lp::Variant::normal))==0x6019u);
static_assert(legacy_mask(lp::make(lp::Profile::font_native_reference,lp::Variant::normal))==0x6059u);
static_assert(legacy_mask(lp::make(lp::Profile::font_native_reference,lp::Variant::classic))==0x60d9u);
static_assert(legacy_mask(lp::make(lp::Profile::native_reference,lp::Variant::normal))==0x2059u);
static_assert(legacy_mask(lp::make(lp::Profile::native_reference,lp::Variant::classic))==0x20d9u);
static_assert(legacy_mask(lp::make(lp::Profile::classic_reference,lp::Variant::normal))==0x89u);
static_assert(legacy_mask(lp::make(lp::Profile::hd_reference,lp::Variant::normal))==0x9u);
static_assert(legacy_mask(lp::make(lp::Profile::original,lp::Variant::normal))==0x0u);
static_assert(legacy_mask(lp::resolve_standard(true))==0x7f3du);
// Classic keeps the entire feature group; only FOV and forced aspect differ.
static_assert(legacy_mask(lp::resolve_standard(false))==0x7f9du);
static_assert(lp::make(lp::Profile::windowed).mode==lp::Mode::windowed);
static_assert(lp::make(lp::Profile::forced_movie).policy==movie_fix::Policy::forced);
static_assert(lp::make(lp::Profile::original).policy==movie_fix::Policy::disabled);
static_assert(lp::make(lp::Profile::standard).policy==movie_fix::Policy::automatic);
static_assert(lp::resolve_standard(true).global_font_gameplay());
static_assert(lp::resolve_standard(false).global_font_gameplay());
static_assert(lp::resolve_standard(false).integrated&&!lp::resolve_standard(false).fov_trial);
static_assert(!lp::make(lp::Profile::classic_reference).integrated);
int main() {
    auto check=[](bool b){if(!b)throw std::runtime_error("Graphics geometry or timing assertion failed");};
    auto eq=[&](Rect r,int x,int y,int w,int h){check(r.x==x&&r.y==y&&r.w==w&&r.h==h);};
    eq(scene(1920,1080,Aspect::classic),240,0,1440,1080);
    eq(scene(1920,1080,Aspect::automatic),0,0,1920,1080);
    eq(scene(3440,1440,Aspect::classic),760,0,1920,1440);
    eq(scene(3440,1440,Aspect::automatic),0,0,3440,1440);
    eq(fit_4_3(2560,1080),560,0,1440,1080);
    eq(fit_4_3(3840,1600),854,0,2132,1599);
    eq(fit_4_3(5120,2160),1120,0,2880,2160);
    eq(fit_4_3(3840,1080),1200,0,1440,1080);
    eq(fit_4_3(5120,1440),1600,0,1920,1440);
    eq(scene(5120,1440,Aspect::automatic),0,0,5120,1440);
    eq(fit_4_3(7680,2160),2400,0,2880,2160);
    eq(scene(7680,2160,Aspect::automatic),0,0,7680,2160);
    eq(scene(1280,960,Aspect::classic),0,0,1280,960);
    eq(scene(1080,1920,Aspect::classic),0,555,1080,810);
    eq(scene(1366,768,Aspect::classic),171,0,1024,768);
    check(parse("auto","60").fps==60);
    check(parse("4:3","30").aspect==Aspect::classic);
    using Profile=LaunchProfile;
    check(standard_profile(Aspect::automatic,1920,1080)==Profile::combined_widescreen);
    check(standard_profile(Aspect::automatic,1920,1200)==Profile::combined_widescreen);
    check(standard_profile(Aspect::automatic,1280,720)==Profile::combined_widescreen);
    check(standard_profile(Aspect::automatic,1366,768)==Profile::combined_widescreen); // rounded 16:9
    check(standard_profile(Aspect::automatic,1365,768)==Profile::combined_widescreen);
    check(standard_profile(Aspect::automatic,1367,768)==Profile::combined_widescreen);
    check(!at_most_rounded_16_9(1367,768));
    check(standard_profile(Aspect::automatic,1281,720)==Profile::combined_widescreen);
    check(standard_profile(Aspect::automatic,1366,767)==Profile::combined_widescreen);
    check(standard_profile(Aspect::classic,1366,768)==Profile::classic_requested);
    check(standard_profile(Aspect::automatic,1280,960)==Profile::classic_native);
    check(standard_profile(Aspect::automatic,2560,1440)==Profile::combined_widescreen);
    check(standard_profile(Aspect::automatic,1920,1440)==Profile::classic_native);
    check(standard_profile(Aspect::automatic,3440,1440)==Profile::combined_widescreen);
    check(standard_profile(Aspect::automatic,3840,2160)==Profile::combined_widescreen);
    check(standard_profile(Aspect::automatic,2880,2160)==Profile::classic_native);
    check(standard_profile(Aspect::automatic,3841,2160)==Profile::combined_widescreen);
    check(standard_profile(Aspect::automatic,2560,1080)==Profile::combined_widescreen);
    check(standard_profile(Aspect::automatic,3840,1600)==Profile::combined_widescreen);
    check(standard_profile(Aspect::automatic,5120,2160)==Profile::combined_widescreen);
    check(standard_profile(Aspect::automatic,7681,2160)==Profile::classic_fallback);
    check(standard_profile(Aspect::automatic,3841,1600)==Profile::combined_widescreen);
    check(standard_profile(Aspect::automatic,3840,1080)==Profile::combined_widescreen);
    check(standard_profile(Aspect::automatic,5120,1440)==Profile::combined_widescreen);
    check(standard_profile(Aspect::automatic,5120,1439)==Profile::classic_fallback);
    check(standard_profile(Aspect::automatic,3841,1080)==Profile::classic_fallback);
    check(standard_profile(Aspect::automatic,7680,2160)==Profile::combined_widescreen);
    check(standard_profile(Aspect::automatic,7680,2159)==Profile::classic_fallback);
    check(standard_profile(Aspect::automatic,7680,2161)==Profile::classic_fallback);
    check(standard_profile(Aspect::automatic,7680,4320)==Profile::classic_fallback);
    check(standard_profile(Aspect::automatic,3840,2161)==Profile::classic_fallback);
    check(standard_profile(Aspect::automatic,5120,2880)==Profile::classic_fallback);
    check(standard_profile(Aspect::automatic,600,400)==Profile::classic_fallback);
    check(standard_profile(Aspect::classic,1920,1080)==Profile::classic_requested);
    check(standard_profile(Aspect::automatic,640,480)==Profile::classic_native);
    check(standard_profile(Aspect::automatic,1600,1200)==Profile::classic_native);
    const auto classic_size=[&](unsigned w,unsigned h,unsigned rw,unsigned rh) {
        const auto size=classic_render_size(w,h);
        check(size.width==rw&&size.height==rh);
    };
    classic_size(640,480,640,480);
    classic_size(1024,768,1024,768);
    classic_size(1366,768,1024,768);
    classic_size(1920,1080,1440,1080);
    classic_size(1920,1200,1600,1200);
    classic_size(3840,2160,2880,2160);
    classic_size(2560,1440,1920,1440);
    classic_size(5120,2880,2880,2160);
    classic_size(600,400,1024,768);
    check(frame_offset(60,60).count()==1000000000LL);
    check(frame_offset(3600,60).count()==60000000000LL);
    check(frame_offset(144,144).count()==1000000000LL);
    for(auto fps:{"","0","-1","241","1a"}) {
        bool rejected=false;try{parse("auto",fps);}catch(const std::runtime_error&){rejected=true;}
        check(rejected);
    }
    check(horizontal_projection_multiplier(1440,1080)==1.0);
    check(horizontal_projection_multiplier(1920,1080)==0.75);
    check(horizontal_projection_multiplier(5120,1440)==0.375);
    check(horizontal_projection_multiplier(7680,2160)==0.375);
    using namespace std::chrono;
    FrameCap cap(60);
    check(cap.ready(nanoseconds(0)));cap.start(nanoseconds(0));
    check(cap.next()==nanoseconds(16666667));
    check(!cap.ready(nanoseconds(16666666)));
    check(cap.ready(milliseconds(100)));cap.start(milliseconds(100));
    check(cap.next()==nanoseconds(116666667));
    check(!cap.ready(milliseconds(101))); // no catch-up burst after a stall
    FrameCap slow(1);slow.start(nanoseconds(0));
    check(slow.next()==seconds(1));
    std::cout<<"Graphics settings, exact aspect fitting, projection and pacing math passed\n";
}
