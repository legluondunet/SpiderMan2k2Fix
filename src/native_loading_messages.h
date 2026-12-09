#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace native_loading_messages {
struct Phase {std::string_view prefix, id;};
inline constexpr std::array<Phase,6> phases{{
    {"Pre-level-stash load time: ","pre_level_stash"},
    {"Post-level-stash load time: ","post_level_stash"},
    {"Pre-load-scene load time: ","pre_load_scene"},
    {"Post-load-scene load time: ","post_load_scene"},
    {"load_this_level 1 load time: ","load_this_level_1"},
    {"Level load time: ","level"}
}};
struct Message {
    bool valid=false;
    std::size_t phase=0;
    std::uint64_t microseconds=0;
};
// Accept only the six observed native format strings after %f expansion.
// No arbitrary debug output, paths, multiline payloads or locale-dependent parsing.
inline Message parse(std::string_view line) noexcept {
    while(!line.empty()&&(line.back()=='\0'||line.back()=='\r'||line.back()=='\n'))line.remove_suffix(1);
    for(std::size_t phase=0;phase<phases.size();++phase) {
        const auto prefix=phases[phase].prefix;
        constexpr std::string_view suffix=" seconds";
        if(line.size()<=prefix.size()+suffix.size()||
           line.substr(0,prefix.size())!=prefix||
           line.substr(line.size()-suffix.size())!=suffix)continue;
        auto number=line.substr(prefix.size(),line.size()-prefix.size()-suffix.size());
        const auto dot=number.find('.');
        if(dot==0||dot==std::string_view::npos||dot>6||number.size()-dot-1!=6)return {};
        std::uint64_t seconds=0,fraction=0;
        for(std::size_t i=0;i<dot;++i) {
            if(number[i]<'0'||number[i]>'9')return {};
            seconds=seconds*10+unsigned(number[i]-'0');
        }
        for(std::size_t i=dot+1;i<number.size();++i) {
            if(number[i]<'0'||number[i]>'9')return {};
            fraction=fraction*10+unsigned(number[i]-'0');
        }
        return {true,phase,seconds*1000000+fraction};
    }
    return {};
}
}
