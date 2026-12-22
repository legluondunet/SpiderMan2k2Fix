#pragma once
#include <cstddef>
#include <cstdint>

namespace keyboard_capture {
// US 1.3 MENU.SXL: assignments to controller_setup's waiting-for-key
// flag (+0xc4). The caller must first authenticate the full menu script.
// Both keyboard pages use the same flag but have separate assignments.
enum class Marker { none, begin, end };
constexpr Marker marker(std::size_t offset, std::uint32_t bits) noexcept {
    if(bits==0x3f800000u&&(offset==112798||offset==114312))
        return Marker::begin;
    if(bits==0u&&(offset==84734||offset==93186||offset==93560||
                 offset==93890||offset==111684||offset==113906))
        return Marker::end;
    return Marker::none;
}

// A fresh east press from the selected, neutral-armed controller requests
// exactly one native Escape edge. No synthesized key is sent outside capture.
struct Policy {
    bool active=false,armed=false,pending=false;
    std::uint32_t owner=0;
    void reset_input() noexcept { owner=0;armed=false;pending=false; }
    void set(bool waiting) noexcept {
        if(active==waiting)return;
        active=waiting;reset_input();
    }
    void update(std::uint32_t id,bool east) noexcept {
        if(!active||!id) {reset_input();return;}
        if(id!=owner){reset_input();owner=id;}
        if(!east){armed=true;return;}
        if(armed){armed=false;pending=true;}
    }
    bool take() noexcept {
        if(!active||!pending)return false;
        pending=false;return true;
    }
};
}
