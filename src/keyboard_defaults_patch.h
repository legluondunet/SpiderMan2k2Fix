#pragma once
#include "movie_fix.h"
namespace keyboard_defaults_patch {
// Official US 1.3. The native reset routine copies 12 entries from
// 0x8a9eb0 and the movement/camera group from 0x8a9edc.
// Both tables contain logical keyboard IDs, not DirectInput scan codes.
// The second table initializes the native active settings before
// loading user preferences. Do not overwrite any saved preferences.
inline constexpr std::size_t defaults_at=0x4a9eb0,initial_at=0x4fb868;
inline constexpr std::array<unsigned char,19> original{
    49,96,98,100,3,46,97,99,37,94,101,23,19,1,4,86,85,84,83};
inline constexpr std::array<unsigned char,19> modern{
    49,10,11,9,3,46,21,15,37,12,16,23,19,1,4,86,85,84,83};
inline constexpr std::array<const wchar_t*,19> ini_keys{
    L"JUMP",L"PUNCH",L"KICK",L"WEB",L"CROUCH",L"START",
    L"WEB_SWING",L"WEB_ZIP",L"WEB_MODIFIER",L"CAMERA_LOCK",L"TARGET_CAMERA",
    L"UP",L"DOWN",L"LEFT",L"RIGHT",L"R_UP",L"R_DOWN",L"R_LEFT",L"R_RIGHT"};
// Migrate only the exact old effective default profile, including
// movement and camera. Never replace a partially customized profile.
inline bool legacy_profile(const std::array<int,19>& actual) noexcept {
    for(std::size_t i=0;i<actual.size();++i)
        if(actual[i]!=original[i])return false;
    return true;
}
inline bool matches(const std::vector<unsigned char>& b,std::size_t at,
                    const std::array<unsigned char,19>& values) noexcept {
    if(at>b.size()||b.size()-at<values.size()*4)return false;
    for(std::size_t i=0;i<values.size();++i)
        if(b[at+4*i]!=values[i]||b[at+4*i+1]||b[at+4*i+2]||b[at+4*i+3])return false;
    return true;
}
inline void apply(std::vector<unsigned char>& b) {
    if(b.size()!=movie_fix::image_size||!matches(b,defaults_at,original)||!matches(b,initial_at,original))
        throw std::runtime_error("US 1.3 keyboard defaults layout mismatch");
    for(std::size_t i=0;i<modern.size();++i) {
        b[defaults_at+4*i]=modern[i];b[initial_at+4*i]=modern[i];
    }
}
}
