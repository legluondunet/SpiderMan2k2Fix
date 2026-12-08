#pragma once
#include "script_observation.h"
#include <algorithm>
#include <limits>
namespace pause_typography {
inline constexpr std::uint32_t normal=0x3f99999a,normal_new=0x3fe66666,
    pulse=0x40000000,pulse_new=0x40200000,title=0x400ccccd,title_new=0x403e147b;
struct Rule {std::size_t fn,offset;std::uint32_t old_bits,new_bits;};
inline constexpr auto rules=[] {
    std::array<Rule,69> out{};
    std::size_t i=0;
    auto add=[&](std::size_t fn,std::size_t offset,std::uint32_t old_bits,std::uint32_t new_bits){
        out[i++]={fn,offset,old_bits,new_bits};
    };
    add(0,614,title,title_new);add(0,652,title,title_new);
    for(auto at:{700u,748u,796u,844u,892u,940u,998u,1046u,1094u,1142u,1190u,1238u,1286u,1334u,1382u,1430u})add(0,at,normal,normal_new);
    for(unsigned at=30;at<=190;at+=32)add(1,at,normal,normal_new);
    for(unsigned at=182;at<=622;at+=88){add(2,at,normal,normal_new);add(2,at+6,pulse,pulse_new);}
    for(unsigned at=30;at<=126;at+=32)add(3,at,normal,normal_new);
    for(unsigned at=250;at<=514;at+=88){add(3,at,normal,normal_new);add(3,at+6,pulse,pulse_new);}
    for(unsigned at=30;at<=94;at+=32)add(4,at,normal,normal_new);
    for(unsigned at=222;at<=406;at+=92){add(4,at,normal,normal_new);add(4,at+6,pulse,pulse_new);}
    // The title foreground is red; leave the second, darker layer intact.
    add(0,288,0x3e74f4f6,0x3f266666); // 0.239216 -> 0.65; foreground only
    // Native combat list labels, heading (both mode branches), button
    // widget creation scale, and estimated vertical origin adjustment.
    add(5,0,0x3f59999a,0x3fa33333); // 0.85 -> 1.275
    add(5,256,0x3fb33333,0x3fe00000); // 1.4 -> 1.75
    add(5,1154,0x3fb33333,0x3fe00000);
    add(6,14,0x3f0ccccd,0x3f7d70a4); // 0.55 -> 0.99
    add(7,24,0x3e2e147b,0x3e3c6a7f); // y: 0.17 -> 0.184
    // Only the six RGB operands of the unavailable combo branch.
    for(auto at:{76u,82u,88u,116u,122u,128u})add(9,at,0x3e99999a,0x3ecccccd); // 0.30 -> 0.40, keep stronger state contrast
    return out;
}();
static_assert(rules[56].fn==4&&rules[56].offset==412);
static_assert(rules[62].fn==7&&rules[62].offset==24);
static_assert(rules.back().fn==9&&rules.back().offset==128);
inline constexpr std::size_t pause_rules=58,combat_rules=5,contrast_rules=6;
inline std::uint16_t word(const unsigned char* p) noexcept {
    return static_cast<std::uint16_t>(p[0]|(unsigned(p[1])<<8));
}
inline std::uint32_t mixed(const unsigned char* p) noexcept {
    return (std::uint32_t(word(p))<<16)|word(p+2);
}
inline constexpr std::size_t max_function=3460;
struct Guard {
    std::uintptr_t start=0;
    std::size_t length=0;
    std::array<unsigned char,max_function> bytes{},fixed{};
    // Only recognized symbol-link operands may vary. For exact combat
    // functions, also allow the resolved operand of push-string (0x1d03).
    // All opcodes, extra-size words, floats, local offsets and branches stay exact.
    bool prepare(std::size_t fn,const unsigned char* data,std::size_t size,std::uintptr_t address) noexcept {
        start=0;length=0;
        if(!data||!address||fn>=script_observation::signatures.size()||
           size!=script_observation::signatures[fn].length||size>max_function||
           address>std::numeric_limits<std::uintptr_t>::max()-size)return false;
        std::copy_n(data,size,bytes.begin());std::fill_n(fixed.begin(),size,1);
        std::array<bool,rules.size()> found{};
        std::size_t p=0;
        while(p<size) {
            if(size-p<2)return false;
            const auto at=p,w=std::size_t(word(data+p)),op=w>>8,mode=w&127;
            p+=2;
            if(op>46||mode>16)return false;
            if(w&128){if(size-p<2)return false;p+=2;}
            const std::size_t width=(mode>=1&&mode<=3)||(mode>=8&&mode<=11)?4:
                (mode>=4&&mode<=7)||(mode>=15&&mode<=16)?2:0;
            if(width>size-p)return false;
            if(mode>=8&&mode<=11)std::fill_n(fixed.begin()+p,width,0);
            // Original combat string operands are a 16-bit string-table index
            // followed by a zero word; the VM uses the linked 32-bit value.
            // Do not exempt other mode-3 instructions or base pause functions.
            if(fn>=script_observation::pause_count&&w==0x1d03&&width==4&&word(data+p+2)==0)
                std::fill_n(fixed.begin()+p,width,0);
            // The one verified string-comparison operand in display_combo
            // is also resolved to an address by the native linker.
            if(fn==9&&at==150&&w==0x2403&&width==4&&mixed(data+p)==0x000a0000)
                std::fill_n(fixed.begin()+p,width,0);
            for(std::size_t j=0;j<rules.size();++j) {
                const auto& rule=rules[j];
                if(rule.fn!=fn||rule.offset!=at)continue;
                if(w!=0x1d01||width!=4||mixed(data+p)!=rule.old_bits)return false;
                found[j]=true;
            }
            p+=width;
        }
        for(std::size_t j=0;j<rules.size();++j)if(rules[j].fn==fn&&!found[j])return false;
        start=address;length=size;return true;
    }
    struct Difference {
        std::size_t count=0,first=0;
        unsigned char expected=0,actual=0;
    };
    Difference differences(const unsigned char* current,std::size_t size) const noexcept {
        Difference d{};
        if(!start||!current||size!=length){d.count=1;return d;}
        for(std::size_t i=0;i<size;++i)if(fixed[i]&&bytes[i]!=current[i]) {
            if(!d.count){d.first=i;d.expected=bytes[i];d.actual=current[i];}
            ++d.count;
        }
        return d;
    }
    bool matches(const unsigned char* current,std::size_t size) const noexcept {
        return differences(current,size).count==0;
    }
};
enum class Status {unrelated, rejected, applied};
enum class Reason {none, original_value, unreadable, function_changed};
struct Decision {
    std::uint32_t bits;
    std::size_t rule;
    Status status;
    Reason reason=Reason::none;
    Guard::Difference difference{};
};
struct Plan {
    bool armed=false,combat_armed=false,contrast_armed=false;
    std::array<Guard,script_observation::signatures.size()> guards{};
    void clear() noexcept {armed=false;combat_armed=false;contrast_armed=false;}
    bool prepare(const unsigned char* bytes,std::size_t size,std::uintptr_t base,
                 const script_observation::Result& matches) noexcept {
        clear();
        if(!bytes||!base||size>2*1024*1024||
           base>std::numeric_limits<std::uintptr_t>::max()-size)return false;
        const auto group=[&](std::size_t first,std::size_t end) noexcept {
            for(std::size_t i=first;i<end;++i) {
                const auto offset=matches[i].offset,length=script_observation::signatures[i].length;
                if(matches[i].count!=1||offset>size||length>size-offset)return false;
                for(std::size_t j=0;j<i;++j)
                    if(offset<matches[j].offset+guards[j].length&&matches[j].offset<offset+length)return false;
                if(!guards[i].prepare(i,bytes+offset,length,base+offset))return false;
            }
            return true;
        };
        armed=group(0,script_observation::pause_count);
        if(armed)combat_armed=group(script_observation::pause_count,script_observation::combat_end);
        if(combat_armed)contrast_armed=group(script_observation::combat_end,guards.size());
        return armed;
    }
    template<class Read>
    Decision choose(std::uintptr_t ip,std::uint32_t bits,Read read) const noexcept {
        if(!armed)return {bits,0,Status::unrelated};
        for(std::size_t i=0;i<(contrast_armed?guards.size():combat_armed?script_observation::combat_end:script_observation::pause_count);++i) {
            const auto& g=guards[i];
            if(ip<g.start||ip-g.start>=g.length)continue;
            for(std::size_t j=0;j<rules.size();++j) {
                const auto& rule=rules[j];
                if(rule.fn!=i||rule.offset!=ip-g.start)continue;
                std::array<unsigned char,max_function> current{};
                if(bits!=rule.old_bits)return {bits,j,Status::rejected,Reason::original_value};
                if(!read(g.start,current.data(),g.length))return {bits,j,Status::rejected,Reason::unreadable};
                const auto difference=g.differences(current.data(),g.length);
                if(difference.count)return {bits,j,Status::rejected,Reason::function_changed,difference};
                return {rule.new_bits,j,Status::applied};
            }
        }
        return {bits,0,Status::unrelated};
    }
};
}
