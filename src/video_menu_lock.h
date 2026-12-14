#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>
#include <vector>
#include <utility>
#include "frontend_typography.h"

namespace video_menu_lock {
// Exact original US 1.3 MENU.SXL, after the previously accepted dialog
// scaling. These eight edits belong ONLY to the two video menu objects.
// No generic VM rewriting or modification of the original package on disk.
inline constexpr std::string_view combined_sha="d8a78a3ed44da5296da9d3abe3e20ad42d156566673e80d9cf13cf136685d672";
struct Edit {
    std::size_t offset,length;
    std::array<unsigned char,6> original,trial;
};
inline constexpr std::array<Edit,8> edits{{
    // Keep callback cleanup, native controller cancel and keyboard dispatch;
    // skip all edit/selection/mouse callback registrations.
    {1442+72,6,{0x0b,0x1d,0x06,0x00,0x07,0x00},{0x05,0x03,0xfe,0x00,0x00,0x1e}},
    {54340+72,6,{0x0b,0x1d,0x06,0x00,0x07,0x00},{0x05,0x03,0xfe,0x00,0x00,0x1e}},
    // Retain original cancel branch and its epilogue. Other keys do
    // not invoke selection or settings changes.
    {2420+46,4,{0x06,0x1d,0xfc,0xff},{0x05,0x03,0xa8,0x00}},
    {55242+46,4,{0x06,0x1d,0xfc,0xff},{0x05,0x03,0xa8,0x00}},
    // Preserve native teardown, callbacks and return signal.
    {10016+16,4,{0x06,0x1d,0xfc,0xff},{0x05,0x03,0x82,0x00}},
    {62066+26,4,{0x06,0x1d,0xfc,0xff},{0x05,0x03,0x7a,0x00}},
    {62066+176,4,{0x06,0x1d,0xfc,0xff},{0x05,0x03,0x32,0x00}},
    {62066+280,6,{0x0a,0x04,0x02,0x00,0x14,0x00},{0x05,0x03,0x02,0x00,0x00,0x1e}}
}};
inline bool operands_match(const unsigned char* bytes,std::size_t size,bool locked) noexcept {
    if(!bytes||size!=frontend_typography::script_size)return false;
    for(const auto& edit:edits) {
        const auto& expected=locked?edit.trial:edit.original;
        if(!std::equal(expected.begin(),expected.begin()+edit.length,bytes+edit.offset))return false;
    }
    return true;
}
inline void copy_edits(unsigned char* bytes,bool locked) noexcept {
    for(const auto& edit:edits) {
        const auto& value=locked?edit.trial:edit.original;
        std::copy_n(value.begin(),edit.length,bytes+edit.offset);
    }
}
// Operate on a private copy; verify both complete image digests before
// publishing any live changes. On hash rejection restore the copy.
template<class Hash>
bool transform(unsigned char* bytes,std::size_t size,std::string_view digest,bool lock,Hash hash) {
    const auto from=lock?frontend_typography::dialog_scaled_sha:combined_sha;
    const auto to=lock?combined_sha:frontend_typography::dialog_scaled_sha;
    if(digest!=from||!operands_match(bytes,size,!lock)||hash(bytes,size)!=from)return false;
    copy_edits(bytes,lock);
    try {
        if(hash(bytes,size)==to)return true;
    } catch(...) {
        copy_edits(bytes,!lock);
        throw;
    }
    copy_edits(bytes,!lock);
    return false;
}
// Audio synchronization trial: the early replacement renders the full
// page before the original progressive reveal has finished. Remove only
// the four 0.2 s waits in each position_buttons function. Preserve
// activate's initial 0.5 s wait, every native show and sound call,
// callback and return path. These offsets come from MENU.SX descriptors
// and the original US 1.3 MENU.SXL instruction audit.
namespace reveal_timing {
inline constexpr std::array<std::size_t,8> offsets{{
    5382+2450,5382+2490,5382+2558,5382+2598,
    57560+1922,57560+1962,57560+2002,57560+2028
}};
inline constexpr std::array<unsigned char,12> original{{
    0x01,0x1d,0x4c,0x3e,0xcd,0xcc, // push float 0.2
    0x0a,0x04,0x0d,0x00,0x0e,0x00  // dilated_delay(num)
}};
inline constexpr std::array<unsigned char,12> trial{{
    0x01,0x1d,0x00,0x00,0x00,0x00,
    0x0a,0x04,0x0d,0x00,0x0e,0x00
}};
inline bool matches(const unsigned char* bytes,std::size_t size,bool fast) noexcept {
    if(!bytes||size!=frontend_typography::script_size)return false;
    const auto& expected=fast?trial:original;
    for(auto at:offsets)
        if(!std::equal(expected.begin(),expected.end(),bytes+at))return false;
    return true;
}
inline void copy_literals(unsigned char* bytes,bool fast) noexcept {
    const auto& value=fast?trial:original;
    for(auto at:offsets)std::copy_n(value.begin()+2,4,bytes+at+2);
}
// Reversibility proves that the only changed bytes are the eight float
// operands. A normalized copy must reproduce the known full locked hash.
template<class Hash>
bool normalize(unsigned char* bytes,std::size_t size,Hash hash) {
    if(!matches(bytes,size,true))return false;
    copy_literals(bytes,false);
    try {
        if(hash(bytes,size)==combined_sha)return true;
    } catch(...) {
        copy_literals(bytes,true);
        throw;
    }
    copy_literals(bytes,true);
    return false;
}
template<class Hash>
bool prepare(unsigned char* bytes,std::size_t size,Hash hash) {
    if(!matches(bytes,size,false)||hash(bytes,size)!=combined_sha)return false;
    copy_literals(bytes,true);
    return true;
}
} // namespace reveal_timing

// First mouse-removal trial: Control Options only. Keep the original
// widgets allocated for native cleanup; never show the mouse-only rows.
// Native main-page selection becomes 0=controller, 1=keyboard, 2=vibration.
// All offsets and instruction boundaries are from the US 1.3 mouse audit.
namespace mouse_menu {
inline constexpr std::array<Edit,14> edits{{
    // position_buttons: compact vibration row, omit mouse widgets/arrows.
    {98222+524,6,{0x01,0x1d,0x19,0x3f,0x9a,0x99},{0x01,0x1d,0x00,0x3f,0x00,0x00}},
    {98222+658,6,{0x01,0x1d,0x19,0x3f,0x9a,0x99},{0x01,0x1d,0x00,0x3f,0x00,0x00}},
    {98222+1454,4,{0x06,0x1d,0xfc,0xff},{0x05,0x03,0x16,0x00}},
    {98222+1520,4,{0x06,0x1d,0xfc,0xff},{0x05,0x03,0x34,0x00}},
    // show_buttons: same omissions on return from either setup submenu.
    {99840+120,4,{0x06,0x1d,0xfc,0xff},{0x05,0x03,0x38,0x00}},
    {99840+300,4,{0x06,0x1d,0xfc,0xff},{0x05,0x03,0x38,0x00}},
    {99840+412,4,{0x06,0x1d,0xfc,0xff},{0x05,0x03,0x54,0x00}},
    // change_focus_main: wrap at 2; bypass old mouse focus branch,
    // map vibration to 2 and align the native selection indicator.
    {100774+94,6,{0x01,0x1d,0x80,0x40,0,0},{0x01,0x1d,0x00,0x40,0,0}},
    {100774+116,6,{0x01,0x0d,0x80,0x40,0,0},{0x01,0x0d,0x00,0x40,0,0}},
    {100774+328,4,{0x06,0x1d,0xf8,0xff},{0x05,0x03,0x5a,0x00}},
    {100774+430,6,{0x01,0x0b,0x40,0x40,0,0},{0x01,0x0b,0x00,0x40,0,0}},
    {100774+452,6,{0x01,0x1d,0x19,0x3f,0x9a,0x99},{0x01,0x1d,0x00,0x3f,0x00,0x00}},
    // make_selection_main: vibration now index 2, which also makes the
    // old mouse setup case unreachable (the earlier case exits directly).
    {107090+8,6,{0x01,0x0b,0x40,0x40,0,0},{0x01,0x0b,0x00,0x40,0,0}},
    // set_controls: retain controller and keyboard, skip mouse callbacks.
    {91982+490,6,{0x0b,0x1d,0x00,0x00,0x01,0x00},{0x05,0x03,0x6e,0x00,0x00,0x1e}}
}};
inline bool matches(const unsigned char* bytes,std::size_t size,bool applied) noexcept {
    if(!bytes||size!=frontend_typography::script_size)return false;
    for(const auto& e:edits) {
        const auto& expected=applied?e.trial:e.original;
        if(!std::equal(expected.begin(),expected.begin()+e.length,bytes+e.offset))return false;
    }
    return true;
}
inline void copy_edits(unsigned char* bytes,bool applied) noexcept {
    for(const auto& e:edits) {
        const auto& value=applied?e.trial:e.original;
        std::copy_n(value.begin(),e.length,bytes+e.offset);
    }
}
} // namespace mouse_menu

namespace controller_reference {
// make_selection_main(), controller-only branch:
// 286: push this; 290: call show_controller_buttons(); 296: push this.
// The 22 shared label/value widgets stay hidden on controller entry.
// Keyboard entry has its own call at 866; do not modify that call,
// shared show/hide routines, setup/teardown, or footer selection.
inline constexpr std::size_t offset=107090+286;
inline constexpr std::array<unsigned char,10> original{
    0x06,0x1d,0xfc,0xff,0x09,0x05,0x0b,0x00,0x07,0x00};
inline constexpr std::array<unsigned char,10> trial{
    0x05,0x03,0x06,0x00,0x09,0x05,0x0b,0x00,0x07,0x00};
inline bool matches(const unsigned char* bytes,std::size_t size,bool applied) noexcept {
    if(!bytes||size!=frontend_typography::script_size)return false;
    const auto& expected=applied?trial:original;
    return std::equal(expected.begin(),expected.end(),bytes+offset);
}
inline void copy_edit(unsigned char* bytes,bool applied) noexcept {
    const auto& value=applied?trial:original;
    std::copy_n(value.begin(),4,bytes+offset);
}
// Call on a private copy only. Verify the whole existing menu image
// with all accepted modifications reversed to its known locked hash.
template<class Hash>
bool verify(const unsigned char* bytes,std::size_t size,bool applied,Hash hash) {
    if(!matches(bytes,size,applied)||!mouse_menu::matches(bytes,size,true))return false;
    std::vector<unsigned char> candidate(bytes,bytes+size);
    copy_edit(candidate.data(),false);
    mouse_menu::copy_edits(candidate.data(),false);
    return reveal_timing::normalize(candidate.data(),candidate.size(),hash);
}
} // namespace controller_reference

// Set the main Control Options widgets' scale at the native source,
// not on individual rendered glyphs. These are MUL (0x16) immediate
// operands in three audited controller_setup functions. The original
// animation timings, alignment, colors and native calls are unchanged.
namespace control_font {
inline constexpr std::array<unsigned char,6> normal{1,0x16,0x80,0x3f,0,0};
inline constexpr std::array<unsigned char,6> normal_large{1,0x16,0xb3,0x3f,0x33,0x33};
inline constexpr std::array<unsigned char,6> small{1,0x16,0x66,0x3f,0x66,0x66};
inline constexpr std::array<unsigned char,6> small_large{1,0x16,0xa1,0x3f,0xae,0x47};
inline constexpr std::array<unsigned char,6> selected_large{1,0x16,0xfa,0x3f,0x48,0xe1};
inline constexpr std::array<Edit,14> edits{{
    // position_buttons: Controller, Keyboard, Vibration label and value.
    {98222+62,6,normal,normal_large},
    {98222+196,6,normal,normal_large},
    {98222+464,6,normal,normal_large},
    {98222+598,6,small,small_large},
    // show_buttons: the same four widgets on return.
    {99840+26,6,normal,normal_large},
    {99840+86,6,normal,normal_large},
    {99840+206,6,normal,normal_large},
    {99840+266,6,small,small_large},
    // change_focus_main: the stored normal and selected scale pairs.
    // The vibration value has native normal 0.9 and selected 1.4.
    {100774+196,6,normal,normal_large},
    {100774+208,6,normal_large,selected_large},
    {100774+290,6,normal,normal_large},
    {100774+302,6,normal_large,selected_large},
    {100774+478,6,small,small_large},
    {100774+490,6,normal_large,selected_large}
}};
inline bool matches(const unsigned char* bytes,std::size_t size,bool applied) noexcept {
    if(!bytes||size!=frontend_typography::script_size)return false;
    for(const auto& e:edits) {
        const auto& expected=applied?e.trial:e.original;
        if(!std::equal(expected.begin(),expected.end(),bytes+e.offset))return false;
    }
    return true;
}
inline void copy_edits(unsigned char* bytes,bool applied) noexcept {
    for(const auto& e:edits) {
        const auto& value=applied?e.trial:e.original;
        std::copy_n(value.begin()+2,4,bytes+e.offset+2);
    }
}
template<class Hash>
bool verify(const unsigned char* bytes,std::size_t size,bool applied,Hash hash) {
    if(!matches(bytes,size,applied))return false;
    std::vector<unsigned char> candidate(bytes,bytes+size);
    copy_edits(candidate.data(),false);
    return controller_reference::verify(candidate.data(),candidate.size(),true,hash);
}
 } // namespace control_font

// Suppress the obsolete selector at its source, rather than waiting
// for a completed draw. These audited unconditional jumps skip only
// the balanced widget::show calls (and their receiver pushes). Leave
// the hide calls, type values, positioning and other menu logic intact.
namespace controller_selector {
inline constexpr std::array<Edit,7> edits{{
    // position_controller_buttons +204 -> +232, skips both arrow shows.
    {87858+204,4,{0x06,0x1d,0xf8,0xff},{0x05,0x03,0x18,0x00}},
    // change_controller: the six mutually exclusive legacy names.
    {101386+602,4,{0x06,0x1d,0xf8,0xff},{0x05,0x03,0x0a,0x00}},
    {101386+638,4,{0x06,0x1d,0xf8,0xff},{0x05,0x03,0x0a,0x00}},
    {101386+894,4,{0x06,0x1d,0xf8,0xff},{0x05,0x03,0x0a,0x00}},
    {101386+1150,4,{0x06,0x1d,0xf8,0xff},{0x05,0x03,0x0a,0x00}},
    {101386+1406,4,{0x06,0x1d,0xf8,0xff},{0x05,0x03,0x0a,0x00}},
    {101386+1662,4,{0x06,0x1d,0xf8,0xff},{0x05,0x03,0x0a,0x00}}
}};
inline bool matches(const unsigned char* p,std::size_t n,bool applied) noexcept {
    if(!p||n!=frontend_typography::script_size)return false;
    for(const auto& e:edits) {
        const auto& expected=applied?e.trial:e.original;
        if(!std::equal(expected.begin(),expected.begin()+e.length,p+e.offset))return false;
    }
    return true;
}
inline void copy_edits(unsigned char* p,bool applied) noexcept {
    for(const auto& e:edits) {
        const auto& value=applied?e.trial:e.original;
        std::copy_n(value.begin(),e.length,p+e.offset);
    }
}
} // namespace controller_selector

// Global-font integration: the non-font edits are independent of
// the legacy dialog/control font changes. Authenticate the full original
// script, or reverse exactly this complete edit set and authenticate it.
// Never publish a partial set or touch the font operands.
namespace global_font_menu {
inline bool matches(const unsigned char* p,std::size_t n,bool applied) noexcept {
    return operands_match(p,n,applied)&&reveal_timing::matches(p,n,applied)&&
        mouse_menu::matches(p,n,applied)&&controller_reference::matches(p,n,applied)&&
        controller_selector::matches(p,n,applied)&&
        control_font::matches(p,n,false)&&frontend_typography::dialog_operands_match(p,n,false);
}
inline void copy_edits(unsigned char* p,bool applied) noexcept {
    video_menu_lock::copy_edits(p,applied);
    reveal_timing::copy_literals(p,applied);
    mouse_menu::copy_edits(p,applied);
    controller_reference::copy_edit(p,applied);
    controller_selector::copy_edits(p,applied);
}
template<class Hash>
bool prepare(const std::vector<unsigned char>& input,std::vector<unsigned char>& original,
             std::vector<unsigned char>& replacement,Hash hash) {
    const bool applied=matches(input.data(),input.size(),true);
    if(!applied&&!matches(input.data(),input.size(),false))return false;
    auto baseline=input;
    if(applied)copy_edits(baseline.data(),false);
    if(hash(baseline.data(),baseline.size())!=frontend_typography::script_sha)return false;
    auto candidate=baseline;
    copy_edits(candidate.data(),true);
    if(!matches(candidate.data(),candidate.size(),true)||(applied&&candidate!=input))return false;
    original=std::move(baseline);
    replacement=std::move(candidate);
    return true;
}
} // namespace global_font_menu
}
