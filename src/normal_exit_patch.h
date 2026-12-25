#pragma once
#include "movie_fix.h"

namespace normal_exit_patch {
// Official US 1.3 WinMain normal shutdown epilogue (VA 0x82ef1f).
// The engine can leave its main loop before receiving WM_QUIT, so the
// native return of MSG.wParam can be an unrelated keyboard/window value.
// Keep cleanup, stack restoration, and all other termination paths intact.
inline constexpr std::size_t signature_at=0x42ef1f,return_at=0x42ef28;
inline constexpr std::array<unsigned char,24> signature{
    0x55,0xff,0x15,0x9c,0x98,0x8a,0x01,0x5f,0x5e,
    0x8b,0x44,0x24,0x4c, // mov eax,[esp+0x4c] (MSG.wParam)
    0x5d,0x5b,0x81,0xc4,0xfc,0x01,0x00,0x00,0xc2,0x10,0x00};
inline constexpr std::array<unsigned char,4> replacement{
    0x31,0xc0,0x90,0x90}; // xor eax,eax; nop; nop

// The launcher verifies the original full-image SHA-256 before deriving
// a private image. Refuse any unexpected size or surrounding code.
inline void apply(std::vector<unsigned char>& image) {
    if(image.size()!=movie_fix::image_size||
       !std::equal(signature.begin(),signature.end(),image.begin()+signature_at))
        throw std::runtime_error("US 1.3 normal exit signature mismatch");
    std::copy(replacement.begin(),replacement.end(),image.begin()+return_at);
}
}
