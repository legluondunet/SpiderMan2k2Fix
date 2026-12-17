#include <cmath>
#include "movie_fix.h"
#include "hd_test.h"
#include "movie_scale_patch.h"
#include "ui_quad_patch.h"
#include "script_observer_patch.h"
#include "pause_typography_patch.h"
#include "loading_screen_patch.h"
#include "mouse_input_patch.h"
#include "native_gamepad_mapping_patch.h"
#include "script_observation.h"
#include "fov_test.h"
#include "screenshot_patch.h"
#include "native_font_patch.h"
int main() {
    using namespace movie_fix;
    static_assert(enabled(Policy::automatic,true));
    static_assert(!enabled(Policy::automatic,false));
    static_assert(!enabled(Policy::disabled,true) && !enabled(Policy::disabled,false));
    static_assert(enabled(Policy::forced,true) && enabled(Policy::forced,false));
    static_assert(enabled(Policy::automatic,false,true));
    static_assert(enabled(Policy::automatic,true,true));
    static_assert(!enabled(Policy::disabled,false,true));
    static_assert(!enabled(Policy::disabled,true,true));
    std::vector<unsigned char> data(image_size,0x55);
    std::copy(original.begin(),original.end(),data.begin()+offset);
    auto before=data;
    apply(data);
    if(!std::equal(replacement.begin(),replacement.end(),data.begin()+offset))return 1;
    if(!std::equal(data.begin(),data.begin()+offset,before.begin()))return 2;
    if(!std::equal(data.begin()+offset+48,data.end(),before.begin()+offset+48))return 3;
    if(!std::equal(data.begin()+offset,data.begin()+offset+9,before.begin()+offset))return 4;
    try{apply(data);return 5;}catch(const std::runtime_error&){}
    before[offset]^=1;
    try{apply(before);return 6;}catch(const std::runtime_error&){}
    before.resize(10);
    try{apply(before);return 7;}catch(const std::runtime_error&){}
    std::vector<unsigned char> hd(image_size,0x55);
    std::copy(hd_test::width_old.begin(),hd_test::width_old.end(),hd.begin()+hd_test::width_at);
    std::copy(hd_test::height_old.begin(),hd_test::height_old.end(),hd.begin()+hd_test::height_at);
    auto baseline=hd;
    try{hd_test::apply(hd,{5121,2160});return 8;}catch(const std::runtime_error&){}
    if(hd!=baseline)return 9;
    for(const auto dims:{hd_test::Size{2560,1440},hd_test::Size{3840,2160},hd_test::Size{3440,1440},hd_test::Size{5120,2160}}) {
        auto large=hd,expected=hd;
        hd_test::apply(large,dims);
        for(unsigned i=0;i<4;++i) {
            expected[hd_test::width_at+1+i]=static_cast<unsigned char>(dims.width>>(8*i));
            expected[hd_test::height_at+1+i]=static_cast<unsigned char>(dims.height>>(8*i));
        }
        if(large!=expected)return 241;
    }
    hd_test::apply(hd,{1920,1080});
    const std::array<unsigned char,4> w{0x80,0x07,0,0},h{0x38,0x04,0,0};
    std::copy(w.begin(),w.end(),baseline.begin()+hd_test::width_at+1);
    std::copy(h.begin(),h.end(),baseline.begin()+hd_test::height_at+1);
    if(hd!=baseline)return 10;
    try{hd_test::apply(hd,{1280,720});return 11;}catch(const std::runtime_error&){}
    using namespace movie_scale_patch;
    std::vector<unsigned char> pe(image_size,0);
    put32(pe,0x3c,0x128);put32(pe,0x1a8,0x14a9000);put32(pe,0x1ac,0x104);
    put32(pe,0x200,0x14a9734);put32(pe,0x204,0x630);put32(pe,0x2a0,0x2030);
    put32(pe,0x2a4,0x14a9000);put32(pe,0x2a8,0x3000);put32(pe,0x2ac,old_import);
    std::fill_n(pe.begin()+old_import,240,0x33);
    std::copy(movie_fix::replacement.begin(),movie_fix::replacement.end(),pe.begin()+movie_fix::offset);
    auto malformed=pe;malformed[extra]=1;
    auto unchanged=malformed;
    try{movie_scale_patch::apply(malformed);return 12;}catch(const std::runtime_error&){}
    if(malformed!=unchanged)return 13;
    auto combined=pe;
    put32(combined,0x2a0,0x2400);
    combined[0x509300]=0x5a; // sentinel in independent audio flag storage
    auto combined_before=combined;
    try{movie_scale_patch::apply(combined);return 18;}catch(const std::runtime_error&){}
    if(combined!=combined_before)return 19;
    movie_scale_patch::apply(combined,true);
    if(get32(combined,0x2a0)!=0x2400||combined[0x509300]!=0x5a||
       get32(combined,0x1a8)!=extra_rva||get32(combined,extra+256)!=extra_rva+0x120)return 20;
    auto wrong_audio=pe;
    try{movie_scale_patch::apply(wrong_audio,true);return 21;}catch(const std::runtime_error&){}
    if(wrong_audio!=pe)return 22;
    movie_scale_patch::apply(pe);
    if(get32(pe,0x1a8)!=extra_rva||get32(pe,extra+256)!=extra_rva+0x120||
       get32(pe,extra+0x120)!=extra_rva+0x140)return 14;
    if(!std::equal(pe.begin()+old_import,pe.begin()+old_import+240,pe.begin()+extra))return 15;
    if(!std::equal(stub.begin(),stub.end(),pe.begin()+movie_fix::offset))return 16;
    try{movie_scale_patch::apply(pe);return 17;}catch(const std::runtime_error&){}
    // Compact movie decode is only legal with the scaled draw import.
    // Verify exact binary changes and both branch targets.
    auto compact=pe;
    std::copy(compact_original.begin(),compact_original.end(),compact.begin()+compact_at);
    std::fill_n(compact.begin()+compact_cave,compact_thunk.size(),0xcc);
    for(const auto offset:{compact_at,compact_cave,movie_fix::offset,std::size_t(0x1a8)}) {
        auto wrong=compact;wrong[offset]^=1;const auto saved=wrong;
        try{compact_source(wrong);return 234;}catch(const std::runtime_error&){}
        if(wrong!=saved)return 235;
    }
    auto compact_expected=compact;
    std::copy(compact_branch.begin(),compact_branch.end(),compact_expected.begin()+compact_at);
    std::copy(compact_thunk.begin(),compact_thunk.end(),compact_expected.begin()+compact_cave);
    compact_source(compact);
    if(compact!=compact_expected)return 236;
    if(std::int64_t(compact_at)+5+static_cast<std::int32_t>(get32(compact,compact_at+1))!=std::int64_t(compact_cave)||
       std::int64_t(compact_cave)+std::int64_t(compact_thunk.size())+static_cast<std::int32_t>(get32(compact,compact_cave+24))!=std::int64_t(compact_at)+std::int64_t(compact_original.size()))return 237;
    if(get32(compact,compact_cave+3)!=640||get32(compact,compact_cave+10)!=480)return 238;
    try{compact_source(compact);return 239;}catch(const std::runtime_error&){}
    if(compact!=compact_expected)return 240;
    std::copy(ui_quad_patch::original.begin(),ui_quad_patch::original.end(),pe.begin()+ui_quad_patch::call_at);
    std::fill_n(pe.begin()+ui_quad_patch::cave,ui_quad_patch::thunk.size(),0xcc);
    std::copy(ui_quad_patch::widget_original.begin(),ui_quad_patch::widget_original.end(),pe.begin()+ui_quad_patch::widget_call);
    std::fill_n(pe.begin()+ui_quad_patch::widget_cave,ui_quad_patch::widget_thunk.size(),0xcc);
    std::copy(ui_quad_patch::other_original.begin(),ui_quad_patch::other_original.end(),pe.begin()+ui_quad_patch::other_call);
    std::copy(ui_quad_patch::buffered_original.begin(),ui_quad_patch::buffered_original.end(),
              pe.begin()+ui_quad_patch::buffered_call);
    std::fill_n(pe.begin()+ui_quad_patch::buffered_cave,ui_quad_patch::buffered_thunk.size(),0xcc);
    for(const auto at:{ui_quad_patch::buffered_call,ui_quad_patch::buffered_cave}) {
        auto wrong=pe;wrong[at]^=1;const auto before=wrong;
        try{ui_quad_patch::apply(wrong);return 111;}catch(const std::runtime_error&){}
        if(wrong!=before)return 112;
    }
    auto invalid=pe;invalid[ui_quad_patch::call_at]^=1;
    auto saved=invalid;
    try{ui_quad_patch::apply(invalid);return 23;}catch(const std::runtime_error&){}
    if(invalid!=saved)return 24;
    // The audio+movie image already uses a larger writable .idata span.
    // UI imports must coexist without touching the independent audio flag.
    auto audio_ui=pe;
    put32(audio_ui,0x2a0,0x2400);
    audio_ui[0x509300]=0x5a;
    ui_quad_patch::apply(audio_ui);
    if(get32(audio_ui,0x2a0)!=0x2400||audio_ui[0x509300]!=0x5a||
       get32(audio_ui,extra+0x128)!=extra_rva+0x1a0)return 33;
    auto bad_other=pe;bad_other[ui_quad_patch::other_call]^=1;
    auto bad_saved=bad_other;
    try{ui_quad_patch::apply(bad_other);return 26;}catch(const std::runtime_error&){}
    if(bad_other!=bad_saved)return 27;
    ui_quad_patch::apply(pe);
    if(!std::equal(ui_quad_patch::buffered_branch.begin(),ui_quad_patch::buffered_branch.end(),
                   pe.begin()+ui_quad_patch::buffered_call)||
       !std::equal(ui_quad_patch::buffered_thunk.begin(),ui_quad_patch::buffered_thunk.end(),
                   pe.begin()+ui_quad_patch::buffered_cave))return 113;
    if(!std::equal(ui_quad_patch::other_branch.begin(),ui_quad_patch::other_branch.end(),
                   pe.begin()+ui_quad_patch::other_call))return 28;
    if(get32(pe,extra+0x120)!=extra_rva+0x140||get32(pe,extra+0x124)!=extra_rva+0x180||
       get32(pe,extra+0x128)!=extra_rva+0x1a0||get32(pe,extra+0x12c)!=0||
       get32(pe,extra+0x178)!=extra_rva+0x1a0||get32(pe,extra+240)!=extra_rva+0x170||
       !std::equal(ui_quad_patch::widget_thunk.begin(),ui_quad_patch::widget_thunk.end(),pe.begin()+ui_quad_patch::widget_cave)||
       !std::equal(ui_quad_patch::thunk.begin(),ui_quad_patch::thunk.end(),pe.begin()+ui_quad_patch::cave))return 25;
    using graphics::Aspect;
    static_assert(fov_test::eligible(1920,1200,Aspect::automatic));
    static_assert(fov_test::eligible(1920,1080,Aspect::automatic));
    static_assert(fov_test::eligible(1366,768,Aspect::automatic));
    static_assert(fov_test::eligible(2560,1440,Aspect::automatic));
    static_assert(fov_test::eligible(3840,2160,Aspect::automatic));
    static_assert(fov_test::eligible(3440,1440,Aspect::automatic));
    static_assert(fov_test::eligible(2560,1080,Aspect::automatic));
    static_assert(fov_test::eligible(3840,1600,Aspect::automatic));
    static_assert(fov_test::eligible(5120,2160,Aspect::automatic));
    static_assert(!fov_test::eligible(5120,1440,Aspect::automatic));
    static_assert(!fov_test::eligible(3841,1600,Aspect::automatic));
    static_assert(fov_test::eligible(1367,768,Aspect::automatic));
    static_assert(!fov_test::eligible(1366,768,Aspect::classic));
    static_assert(!fov_test::eligible(1600,1200,Aspect::automatic));
    static_assert(!fov_test::eligible(1920,1200,Aspect::classic));
    static_assert(!fov_test::eligible(2048,768,Aspect::automatic));
    auto fov=pe;
    std::copy(fov_test::original.begin(),fov_test::original.end(),fov.begin()+fov_test::at);
    std::fill_n(fov.begin()+fov_test::constant_at,4,0xcc);
    auto bad_fov=fov;bad_fov[fov_test::constant_at]=0;
    auto bad_fov_saved=bad_fov;
    try{fov_test::apply(bad_fov);return 29;}catch(const std::runtime_error&){}
    if(bad_fov!=bad_fov_saved)return 30;
    auto expected_fov=fov;
    std::copy(fov_test::replacement.begin(),fov_test::replacement.end(),expected_fov.begin()+fov_test::at);
    std::copy(fov_test::reference_scale.begin(),fov_test::reference_scale.end(),expected_fov.begin()+fov_test::constant_at);
    fov_test::apply(fov);
    if(fov!=expected_fov)return 31;
    try{fov_test::apply(fov);return 32;}catch(const std::runtime_error&){}
    // Both culling stages use the active projection. Validate the
    // complete image transaction and the two relative return targets.
    for(const auto& site:fov_test::visibility_sites) {
        std::copy(site.original.begin(),site.original.end(),fov.begin()+site.at);
        std::fill_n(fov.begin()+site.cave,site.thunk.size(),0xcc);
    }
    const auto unpatched_visibility=fov;
    auto visibility_expected=fov;
    for(const auto& site:fov_test::visibility_sites) {
        for(const auto offset:{site.at,site.cave}) {
            auto broken=fov;broken[offset]^=1;const auto before=broken;
            try{fov_test::apply_visibility(broken);return 220;}catch(const std::runtime_error&){}
            if(broken!=before)return 221;
        }
        std::copy(site.branch.begin(),site.branch.end(),visibility_expected.begin()+site.at);
        std::copy(site.thunk.begin(),site.thunk.end(),visibility_expected.begin()+site.cave);
    }
    auto classic_visibility=fov;
    std::copy(fov_test::original.begin(),fov_test::original.end(),classic_visibility.begin()+fov_test::at);
    const auto classic_saved=classic_visibility;
    try{fov_test::apply_visibility(classic_visibility);return 222;}catch(const std::runtime_error&){}
    if(classic_visibility!=classic_saved)return 223;
    fov_test::apply_visibility(fov);
    if(fov!=visibility_expected)return 224;
    for(const auto& site:fov_test::visibility_sites) {
        const auto displacement=[&](std::size_t offset) {
            std::uint32_t raw=0;
            for(unsigned i=0;i<4;++i)raw|=std::uint32_t(fov[offset+i])<<(i*8);
            return static_cast<std::int32_t>(raw);
        };
        if(std::int64_t(site.at)+5+displacement(site.at+1)!=std::int64_t(site.cave)||
           std::int64_t(site.cave)+24+displacement(site.cave+20)!=std::int64_t(site.at)+14)return 225;
    }
    try{fov_test::apply_visibility(fov);return 226;}catch(const std::runtime_error&){}
    if(fov!=visibility_expected)return 227;
    // Portal A/B trial changes only the guarded short branch opcode.
    auto portal_image=fov;
    std::copy(fov_test::portal_original.begin(),fov_test::portal_original.end(),
              portal_image.begin()+fov_test::portal_site);
    const auto portal_before=portal_image;
    for(std::size_t i=0;i<fov_test::portal_original.size();++i) {
        auto wrong=portal_before;wrong[fov_test::portal_site+i]^=1;
        const auto saved=wrong;
        try{fov_test::apply_portal_trial(wrong);return 244;}catch(const std::runtime_error&){}
        if(wrong!=saved)return 245;
    }
    auto portal_expected=portal_before;portal_expected[fov_test::portal_site+3]=0xeb;
    fov_test::apply_portal_trial(portal_image);
    if(portal_image!=portal_expected)return 246;
    try{fov_test::apply_portal_trial(portal_image);return 247;}catch(const std::runtime_error&){}
    if(portal_image!=portal_expected)return 248;
    // Entity plane diagnostic: exact six-byte conditional jump only.
    auto entity_image=fov;
    std::copy(fov_test::entity_plane_original.begin(),fov_test::entity_plane_original.end(),
              entity_image.begin()+fov_test::entity_plane_site);
    const auto entity_before=entity_image;
    for(std::size_t i=0;i<fov_test::entity_plane_original.size();++i) {
        auto wrong=entity_before;wrong[fov_test::entity_plane_site+i]^=1;
        const auto saved=wrong;
        try{fov_test::apply_entity_plane_trial(wrong);return 249;}catch(const std::runtime_error&){}
        if(wrong!=saved)return 250;
    }
    auto entity_expected=entity_before;
    std::fill_n(entity_expected.begin()+fov_test::entity_plane_site+7,6,0x90);
    fov_test::apply_entity_plane_trial(entity_image);
    if(entity_image!=entity_expected)return 251;
    try{fov_test::apply_entity_plane_trial(entity_image);return 252;}catch(const std::runtime_error&){}
    if(entity_image!=entity_expected)return 253;
    // Corrected lateral plane builder retains the entity rejection branch.
    auto angle_image=entity_before;
    std::copy(fov_test::entity_angle_original.begin(),fov_test::entity_angle_original.end(),
              angle_image.begin()+fov_test::entity_angle_site);
    std::fill_n(angle_image.begin()+fov_test::entity_angle_cave,
                fov_test::entity_angle_template.size(),0xcc);
    const auto angle_before=angle_image;
    for(const auto offset:{fov_test::at,fov_test::constant_at,fov_test::entity_plane_site,
                           fov_test::entity_angle_site,fov_test::entity_angle_cave}) {
        auto wrong=angle_before;wrong[offset]^=1;const auto saved=wrong;
        try{fov_test::apply_entity_angle(wrong,3840,2160);return 254;}catch(const std::runtime_error&){}
        if(wrong!=saved)return 255;
    }
    for(const auto dims:{hd_test::Size{1920,1080},hd_test::Size{3840,2160},
                          hd_test::Size{3440,1440},hd_test::Size{5120,2160}}) {
        auto corrected=angle_before;
        const auto thunk=fov_test::entity_angle_thunk(dims.width,dims.height);
        auto expected=angle_before;
        std::copy(thunk.begin(),thunk.end(),expected.begin()+fov_test::entity_angle_cave);
        std::copy(fov_test::entity_angle_branch.begin(),fov_test::entity_angle_branch.end(),
                  expected.begin()+fov_test::entity_angle_site);
        fov_test::apply_entity_angle(corrected,dims.width,dims.height);
        if(corrected!=expected)return 256;
        std::uint32_t bits=0;
        for(unsigned i=0;i<4;++i)
            bits|=std::uint32_t(thunk[fov_test::entity_angle_ratio_at+i])<<(i*8);
        float ratio=0;std::memcpy(&ratio,&bits,sizeof(ratio));
        if(ratio!=float(dims.width)/float(dims.height))return 257;
        const auto rel=[&](std::size_t at) {
            std::uint32_t v=0;
            for(unsigned i=0;i<4;++i)v|=std::uint32_t(corrected[at+i])<<(8*i);
            return static_cast<std::int32_t>(v);
        };
        if(std::int64_t(fov_test::entity_angle_site)+5+rel(fov_test::entity_angle_site+1)!=
           std::int64_t(fov_test::entity_angle_cave)||
           std::int64_t(fov_test::entity_angle_cave)+71+rel(fov_test::entity_angle_cave+67)!=
           std::int64_t(fov_test::entity_angle_site)+12)return 258;
        try{fov_test::apply_entity_angle(corrected,dims.width,dims.height);return 259;}catch(const std::runtime_error&){}
        if(corrected!=expected)return 260;
    }
    try{fov_test::apply_entity_angle(angle_image,2880,2160);return 261;}catch(const std::runtime_error&){}
    if(angle_image!=angle_before)return 262;
    // Keep later independent patch fixtures at their previous baseline.
    fov=unpatched_visibility;
    std::copy(script_observer_patch::original.begin(),script_observer_patch::original.end(),fov.begin()+script_observer_patch::call_at);
    std::fill_n(fov.begin()+script_observer_patch::cave,script_observer_patch::thunk.size(),0xcc);
    auto bad_script=fov;bad_script[script_observer_patch::call_at]^=1;
    auto bad_script_saved=bad_script;
    try{script_observer_patch::apply(bad_script);return 34;}catch(const std::runtime_error&){}
    if(bad_script!=bad_script_saved)return 35;
    script_observer_patch::apply(fov);
    if(get32(fov,extra+0x120)!=extra_rva+0x140||
       get32(fov,extra+0x124)!=extra_rva+0x180||
       get32(fov,extra+0x128)!=extra_rva+0x1a0||
       get32(fov,extra+0x12c)!=extra_rva+0x1e0||
       get32(fov,extra+0x130)!=0||get32(fov,extra+240)!=extra_rva+0x1c4||
       get32(fov,extra+0x1d4)!=0||fov[extra+0x1c0]!=0||
       std::memcmp(fov.data()+extra+0x1a2,"SpiderMan2k2FixWidgetTransform",31)!=0||
       get32(fov,extra+252)!=extra_rva+0x1d8||
       !std::equal(script_observer_patch::thunk.begin(),script_observer_patch::thunk.end(),fov.begin()+script_observer_patch::cave))return 36;
    // The new observer must also coexist with the independent audio flag.
    std::copy(script_observer_patch::original.begin(),script_observer_patch::original.end(),audio_ui.begin()+script_observer_patch::call_at);
    std::fill_n(audio_ui.begin()+script_observer_patch::cave,script_observer_patch::thunk.size(),0xcc);
    script_observer_patch::apply(audio_ui);
    if(audio_ui[0x509300]!=0x5a||get32(audio_ui,0x2a0)!=0x2400)return 37;
    const auto& sig=script_observation::signatures[0];
    std::vector<unsigned char> fake(sig.length+8,0);
    for(unsigned i=0;i<24;++i)fake[i+4]=static_cast<unsigned char>((script_observation::digit(sig.prefix[2*i])<<4)|script_observation::digit(sig.prefix[2*i+1]));
    auto no_hash=[](const unsigned char*,std::size_t){return std::string{};};
    if(script_observation::find(fake.data(),fake.size(),no_hash)[0].count)return 38;
    auto expected_hash=[&](const unsigned char*,std::size_t size){return size==sig.length?std::string(sig.sha):std::string{};};
    const auto match=script_observation::find(fake.data(),fake.size(),expected_hash);
    if(match[0].count!=1||match[0].offset!=4)return 39;
    std::copy(pause_typography_patch::original.begin(),pause_typography_patch::original.end(),audio_ui.begin()+pause_typography_patch::at);
    std::fill_n(audio_ui.begin()+pause_typography_patch::cave,pause_typography_patch::thunk.size(),0xcc);
    auto bad_typo=audio_ui;bad_typo[pause_typography_patch::at]^=1;
    auto saved_typo=bad_typo;
    try{pause_typography_patch::apply(bad_typo);return 40;}catch(const std::runtime_error&){}
    if(bad_typo!=saved_typo)return 41;
    auto before_typo=audio_ui;
    pause_typography_patch::apply(audio_ui);
    if(get32(audio_ui,extra+240)!=extra_rva+0x200||
       get32(audio_ui,extra+0x130)!=extra_rva+0x218||
       get32(audio_ui,extra+0x134)!=0||get32(audio_ui,extra+0x214)!=0||
       audio_ui[0x509300]!=0x5a||get32(audio_ui,0x2a0)!=0x2400||
       !std::equal(before_typo.begin()+extra+0x120,before_typo.begin()+extra+0x130,audio_ui.begin()+extra+0x120)||
       !std::equal(before_typo.begin()+extra+0x1d8,before_typo.begin()+extra+0x200,audio_ui.begin()+extra+0x1d8)||
       !std::equal(pause_typography_patch::thunk.begin(),pause_typography_patch::thunk.end(),audio_ui.begin()+pause_typography_patch::cave))return 42;
    using namespace loading_screen_patch;
    std::copy(final_original.begin(),final_original.end(),audio_ui.begin()+final_at);
    std::copy(present_original.begin(),present_original.end(),audio_ui.begin()+present_at);
    std::fill_n(audio_ui.begin()+final_cave,final_bridge.size(),0xcc);
    std::fill_n(audio_ui.begin()+present_cave,present_bridge.size(),0xcc);
    auto invalid_loading=audio_ui;
    invalid_loading[present_at]^=1;
    auto unchanged_loading=invalid_loading;
    try{loading_screen_patch::apply(invalid_loading);return 43;}catch(const std::runtime_error&){}
    if(invalid_loading!=unchanged_loading)return 44;
    auto before_loading=audio_ui;
    loading_screen_patch::apply(audio_ui);
    if(audio_ui[0x509300]!=0x5a||
       !std::equal(before_loading.begin()+extra+0x120,before_loading.begin()+extra+0x134,audio_ui.begin()+extra+0x120)||
       get32(audio_ui,extra+240)!=extra_rva+0x300||
       get32(audio_ui,extra+0x134)!=extra_rva+0x320||
       get32(audio_ui,extra+0x138)!=extra_rva+0x360||
       get32(audio_ui,extra+0x13c)!=0||
       get32(audio_ui,extra+0x31c)!=0||
       final_at+5+get32(audio_ui,final_at+1)!=final_cave||
       present_at+14+get32(audio_ui,present_at+10)!=present_cave||
       final_cave+6+get32(audio_ui,final_cave+9)!=extra_rva+0x134||
       present_cave+25+get32(audio_ui,present_cave+28)!=extra_rva+0x138)return 45;
    try{loading_screen_patch::apply(audio_ui);return 46;}catch(const std::runtime_error&){}
    // Mouse-only patch: all guards are checked before any write.
    namespace mi=mouse_input_patch;
    std::vector<unsigned char> mouse(image_size,0x55);
    std::copy(mi::original.begin(),mi::original.end(),mouse.begin()+mi::poll_at);
    std::copy(mi::absolute_original.begin(),mi::absolute_original.end(),mouse.begin()+mi::absolute_at);
    std::copy(mi::mouse_constructor.begin(),mi::mouse_constructor.end(),mouse.begin()+0x420f33);
    const std::array<unsigned char,7> mt{0xc7,0x45,0x04,0x0a,0,0,0};
    std::copy(mt.begin(),mt.end(),mouse.begin()+0x420f45);
    std::fill_n(mouse.begin()+mi::cave,mi::thunk.size(),0xcc);
    for(auto at:{mi::poll_at,mi::absolute_at,mi::cave,std::size_t(0x420f33),std::size_t(0x420f45)}) {
        auto wrong=mouse;wrong[at]^=1;auto saved_mouse=wrong;
        try{mi::apply(wrong);return 80;}catch(const std::runtime_error&){}
        if(wrong!=saved_mouse)return 81;
    }
    auto expected_mouse=mouse;
    std::copy(mi::branch.begin(),mi::branch.end(),expected_mouse.begin()+mi::poll_at);
    std::copy(mi::absolute_branch.begin(),mi::absolute_branch.end(),expected_mouse.begin()+mi::absolute_at);
    std::copy(mi::thunk.begin(),mi::thunk.end(),expected_mouse.begin()+mi::cave);
    mi::apply(mouse);
    if(mouse!=expected_mouse)return 82;
    try{mi::apply(mouse);return 83;}catch(const std::runtime_error&){}
    // Verify relative jump destinations, including both native paths.
    auto target=[&](std::size_t at) {
        return static_cast<std::uint32_t>(at+5)+movie_scale_patch::get32(mouse,at+1);
    };
    if(target(mi::poll_at)!=mi::cave||target(mi::absolute_at)!=0x4222ff||
       target(mi::cave+0x2b)!=0x422555||target(mi::cave+0x36)!=0x4224db)return 84;
    // The longer opt-in poll trial must fail closed on non-padding.
    auto joy=mouse;
    if(mi::isolate_joystick_poll(joy)||joy!=mouse)return 239;
    std::fill(joy.begin()+mi::cave+mi::thunk.size(),joy.begin()+mi::cave+mi::joystick_thunk.size(),0xcc);
    const auto joy_before=joy;
    auto joy_expected=joy;
    std::copy(mi::joystick_thunk.begin(),mi::joystick_thunk.end(),joy_expected.begin()+mi::cave);
    if(!mi::isolate_joystick_poll(joy)||joy!=joy_expected)return 240;
    if(mi::isolate_joystick_poll(joy)||joy!=joy_expected)return 241;
    auto joy_target=[&](std::size_t at) {
        return static_cast<std::uint32_t>(at+5)+movie_scale_patch::get32(joy,at+1);
    };
    if(joy_target(mi::cave+0x37)!=0x422555||joy_target(mi::cave+0x42)!=0x4224db||
       joy_target(mi::cave+0x4d)!=mi::cave+0x62||joy_target(mi::cave+0x58)!=mi::cave+0x62||
       joy_target(mi::cave+0x5d)!=0x422555)return 242;
    for(auto at:{mi::poll_at,mi::cave,mi::cave+mi::thunk.size()}) {
        auto wrong=joy_before;wrong[at]^=1;const auto saved=wrong;
        if(mi::isolate_joystick_poll(wrong)||wrong!=saved)return 243;
    }
    // Native mapping isolation: preserve mouse/keyboard selector paths
    // and fail before writing on any signature mismatch.
    namespace gm=native_gamepad_mapping_patch;
    std::copy(gm::selector.begin(),gm::selector.end(),mouse.begin()+gm::selector_at);
    std::copy(gm::unsupported.begin(),gm::unsupported.end(),mouse.begin()+gm::unsupported_at);
    const auto before_gm=mouse;
    for(auto at:{gm::selector_at,gm::branch_at,gm::unsupported_at}) {
        auto wrong=mouse;wrong[at]^=1;auto saved=wrong;
        try{gm::apply(wrong);return 85;}catch(const std::runtime_error&){}
        if(wrong!=saved)return 86;
    }
    auto expected_gm=before_gm;
    std::copy(gm::bypass.begin(),gm::bypass.end(),expected_gm.begin()+gm::branch_at);
    gm::apply(mouse);
    if(mouse!=expected_gm||target(gm::branch_at)!=gm::unsupported_at)return 87;
    try{gm::apply(mouse);return 88;}catch(const std::runtime_error&){}
    // Native font prototype: the two globals remain the sole metric
    // multiplier. Rendering scales its two arguments, not individual glyphs.
    namespace nf=native_font_patch;
    std::vector<unsigned char> font(image_size,0x55);
    std::copy(nf::init_original.begin(),nf::init_original.end(),font.begin()+nf::init);
    std::copy(nf::entry_original.begin(),nf::entry_original.end(),font.begin()+nf::entry);
    std::fill(font.begin()+nf::cave,font.begin()+nf::entry,0xcc);
    put32(font,nf::one-0x400000,0x3f800000);
    for(auto p:nf::render_products) {
        font[p.at]=0xd8;font[p.at+1]=0x0d;put32(font,p.at+2,p.address);
    }
    for(auto p:nf::metric_products) {
        font[p.at]=p.at==0x3aec90?0xd9:0xd8;
        font[p.at+1]=p.at==0x3aec90?0x05:0x0d;put32(font,p.at+2,p.address);
    }
    const auto original_font=font;
    nf::apply(font,768);
    if(font!=original_font)return 89;
    for(auto at:{nf::init,nf::entry,nf::cave,nf::entry-1,
                 std::size_t(nf::one-0x400000),nf::render_products[1].at+2,nf::metric_products[2].at}) {
        auto wrong=font;wrong[at]^=1;const auto saved=wrong;
        try{nf::apply(wrong,1080);return 90;}catch(const std::runtime_error&){}
        if(wrong!=saved)return 91;
    }
    for(unsigned h:{0u,479u,2161u}) {
        try{nf::apply(font,h);return 92;}catch(const std::runtime_error&){}
        if(font!=original_font)return 93;
    }
    for(unsigned h:{480u,600u,1080u,1200u,1440u,2048u,2160u}) {
        auto trial=font;nf::apply(trial,h);
        auto expected=font;
        put32(expected,nf::init+6,nf::bits(float(h)/768.f));
        put32(expected,nf::init+16,nf::bits(float(h)/768.f));
        for(auto p:nf::render_products)put32(expected,p.at+2,nf::one);
        std::copy(nf::entry_branch.begin(),nf::entry_branch.end(),expected.begin()+nf::entry);
        std::copy(nf::thunk.begin(),nf::thunk.end(),expected.begin()+nf::cave);
        if(trial!=expected)return 94;
        for(auto p:nf::metric_products)if(get32(trial,p.at+2)!=p.address)return 95;
        if(std::uint32_t(nf::entry+5)+get32(trial,nf::entry+1)!=nf::cave||
           std::uint32_t(nf::cave+51)+get32(trial,nf::cave+47)!=nf::entry+10||
           std::uint32_t(0x400000+nf::cave+6)+get32(trial,nf::cave+13)!=nf::x_global||
           std::uint32_t(0x400000+nf::cave+6)+get32(trial,nf::cave+27)!=nf::y_global)return 96;
        const auto applied=trial;
        try{nf::apply(trial,h);return 97;}catch(const std::runtime_error&){}
        if(trial!=applied)return 98;
    }
    if(nf::bits(nf::scale(1080))!=0x3fb40000u||
       nf::bits(nf::scale(1200))!=0x3fc80000u)return 99;
    // The full 4:3 canvas map is applied after native font geometry.
    // Test independent X/Y metrics, with no second glyph scale.
    for(const auto dims:std::array<std::array<unsigned,2>,11>{{
        {{1024,768}},{{1920,1080}},{{1920,1200}},{{1280,1024}},{{800,600}},{{2560,1440}},{{3840,2160}},{{2560,1080}},{{3440,1440}},{{3840,1600}},{{5120,2160}}
    }}) {
        const auto w=dims[0],h=dims[1];
        const auto units=(std::min)(w/4,h/3);
        const auto sx=nf::horizontal_scale(h,w),sy=nf::scale(h);
        if(std::fabs(sx*float(units*4)/w-sy*float(units*3)/h)>.00001f)return 100;
        auto mapped_font=original_font;
        nf::apply(mapped_font,h,w);
        if(w==1024&&h==768) {
            if(mapped_font!=original_font)return 101;
        } else {
            auto expected=original_font;
            put32(expected,nf::init+6,nf::bits(sx));
            put32(expected,nf::init+16,nf::bits(sy));
            for(auto p:nf::render_products)put32(expected,p.at+2,nf::one);
            std::copy(nf::entry_branch.begin(),nf::entry_branch.end(),expected.begin()+nf::entry);
            std::copy(nf::thunk.begin(),nf::thunk.end(),expected.begin()+nf::cave);
            if(mapped_font!=expected)return 102;
        }
    }
    for(unsigned w:{639u,5121u}) {
        auto wrong=original_font;
        try{nf::apply(wrong,1080,w);return 103;}catch(const std::runtime_error&){}
        if(wrong!=original_font)return 104;
    }
    if(nf::bits(nf::horizontal_scale(1080,1920))!=0x3ff00000u)return 105;
    auto shot=std::vector<unsigned char>(movie_fix::image_size,0x55);
    std::copy(screenshot_patch::original.begin(),screenshot_patch::original.end(),
              shot.begin()+screenshot_patch::site);
    const auto shot_before=shot;
    for(std::size_t i=0;i<screenshot_patch::original.size();++i) {
        auto wrong=shot_before;wrong[screenshot_patch::site+i]^=1;const auto saved=wrong;
        try{screenshot_patch::apply(wrong);return 106;}catch(const std::runtime_error&){}
        if(wrong!=saved)return 107;
    }
    auto shot_expected=shot;
    std::fill_n(shot_expected.begin()+screenshot_patch::site+25,5,0x90);
    screenshot_patch::apply(shot);
    if(shot!=shot_expected)return 108;
    try{screenshot_patch::apply(shot);return 109;}catch(const std::runtime_error&){}
    if(shot!=shot_expected)return 110;
    return 0;
}
