#include "controller_guide.h"
using namespace controller_guide;
int main() {
    if(family(0x054c)!=Family::playstation||family(0x045e)!=Family::xbox||
       family(0)!=Family::xbox)return 1;
    if(control(rows[2],Family::playstation)!="CROSS"||
       control(rows[2],Family::xbox)!="A"||
       control(rows[3],Family::playstation)!="CIRCLE"||
       control(rows[4],Family::xbox)!="X"||
       control(rows[7],Family::xbox)!="LT"||
       control(rows[9],Family::playstation)!="R2")return 2;
    ui_quad::Vertex v{0,0,.000248333f,248333.f,0xffffffff,0,0};
    for(auto f:{Family::playstation,Family::xbox}) {
        for(auto size:{std::array<int,2>{640,480},{1024,768},{1920,1080},{1920,1200}}) {
            const auto w=size[0],h=size[1];
            const auto c=graphics::fit_4_3(w,h);
            const auto quads=page(f,w,h,v);
            if(quads.empty()||quads.size()>256)return 3;
            for(const auto& q:quads) {
                ui_quad::Bounds b{};
                if(!ui_quad::bounds(q,b)||b.l<c.x||b.r>c.x+c.w||
                   b.t<c.y+.18f*c.h||b.b>c.y+.79f*c.h)return 4;
                for(const auto& vertex:q)if(vertex.u<0||vertex.u>1||
                    vertex.v<0||vertex.v>1||vertex.diffuse!=0xffffffff)return 5;
            }
        }
    }
    if(!page(Family::xbox,0,0,v).empty())return 6;
    return 0;
}
