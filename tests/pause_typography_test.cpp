#include "pause_typography.h"
#include <vector>
int main() {
    using namespace pause_typography;
    // Synthetic code has the same verified function lengths and literal
    // positions, but no original game code or assets. Fill other words
    // with zero-mode instructions; give each function a link operand.
    script_observation::Result matches{};
    std::vector<unsigned char> data;
    auto put=[](unsigned char* p,std::uint16_t w){p[0]=static_cast<unsigned char>(w);p[1]=static_cast<unsigned char>(w>>8);};
    for(std::size_t i=0;i<matches.size();++i) {
        matches[i]={1,data.size()};
        const auto start=data.size(),length=script_observation::signatures[i].length;
        data.resize(start+length);
        put(data.data()+start,0x040a);
        if(i==6) { // create_combo_text: linked string precedes scale literal
            put(data.data()+start,0);
            put(data.data()+start+4,0x1d03);
            put(data.data()+start+6,3);
            put(data.data()+start+8,0);
        }
        if(i==0) { // mode-3 operand outside combat remains protected
            put(data.data()+start+10,0x1d03);
            put(data.data()+start+12,3);
        }
        if(i==7) { // different opcode using mode 3 remains protected
            put(data.data()+start+10,0x1603);
            put(data.data()+start+12,3);
        }
        if(i==9) {put(data.data()+start+150,0x2403);put(data.data()+start+152,10);}
        for(const auto& rule:rules)if(rule.fn==i) {
            auto* p=data.data()+start+rule.offset;
            put(p,0x1d01);put(p+2,static_cast<std::uint16_t>(rule.old_bits>>16));put(p+4,static_cast<std::uint16_t>(rule.old_bits));
        }
    }
    const std::uintptr_t base=0x100000;
    Plan p{};
    if(!p.prepare(data.data(),data.size(),base,matches)||!p.combat_armed||!p.contrast_armed)return 1;
    // The geometry plan authenticates original functions only; it has
    // no API for replacing their float values.
    const auto& rule=rules[0];
    auto live=data;
    const auto guard_matches=[&](std::size_t fn){
        return p.guards[fn].matches(live.data()+matches[fn].offset,script_observation::signatures[fn].length);
    };
    for(std::size_t i=0;i<matches.size();++i)if(!guard_matches(i))return 2;
    const auto string_at=matches[6].offset+6;
    live[string_at]=0x7c;live[string_at+1]=0x12;live[string_at+2]=0x34;live[string_at+3]=0x56;
    if(!guard_matches(6))return 20;
    live[string_at-2]^=1;
    if(guard_matches(6))return 21;
    live=data;live[string_at+10]^=1;
    if(guard_matches(6))return 22;
    live=data;live[12]^=1;
    if(guard_matches(0))return 23;
    live=data;live[matches[7].offset+12]^=1;
    if(guard_matches(7))return 24;
    live=data;live[2]=0x55;
    if(!guard_matches(0))return 3;
    live[0]^=1;
    if(guard_matches(0))return 4;
    live=data;live[rule.offset+2]^=1;
    if(guard_matches(0))return 5;
    p.clear();
    if(p.armed||p.combat_armed||p.contrast_armed)return 8;
    auto ambiguous=matches;ambiguous[1].count=2;
    if(p.prepare(data.data(),data.size(),base,ambiguous)||p.armed)return 9;
    auto bad=data;bad[rule.offset+2]^=1;
    if(p.prepare(bad.data(),bad.size(),base,matches)||p.armed)return 10;
    if(!p.prepare(data.data(),data.size(),base,matches))return 11;
    auto missing_combat=matches;missing_combat[8].count=0;
    if(!p.prepare(data.data(),data.size(),base,missing_combat)||p.combat_armed)return 15;
    if(!p.prepare(data.data(),data.size(),base,matches)||!p.combat_armed)return 18;
    p.clear();
    if(p.armed||p.combat_armed||p.contrast_armed)return 19;
    if(!p.prepare(data.data(),data.size(),base,matches)||!p.contrast_armed)return 25;
    live=data;live[matches[9].offset+152]^=1;
    if(!guard_matches(9))return 26;
    live[matches[9].offset+150]^=1;
    if(guard_matches(9))return 27;
    auto no_colour=matches;no_colour[9].count=0;
    if(!p.prepare(data.data(),data.size(),base,no_colour)||!p.combat_armed||p.contrast_armed)return 28;
    // Test the alternate image selection with synthetic data and a mock
    // digest provider. Actual archive bytes are never included in CI.
    using namespace script_observation;
    std::vector<unsigned char> alternate(origin_z_size);
    for(std::size_t i=0;i<origin_z_functions.size();++i)
        std::copy_n(data.data()+matches[i].offset,signatures[i].length,
                    alternate.data()+origin_z_functions[i].offset);
    bool allow_image=true,allow_function=true;
    auto mock_hash=[&](const unsigned char* ptr,std::size_t size)->std::string {
        if(ptr==alternate.data()&&size==alternate.size())
            return allow_image?origin_z_sha:"wrong-image";
        for(std::size_t i=0;i<origin_z_functions.size();++i)
            if(ptr==alternate.data()+origin_z_functions[i].offset&&size==signatures[i].length)
                return (allow_function||i!=3)?origin_z_functions[i].sha:"wrong-function";
        return {};
    };
    auto alternate_matches=find(alternate.data(),alternate.size(),mock_hash);
    for(std::size_t i=0;i<alternate_matches.size();++i)
        if(alternate_matches[i].count!=1||
           alternate_matches[i].offset!=origin_z_functions[i].offset)return 30;
    Plan alt{};
    if(!alt.prepare(alternate.data(),alternate.size(),base,alternate_matches)||
       !alt.combat_armed||!alt.contrast_armed)return 31;
    allow_function=false;
    for(const auto& m:find(alternate.data(),alternate.size(),mock_hash))if(m.count)return 33;
    allow_function=true;allow_image=false;
    for(const auto& m:find(alternate.data(),alternate.size(),mock_hash))if(m.count)return 34;
    allow_image=true;
    for(const auto& m:find(alternate.data(),alternate.size()-1,mock_hash))if(m.count)return 35;
    alternate[origin_z_functions[0].offset+rules[0].offset+2]^=1;
    if(alt.guards[0].matches(alternate.data()+origin_z_functions[0].offset,signatures[0].length))return 36;
    return 0;
}
