#pragma once
#include <cstdint>
#include <vector>
#include <stdexcept>
#include <cstring>
#include <zlib.h>

namespace screenshot {
using Bytes=std::vector<unsigned char>;
inline void be32(Bytes& dst,std::uint32_t n) {
    for(int s=24;s>=0;s-=8)dst.push_back(static_cast<unsigned char>(n>>s));
}
inline void chunk(Bytes& dst,const char* type,const Bytes& data) {
    be32(dst,static_cast<std::uint32_t>(data.size()));
    const auto at=dst.size();
    dst.insert(dst.end(),type,type+4);
    dst.insert(dst.end(),data.begin(),data.end());
    be32(dst,static_cast<std::uint32_t>(crc32(0,dst.data()+at,static_cast<uInt>(4+data.size()))));
}
// Top-down 32-bit GDI BGRX pixels to lossless RGB PNG; no alpha channel,
// external program, image metadata or dependence on a system PNG codec.
inline Bytes encode_png(const unsigned char* pixels,unsigned w,unsigned h) {
    if(!pixels||!w||!h||w>8192||h>8192||std::uint64_t(w)*h>16777216)
        throw std::invalid_argument("invalid screenshot dimensions");
    const auto row=std::size_t(w)*3+1;
    Bytes raw(row*h);
    for(unsigned y=0;y<h;++y) {
        auto* dst=raw.data()+row*y+1;
        const auto* src=pixels+std::size_t(y)*w*4;
        for(unsigned x=0;x<w;++x,src+=4,dst+=3) {
            dst[0]=src[2];dst[1]=src[1];dst[2]=src[0];
        }
    }
    uLongf length=compressBound(static_cast<uLong>(raw.size()));
    Bytes compressed(length);
    if(compress2(compressed.data(),&length,raw.data(),static_cast<uLong>(raw.size()),1)!=Z_OK)
        throw std::runtime_error("PNG compression failed");
    compressed.resize(length);
    Bytes png{137,80,78,71,13,10,26,10},ihdr;
    be32(ihdr,w);be32(ihdr,h);
    ihdr.insert(ihdr.end(),{8,2,0,0,0});
    chunk(png,"IHDR",ihdr);chunk(png,"IDAT",compressed);chunk(png,"IEND",{});
    return png;
}
// Top-down D3D8 X8R8G8B8/A8R8G8B8 surface, respecting pitch.
inline Bytes pack_bgrx(const void* pixels,int pitch,unsigned w,unsigned h) {
    if(!pixels||!w||!h||w>8192||h>8192||std::uint64_t(w)*h>16777216||
       pitch<=0||std::uint64_t(pitch)<std::uint64_t(w)*4)
        throw std::invalid_argument("invalid screenshot surface");
    const auto row=std::size_t(w)*4;
    Bytes result(row*h);
    for(unsigned y=0;y<h;++y)
        std::memcpy(result.data()+std::size_t(y)*row,
            static_cast<const unsigned char*>(pixels)+std::size_t(y)*pitch,row);
    return result;
}
inline bool contained(long l,long t,long r,long b,long ml,long mt,long mr,long mb) noexcept {
    return l<r&&t<b&&l>=ml&&t>=mt&&r<=mr&&b<=mb;
}
inline bool all_black(const unsigned char* pixels,unsigned w,unsigned h) noexcept {
    if(!pixels||!w||!h||w>8192||h>8192||std::uint64_t(w)*h>16777216)return true;
    const auto count=std::size_t(w)*h*4;
    for(std::size_t i=0;i<count;i+=4)
        if(pixels[i]||pixels[i+1]||pixels[i+2])return false;
    return true;
}
class Key {
    bool armed=false;
public:
    bool sample(bool focused,bool down) noexcept {
        if(!focused){armed=false;return false;}
        if(!down){armed=true;return false;}
        const bool fire=armed;armed=false;return fire;
    }
};
}
