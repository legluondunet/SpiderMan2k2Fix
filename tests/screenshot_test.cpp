#include "screenshot.h"
#include <array>
#include <algorithm>
int main() {
    using namespace screenshot;
    Key key;
    if(key.sample(true,true)||key.sample(true,false)||!key.sample(true,true)||
       key.sample(true,true)||key.sample(false,false)||key.sample(true,true)||
       key.sample(true,false)||!key.sample(true,true))return 1;
    // Top-down 2x2 BGRX, with unrelated X bytes.
    const std::array<unsigned char,16> pixels{0,0,255,1,0,255,0,2,255,0,0,3,255,255,255,4};
    const auto png=encode_png(pixels.data(),2,2);
    const Bytes signature{137,80,78,71,13,10,26,10};
    if(png.size()<45||!std::equal(signature.begin(),signature.end(),png.begin()))return 2;
    auto read=[&](size_t p){return (std::uint32_t(png[p])<<24)|(std::uint32_t(png[p+1])<<16)|
        (std::uint32_t(png[p+2])<<8)|png[p+3];};
    if(read(8)!=13||std::memcmp(png.data()+12,"IHDR",4)||read(16)!=2||read(20)!=2||
       png[24]!=8||png[25]!=2)return 3;
    const auto n=read(33);
    if(n>png.size()-45||std::memcmp(png.data()+37,"IDAT",4))return 4;
    std::array<unsigned char,14> raw{};
    uLongf length=raw.size();
    if(uncompress(raw.data(),&length,png.data()+41,n)!=Z_OK||length!=raw.size())return 5;
    const std::array<unsigned char,14> expected{0,255,0,0,0,255,0,0,0,0,255,255,255,255};
    if(raw!=expected)return 6;
    for(size_t p=8;p<png.size();) {
        if(png.size()-p<12)return 7;
        const auto bytes=read(p);
        if(bytes>png.size()-p-12||read(p+8+bytes)!=crc32(0,png.data()+p+4,bytes+4))return 8;
        p+=12+bytes;
    }
    try{encode_png(pixels.data(),0,2);return 9;}catch(const std::invalid_argument&){}
    if(!contained(0,0,1920,1200,0,0,1920,1200)||
       !contained(-1920,0,0,1080,-1920,0,0,1080)||
       contained(-1,0,1919,1200,0,0,1920,1200)||
       contained(0,0,0,1200,0,0,1920,1200))return 10;
    std::array<unsigned char,8> black{0,0,0,255,0,0,0,255};
    if(!all_black(black.data(),2,1)||all_black(pixels.data(),2,2))return 11;
    black[6]=1;
    if(all_black(black.data(),2,1))return 12;
    const std::array<unsigned char,24> pitched{0,0,255,1,0,255,0,2,9,9,9,9,
        255,0,0,3,255,255,255,4,8,8,8,8};
    const auto packed=pack_bgrx(pitched.data(),12,2,2);
    if(packed!=Bytes(pixels.begin(),pixels.end()))return 13;
    if(encode_png(packed.data(),2,2)!=png)return 14;
    try{pack_bgrx(pitched.data(),7,2,2);return 15;}catch(const std::invalid_argument&){}
    return 0;
}
