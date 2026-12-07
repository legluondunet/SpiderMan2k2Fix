#include "pause_typography.h"
#include <vector>
int main() {
    using namespace pause_typography;
    // Pin the approved second-trial values independently of the rule table.
    static_assert(normal_new==0x3fe66666 && pulse_new==0x40200000 && title_new==0x403e147b);
    unsigned titles=0,ordinary=0,peaks=0,extra=0,contrast=0;
    for(const auto& rule:rules) {
        if(rule.old_bits==0x400ccccd&&rule.new_bits==0x403e147b)++titles;
        else if(rule.old_bits==0x3f99999a&&rule.new_bits==0x3fe66666)++ordinary;
        else if(rule.old_bits==0x40000000&&rule.new_bits==0x40200000)++peaks;
        else if((rule.fn==0&&rule.offset==288&&rule.old_bits==0x3e74f4f6&&rule.new_bits==0x3ec28f5c)||
                (rule.fn==5&&rule.offset==0&&rule.old_bits==0x3f59999a&&rule.new_bits==0x3fa33333)||
                (rule.fn==5&&(rule.offset==256||rule.offset==1154)&&rule.old_bits==0x3fb33333&&rule.new_bits==0x3fe00000)||
                (rule.fn==6&&rule.offset==14&&rule.old_bits==0x3f0ccccd&&rule.new_bits==0x3f7d70a4)||
                (rule.fn==7&&rule.offset==24&&rule.old_bits==0x3e2e147b&&rule.new_bits==0x3e3c6a7f))++extra;
        else if(rule.fn==9&&rule.old_bits==0x3e99999a&&rule.new_bits==0x3ecccccd)++contrast;
        else return 13;
    }
    if(titles!=2||ordinary!=42||peaks!=13||extra!=6||contrast!=6)return 14;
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
    auto live=data;
    auto read=[&](std::uintptr_t address,unsigned char* output,std::size_t size) noexcept {
        if(address<base||address-base>live.size()||size>live.size()-(address-base))return false;
        std::copy_n(live.data()+address-base,size,output);return true;
    };
    for(const auto& rule:rules) {
        const auto ip=base+matches[rule.fn].offset+rule.offset;
        const auto result=p.choose(ip,rule.old_bits,read);
        if(result.status!=Status::applied||result.bits!=rule.new_bits)return 2;
    }
    const auto& rule=rules[0];const auto ip=base+rule.offset;
    const auto string_at=matches[6].offset+6;
    const auto string_ip=base+matches[6].offset+14;
    live[string_at]=0x7c;live[string_at+1]=0x12;live[string_at+2]=0x34;live[string_at+3]=0x56;
    if(p.choose(string_ip,0x3f0ccccd,read).bits!=0x3f7d70a4)return 20;
    live[string_at-2]^=1; // opcode is still immutable
    if(p.choose(string_ip,0x3f0ccccd,read).reason!=Reason::function_changed)return 21;
    live=data;
    live[string_at+10]^=1; // targeted float still immutable
    if(p.choose(string_ip,0x3f0ccccd,read).reason!=Reason::function_changed)return 22;
    live=data;
    live[12]^=1; // base pause string not exempted
    if(p.choose(ip,rule.old_bits,read).reason!=Reason::function_changed)return 23;
    live=data;
    live[matches[7].offset+12]^=1; // non-push mode 3 not exempted
    if(p.choose(base+matches[7].offset+24,0x3e2e147b,read).reason!=Reason::function_changed)return 24;
    live=data;
    live[2]=0x55; // linker operand can change
    if(p.choose(ip,rule.old_bits,read).bits!=rule.new_bits)return 3;
    live[0]^=1; // changed opcode must fail closed
    const auto changed_opcode=p.choose(ip,rule.old_bits,read);
    if(changed_opcode.status!=Status::rejected||changed_opcode.reason!=Reason::function_changed||
       changed_opcode.difference.count!=1||changed_opcode.difference.first!=0||
       changed_opcode.difference.expected!=data[0]||changed_opcode.difference.actual!=live[0])return 4;
    live[0]^=1;
    live[rule.offset+2]^=1; // changed literal must fail closed
    const auto changed_literal=p.choose(ip,rule.old_bits,read);
    if(changed_literal.status!=Status::rejected||changed_literal.reason!=Reason::function_changed||
       changed_literal.difference.count!=1||changed_literal.difference.first!=rule.offset+2)return 5;
    live=data;
    if(p.choose(ip+2,rule.old_bits,read).status!=Status::unrelated)return 6;
    const auto wrong_value=p.choose(ip,normal,read);
    if(wrong_value.bits!=normal||wrong_value.status!=Status::rejected||wrong_value.reason!=Reason::original_value)return 7;
    p.clear();
    if(p.choose(ip,rule.old_bits,read).bits!=rule.old_bits)return 8;
    auto ambiguous=matches;ambiguous[1].count=2;
    if(p.prepare(data.data(),data.size(),base,ambiguous)||p.armed)return 9;
    auto bad=data;bad[rule.offset+2]^=1;
    if(p.prepare(bad.data(),bad.size(),base,matches)||p.armed)return 10;
    if(!p.prepare(data.data(),data.size(),base,matches))return 11;
    auto unreadable=[](std::uintptr_t,unsigned char*,std::size_t) noexcept {return false;};
    const auto read_failure=p.choose(ip,rule.old_bits,unreadable);
    if(read_failure.status!=Status::rejected||read_failure.reason!=Reason::unreadable)return 12;
    auto missing_combat=matches;missing_combat[8].count=0;
    if(!p.prepare(data.data(),data.size(),base,missing_combat)||p.combat_armed)return 15;
    if(p.choose(ip,rule.old_bits,read).bits!=rule.new_bits)return 16;
    const auto& combat=rules[62];
    const auto cip=base+matches[combat.fn].offset+combat.offset;
    if(p.choose(cip,combat.old_bits,read).status!=Status::unrelated)return 17;
    if(!p.prepare(data.data(),data.size(),base,matches)||!p.combat_armed)return 18;
    p.clear();
    if(p.combat_armed||p.choose(cip,combat.old_bits,read).bits!=combat.old_bits)return 19;
    if(!p.prepare(data.data(),data.size(),base,matches)||!p.contrast_armed)return 25;
    const auto& colour=rules.back();
    const auto colour_ip=base+matches[9].offset+colour.offset;
    live[matches[9].offset+152]^=1;
    if(p.choose(colour_ip,colour.old_bits,read).bits!=colour.new_bits)return 26;
    live[matches[9].offset+150]^=1;
    if(p.choose(colour_ip,colour.old_bits,read).reason!=Reason::function_changed)return 27;
    live=data;
    auto no_colour=matches;no_colour[9].count=0;
    if(!p.prepare(data.data(),data.size(),base,no_colour)||!p.combat_armed||p.contrast_armed)return 28;
    if(p.choose(cip,combat.old_bits,read).bits!=combat.new_bits||
       p.choose(colour_ip,colour.old_bits,read).status!=Status::unrelated)return 29;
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
    auto read_alternate=[&](std::uintptr_t address,unsigned char* output,std::size_t size) noexcept {
        if(address<base||address-base>alternate.size()||size>alternate.size()-(address-base))return false;
        std::copy_n(alternate.data()+address-base,size,output);return true;
    };
    for(const auto& r:rules) {
        const auto result=alt.choose(base+alternate_matches[r.fn].offset+r.offset,r.old_bits,read_alternate);
        if(result.status!=Status::applied||result.bits!=r.new_bits)return 32;
    }
    allow_function=false;
    for(const auto& m:find(alternate.data(),alternate.size(),mock_hash))if(m.count)return 33;
    allow_function=true;allow_image=false;
    for(const auto& m:find(alternate.data(),alternate.size(),mock_hash))if(m.count)return 34;
    allow_image=true;
    for(const auto& m:find(alternate.data(),alternate.size()-1,mock_hash))if(m.count)return 35;
    alternate[origin_z_functions[0].offset+rules[0].offset+2]^=1;
    if(alt.choose(base+alternate_matches[0].offset+rules[0].offset,rules[0].old_bits,read_alternate).reason!=Reason::function_changed)return 36;
    return 0;
}
