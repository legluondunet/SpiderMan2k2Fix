#include "video_information_render.h"
int main() {
    using namespace video_information_render;
    Frame f;f.begin();if(f.ready())return 1;
    f.note_arrow(1);f.note_arrow(2);f.note_arrow(4);f.note_arrow(8);f.detail=true;
    f.begin();if(f.ready()||!f.previous)return 2;
    f.note_arrow(15);if(!f.ready())return 3;
    f.begin();if(f.previous)return 4;
    video_mode_observation::Sample s{};ui_quad::Vertex v{0,0,.000248333f,248333.f,0xffffffff,0,0};
    if(!page(s,1920,1080,v).empty())return 5;
    s.available=true;s.surface.format=22;
    for(int h:{1080,1200}) {
        int w=1920;s.surface.width=w;s.surface.height=h;
        auto p=page(s,w,h,v);if(p.empty()||p.size()>256)return 6;
        const auto canvas=graphics::fit_4_3(w,h);
        for(const auto& q:p) {
            ui_quad::Bounds b{};if(!ui_quad::bounds(q,b)||b.l<canvas.x||b.r>canvas.x+canvas.w||
                b.t<.2f*h||b.b>.8f*h)return 7;
            for(const auto& a:q)if(a.u<0||a.u>1||a.v<0||a.v>1||a.diffuse!=0xffffffff)return 8;
        }
        ui_quad::Quad q{{{.53f*w,.188f*h,.000249167f,249167.f,0xffffffff,127.f/128,1.f/256},
                         {.57f*w,.188f*h,.000249167f,249167.f,0xffffffff,1.f/128,1.f/256},
                         {.53f*w,.292f*h,.000249167f,249167.f,0xffffffff,127.f/128,255.f/256},
                         {.57f*w,.292f*h,.000249167f,249167.f,0xffffffff,1.f/128,255.f/256}}};
        ui_quad::Bounds b{};ui_quad::bounds(q,b);if(arrow(q,b,w,h)!=1)return 9;
        q[0].diffuse=0xff000000;if(arrow(q,b,w,h))return 10;
    }
    return 0;
}
