#include "video_menu_lock.h"
#include <vector>
#include <string>

int main() {
    using namespace video_menu_lock;
    std::vector<unsigned char> data(frontend_typography::script_size);
    copy_edits(data.data(),false);
    auto hash=[](const unsigned char* p,std::size_t n)->std::string {
        if(operands_match(p,n,false))return std::string(frontend_typography::dialog_scaled_sha);
        if(operands_match(p,n,true))return std::string(combined_sha);
        return "mismatch";
    };
    const auto original=data;
    if(transform(data.data(),data.size(),"unknown",true,hash)||data!=original)return 1;
    if(transform(data.data(),data.size()-1,frontend_typography::dialog_scaled_sha,true,hash)||data!=original)return 2;
    data[edits.back().offset]^=1;
    const auto damaged=data;
    if(transform(data.data(),data.size(),frontend_typography::dialog_scaled_sha,true,hash)||data!=damaged)return 3;
    data=original;
    if(!transform(data.data(),data.size(),frontend_typography::dialog_scaled_sha,true,hash)||
       !operands_match(data.data(),data.size(),true))return 4;
    const auto locked=data;
    if(transform(data.data(),data.size(),frontend_typography::dialog_scaled_sha,true,hash)||data!=locked)return 5;
    if(!transform(data.data(),data.size(),combined_sha,false,hash)||data!=original)return 6;
    auto wrong_output=[](const unsigned char* p,std::size_t n)->std::string {
        return operands_match(p,n,false)?std::string(frontend_typography::dialog_scaled_sha):"bad output";
    };
    if(transform(data.data(),data.size(),frontend_typography::dialog_scaled_sha,true,wrong_output)||data!=original)return 7;
    // The branch destinations are within the reviewed functions; no
    // generic branch builder is used by the runtime.
    const std::size_t expected[]={1442+330,54340+330,2420+218,55242+218,10016+150,62066+152,62066+230,62066+286};
    for(unsigned i=0;i<edits.size();++i) {
        const auto& e=edits[i];
        if(e.trial[0]!=5||e.trial[1]!=3||
           e.offset+4+e.trial[2]+256u*e.trial[3]!=expected[i])return 8;
    }
    // The audited waits are scoped to the two video objects. Verify
    // all eight adjacent call signatures, full input hash, round trip,
    // rejection of a partial edit and rejection of an unknown image.
    using namespace reveal_timing;
    data=locked;
    for(auto at:offsets)std::copy(reveal_timing::original.begin(),reveal_timing::original.end(),data.begin()+at);
    const auto with_waits=data;
    auto timing_hash=[&](const unsigned char* p,std::size_t n)->std::string {
        if(n==with_waits.size()&&std::equal(with_waits.begin(),with_waits.end(),p))
            return std::string(combined_sha);
        return "mismatch";
    };
    if(!prepare(data.data(),data.size(),timing_hash)||!matches(data.data(),data.size(),true))return 9;
    const auto fast=data;
    if(prepare(data.data(),data.size(),timing_hash)||data!=fast)return 10;
    if(!normalize(data.data(),data.size(),timing_hash)||data!=with_waits)return 11;
    data[offsets.back()+6]^=1;
    const auto bad_call=data;
    if(prepare(data.data(),data.size(),timing_hash)||data!=bad_call)return 12;
    data=with_waits;data[0]^=1;
    const auto unknown=data;
    if(prepare(data.data(),data.size(),timing_hash)||data!=unknown)return 13;
    data=fast;data[0]^=1;
    const auto unknown_fast=data;
    if(normalize(data.data(),data.size(),timing_hash)||data!=unknown_fast)return 14;
    if(prepare(data.data(),data.size()-1,timing_hash))return 15;
    data=with_waits;
    for(const auto& edit:mouse_menu::edits)
        std::copy_n(edit.original.begin(),edit.length,data.begin()+edit.offset);
    const auto mouse_original=data;
    if(!mouse_menu::matches(data.data(),data.size(),false))return 16;
    mouse_menu::copy_edits(data.data(),true);
    if(!mouse_menu::matches(data.data(),data.size(),true))return 17;
    mouse_menu::copy_edits(data.data(),false);
    if(data!=mouse_original)return 18;
    data[mouse_menu::edits.back().offset]^=1;
    if(mouse_menu::matches(data.data(),data.size(),false))return 19;
    if(mouse_menu::matches(data.data(),data.size()-1,false))return 20;
    // Confirm each new unconditional jump lands on the audited boundary.
    const std::size_t mouse_destinations[]={98222+1480,98222+1576,
        99840+180,99840+360,99840+500,100774+422,91982+604};
    unsigned jumps=0;
    for(const auto& e:mouse_menu::edits) {
        if(e.trial[0]!=5||e.trial[1]!=3)continue;
        if(jumps>=7||e.offset+4+e.trial[2]+256u*e.trial[3]!=mouse_destinations[jumps++])return 21;
    }
    if(jumps!=7)return 22;
    return 0;
}
