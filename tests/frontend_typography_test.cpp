#include "frontend_typography.h"
#include <string>
#include <vector>
int main() {
    using namespace frontend_typography;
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
    if(!plan.prepare(data.data(),data.size(),base,script_sha,hash))return 1;
    for(std::size_t i=0;i<targets.size();++i) {
        const auto& g=plan.guards[i];
        if(g.address!=base+targets[i].offset)return 2;
        std::array<unsigned char,function_size> current{};
        std::copy_n(data.data()+targets[i].offset,function_size,current.begin());
        for(auto at:native_calls)for(std::size_t j=2;j<6;++j)current[at+j]^=0x55;
        if(!g.matches(current))return 5;
        for(auto at:{0u,2u,14u,32u,38u,46u,70u}) {
            current[at]^=1;
            if(g.matches(current))return 6;
            current[at]^=1;
        }
    }
    if(plan.prepare(data.data(),data.size(),base,"unknown",hash)||plan.armed)return 8;
    if(plan.prepare(data.data(),data.size()-1,base,script_sha,hash))return 10;
    const auto wrong_hash=[](const unsigned char*,std::size_t)->std::string_view{return {};};
    if(plan.prepare(data.data(),data.size(),base,script_sha,wrong_hash))return 11;
    data[targets[1].offset+2]^=1;
    if(plan.prepare(data.data(),data.size(),base,script_sha,hash)||plan.armed)return 12;
    data[targets[1].offset+2]^=1;
    if(!plan.prepare(data.data(),data.size(),base,script_sha,hash))return 13;
    plan.clear();
    if(plan.armed)return 14;
    // The global font transaction requires both original dialog operands.
    // These checks are read-only; there is no replacement value.
    for(const auto& op:dialog_operands)
        std::copy(op.original.begin(),op.original.end(),data.begin()+op.offset);
    if(!dialog_operands_match(data.data(),data.size()))return 15;
    if(dialog_operands_match(data.data(),data.size()-1)||dialog_operands_match(nullptr,data.size()))return 16;
    for(const auto& op:dialog_operands) {
        for(std::size_t i=0;i<op.original.size();++i) {
            data[op.offset+i]^=1;
            if(dialog_operands_match(data.data(),data.size()))return 17;
            data[op.offset+i]^=1;
        }
    }
    if(!dialog_operands_match(data.data(),data.size()))return 18;
    return 0;
}
