#include "ui_quad.h"
#include <limits>
#include <cmath>
#include <cstring>
int main() {
    using namespace ui_quad;
    Quad q{{{0,100,.1f,1,0xffffffff,0,0},{1920,100,.1f,1,0xffffffff,1,0},
            {0,500,.1f,1,0xffffffff,0,1},{1920,500,.1f,1,0xffffffff,1,1}}},out{};
    if(!map(q,out,1920,1200))return 1;
    if(std::fabs(out[0].x-160)>.01f||std::fabs(out[1].x-1760)>.01f||
       out[0].y!=q[0].y)return 2;
    for(unsigned i=0;i<4;++i)
        if(std::memcmp(&q[i].z,&out[i].z,20)!=0)return 3;
    if(map(q,out,1600,1200))return 4;
    q[0].x=std::numeric_limits<float>::quiet_NaN();
    if(map(q,out,1920,1200))return 5;
    q[0].x=0;q[0].y=q[1].y=0;q[2].y=q[3].y=1200;
    if(map(q,out,1920,1200))return 6;
    q[2].y=q[3].y=200;
    if(map(q,out,1920,1200))return 7;
    return 0;
}
