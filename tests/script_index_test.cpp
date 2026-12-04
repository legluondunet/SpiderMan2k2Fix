#include "script_index.h"
#include <sstream>
int main() {
    using namespace script_index;
    const std::string sx="strngtbl\n2\n\"pause_menu\"\n\"play_pause_menu_intro\"\nscrobjs\nscrobj\n0\nstandard\n";
    std::string pkg(12+48,'\0');
    auto put=[&](std::size_t at,unsigned n){for(unsigned i=0;i<4;++i)pkg[at+i]=char(n>>(i*8));};
    put(0,8);put(4,1);put(8,unsigned(sx.size()));
    pkg.replace(12,7,"TEST.SX");put(52,unsigned(sx.size()));put(56,0);
    pkg+=sx;
    std::istringstream in(pkg);
    auto entries=index(in,pkg.size());
    if(entries.size()!=1||entries[0].name!="TEST.SX"||entries[0].offset!=60||entries[0].size!=sx.size())return 1;
    auto result=describe(sx);
    if(!result.pause_object||!result.pause_literal||result.objects!=1||result.strings!=2)return 2;
    auto other=describe("strngtbl\n1\n\"play_pause_menu_intro\"\nscrobjs\nscrobj\n0\n");
    if(other.pause_object||!other.pause_literal)return 3;
    put(56,1);std::istringstream broken(pkg);
    try{index(broken,pkg.size());return 4;}catch(const std::runtime_error&){}
    return 0;
}
