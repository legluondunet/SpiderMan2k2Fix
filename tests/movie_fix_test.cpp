#include "movie_fix.h"
int main() {
    using namespace movie_fix;
    static_assert(enabled(Policy::automatic,true));
    static_assert(!enabled(Policy::automatic,false));
    static_assert(!enabled(Policy::disabled,true) && !enabled(Policy::disabled,false));
    static_assert(enabled(Policy::forced,true) && enabled(Policy::forced,false));
    std::vector<unsigned char> data(image_size,0x55);
    std::copy(original.begin(),original.end(),data.begin()+offset);
    auto before=data;
    apply(data);
    if(!std::equal(replacement.begin(),replacement.end(),data.begin()+offset))return 1;
    if(!std::equal(data.begin(),data.begin()+offset,before.begin()))return 2;
    if(!std::equal(data.begin()+offset+48,data.end(),before.begin()+offset+48))return 3;
    if(!std::equal(data.begin()+offset,data.begin()+offset+9,before.begin()+offset))return 4;
    try{apply(data);return 5;}catch(const std::runtime_error&){}
    before[offset]^=1;
    try{apply(before);return 6;}catch(const std::runtime_error&){}
    before.resize(10);
    try{apply(before);return 7;}catch(const std::runtime_error&){}
    return 0;
}
