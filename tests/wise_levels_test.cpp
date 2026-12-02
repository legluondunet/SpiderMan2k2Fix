#include "wise_levels.h"
#include <algorithm>
#include <string>
int main() {
    // Raw DEFLATE stored block containing "abc", followed by CRC32 352441c2.
    const std::vector<unsigned char> sample{1,3,0,252,255,97,98,99,194,65,36,53};
    auto p=wise::decode(sample.data(),static_cast<unsigned>(sample.size()),3,0x352441c2u);
    if(std::string(p.begin(),p.end())!="abc") return 1;
    auto bad=[&](std::vector<unsigned char> b,unsigned size,std::uint32_t crc){
        try {wise::decode(b.data(),static_cast<unsigned>(b.size()),size,crc);}
        catch(const std::runtime_error&) {return true;}
        return false;
    };
    if(!bad(sample,2,0x352441c2u) || !bad(sample,4,0x352441c2u)) return 2;
    auto mutated=sample;mutated[5]^=1;
    if(!bad(mutated,3,0x352441c2u)) return 3;
    mutated=sample;mutated.back()^=1;
    if(!bad(mutated,3,0x352441c2u)) return 4;
    mutated=sample;mutated.insert(mutated.begin()+8,0);
    if(!bad(mutated,3,0x352441c2u)) return 5;
    std::uint64_t sum=0;
    unsigned previous=0;
    for(const auto& l:wise::levels) {
        if(l.start<previous || l.start>=l.end || l.end>wise::setup_size) return 6;
        previous=l.end;sum+=l.size;
    }
    return sum==wise::extra_bytes?0:7;
}
