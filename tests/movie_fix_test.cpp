#include "movie_fix.h"
#include "hd_test.h"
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
    std::vector<unsigned char> hd(image_size,0x55);
    std::copy(hd_test::width_old.begin(),hd_test::width_old.end(),hd.begin()+hd_test::width_at);
    std::copy(hd_test::height_old.begin(),hd_test::height_old.end(),hd.begin()+hd_test::height_at);
    auto baseline=hd;
    try{hd_test::apply(hd,{3840,2160});return 8;}catch(const std::runtime_error&){}
    if(hd!=baseline)return 9;
    hd_test::apply(hd,{1920,1080});
    const std::array<unsigned char,4> w{0x80,0x07,0,0},h{0x38,0x04,0,0};
    std::copy(w.begin(),w.end(),baseline.begin()+hd_test::width_at+1);
    std::copy(h.begin(),h.end(),baseline.begin()+hd_test::height_at+1);
    if(hd!=baseline)return 10;
    try{hd_test::apply(hd,{1280,720});return 11;}catch(const std::runtime_error&){}
    return 0;
}
