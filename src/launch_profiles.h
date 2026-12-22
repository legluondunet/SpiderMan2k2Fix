#pragma once
#include "movie_fix.h"

namespace launch_profiles {
enum class Mode {windowed,borderless};
enum class Profile {
    standard,windowed,forced_movie,audio_diagnostic,audio_fix,
    fov_reference,ui_reference,combined_reference,gameplay_reference,
    font_ui_reference,font_native_reference,native_reference,
    classic_reference,hd_reference,original
};
enum class Variant {normal,hd,original_ui,classic};
struct Options {
    Mode mode=Mode::borderless;
    movie_fix::Policy policy=movie_fix::Policy::automatic;
    bool hd=false,trace_audio=false,audio_fix=false,local_media=true;
    bool ui_test=false,fov_trial=false,original_ui=false,force_classic=false;
    // Loading holds, read-only video menu, mouse removal, SDL3,
    // keyboard migration and native gamepad isolation are one profile.
    bool integrated=false;
    bool font_reference=false,global_font_trial=false,standard=false;
    constexpr bool global_font_gameplay() const noexcept {
        return global_font_trial&&(fov_trial||integrated);
    }
};
inline constexpr Options make(Profile profile,Variant variant=Variant::normal) noexcept {
    Options o{};
    switch(profile) {
        case Profile::standard:o.standard=true;break;
        case Profile::windowed:o.mode=Mode::windowed;break;
        case Profile::forced_movie:o.policy=movie_fix::Policy::forced;break;
        case Profile::audio_diagnostic:
        case Profile::audio_fix:
            o.hd=variant==Variant::hd;o.trace_audio=true;
            o.audio_fix=profile==Profile::audio_fix;break;
        case Profile::fov_reference:
        case Profile::ui_reference:
            o.hd=o.trace_audio=o.audio_fix=o.ui_test=true;
            o.fov_trial=profile==Profile::fov_reference;
            o.original_ui=variant==Variant::original_ui;break;
        case Profile::combined_reference:
        case Profile::gameplay_reference:
            o.hd=o.trace_audio=o.audio_fix=o.ui_test=o.fov_trial=
                o.font_reference=o.global_font_trial=true;
            o.integrated=profile==Profile::combined_reference;break;
        case Profile::font_ui_reference:
        case Profile::font_native_reference:
        case Profile::native_reference:
            o.hd=o.ui_test=o.font_reference=true;
            o.global_font_trial=profile!=Profile::native_reference;
            o.original_ui=profile!=Profile::font_ui_reference;
            o.force_classic=o.original_ui&&variant==Variant::classic;break;
        case Profile::classic_reference:
            o.force_classic=true;o.hd=true;break;
        case Profile::hd_reference:o.hd=true;break;
        case Profile::original:
            o.policy=movie_fix::Policy::disabled;o.local_media=false;break;
    }
    return o;
}
// Trace output is independent of the actual graphics/input features.
inline constexpr bool runtime_trace(const Options& o,bool diagnostics) noexcept {
    return o.hd&&diagnostics;
}
// Modernization is independent of aspect. The standard classic path
// uses the same feature group, but no widescreen projection patch.
// Explicit classic_reference/native_reference remain unchanged.
inline constexpr Options resolve_standard(bool widescreen) noexcept {
    auto o=make(Profile::combined_reference);
    o.trace_audio=false;
    o.force_classic=!widescreen;
    o.fov_trial=widescreen;
    o.standard=false;
    return o;
}
}
