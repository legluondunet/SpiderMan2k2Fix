#include "loading_frame_evidence.h"
int main() {
    using namespace loading_frame_evidence;
    Evidence e;
    if(e.kind()!=Kind::none)return 1;
    for(unsigned i=0;i<3;++i)e.add(false,true,0);
    if(e.kind()!=Kind::none)return 2;
    e.add(false,true,0);
    if(e.kind()!=Kind::illustrated)return 3;
    for(unsigned i=0;i<4;++i)e.add(true,false,0);
    if(e.kind()!=Kind::tip)return 4;
    e.reset();
    for(unsigned i=0;i<5;++i)e.add(false,false,1u<<i);
    if(e.kind()!=Kind::none)return 5;
    e.add(false,false,32);
    if(e.kind()!=Kind::illustrated)return 6;
    e.reset();
    if(e.kind()!=Kind::none)return 7;
    for(const auto dims:std::array<std::array<int,2>,13>{{{{640,480}},{{1024,768}},{{1600,1200}},{{1920,1080}},{{1920,1200}},{{2560,1440}},{{3840,2160}},{{2560,1080}},{{3440,1440}},{{5120,2160}},{{3840,1080}},{{5120,1440}},{{7680,2160}}}}) {
        const int w=dims[0],h=dims[1];
        const float xs[]={0.f,.2f*w,.6f*w,float(w)};
        const float ys[]={0.f,(8.f/15.f)*h,(16.f/15.f)*h};
        for(unsigned row=0;row<2;++row)for(unsigned col=0;col<3;++col) {
            const auto l=xs[col],r=xs[col+1],top=ys[row],bottom=ys[row+1];
            ui_quad::Quad q{{{l,top,.0000999149f,999167.f,0xffffffff,.001953125f,.001953125f},
                            {r,top,.0000999149f,999167.f,0xffffffff,.998046875f,.001953125f},
                            {l,bottom,.0000999149f,999167.f,0xffffffff,.001953125f,.998046875f},
                            {r,bottom,.0000999149f,999167.f,0xffffffff,.998046875f,.998046875f}}};
            ui_quad::Bounds b{l,top,r,bottom};
            if(tile(q,b,w,h)!=(1u<<(row*3+col)))return 8;
            q[0].diffuse=0xff000000;
            if(tile(q,b,w,h))return 9;
            q[0].diffuse=0xffffffff;q[0].rhw=582500;
            if(tile(q,b,w,h))return 10;
        }
    }
    return 0;
}
