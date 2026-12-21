#pragma once
#include <array>
#include <cstdint>
#include <string_view>
#include "vibration_observation.h"
namespace vibration_settings {
inline constexpr wchar_t section[]=L"Features",key[]=L"Vibration";
inline bool parse(std::wstring_view text,unsigned& value) noexcept {
    if(text==L"0"){value=0;return true;}
    if(text==L"1"){value=1;return true;}
    return false;
}
struct Preference {
    unsigned value=1;
    bool ready=false,menu_pending=false;
    std::uint64_t deadline=0;
    void arm(std::uint64_t now) noexcept {menu_pending=ready;deadline=now+2000;}
    void cancel() noexcept {menu_pending=false;}
    // A native VIBRATION assignment is persisted only following the
    // authenticated control menu's disable callback. Constructor and other
    // assignments must use the master preference, even after level reloads.
    template<class Save>
    unsigned assign(bool menu,std::uint32_t requested,std::uint64_t now,Save save) noexcept {
        if(!ready)return requested;
        if(menu&&menu_pending&&now<=deadline) {
            menu_pending=false;
            if(requested<=1&&requested!=value&&save(requested))value=requested;
        }
        return value;
    }
};
struct StoreSite {std::uint32_t address;std::array<std::uint8_t,6> original;std::uint8_t kind;};
// The two exact stores to game-info VIBRATION. The constructor uses
// EBP/EDX, the named-script setter uses EDI/EAX. Preserve both registers.
inline constexpr std::array<StoreSite,2> stores{{
    {0x5ccaa6,{0x89,0x95,0xdc,0x14,0,0},0},
    {0x5d6ae0,{0x89,0x87,0xdc,0x14,0,0},1}
}};
using StoreStub=std::array<std::uint8_t,60>;
inline StoreStub store_stub(std::uint32_t at,std::uint32_t helper,const StoreSite& site) noexcept {
    // Read original source/destination from pushad frame, call helper with
    // (kind,value); store returned master in the original game-info field.
    // The full integer and FP context is restored before native continuation.
    StoreStub code{
        0x9c,0x60,0x8b,0xec,
        0x81,0xec,0x10,0x02,0,0,0x83,0xe4,0xf0,
        0x0f,0xae,0x04,0x24,0xdb,0xe3,0xfc,
        0x83,0xec,0x08,
        0xff,0x75,static_cast<std::uint8_t>(site.kind?0x1c:0x14),
        0x6a,site.kind,
        0xb8,0,0,0,0,0xff,0xd0,
        0x8b,0x4d,static_cast<std::uint8_t>(site.kind?0x00:0x08),
        0x89,0x81,0xdc,0x14,0,0,
        0x83,0xc4,0x10,0x0f,0xae,0x0c,0x24,
        0x8b,0xe5,0x61,0x9d,
        0xe9,0,0,0,0
    };
    vibration_observation::put(code.data()+29,helper);
    vibration_observation::put(code.data()+56,site.address+6-(at+60));
    return code;
}
}
