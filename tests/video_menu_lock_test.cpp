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
    // The controller branch alone skips the shared show routine.
    // Preserve the keyboard call and verify the full normalized image.
    using namespace controller_reference;
    data=fast;
    for(const auto& edit:mouse_menu::edits)
        std::copy_n(edit.trial.begin(),edit.length,data.begin()+edit.offset);
    std::copy(controller_reference::original.begin(),controller_reference::original.end(),
              data.begin()+controller_reference::offset);
    constexpr std::array<unsigned char,6> keyboard_call{0x09,0x05,0x0b,0x00,0x07,0x00};
    std::copy(keyboard_call.begin(),keyboard_call.end(),data.begin()+107090+866);
    auto normalized=data;
    mouse_menu::copy_edits(normalized.data(),false);
    reveal_timing::copy_literals(normalized.data(),false);
    auto verified_hash=[&](const unsigned char* p,std::size_t n)->std::string {
        return n==normalized.size()&&std::equal(normalized.begin(),normalized.end(),p)?
            std::string(combined_sha):"mismatch";
    };
    if(!verify(data.data(),data.size(),false,verified_hash))return 23;
    const auto before=data;
    copy_edit(data.data(),true);
    if(!verify(data.data(),data.size(),true,verified_hash))return 24;
    if(!std::equal(keyboard_call.begin(),keyboard_call.end(),data.begin()+107090+866))return 25;
    if(controller_reference::offset+4+controller_reference::trial[2]!=107090+296)return 26;
    copy_edit(data.data(),false);
    if(data!=before)return 27;
    data[controller_reference::offset+4]^=1;
    if(verify(data.data(),data.size(),false,verified_hash))return 28;
    data=before;data[0]^=1;
    if(verify(data.data(),data.size(),false,verified_hash))return 29;
    data=before;
    controller_reference::copy_edit(data.data(),true);
    for(const auto& e:control_font::edits)
        std::copy(e.original.begin(),e.original.end(),data.begin()+e.offset);
    normalized=data;
    controller_reference::copy_edit(normalized.data(),false);
    mouse_menu::copy_edits(normalized.data(),false);
    reveal_timing::copy_literals(normalized.data(),false);
    if(!control_font::verify(data.data(),data.size(),false,verified_hash))return 30;
    const auto unscaled=data;
    control_font::copy_edits(data.data(),true);
    if(!control_font::verify(data.data(),data.size(),true,verified_hash))return 31;
    for(const auto& e:control_font::edits) {
        if(data[e.offset]!=1||data[e.offset+1]!=0x16)return 32;
        // No instruction may modify the shared setup functions.
        if(e.offset<98222||e.offset>=101386)return 33;
    }
    if(!std::equal(keyboard_call.begin(),keyboard_call.end(),data.begin()+107090+866))return 34;
    control_font::copy_edits(data.data(),false);
    if(data!=unscaled)return 35;
    data[control_font::edits.back().offset+3]^=1;
    if(control_font::verify(data.data(),data.size(),false,verified_hash))return 36;
    data=unscaled;data[0]^=1;
    if(control_font::verify(data.data(),data.size(),false,verified_hash))return 37;
    // Global font menu must reproduce only the behavioral edits,
    // with an authenticated pristine script and no old font literals.
    auto native_menu=unscaled;
    controller_reference::copy_edit(native_menu.data(),false);
    mouse_menu::copy_edits(native_menu.data(),false);
    reveal_timing::copy_literals(native_menu.data(),false);
    video_menu_lock::copy_edits(native_menu.data(),false);
    for(const auto& op:frontend_typography::dialog_operands)
        std::copy(op.original.begin(),op.original.end(),native_menu.begin()+op.offset);
    // The full-image hash also guards the remaining skipped call bytes.
    // Seed all seven audited source show sites in the synthetic fixture.
    for(const auto& e:controller_selector::edits)
        std::copy_n(e.original.begin(),e.length,native_menu.begin()+e.offset);
    const auto native_hash=[&](const unsigned char* p,std::size_t n)->std::string {
        return n==native_menu.size()&&std::equal(native_menu.begin(),native_menu.end(),p)?
            std::string(frontend_typography::script_sha):"mismatch";
    };
    namespace gm=video_menu_lock::global_font_menu;
    std::vector<unsigned char> baseline,replacement;
    if(!gm::prepare(native_menu,baseline,replacement,native_hash)||baseline!=native_menu||
       !gm::matches(replacement.data(),replacement.size(),true))return 38;
    auto expected_menu=native_menu;
    video_menu_lock::copy_edits(expected_menu.data(),true);
    reveal_timing::copy_literals(expected_menu.data(),true);
    mouse_menu::copy_edits(expected_menu.data(),true);
    controller_reference::copy_edit(expected_menu.data(),true);
    controller_selector::copy_edits(expected_menu.data(),true);
    if(replacement!=expected_menu)return 39;
    constexpr std::array<std::size_t,7> destinations{
        87858+232,101386+616,101386+652,101386+908,
        101386+1164,101386+1420,101386+1676};
    for(std::size_t i=0;i<destinations.size();++i) {
        const auto& e=controller_selector::edits[i];
        if(e.trial[0]!=5||e.trial[1]!=3||
           e.offset+4+e.trial[2]+256u*e.trial[3]!=destinations[i])return 45;
        auto corrupt=expected_menu;corrupt[e.offset+4]^=1;
        if(gm::prepare(corrupt,baseline,replacement,native_hash))return 46;
    }
    if(!gm::prepare(expected_menu,baseline,replacement,native_hash)||
       baseline!=native_menu||replacement!=expected_menu)return 40;
    for(const auto at:{video_menu_lock::edits[0].offset,reveal_timing::offsets[0]+2,
            mouse_menu::edits[0].offset,controller_reference::offset,
            control_font::edits[0].offset+2,frontend_typography::dialog_operands[0].offset+2,
            controller_selector::edits[0].offset,std::size_t(0)}) {
        auto wrong=expected_menu;wrong[at]^=1;
        if(gm::prepare(wrong,baseline,replacement,native_hash)||
           baseline!=native_menu||replacement!=expected_menu)return 41;
    }
    auto partial=native_menu;mouse_menu::copy_edits(partial.data(),true);
    if(gm::prepare(partial,baseline,replacement,native_hash))return 42;
    partial=native_menu;partial.pop_back();
    if(gm::prepare(partial,baseline,replacement,native_hash))return 43;
    if(!std::equal(keyboard_call.begin(),keyboard_call.end(),replacement.begin()+107090+866))return 44;
    return 0;
}
