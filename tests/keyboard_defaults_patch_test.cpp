#include "keyboard_defaults_patch.h"
int main() {
    using namespace keyboard_defaults_patch;
    std::vector<unsigned char> b(movie_fix::image_size,0);
    for(auto at:{defaults_at,initial_at})
        for(std::size_t i=0;i<original.size();++i)b[at+4*i]=original[i];
    const auto old=b;
    auto damaged=b;damaged[initial_at+5]^=1;const auto before=damaged;
    try{apply(damaged);return 1;}catch(const std::runtime_error&){}
    if(damaged!=before)return 2;
    apply(b);
    if(!matches(b,defaults_at,modern)||!matches(b,initial_at,modern))return 3;
    auto expected=old;
    for(auto at:{defaults_at,initial_at})
        for(std::size_t i=0;i<modern.size();++i)expected[at+4*i]=modern[i];
    if(b!=expected)return 4;
    for(std::size_t i=0;i<modern.size();++i)
        for(std::size_t j=i+1;j<modern.size();++j)if(modern[i]==modern[j])return 5;
    for(auto id:modern)if(id>=87&&id<=103)return 6;
    std::array<int,19> saved{};
    std::copy(original.begin(),original.end(),saved.begin());
    if(!legacy_profile(saved))return 7;
    saved[12]=5;if(legacy_profile(saved))return 8;
    std::copy(modern.begin(),modern.end(),saved.begin());
    if(legacy_profile(saved))return 9;
    return 0;
}
