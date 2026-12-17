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
    auto quad=[](float l,float t,float r,float b,float z,float rhw,float u,float vv,float u1,float v1,unsigned color) {
        return ui_quad::Quad{{{l,t,z,rhw,color,u,vv},{r,t,z,rhw,color,u1,vv},
                            {l,b,z,rhw,color,u,v1},{r,b,z,rhw,color,u1,v1}}};
    };
    ui_quad::Bounds b{};
    auto upper=quad(-288,-237.6f,2208,194.4f,.0003325f,332500,.5f,.5f,.5f,.5f,0xff000000);
    auto lower=quad(-288,885.6f,2208,1317.6f,.0003325f,332500,.5f,.5f,.5f,.5f,0xff000000);
    Evidence e;
    if(!ui_quad::bounds(upper,b)||(e.mattes|=matte(upper,b,1920,1080))!=1)return 7;
    if(!ui_quad::bounds(lower,b)||(e.mattes|=matte(lower,b,1920,1080))!=3||e.ready())return 8;
    auto left=quad(105.6f,915.84f,201.6f,984.96f,.000249167f,249167,127.f/128,1.f/256,1.f/128,255.f/256,0xffffffff);
    auto right=quad(1142.4f,915.84f,1238.4f,984.96f,.000249167f,249167,1.f/128,1.f/256,127.f/128,255.f/256,0xffffffff);
    if(!ui_quad::bounds(left,b)||(e.arrows|=selector_arrow(left,b,1920,1080))!=1||e.ready())return 9;
    if(!ui_quad::bounds(right,b)||(e.arrows|=selector_arrow(right,b,1920,1080))!=3||!e.ready())return 10;
    auto foot=quad(549.675f,928.125f,567.525f,950.175f,.000248333f,248333,170.f/512,94.f/512,203.f/512,135.f/512,0xffffffff);
    if(!ui_quad::bounds(foot,b)||!footer_glyph(foot,b,1920,1080)||setup_body_glyph(foot,b,1920,1080))return 11;
    auto body=quad(169.25f,441.431f,186.05f,465.931f,.000248333f,248333,445.f/512,41.f/512,468.f/512,75.f/512,0xffffffff);
    if(!ui_quad::bounds(body,b)||!setup_body_glyph(body,b,1920,1080)||footer_glyph(body,b,1920,1080))return 12;
    auto digit=quad(568,441.431f,584,465.931f,.0002475f,247500,32.f/512,41.f/512,55.f/512,75.f/512,0xffff8080);
    if(!ui_quad::bounds(digit,b)||!setup_body_glyph(digit,b,1920,1080))return 16;
    auto target=quad(1088,631.511f,1112,656.011f,.000249167f,249167,40.f/512,48.f/512,63.f/512,89.f/512,0xffffffff);
    if(!ui_quad::bounds(target,b)||!setup_body_glyph(target,b,1920,1080))return 17;
    auto unrelated=target;
    for(auto& x:unrelated)x.y+=43.f;
    if(!ui_quad::bounds(unrelated,b)||setup_body_glyph(unrelated,b,1920,1080))return 18;
    if(!ui_quad::bounds(left,b)||setup_body_glyph(left,b,1920,1080))return 19;
    if(!ui_quad::bounds(upper,b)||setup_body_glyph(upper,b,1920,1080))return 20;
    e.reset();if(e.ready()||e.drawn)return 13;
    for(auto f:{Family::playstation,Family::xbox}) {
        auto q=footer_page(f,1920,1080,v);
        if(q.empty())return 14;
        for(auto& x:q)if(!ui_quad::bounds(x,b)||b.t<885.6f||b.b>984.96f||b.l<400||b.r>1000)return 15;
    }
    for(auto f:{Family::playstation,Family::xbox}) {
        for(auto size:{std::array<int,2>{1280,720},{1920,1080},{1920,1200}}) {
            const int w=size[0],h=size[1];
            auto q=footer_page(f,w,h,v,true);
            if(q.empty())return 21;
            float left=float(w),right=0;
            for(const auto& cell:q) {
                if(!ui_quad::bounds(cell,b)||b.t<.82f*h||b.b>.92f*h||
                   std::fabs((b.b-b.t)-42.f*.00078f*graphics::fit_4_3(w,h).h)>.02f)return 22;
                left=(std::min)(left,b.l);right=(std::max)(right,b.r);
            }
            if(std::fabs((left+right)*.5f-w*.5f)>2.f)return 23;
        }
    }
    // Preserve every submitted vertex of the accepted build 212 layout
    // while moving both menus to the common paired-row renderer.
    namespace vr=video_information_render;
    const auto same=[](const auto& a,const auto& b) {
        if(a.size()!=b.size())return false;
        for(std::size_t i=0;i<a.size();++i)
            for(unsigned j=0;j<4;++j) {
                const auto& x=a[i][j];const auto& y=b[i][j];
                if(x.x!=y.x||x.y!=y.y||x.z!=y.z||x.rhw!=y.rhw||
                   x.diffuse!=y.diffuse||x.u!=y.u||x.v!=y.v)return false;
            }
        return true;
    };
    for(auto dim:std::array<std::array<int,2>,13>{{{{640,480}},{{1024,768}},{{1280,720}},{{1920,1080}},{{1920,1200}},{{2560,1440}},{{3840,2160}},{{2560,1080}},{{3440,1440}},{{5120,2160}},{{3840,1080}},{{5120,1440}},{{7680,2160}}}}) {
        const int w=dim[0],h=dim[1];
        const auto c=graphics::fit_4_3(w,h);
        for(auto f:{Family::playstation,Family::xbox}) {
            std::vector<ui_quad::Quad> expected;
            const float scale=.00066f*c.h;
            const auto old_column=[&](const auto& indices,float l,float r) {
                for(unsigned j=0;j<indices.size();++j) {
                    const auto& row=rows[indices[j]];
                    const float y=c.y+(.245f+.079f*j)*c.h;
                    vr::text(expected,row.action,l,y,scale,v);
                    const auto label=control(row,f);
                    vr::text(expected,label,r-vr::text_width(label,scale),y,scale,v);
                }
            };
            old_column(std::array<unsigned,7>{0,1,2,4,3,5,12},c.x+.065f*c.w,c.x+.46f*c.w);
            old_column(std::array<unsigned,6>{6,7,8,9,10,11},c.x+.54f*c.w,c.x+.935f*c.w);
            if(!same(expected,page(f,w,h,v)))return 24;
            for(bool centered:{false,true}) {
                expected.clear();
                const auto label=footer(f);
                const float fs=centered?.00078f*c.h:.00052f*h;
                const float center=c.x+(centered?.5f:.35f)*c.w;
                vr::text(expected,label,center-vr::text_width(label,fs)*.5f,.87f*h,fs,v);
                if(!same(expected,footer_page(f,w,h,v,centered)))return 25;
            }
        }
        video_mode_observation::Sample sample{};
        sample.available=true;sample.surface.width=w;sample.surface.height=h;sample.surface.format=22;
        const auto model=video_information::rows(sample);
        const auto layout=video_information::layout(w,h);
        std::vector<ui_quad::Quad> expected;
        const float scale=.00085f*h;
        for(unsigned i=0;i<model.size();++i) {
            vr::text(expected,model[i].label,float(layout.left),float(layout.row_y[i]),scale,v);
            vr::text(expected,model[i].value,layout.right-vr::text_width(model[i].value,scale),float(layout.row_y[i]),scale,v);
        }
        if(!same(expected,vr::page(sample,w,h,v)))return 26;
    }
    std::vector<ui_quad::Quad> preserved;
    vr::text(preserved,"A",0,20,1,v);
    const auto before=preserved;
    const std::array<vr::TextRow,2> bad{{{"A","B",20},{"LONG LABEL","LONG VALUE",40}}};
    if(vr::append_rows(preserved,bad,{0,100,1,.9f},v)||!same(before,preserved))return 27;
    return 0;
}
