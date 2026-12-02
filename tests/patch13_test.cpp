#include "patch13.h"
#include <iostream>
using Bytes=std::vector<unsigned char>;
static void put(Bytes& v,size_t at,std::uint32_t n) {
    for(unsigned i=0;i<4;++i)v[at+i]=static_cast<unsigned char>(n>>(i*8));
}
static std::uint32_t crc(const Bytes& b) {return crc32(0,b.data(),static_cast<uInt>(b.size()));}
static Bytes delta(const Bytes& old,const Bytes& output,const Bytes& controls,const Bytes& literals) {
    Bytes d(29);d[0]=1;
    put(d,5,crc(output));put(d,9,static_cast<unsigned>(output.size()));put(d,13,25);
    put(d,17,crc(old));put(d,21,static_cast<unsigned>(old.size()));put(d,25,static_cast<unsigned>(controls.size()));
    d.insert(d.end(),controls.begin(),controls.end());d.insert(d.end(),literals.begin(),literals.end());return d;
}
int main() {
    // Replace two source bytes, then copy 3 (compact).
    Bytes old{'a','b','c','d','e'}, expected{'X','Y','c','d','e'};
    auto d=delta(old,expected,{0x20},{'X','Y'});
    if(patch13::reconstruct(d,old,5,crc(expected))!=expected)return 1;
    // Signed relative seek: insert 1 byte without discarding input (offset -1).
    expected={'X','a','b','c','d','e'};
    d=delta(old,expected,{0x81,0x02,0x7f},{'X'});
    if(patch13::reconstruct(d,old,6,crc(expected))!=expected)return 2;
    // Extended literal count and terminal literal-only operation.
    old=Bytes(80,'a');expected=Bytes(70,'b');
    d=delta(old,expected,{0xc0,70,0x40},expected);
    if(patch13::reconstruct(d,old,70,crc(expected))!=expected)return 3;
    auto bad=[&](Bytes x,Bytes input=Bytes(80,'a')){
        try {patch13::reconstruct(x,input,70,crc(expected));}
        catch(const std::runtime_error&) {return true;}
        return false;
    };
    auto truncated=d;truncated.pop_back();if(!bad(truncated))return 4;
    auto extra=d;extra.push_back(0);if(!bad(extra))return 5;
    auto corrupt=old;corrupt[0]='z';if(!bad(d,corrupt))return 6;
    auto wrong=d;wrong.back()='c';if(!bad(wrong))return 7;
    std::int64_t total=0;unsigned pkgs=0,added=0;
    for(const auto& t:patch13::targets) {
        if(t.start>=t.end || t.end>patch13::installer_size)return 8;
        total+=std::int64_t(t.size)-t.old_size;pkgs+=t.differential;added+=!t.old_size;
    }
    if(total!=366369 || pkgs!=52 || added!=6)return 9;
    return 0;
}
