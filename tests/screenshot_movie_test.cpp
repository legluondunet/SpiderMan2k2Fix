#ifdef NDEBUG
#undef NDEBUG
#endif
#include "movie_present_patch.h"
#include "screenshot_font_asset.h"
#include <cassert>
#include <cstring>
#include <sstream>

static void put(std::string& b,std::size_t at,std::uint32_t n) {
    for(unsigned i=0;i<4;++i)b[at+i]=char(n>>(8*i));
}
static std::string package(bool top) {
    using namespace screenshot_font_asset;
    // Synthetic one-entry package; no original game data.
    constexpr unsigned payload=18+pixel_bytes,base=12+48;
    std::string b(base+payload,'\0');
    put(b,0,8);put(b,4,1);put(b,8,payload);
    std::memcpy(&b[12],"CHISELWIDE 36PX.TGA",19);
    put(b,12+40,payload);
    b[base+2]=2;b[base+13]=2;b[base+15]=2;b[base+16]=32;b[base+17]=top?40:8;
    b[base+18]=char(0x12);
    b[base+18+(extent-1)*row_bytes]=char(0x34);
    return b;
}
int main() {
    using namespace movie_present_patch;
    constexpr std::size_t bridge=0x402800;
    std::vector<unsigned char> image(bridge+38,0xcc);
    std::copy(original.begin(),original.end(),image.begin()+at);
    auto invalid=image;
    invalid[at+6]^=1;
    assert(!apply(invalid,bridge)&&invalid[at+9]==original[9]);
    assert(apply(image,bridge)&&!matches(image));
    assert(std::equal(arguments.begin(),arguments.end(),image.begin()+at));
    assert(image[at+9]==0xe8&&image[at+14]==0xcc);
    const auto rel=script_index::le(image.data()+at+10);
    assert(at+14+rel==bridge);
    for(bool top:{false,true}) {
        auto b=package(top);
        std::istringstream in(b);
        auto p=screenshot_font_asset::read_atlas(in,b.size());
        assert(p.size()==screenshot_font_asset::pixel_bytes);
        assert(p.front()==(top?0x12:0x34));
        assert(p[(screenshot_font_asset::extent-1)*screenshot_font_asset::row_bytes]==(top?0x34:0x12));
        b[12+48+16]=24;
        std::istringstream invalid(b);
        assert(screenshot_font_asset::read_atlas(invalid,b.size()).empty());
    }
    auto missing=package(true);missing[12]='X';
    std::istringstream other(missing);
    assert(screenshot_font_asset::read_atlas(other,missing.size()).empty());
}
