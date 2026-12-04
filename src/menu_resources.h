#pragma once
#include <array>
#include <cstdint>
#include <istream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace menu_resources {
// Read-only literal discovery, not an archive decoder. Never export asset
// bytes or infer that a match is an actual script entry.
inline constexpr std::array<std::string_view,15> markers{
    "common.sc","pause_menu","text_block_widget","blur_text_widget",
    "scroll_text_widget","vibe_text_block_widget","set_scale(num)",
    "wait_set_scale(num,num)","frontendfont","game paused","audio options",
    "restart level","combat controls","exit to menu","script_file:"
};
struct Hit {
    std::uint64_t count=0;
    std::array<std::uint64_t,8> first{};
    std::size_t stored=0;
};
struct Result {
    std::uint64_t bytes=0;
    std::array<Hit,markers.size()> hits{};
};
inline constexpr std::uint64_t max_bytes=512ull*1024*1024;
inline Result scan(std::istream& in,std::size_t block_size=1024*1024) {
    if(!block_size||block_size>4*1024*1024)throw std::runtime_error("Invalid scan block size");
    std::size_t longest=0;
    for(auto marker:markers)if(marker.size()>longest)longest=marker.size();
    std::vector<char> block(block_size);
    std::string pending;
    std::uint64_t base=0;
    Result out;
    for(;;) {
        in.read(block.data(),static_cast<std::streamsize>(block.size()));
        const auto n=in.gcount();
        if(in.bad()||(!in.eof()&&in.fail()))throw std::runtime_error("Package read error");
        if(n<0||std::uint64_t(n)>max_bytes-out.bytes)throw std::runtime_error("Package scan size limit exceeded");
        out.bytes+=std::uint64_t(n);
        for(std::streamsize i=0;i<n;++i) {
            char ch=block[static_cast<std::size_t>(i)];
            if(ch>='A'&&ch<='Z')ch=char(ch-'A'+'a');
            pending.push_back(ch);
        }
        const bool last=in.eof();
        // Keep enough suffix bytes for the longest marker to cross a
        // read boundary, and count only starts in the committed prefix.
        const std::size_t committed=last?pending.size():
            (pending.size()>=longest?pending.size()-longest+1:0);
        for(std::size_t i=0;i<markers.size();++i) {
            auto& hit=out.hits[i];
            std::size_t at=0;
            while((at=pending.find(markers[i],at))!=std::string::npos&&at<committed) {
                ++hit.count;
                if(hit.stored<hit.first.size())hit.first[hit.stored++]=base+at;
                ++at;
            }
        }
        base+=committed;
        pending.erase(0,committed);
        if(last)break;
    }
    return out;
}
}
