#pragma once
#include <string_view>
#include <cstdint>
namespace loading_settings {
inline constexpr unsigned default_tips_ms=5000,default_wait_ms=2500,max_ms=30000;
struct Settings {
    unsigned tips_ms=default_tips_ms,wait_ms=default_wait_ms;
    constexpr unsigned duration(bool tip) const noexcept {return tip?tips_ms:wait_ms;}
};
// Both launcher INI and runtime child values use decimal integer milliseconds.
// Reject invalid text; zero restores native timing, not zero loading time.
inline bool parse(std::wstring_view text,unsigned& result) noexcept {
    if(text.empty()||text.size()>5)return false;
    unsigned value=0;
    for(wchar_t ch:text) {
        if(ch<L'0'||ch>L'9')return false;
        value=value*10+unsigned(ch-L'0');
    }
    if(value>max_ms)return false;
    result=value;return true;
}
}
