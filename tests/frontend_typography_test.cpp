#include "frontend_typography.h"
#include <string>
#include <vector>
int main() {
    using namespace frontend_typography;
    static_assert(original_bits==0x3fb33333 && replacement_bits==0x3fe8f5c3);
    std::vector<unsigned char> data(script_size);
    for(auto& t:targets) {
        auto* p=data.data()+t.offset;
        std::copy(original_literal.begin(),original_literal.end(),p);
        for(auto at:native_calls){p[at]=0x0a;p[at+1]=0x04;}
    }
    const auto hash=[&](const unsigned char* p,std::size_t n)->std::string_view {
        if(n!=function_size)return {};
        for(auto& t:targets)if(p==data.data()+t.offset)return t.sha;
        return {};
    };
    const std::uintptr_t base=0x100000;
    Plan plan;
    auto live=data;
    auto read=[&](std::uintptr_t address,unsigned char* out,std::size_t size) noexcept {
        if(address<base||address-base>live.size()||size>live.size()-(address-base))return false;
        std::copy_n(live.data()+address-base,size,out);return true;
    };
    if(!plan.prepare(data.data(),data.size(),base,script_sha,hash))return 1;
    for(std::size_t i=0;i<targets.size();++i) {
        const auto ip=base+targets[i].offset;
        const auto d=plan.choose(ip,original_bits,read);
        if(d.bits!=replacement_bits||d.target!=i||d.status!=Status::applied)return 2;
        if(plan.choose(ip+6,original_bits,read).status!=Status::unrelated)return 3;
        if(plan.choose(ip,0x3f800000,read).status!=Status::original_value)return 4;
        for(auto at:native_calls)for(std::size_t j=2;j<6;++j)live[targets[i].offset+at+j]^=0x55;
        if(plan.choose(ip,original_bits,read).status!=Status::applied)return 5;
        // Changing a call opcode, width-limit operand, loop decrement,
        // branch displacement, or scale literal must reject the change.
        for(auto at:{0u,2u,14u,32u,38u,46u,70u}) {
            live[targets[i].offset+at]^=1;
            if(plan.choose(ip,original_bits,read).status!=Status::function_changed)return 6;
            live[targets[i].offset+at]^=1;
        }
    }
    auto unreadable=[](std::uintptr_t,unsigned char*,std::size_t) noexcept{return false;};
    if(plan.choose(base+targets[0].offset,original_bits,unreadable).status!=Status::unreadable)return 7;
    if(plan.prepare(data.data(),data.size(),base,"unknown",hash)||plan.armed)return 8;
    if(plan.choose(base+targets[0].offset,original_bits,read).status!=Status::unrelated)return 9;
    if(plan.prepare(data.data(),data.size()-1,base,script_sha,hash))return 10;
    const auto wrong_hash=[](const unsigned char*,std::size_t)->std::string_view{return {};};
    if(plan.prepare(data.data(),data.size(),base,script_sha,wrong_hash))return 11;
    data[targets[1].offset+2]^=1;
    if(plan.prepare(data.data(),data.size(),base,script_sha,hash)||plan.armed)return 12;
    data[targets[1].offset+2]^=1;
    if(!plan.prepare(data.data(),data.size(),base,script_sha,hash))return 13;
    plan.clear();
    if(plan.armed||plan.choose(base+targets[1].offset,original_bits,read).bits!=original_bits)return 14;
    // Synthetic guarded dialog resource: arithmetic opcode and both
    // original values must match. A failed post-transform digest rolls back.
    for(const auto& op:dialog_operands)
        std::copy(op.original.begin(),op.original.end(),data.begin()+op.offset);
    const auto dialog_hash=[&](const unsigned char* p,std::size_t size)->std::string_view {
        if(p==data.data()+dialog_constructor&&size==dialog_constructor_size)return dialog_constructor_sha;
        if(p!=data.data()||size!=script_size)return {};
        if(dialog_operands_match(p,size,true))return dialog_scaled_sha;
        if(dialog_operands_match(p,size,false))return script_sha;
        return {};
    };
    const auto original=data;
    if(scale_dialog_copy(data.data(),data.size(),"wrong",dialog_hash)||data!=original)return 15;
    if(!scale_dialog_copy(data.data(),data.size(),script_sha,dialog_hash)||
       !dialog_operands_match(data.data(),data.size(),true))return 16;
    for(std::size_t i=0;i<data.size();++i) {
        bool changed=false;for(const auto& op:dialog_operands)if(i>=op.offset+2&&i<op.offset+6)changed=true;
        if(!changed&&data[i]!=original[i])return 17;
    }
    if(!normalize_dialog_copy(data.data(),data.size(),dialog_scaled_sha,dialog_hash)||data!=original)return 18;
    const auto bad_post=[&](const unsigned char* p,std::size_t size)->std::string_view {
        if(size==dialog_constructor_size&&p==data.data()+dialog_constructor)return dialog_constructor_sha;
        return {};
    };
    if(scale_dialog_copy(data.data(),data.size(),script_sha,bad_post)||data!=original)return 19;
    data[dialog_operands[1].offset]^=1;
    const auto invalid=data;
    if(scale_dialog_copy(data.data(),data.size(),script_sha,dialog_hash)||data!=invalid)return 20;
    return 0;
}
