#pragma once
#include "script_index.h"
#include <algorithm>
#include <vector>

namespace screenshot_font_asset {
// The locally installed US menu archive contains this original atlas.
// Only read the entry; never unpack it to disk or ship its pixel data.
inline constexpr unsigned extent=512,row_bytes=extent*4,pixel_bytes=row_bytes*extent;
inline std::vector<unsigned char> read_atlas(std::istream& in,std::uint64_t size) {
    for(const auto& item:script_index::index(in,size)) {
        if(script_index::lower(item.name)!="chiselwide 36px.tga")continue;
        if(item.size<18+pixel_bytes||item.size>18+pixel_bytes+4096)return {};
        std::array<unsigned char,18> h{};
        script_index::read_at(in,item.offset,reinterpret_cast<char*>(h.data()),h.size());
        // Uncompressed BGRA 512x512, no color map or image ID,
        // eight alpha bits, left-to-right, either vertical origin.
        if(h[0]!=0||h[1]!=0||h[2]!=2||h[12]!=0||h[13]!=2||
            h[14]!=0||h[15]!=2||h[16]!=32||(h[17]!=8&&h[17]!=40))return {};
        std::vector<unsigned char> pixels(pixel_bytes);
        script_index::read_at(in,item.offset+18,reinterpret_cast<char*>(pixels.data()),pixels.size());
        if(!(h[17]&32))for(unsigned y=0;y<extent/2;++y) {
            auto a=pixels.begin()+std::size_t(y)*row_bytes;
            auto b=pixels.begin()+std::size_t(extent-1-y)*row_bytes;
            std::swap_ranges(a,a+row_bytes,b);
        }
        return pixels;
    }
    return {};
}
}
