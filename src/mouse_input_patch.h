#pragma once
#include "movie_fix.h"
namespace mouse_input_patch {
// Exact official US 1.3, preferred image base 0x400000.
// The native constructor maps device type 2 to internal type 10 and
// 20-byte DIMOUSESTATE2, type 3 to keyboard (256), type 4 to joystick
// (272). At the common poll, both buffers have already been allocated
// and copied. Do not remove the mouse device or alter other devices.
inline constexpr std::size_t poll_at=0x4224d5, cave=0x420430;
inline constexpr std::size_t absolute_at=0x422255;
inline constexpr std::array<unsigned char,6> original{0x8b,0x8d,0x90,0x02,0,0};
inline constexpr std::array<unsigned char,6> branch{0xe9,0x56,0xdf,0xff,0xff,0x90};
inline constexpr std::array<unsigned char,6> absolute_original{0x0f,0x85,0xa4,0,0,0};
inline constexpr std::array<unsigned char,6> absolute_branch{0xe9,0xa5,0,0,0,0x90};
// For the verified mouse type and size, zero current and previous state
// (3 LONG relative axes, 8 button bytes), then continue native conversion.
// No COM polling or reacquire for that device in this path. For every
// other type/size execute the displaced MOV and resume the original code.
// Absolute position query now uses the existing native axis-value path
// instead of the two GetCursorPos paths; no system cursor hooks.
inline constexpr std::array<unsigned char,59> thunk{{
    0x83,0x7d,0x04,0x0a,0x75,0x2a,
    0x83,0xbd,0x8c,0x02,0,0,0x14,0x75,0x21,
    0x8b,0xbd,0x90,0x02,0,0,0x31,0xc0,0xb9,0x05,0,0,0,0xf3,0xab,
    0x8b,0xbd,0x94,0x02,0,0,0xb9,0x05,0,0,0,0xf3,0xab,
    0xe9,0xf5,0x20,0,0,
    0x8b,0x8d,0x90,0x02,0,0,0xe9,0x70,0x20,0,0
}};
// Experimental SDL-only joystick polling. The constructor inventory
// identifies 272-byte DIJOYSTATE2, distinct from the 256-byte keyboard
// and 20-byte mouse. The existing mapping isolation remains necessary.
// Skip only the common COM poll/reacquire path; clear both joystick
// buffers (8 axis/slider DWORDs, 4 centered POV DWORDs, 56 DWORDs of
// buttons/extended axes). Continue through the original conversion.
// Zero axes here are raw values, not a calibration override. Native
// joystick mapping is already disabled; actual menu behavior needs testing.
// All relative destinations are within the original .text section.
inline constexpr std::array<unsigned char,118> joystick_thunk{{
    0x81,0xbd,0x8c,0x02,0,0,0x10,0x01,0,0,0x74,0x3b,
    0x83,0x7d,0x04,0x0a,0x75,0x2a,0x83,0xbd,0x8c,0x02,0,0,0x14,0x75,0x21,
    0x8b,0xbd,0x90,0x02,0,0,0x31,0xc0,0xb9,0x05,0,0,0,0xf3,0xab,
    0x8b,0xbd,0x94,0x02,0,0,0xb9,0x05,0,0,0,0xf3,0xab,
    0xe9,0xe9,0x20,0,0,0x8b,0x8d,0x90,0x02,0,0,0xe9,0x64,0x20,0,0,
    0x8b,0xbd,0x90,0x02,0,0,0xe8,0x10,0,0,0,
    0x8b,0xbd,0x94,0x02,0,0,0xe8,0x05,0,0,0,
    0xe9,0xc3,0x20,0,0,0x31,0xc0,0x6a,0x08,0x59,0xf3,0xab,
    0x48,0x6a,0x04,0x59,0xf3,0xab,0x40,0x6a,0x38,0x59,0xf3,0xab,0xc3
}};
// Extend the already guarded mouse cave only when the entire additional
// span is still INT3 padding. Otherwise leave the validated mouse patch
// and native joystick poll unchanged; report the blocked trial.
inline bool isolate_joystick_poll(std::vector<unsigned char>& b) {
    if(b.size()!=movie_fix::image_size||
       !std::equal(branch.begin(),branch.end(),b.begin()+poll_at)||
       !std::equal(thunk.begin(),thunk.end(),b.begin()+cave)||
       !std::all_of(b.begin()+cave+thunk.size(),b.begin()+cave+joystick_thunk.size(),
           [](unsigned char v){return v==0xcc;}))return false;
    std::copy(joystick_thunk.begin(),joystick_thunk.end(),b.begin()+cave);
    return true;
}
inline constexpr std::array<unsigned char,10> mouse_constructor{{
    0xc7,0x85,0x8c,0x02,0,0,0x14,0,0,0
}};
// Validate every original instruction and the padding before writing
// anything. The caller has already checked the complete original SHA.
inline void apply(std::vector<unsigned char>& b) {
    if(b.size()!=movie_fix::image_size||
       !std::equal(original.begin(),original.end(),b.begin()+poll_at)||
       !std::equal(absolute_original.begin(),absolute_original.end(),b.begin()+absolute_at)||
       !std::equal(mouse_constructor.begin(),mouse_constructor.end(),b.begin()+0x420f33)||
       !std::all_of(b.begin()+cave,b.begin()+cave+thunk.size(),[](unsigned char v){return v==0xcc;}))
        throw std::runtime_error("US 1.3 mouse input trial layout mismatch");
    constexpr std::array<unsigned char,7> mouse_type{0xc7,0x45,0x04,0x0a,0,0,0};
    if(!std::equal(mouse_type.begin(),mouse_type.end(),b.begin()+0x420f45))
        throw std::runtime_error("US 1.3 mouse device type mismatch");
    std::copy(thunk.begin(),thunk.end(),b.begin()+cave);
    std::copy(branch.begin(),branch.end(),b.begin()+poll_at);
    std::copy(absolute_branch.begin(),absolute_branch.end(),b.begin()+absolute_at);
}
}
