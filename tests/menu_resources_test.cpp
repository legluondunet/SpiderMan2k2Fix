#include "menu_resources.h"
#include <sstream>
int main() {
    using namespace menu_resources;
    std::string data="xxCOMMON.SC";
    data.push_back('\0');
    data+="pause_MENU;TEXT_BLOCK_WIDGET;common.sc;frontendfont";
    for(unsigned i=0;i<20;++i)data+=" game paused";
    for(auto block:{1u,7u,19u,1024u}) {
        std::istringstream in(data);
        const auto result=scan(in,block);
        if(result.bytes!=data.size()||result.hits[0].count!=2||
           result.hits[0].first[0]!=2||result.hits[0].stored!=2||
           result.hits[1].count!=1||result.hits[1].first[0]!=12||
           result.hits[2].count!=1||result.hits[8].count!=1||
           result.hits[9].count!=20||result.hits[9].stored!=8||
           result.hits[14].count!=0)return 1;
    }
    std::istringstream empty("");
    if(scan(empty,8).bytes!=0)return 2;
    std::istringstream partial("common.s");
    if(scan(partial,1).hits[0].count)return 3;
    return 0;
}
