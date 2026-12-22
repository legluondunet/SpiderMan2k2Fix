#ifdef NDEBUG
#undef NDEBUG
#endif
#include "screenshot_toast.h"
#include <cassert>
#include <vector>

int main() {
    using namespace screenshot_toast;
    Notice n;
    assert(n.visible(500,true)==Result::none);
    n.publish(Result::saved,100);
    assert(n.visible(2099,true)==Result::saved);
    assert(n.visible(2100,true)==Result::none);
    n.publish(Result::failed,2110);
    n.publish(Result::saved,2200);
    assert(n.visible(4199,true)==Result::saved);
    assert(n.visible(4200,true)==Result::none);
    n.publish(Result::failed,5000);
    assert(n.visible(5001,false)==Result::none);
    n.publish(Result::failed,5000);
    assert(n.visible(4999,true)==Result::none);
    assert(message(Result::saved)=="SCREENSHOT SAVED");
    assert(message(Result::failed)=="SCREENSHOT FAILED");
    for(const auto dims:{std::array<int,2>{640,480},{1024,768},{1920,1080},{1920,1200},{3840,2160},{2560,1080}}) {
        for(const auto result:{Result::saved,Result::failed}) {
            const auto p=layout(dims[0],dims[1],result);
            assert(p.left==0&&p.top>0&&p.right<dims[0]&&p.bottom<dims[1]);
            assert(p.scale>0&&p.border>=1&&p.padding>=4);
            std::vector<ui_quad::Quad> quads;
            const ui_quad::Vertex basis{0,0,0,1,0xffffffff,0,0};
            video_information_render::text(quads,message(result),p.padding+p.border,
                (p.top+p.bottom)*.5f,p.scale,basis);
            unsigned mask=0;
            for(const auto& q:quads) {
                ui_quad::Bounds b{};
                assert(ui_quad::bounds(q,b));
                assert(b.l>=p.left&&b.r<=p.right-p.border&&b.t>=p.top+p.border&&b.b<=p.bottom-p.border);
                const auto bit=glyph_bit(q);assert(bit!=0);mask|=bit;
            }
            assert(distinct_glyphs(mask));
            auto wrong=quads.front();wrong[3].v+=.01f;
            assert(glyph_bit(wrong)==0);
        }
    }
    assert(!distinct_glyphs(0)&&!distinct_glyphs(1)&&distinct_glyphs(3));
    assert(layout(0,0,Result::saved).scale==0);
}
