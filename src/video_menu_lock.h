#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>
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

}
