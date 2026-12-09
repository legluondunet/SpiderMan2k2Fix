#include "transition_history.h"
int main() {
    using namespace transition_history;
    History h;
    Group g{};g.text=true;g.count=1;g.bounds={10,20,25,40};
    h.at(100).add(g);g.bounds={25,20,40,40};h.at(110).add(g);
    unsigned buckets=0;
    h.visit(0,120,[&](const Bucket& b){++buckets;
        if(b.text_count!=1||b.text[0].count!=2||b.text[0].bounds.r!=40)buckets=100;
    });
    if(buckets!=1)return 1;
    for(unsigned i=0;i<100;++i)h.at(200+i*100).add(g);
    buckets=0;h.visit(5100,10100,[&](const Bucket& b){if(b.last<5100||b.first>10100)buckets=1000;++buckets;});
    if(buckets!=51)return 2;
    buckets=0;h.visit(100,100,[&](const Bucket&){++buckets;});
    if(buckets)return 3;
    auto& b=h.at(10200);
    for(int i=0;i<14;++i){g.depth=i;b.add(g);}
    if(b.text_count!=12||b.overflow!=2)return 4;
    g.known_loading=true;g.depth=99;b.add(g);
    if(!b.text[0].known_loading||b.overflow!=3)return 5;
    h.at(1).add(g);buckets=0;h.visit(0,20000,[&](const Bucket&){++buckets;});
    if(buckets!=1)return 6;
    ui_quad::Quad q{{{10,20,.001f,1000,0xffffffff,0,0},{25,20,.001f,1000,0xffffffff,.04f,0},
                     {10,40,.001f,1000,0xffffffff,0,.06f},{25,40,.001f,1000,0xffffffff,.04f,.06f}}};
    ui_quad::Bounds bounds{};Group sample{};
    if(!ui_quad::bounds(q,bounds)||!describe(q,bounds,1920,1080,false,false,sample)||
       !sample.text||sample.known_tip||sample.count!=1)return 7;
    if(describe(q,{10,2000,25,2020},1920,1080,false,false,sample))return 8;
    return 0;
}
