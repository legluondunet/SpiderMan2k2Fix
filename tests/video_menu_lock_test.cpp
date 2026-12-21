#include "video_menu_lock.h"
#include <vector>
#include <string>

int main() {
    using namespace video_menu_lock;
    // Retain every reviewed jump destination. Exercise the only live
    // transaction, not the superseded dialog/font transformation chain.
    const std::size_t expected[]={1442+330,54340+330,2420+218,55242+218,10016+150,62066+152,62066+230,62066+286};
    for(unsigned i=0;i<edits.size();++i) {
        const auto& e=edits[i];
        if(e.trial[0]!=5||e.trial[1]!=3||
           e.offset+4+e.trial[2]+256u*e.trial[3]!=expected[i])return 8;
    }
    const std::size_t mouse_destinations[]={98222+1480,98222+1576,
        99840+180,99840+360,99840+500,100774+422,91982+604};
    unsigned jumps=0;
    for(const auto& e:mouse_menu::edits) {
        if(e.trial[0]!=5||e.trial[1]!=3)continue;
        if(jumps>=7||e.offset+4+e.trial[2]+256u*e.trial[3]!=mouse_destinations[jumps++])return 21;
    }
    if(jumps!=7)return 22;
    if(controller_reference::offset+4+controller_reference::trial[2]!=107090+296)return 26;
    std::vector<unsigned char> native_menu(frontend_typography::script_size);
    video_menu_lock::copy_edits(native_menu.data(),false);
    reveal_timing::copy_literals(native_menu.data(),false);
    for(auto at:reveal_timing::offsets)
        std::copy(reveal_timing::original.begin(),reveal_timing::original.end(),native_menu.begin()+at);
    mouse_menu::copy_edits(native_menu.data(),false);
    vibration_menu::copy_edit(native_menu.data(),false);
    std::copy(controller_reference::original.begin(),controller_reference::original.end(),
              native_menu.begin()+controller_reference::offset);
    constexpr std::array<unsigned char,6> keyboard_call{0x09,0x05,0x0b,0x00,0x07,0x00};
    std::copy(keyboard_call.begin(),keyboard_call.end(),native_menu.begin()+107090+866);
    for(const auto& e:control_font::operands)
        std::copy(e.original.begin(),e.original.end(),native_menu.begin()+e.offset);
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
    vibration_menu::copy_edit(expected_menu.data(),true);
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
            control_font::operands[0].offset+2,frontend_typography::dialog_operands[0].offset+2,
            controller_selector::edits[0].offset,vibration_menu::offset,std::size_t(0)}) {
        auto wrong=expected_menu;wrong[at]^=1;
        if(gm::prepare(wrong,baseline,replacement,native_hash)||
           baseline!=native_menu||replacement!=expected_menu)return 41;
    }
    auto partial=native_menu;mouse_menu::copy_edits(partial.data(),true);
    if(gm::prepare(partial,baseline,replacement,native_hash))return 42;
    partial=native_menu;partial.pop_back();
    if(gm::prepare(partial,baseline,replacement,native_hash))return 43;
    if(!std::equal(keyboard_call.begin(),keyboard_call.end(),replacement.begin()+107090+866))return 44;
    // Every byte outside the intended edit ranges must stay unchanged.
    std::vector<bool> allowed(native_menu.size());
    const auto mark=[&](std::size_t start,std::size_t length) {
        for(std::size_t i=start;i<start+length;++i)allowed[i]=true;
    };
    for(const auto& e:edits)mark(e.offset,e.length);
    for(auto at:reveal_timing::offsets)mark(at+2,4);
    for(const auto& e:mouse_menu::edits)mark(e.offset,e.length);
    mark(controller_reference::offset,4);
    mark(vibration_menu::offset,vibration_menu::original.size());
    for(const auto& e:controller_selector::edits)mark(e.offset,e.length);
    for(std::size_t i=0;i<native_menu.size();++i)
        if(!allowed[i]&&replacement[i]!=native_menu[i])return 47;
    // Reject every adjacent wait-call corruption and every old font operand.
    for(auto at:reveal_timing::offsets) {
        auto wrong=expected_menu;wrong[at+6]^=1;
        if(gm::prepare(wrong,baseline,replacement,native_hash))return 48;
    }
    for(const auto& e:control_font::operands) {
        auto wrong=expected_menu;wrong[e.offset+2]^=1;
        if(gm::prepare(wrong,baseline,replacement,native_hash))return 49;
    }
    for(const auto& e:frontend_typography::dialog_operands) {
        auto wrong=expected_menu;wrong[e.offset+2]^=1;
        if(gm::prepare(wrong,baseline,replacement,native_hash))return 50;
    }
    // The setter comes before enable, then the native preview; the
    // adjacent Off branch and other instructions are never changed.
    const auto& v=vibration_menu::trial;
    if(v[0]!=0x03||v[2]!=0x08||v[12]!=0x0a||v[16]!=0x09||
       v[18]!=0x0a||v[22]!=0x06||v[36]!=0x0a||v[40]!=0x07)return 51;
    for(std::size_t i=0;i<v.size();++i) {
        auto wrong=expected_menu;wrong[vibration_menu::offset+i]^=1;
        if(gm::prepare(wrong,baseline,replacement,native_hash))return 52;
    }
    return 0;
}
