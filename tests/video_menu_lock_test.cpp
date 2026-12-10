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
    return 0;
}
