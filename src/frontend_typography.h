#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string_view>

namespace frontend_typography {
// Read-only recognition of the exact US 1.3 MENU.SXL and native
// layout functions, independent of the gameplay script plan.
inline constexpr std::size_t script_size=238394,function_size=78;
inline constexpr std::string_view script_sha="dc4af947270272c3c76ad04938bb423105041433b3ef83457d71a7c2506bbbfd";
struct Target {const char* name;std::size_t offset;std::string_view sha;};
inline constexpr std::array<Target,2> targets{{
    {"set_vibe_widget_width",193064,"49b1f270d34cae2741830b8b24995be79721b9c898373ccfc9375fec4cd8be68"},
    {"scale_to_width",194222,"3d426fdb317f09b3fc04b660056b99c015bd41899a251790e84628d1582b7326"}
}};
inline constexpr std::array<unsigned char,6> original_literal{0x01,0x1d,0xb3,0x3f,0x33,0x33};
inline constexpr std::array<std::size_t,3> native_calls{14,24,62};
// The original dialog multipliers must remain untouched. Only
// authenticate these operands; native global scaling owns typography.
inline constexpr std::size_t dialog_constructor=192756;
struct DialogOperand {std::size_t offset;std::array<unsigned char,6> original;};
inline constexpr std::array<DialogOperand,2> dialog_operands{{
    {dialog_constructor+176,{0x01,0x16,0x80,0x3f,0x00,0x00}},
    {dialog_constructor+196,{0x01,0x16,0xb3,0x3f,0x33,0x33}}
}};
inline bool dialog_operands_match(const unsigned char* data,std::size_t size) {
    if(!data||size!=script_size)return false;
    for(const auto& operand:dialog_operands)
        if(!std::equal(operand.original.begin(),operand.original.end(),data+operand.offset))return false;
    return true;
}
struct Guard {
    std::uintptr_t address=0;
    std::array<unsigned char,function_size> original{};
    bool matches(const std::array<unsigned char,function_size>& current) const noexcept {
        if(!address)return false;
        for(std::size_t i=0;i<function_size;++i) {
            bool linked=false;
            for(auto at:native_calls)if(i>=at+2&&i<at+6)linked=true;
            if(!linked&&original[i]!=current[i])return false;
        }
        return true;
    }
};
struct Plan {
    bool armed=false;
    std::array<Guard,targets.size()> guards{};
    void clear() noexcept {armed=false;for(auto& guard:guards)guard.address=0;}
    template<class Hash>
    bool prepare(const unsigned char* data,std::size_t size,std::uintptr_t base,
                 std::string_view digest,Hash hash) {
        clear();
        if(!data||size!=script_size||!base||digest!=script_sha||
           base>std::numeric_limits<std::uintptr_t>::max()-size)return false;
        for(std::size_t i=0;i<targets.size();++i) {
            const auto& t=targets[i];
            if(t.offset>size||function_size>size-t.offset)return false;
            const auto* p=data+t.offset;
            if(hash(p,function_size)!=t.sha||
               !std::equal(original_literal.begin(),original_literal.end(),p))return false;
            for(auto at:native_calls)if(p[at]!=0x0a||p[at+1]!=0x04)return false;
            std::copy_n(p,function_size,guards[i].original.begin());
            guards[i].address=base+t.offset;
        }
        armed=true;return true;
    }
};
}
