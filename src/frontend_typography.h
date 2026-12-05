#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string_view>

namespace frontend_typography {
// This experiment is independent of the gameplay pause plan. Only the
// exact observed US 1.3 MENU.SXL can authorize these two replacements.
inline constexpr std::size_t script_size=238394,function_size=78;
inline constexpr std::string_view script_sha="dc4af947270272c3c76ad04938bb423105041433b3ef83457d71a7c2506bbbfd";
inline constexpr std::uint32_t original_bits=0x3fb33333,replacement_bits=0x3fe8f5c3; // 1.4 -> 1.82
struct Target {const char* name;std::size_t offset;std::string_view sha;};
inline constexpr std::array<Target,2> targets{{
    {"set_vibe_widget_width",193064,"49b1f270d34cae2741830b8b24995be79721b9c898373ccfc9375fec4cd8be68"},
    {"scale_to_width",194222,"3d426fdb317f09b3fc04b660056b99c015bd41899a251790e84628d1582b7326"}
}};
inline constexpr std::array<unsigned char,6> original_literal{0x01,0x1d,0xb3,0x3f,0x33,0x33};
inline constexpr std::array<std::size_t,3> native_calls{14,24,62};
// Exact US 1.3 dialog constructor: the shared normal/selected
// scale multipliers are immediate arithmetic operands, not float pushes.
// Adjust only these two values in an opt-in loaded resource. The native
// widget measurement and window sizing routines remain responsible for layout.
inline constexpr std::size_t dialog_constructor=192756,dialog_constructor_size=308;
inline constexpr std::string_view dialog_constructor_sha="5e18440672b2b4e9606d7909242e904ef92270ca39e7805b71bf834a60313307";
inline constexpr std::string_view dialog_scaled_sha="2649f482de48923f4af6c29bfb256619aacf3a35751ba261b5dd0fca5f9b0081";
struct DialogOperand {std::size_t offset;std::array<unsigned char,6> original,scaled;};
inline constexpr std::array<DialogOperand,2> dialog_operands{{
    {dialog_constructor+176,{0x01,0x16,0x80,0x3f,0x00,0x00},{0x01,0x16,0xb3,0x3f,0x33,0x33}},
    {dialog_constructor+196,{0x01,0x16,0xb3,0x3f,0x33,0x33},{0x01,0x16,0xfa,0x3f,0x48,0xe1}}
}}; // 1.0 -> 1.4; 1.4 -> 1.96
inline bool dialog_operands_match(const unsigned char* data,std::size_t size,bool scaled) {
    if(!data||size!=script_size)return false;
    for(const auto& operand:dialog_operands) {
        const auto& expected=scaled?operand.scaled:operand.original;
        if(!std::equal(expected.begin(),expected.end(),data+operand.offset))return false;
    }
    return true;
}
template<class Hash>
bool scale_dialog_copy(unsigned char* data,std::size_t size,std::string_view digest,Hash hash) {
    if(digest!=script_sha||!dialog_operands_match(data,size,false)||
       hash(data+dialog_constructor,dialog_constructor_size)!=dialog_constructor_sha)return false;
    for(const auto& operand:dialog_operands)
        std::copy(operand.scaled.begin()+2,operand.scaled.end(),data+operand.offset+2);
    if(hash(data,size)==dialog_scaled_sha)return true;
    for(const auto& operand:dialog_operands)
        std::copy(operand.original.begin()+2,operand.original.end(),data+operand.offset+2);
    return false;
}
template<class Hash>
bool normalize_dialog_copy(unsigned char* data,std::size_t size,std::string_view digest,Hash hash) {
    if(digest!=dialog_scaled_sha||!dialog_operands_match(data,size,true))return false;
    for(const auto& operand:dialog_operands)
        std::copy(operand.original.begin()+2,operand.original.end(),data+operand.offset+2);
    if(hash(data,size)==script_sha&&hash(data+dialog_constructor,dialog_constructor_size)==dialog_constructor_sha)return true;
    for(const auto& operand:dialog_operands)
        std::copy(operand.scaled.begin()+2,operand.scaled.end(),data+operand.offset+2);
    return false;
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
enum class Status {unrelated,applied,original_value,unreadable,function_changed};
struct Decision {std::uint32_t bits;std::size_t target;Status status;};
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
    template<class Read>
    Decision choose(std::uintptr_t ip,std::uint32_t bits,Read read) const noexcept {
        if(!armed)return {bits,0,Status::unrelated};
        for(std::size_t i=0;i<guards.size();++i) {
            const auto& g=guards[i];
            if(ip!=g.address)continue;
            if(bits!=original_bits)return {bits,i,Status::original_value};
            std::array<unsigned char,function_size> current{};
            if(!read(g.address,current.data(),current.size()))return {bits,i,Status::unreadable};
            if(!g.matches(current))return {bits,i,Status::function_changed};
            return {replacement_bits,i,Status::applied};
        }
        return {bits,0,Status::unrelated};
    }
};
}
