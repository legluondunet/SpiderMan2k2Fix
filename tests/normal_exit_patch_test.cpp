#include "normal_exit_patch.h"
int main() {
    using namespace normal_exit_patch;
    std::vector<unsigned char> image(movie_fix::image_size,0xcc);
    std::copy(signature.begin(),signature.end(),image.begin()+signature_at);
    const auto original=image;
    auto expected=original;
    expected[0x42ef28]=0x31;expected[0x42ef29]=0xc0;
    expected[0x42ef2a]=0x90;expected[0x42ef2b]=0x90;
    apply(image);
    if(image!=expected)return 1;
    // Reject any damaged byte in the complete epilogue, without writing.
    for(std::size_t i=0;i<signature.size();++i) {
        auto wrong=original;
        wrong[signature_at+i]^=1;
        const auto before=wrong;
        try{apply(wrong);return 2;}catch(const std::runtime_error&){}
        if(wrong!=before)return 3;
    }
    auto truncated=original;truncated.pop_back();
    const auto before=truncated;
    try{apply(truncated);return 4;}catch(const std::runtime_error&){}
    if(truncated!=before)return 5;
    // An already patched image is not a valid input.
    try{apply(image);return 6;}catch(const std::runtime_error&){}
    if(image!=expected)return 7;
    return 0;
}
