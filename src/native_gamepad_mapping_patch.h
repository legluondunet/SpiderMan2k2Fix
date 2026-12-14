#pragma once
#include "movie_fix.h"
namespace native_gamepad_mapping_patch {
// US 1.3: native device-specific logical control -> object index lookup.
// The original selector handles mouse (type 2) and keyboard (type 3)
// before reaching the joystick (type 4) path. Its existing unsupported
// control path returns -1 (no object index). Use that path for type 4 too.
// This isolates native mapped controller actions; it does NOT remove the
// DirectInput device, alter calibration, or suppress the native poll.
inline constexpr std::size_t selector_at=0x4218e0,branch_at=0x4218f9,unsupported_at=0x421a03;
inline constexpr std::array<unsigned char,31> selector{{
    0x57,0x8b,0xf9,0x33,0xc0,0x8a,0x47,0x40,0x83,0xe8,0x02,
    0x0f,0x84,0xa2,0x02,0,0,0x48,0x0f,0x84,0x8a,0x02,0,0,0x48,
    0x0f,0x85,0x04,0x01,0,0
}};
inline constexpr std::array<unsigned char,7> unsupported{{0x83,0xc8,0xff,0x5f,0xc2,0x04,0}};
inline constexpr std::array<unsigned char,6> bypass{{0xe9,0x05,0x01,0,0,0x90}};
inline void apply(std::vector<unsigned char>& b) {
    if(b.size()!=movie_fix::image_size||
       !std::equal(selector.begin(),selector.end(),b.begin()+selector_at)||
       !std::equal(unsupported.begin(),unsupported.end(),b.begin()+unsupported_at))
        throw std::runtime_error("US 1.3 native gamepad mapping trial layout mismatch");
    std::copy(bypass.begin(),bypass.end(),b.begin()+branch_at);
}
}
