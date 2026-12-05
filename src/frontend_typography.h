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
