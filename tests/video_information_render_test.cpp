#include "video_information_render.h"
int main() {
    using namespace video_information_render;
    TitleContext title;
    if(title.video(true)||title.controls(true))return 27;
    title.present("VIDEO?OPTIONS",true,true);
    if(!title.video(true)||title.video(false)||title.controls(true))return 28;
    // The first native body can have zero recognized labels and no
    // arrows; the already presented title alone identifies the page.
    Frame first;first.begin(1920,1080);
    if(first.ready()||!title.video(true))return 29;
    title.present("CONTROL?OPTIONS",true,true);
    if(!title.controls(true)||title.video(true)||title.controls(false))return 30;
    title.present("OPTIONS",true,true);
    if(title.controls(true)||title.video(true))return 31;
    for(const auto* name:{"VIDEO","VIDEO?OPTIONS?","CONTROL?OPTIONS?"}) {
        title.present(name,true,true);
        if(title.video(true)||title.controls(true))return 32;
    }
    title.present("VIDEO?OPTIONS",true,true);
    title.present("VIDEO?OPTIONS",false,true);
    if(title.video(true))return 33;
    title.present("CONTROL?OPTIONS",true,false);
    if(title.controls(true))return 34;
    title.present("CONTROL?OPTIONS",true,true);
    title.reset();if(title.controls(true))return 35;
    Frame f;f.begin(1920,1080);if(f.ready())return 1;
    f.note_arrow(15);f.note_label(7);
    f.begin(1920,1080);if(f.previous)return 2;
    f.note_arrow(15);f.note_label(63);
    f.begin(1920,1080);if(f.ready()||!f.previous||!f.previous_full)return 3;
    f.note_arrow(15);if(!f.ready())return 4;
    f.note_label(63);f.begin(1920,1200);if(f.previous)return 11;
    f.note_arrow(15);f.note_label(63);f.reset();
    f.begin(1920,1200);if(f.previous)return 12;
    // Do not present an identified native transition frame, but keep
    // unrelated menus and a successfully replaced frame untouched.
    Frame p;p.begin(1920,1080);p.note_arrow(3);p.note_label(15);
    if(p.defer_native_present())return 17;
    p.begin(1920,1080);p.note_arrow(15);p.note_label(7);
    if(p.defer_native_present())return 18;
    p.begin(1920,1080);p.note_arrow(15);p.note_label(15);
    if(!p.defer_native_present()||p.defer_native_present())return 19;
    // Wine trace: labels=15 precedes the complete signature.
    p.begin(1920,1080);p.note_arrow(15);p.note_label(15);
    if(!p.ready()||p.previous_full||!p.defer_native_present())return 20;
    p.begin(1920,1080);p.note_arrow(15);p.note_label(15);
    if(!p.ready())return 21;
    p.drawn=true;if(p.defer_native_present())return 26;
    p.begin(1920,1080);
    if(p.deferred!=0)return 22;
    p.reset();
    for(unsigned i=0;i<4;++i) {
        p.begin(1920,1080);p.note_arrow(15);p.note_label(15);
        if(p.defer_native_present()!=(i<3))return 23;
    }
    p.begin(1920,1080);p.begin(1920,1080);
    p.note_arrow(15);p.note_label(63);
    if(!p.defer_native_present())return 24;
    p.reset();p.begin(1920,1080);p.note_arrow(15);p.note_label(63);p.drawn=true;
    if(p.defer_native_present())return 25;
    video_mode_observation::Sample s{};ui_quad::Vertex v{0,0,.000248333f,248333.f,0xffffffff,0,0};
    if(!page(s,1920,1080,v).empty())return 5;
    s.available=true;s.surface.format=22;
    for(int h:{1080,1200}) {
        int w=1920;s.surface.width=w;s.surface.height=h;
        auto p=page(s,w,h,v);if(p.empty()||p.size()>256)return 6;
        if(h==1080&&p.size()!=139)return 16;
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
        // Exact captured Wine/Windows leading glyphs, at both heights.
        struct Sample {char ch;float x,y,height,width;unsigned bit;};
        const Sample samples[]={{'D',192,.45f*h-22.499f,29.4f,19.6f,1},
          {'E',210.9f,.45f*h-22.499f,29.4f,16.8f,2},
          {'C',192,.35f*h-22.499f,29.4f,17.5f,4},
          {'O',208.8f,.35f*h-22.499f,29.4f,22.4f,8},
          {'C',870.225f,.60f*h-20.249f,26.46f,15.75f,16},
          {'U',885.345f,.60f*h-20.249f,26.46f,18.27f,32}};
        unsigned mask=0;
        for(const auto& a:samples) {
            const auto g=glyph(a.ch);const float u=g.x/512.f,v=g.y/512.f,u1=(g.x+g.w)/512.f,v1=(g.y+41)/512.f;
            const float x=a.x,y=a.y,r=x+a.width,bt=y+a.height;
            ui_quad::Quad quad{{{x,y,.000248333f,248333.f,0xffffffff,u,v},
                {r,y,.000248333f,248333.f,0xffffffff,u1,v},
                {x,bt,.000248333f,248333.f,0xffffffff,u,v1},
                {r,bt,.000248333f,248333.f,0xffffffff,u1,v1}}};
            ui_quad::Bounds bounds{};ui_quad::bounds(quad,bounds);
            const auto bit=label_bits(quad,bounds,w,h);if(bit!=a.bit)return 13;
            mask|=bit;bounds.l+=8;if(label_bits(quad,bounds,w,h))return 14;
        }
        if(mask!=63)return 15;
    }
    if(!control_family_guard("KEYBOARD?SETUP",false,false,false)||
       !control_family_guard("KEYBOARD?SETUP??",false,false,false)||
       !control_family_guard("CONTROL?OPTIONS",false,false,false)||
       !control_family_guard("CONTROLLER?SETUP",false,false,false))return 36;
    if(!control_family_guard("",true,false,false)||
       !control_family_guard("CONTROL?",false,true,false))return 37;
    if(control_family_guard("VIDEO?OPTIONS",true,true,false)||
       control_family_guard("AUDIO?OPTIONS",true,true,false)||
       control_family_guard("CONTROLLER?SETUP",true,true,true)||
       control_family_guard("",false,false,false))return 38;
    for(const auto dims:std::array<std::array<int,2>,11>{{{{640,480}},{{1024,768}},{{1600,1200}},{{2560,1440}},{{3840,2160}},{{2560,1080}},{{3440,1440}},{{5120,2160}},{{3840,1080}},{{5120,1440}},{{7680,2160}}}}) {
        const int w=dims[0],h=dims[1];
        s.surface.width=w;s.surface.height=h;
        auto quads=page(s,w,h,v);
        if(quads.empty()||quads.size()>256)return 39;
        for(const auto& q:quads) {
            ui_quad::Bounds b{};
            if(!ui_quad::bounds(q,b)||b.l<0||b.r>w||b.t<.2f*h||b.b>.8f*h)return 40;
        }
        // Native font metrics are normalized before body recognition.
        const auto g=glyph('D');
        const float u=g.x/512.f,vt=g.y/512.f,ur=(g.x+g.w)/512.f,vb=(g.y+41)/512.f;
        const float l=.2f*w,t=.4f*h,rr=l+19.6f*w/1024.f,bt=t+29.4f*h/768.f;
        ui_quad::Quad q{{{l,t,.000248333f,248333.f,0xffffffff,u,vt},
                         {rr,t,.000248333f,248333.f,0xffffffff,ur,vt},
                         {l,bt,.000248333f,248333.f,0xffffffff,u,vb},
                         {rr,bt,.000248333f,248333.f,0xffffffff,ur,vb}}};
        ui_quad::Bounds b{};
        if(!ui_quad::bounds(q,b)||!body_glyph(q,ui_quad::native_font_reference_bounds(b,w,h),w,h))return 41;
        ui_quad::Quad a{{{.53f*w,.188f*h,.000249167f,249167.f,0xffffffff,127.f/128,1.f/256},
                         {.57f*w,.188f*h,.000249167f,249167.f,0xffffffff,1.f/128,1.f/256},
                         {.53f*w,.292f*h,.000249167f,249167.f,0xffffffff,127.f/128,255.f/256},
                         {.57f*w,.292f*h,.000249167f,249167.f,0xffffffff,1.f/128,255.f/256}}};
        if(!ui_quad::bounds(a,b)||arrow(a,b,w,h)!=1)return 42;
    }
    return 0;
}
