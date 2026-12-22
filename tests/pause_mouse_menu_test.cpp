#include "pause_mouse_menu.h"
#include <string>
int main() {
    using namespace pause_mouse_menu;
    const std::size_t base=48;
    std::vector<unsigned char> original(base+spans.back().offset+spans.back().length),candidate;
    for(const auto& e:edits)
        std::copy_n(e.original.begin(),e.length,original.data()+base+spans[e.fn].offset+e.offset);
    const auto return_at=base+spans[2].offset+selection_return;
    std::copy(return_bytes.begin(),return_bytes.end(),original.data()+return_at);
    const auto pristine=original;
    const auto hash=[&](const unsigned char* p,std::size_t n)->std::string {
        for(const auto& span:spans)
            if(p==original.data()+base+span.offset&&n==span.length&&
                std::equal(p,p+n,pristine.data()+base+span.offset))return span.sha;
        return {};
    };
    script_observation::Result matches{};
    matches[0]={1,base};matches[4]={1,base+spans.back().offset};
    if(!prepare(original,matches,candidate,hash)||candidate.size()!=original.size())return 1;
    auto restored=candidate;
    for(const auto& e:edits) {
        const auto at=base+spans[e.fn].offset+e.offset;
        if(!std::equal(e.patched.begin(),e.patched.begin()+e.length,candidate.data()+at))return 2;
        std::copy_n(e.original.begin(),e.length,restored.data()+at);
    }
    if(restored!=original)return 3;
    const unsigned destinations[]={72,320,380};unsigned i=0;
    for(const auto& e:edits)if(e.patched[0]==5&&e.patched[1]==3)
        if(i>=3||e.offset+4+e.patched[2]+256u*e.patched[3]!=destinations[i++])return 4;
    if(i!=3)return 5;
    matches[4].count=2;if(prepare(original,matches,candidate,hash))return 6;
    matches[4].count=1;
    original[base+edits[0].offset]^=1;if(prepare(original,matches,candidate,hash))return 7;
    original[base+edits[0].offset]^=1;
    if(prepare(original,matches,candidate,[](auto,auto){return std::string{};}))return 8;
    // A changed restart/skip dialog in the untouched suffix is valid.
    const auto unrelated=base+spans[2].offset+578;
    original[unrelated]=0x5e;
    if(!prepare(original,matches,candidate,hash)||candidate[unrelated]!=0x5e)return 9;
    // The branch exit and its exact epilogue must still be authenticated.
    std::string rejection;
    original[base+spans[2].offset+444]^=1;
    if(prepare(original,matches,candidate,hash,&rejection)||rejection.find("span_2_")!=0)return 10;
    original[base+spans[2].offset+444]^=1;
    original[return_at]^=1;
    if(prepare(original,matches,candidate,hash,&rejection)||rejection!="selection_return")return 11;
    return 0;
}
