#include "native_fps_trial.h"
#include <fstream>
#include <iterator>

int main(int argc,char** argv) {
    using namespace native_fps_trial;
    static_assert(!supported(29)&&supported(30)&&supported(60)&&supported(120)&&!supported(121));
    std::vector<unsigned char> baseline(movie_fix::image_size,0xcc);
    if(argc==2) {
        std::ifstream in(argv[1],std::ios::binary);
        baseline.assign(std::istreambuf_iterator<char>(in),{});
        if(baseline.size()!=movie_fix::image_size)return 1;
    } else {
        std::copy(loop.begin(),loop.end(),baseline.begin()+loop_at);
        std::copy(original.begin(),original.end(),baseline.begin()+threshold_at);
    }
    for(unsigned fps:{30u,60u,120u}) {
        auto image=baseline,expected=baseline;
        const std::array<unsigned char,4> bytes=fps==30?
            std::array<unsigned char,4>{0x89,0x88,0x08,0x3d}:fps==60?
            std::array<unsigned char,4>{0x89,0x88,0x88,0x3c}:original;
        std::copy(bytes.begin(),bytes.end(),expected.begin()+threshold_at);
        native_fps_trial::apply(image,fps);
        if(image!=expected)return 2;
    }
    for(unsigned fps:{0u,29u,121u,240u}) {
        auto image=baseline;
        try{native_fps_trial::apply(image,fps);return 3;}catch(const std::runtime_error&){}
        if(image!=baseline)return 4;
    }
    for(size_t offset:{loop_at,loop_at+25,threshold_at}) {
        auto image=baseline;
        image[offset]^=1;
        auto expected=image;
        try{native_fps_trial::apply(image,60);return 5;}catch(const std::runtime_error&){}
        if(image!=expected)return 6;
    }
    return 0;
}
