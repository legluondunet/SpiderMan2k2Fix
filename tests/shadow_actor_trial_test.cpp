#include "shadow_actor_trial.h"
#include "shadow_actor_skin.h"
#include "shadow_actor_aux.h"
#include <cstring>
using namespace shadow_actor_trial;
int main() {
    FrameIndex f;
    if(f.submit({1,10,20})!=0||f.submit({2,10,21})!=1||f.root(1)!=0||
        f.skin(10,20)!=0||f.skin(10,21)!=1||f.skin(10,22)!=missing)return 1;
    f[0].receivers=1;f[0].skins=1;
    if(!f[0].paired()||f[1].paired())return 2;
    f.submit({3,10,20});
    if(f.skin(10,20)!=missing||f.skin(10,21)!=1)return 3;
    f.submit({2,11,30});
    if(f.root(2)!=missing||f.skin(10,21)!=missing||f.skin(11,30)!=missing)return 4;
    f.reset();
    if(f.size()||f.skin(10,20)!=missing||f.submit({1,0,20})!=missing)return 5;
    for(unsigned i=0;i<max_candidates;++i)
        if(f.submit({100+i,1000+i,2000+i})!=i)return 6;
    if(f.submit({10000,10001,10002})!=missing||!f.overflow()||f.root(100)!=missing)return 7;
    f.reset();
    if(f.overflow()||f.submit({1,10,20})!=0)return 8;
    for(bool submit:{false,true}) {
        const auto s=observer_stub(0x70000000,0x71000000,0x70000100,submit);
        auto u32=[&](unsigned i){std::uint32_t n=0;std::memcpy(&n,s.data()+i,4);return n;};
        if(s[22]!=(submit?24:0)||s[25]!=(submit?0:4)||s[28]!=(submit?4:8)||
            u32(30)!=0x71000000||s[46]!=0x9d||s[47]!=0xe9||
            std::uint32_t(0x70000000+s.size()+u32(48))!=0x70000100)return 9;
    }
    const auto all=shadow_draw_trial::material_stub(0x70000000,0x90b480,0x71000000,0x4015cd,true);
    for(unsigned i=1;i<9;++i)if(all[i]!=0x90)return 10;
    using namespace shadow_actor_skin;
    Matrix I{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    Matrix bind=I,pose=I;
    bind[12]=2;pose[0]=0;pose[1]=1;pose[4]=-1;pose[5]=0;pose[12]=10;
    auto combined=multiply(bind,pose);
    Vertex v{{1,0,0},{0,1,0},{0,-1,-1,-1},{1,0,0,0}};
    std::array<float,3> result{};
    if(!position(v,&combined,1,result)||result!=std::array<float,3>{10,3,0})return 11;
    std::array<Matrix,2> m{combined,I};
    v.bones[1]=1;v.weights={0.25f,0.75f,0,0};
    if(!position(v,m.data(),2,result)||result!=std::array<float,3>{3.25f,0.75f,0})return 12;
    v.bones[1]=2;if(position(v,m.data(),2,result))return 13;
    v.bones[1]=1;v.weights[1]=0.5f;if(position(v,m.data(),2,result))return 14;
    v.weights={1,0,0,0};
    std::array<std::uint32_t,0xec/4> header{};
    header[1]=1;header[2]=0x20000;header[0xe4/4]=1;header[0xe8/4]=0x30000;
    auto read=[&](std::uint32_t a,void* out,std::size_t n) {
        const void* src=nullptr;std::size_t size=0;
        switch(a) {
            case 0x10000:src=header.data();size=sizeof(header);break;
            case 0x20000:src=&v;size=sizeof(v);break;
            case 0x30000:src=bind.data();size=sizeof(bind);break;
            case 0x40000:src=pose.data();size=sizeof(pose);break;
        }
        if(!src||size!=n)return false;
        std::memcpy(out,src,n);return true;
    };
    unsigned budget=1,count=0;std::vector<std::uint32_t> skin;
    if(expand(0x10000,0x40000,read,budget,skin,count)!=Result::ok||
       count!=1||skin.size()!=6||budget!=0)return 15;
    std::memcpy(result.data(),skin.data(),sizeof(result));
    if(result!=std::array<float,3>{10,3,0})return 16;
    if(expand(0x10000,0x40000,read,budget,skin,count)!=Result::budget||count||!skin.empty())return 17;
    budget=1;
    if(expand(0x10000,0x50000,read,budget,skin,count)!=Result::read_failed)return 18;
    header[1]=max_vertices+1;
    if(expand(0x10000,0x40000,read,budget,skin,count)!=Result::unsupported)return 19;
    const auto ray=shadow_actor_aux::ray_stub(0x71000000);
    const auto blob=shadow_actor_aux::blob_stub(0x70000000,0x71000000,0x70000100);
    std::uint32_t operand=0;
    std::memcpy(&operand,ray.data()+28,4);
    if(operand!=0x71000000||ray[22]!=0x28||ray[42]!=0x45||ray[43]!=0x1c||ray.back()!=0xc3)return 20;
    std::memcpy(&operand,blob.data()+27,4);
    if(operand!=0x71000000||blob[43]!=7||blob[44]!=0xc7||blob[46]!=0x28||blob[55]!=0xe9)return 21;
    std::memcpy(&operand,blob.data()+56,4);
    if(std::uint32_t(0x70000000+blob.size()+operand)!=0x70000100)return 22;
    using namespace shadow_actor_aux;
    Point a{},b{};
    if(!retry_segment({1,7,3},{1,3,3},a,b)||a!=Point{1,7.25f,3}||b!=Point{1,-1,3})return 23;
    if(!retry_segment({1,7,3},{5,7,3},a,b)||b!=Point{1,-1,3})return 24;
    if(retry_segment({1,7,3},{1,7,3},a,b)||retry_segment({1,7,3},{1,-40,3},a,b))return 25;
    if(!replaces_blob(1,1,true,false)||!replaces_blob(1,1,false,true)||
       replaces_blob(1,1,false,false)||replaces_blob(1,2,true,true))return 26;
    float half=0.5f;std::memcpy(&operand,&half,4);
    if(opacity(0,0)!=1||opacity(1,0)!=0||opacity(1,operand)!=half||
        mask_alpha(half)!=48||mask_alpha(0)!=0||mask_alpha(1)!=96)return 27;
    shadow_draw_trial::Stream stream{};
    const float tilted[4][3]{{-1,-1,-1},{-1,1,1},{1,-1,-1},{1,1,1}};
    for(unsigned i=0;i<4;++i)std::memcpy(stream.data()+6*i,tilted[i],12);
    if(!surface_stream(stream,{0,0,0},{0,1,0},false))return 28;
    const auto aligned=shadow_draw_trial::receiver(shadow_draw_trial::capture(stream));
    if(std::abs(aligned.origin.y-0.005)>0.00001||
        std::abs(aligned.edge_u.y)>0.00001||std::abs(aligned.edge_v.y)>0.00001||
        shadow_projection::cross(aligned.edge_u,aligned.edge_v).y>=0)return 29;
    if(surface_stream(stream,{0,0,0},{1,0,0},false)||surface_stream(stream,{0,10,0},{0,1,0},false))return 30;
    // Real intro geometry: the near-vertical native cast misses the
    // wall at Z=118.265; the horizontal recast must hit at Peter's height.
    const Point start{140.393f,85.1085f,117.808f},end{140.393f,81.1236f,118.155f};
    const Point wn{0,0,-1},wp{140.393f,start[1],118.265f};
    if(!wall_segment(start,end,a,b)||a!=start||std::abs(b[2]-119.308f)>0.001f||
        !wall_hit(a,b,wp,wn)||wall_hit(a,b,{wp[0],wp[1]-3,wp[2]},wn)||
        wall_hit(a,b,wp,{0,1,0})||wall_hit(a,b,wp,{0,0,1})||
        !wall_segment(start,end,a,b,&wn)||!wall_hit(a,b,wp,wn))return 31;
    if(wall_segment({0,0,0},{0,-4,0},a,b))return 32;
    const float wall_quad[4][3]{{-1,-1,0},{-1,1,0},{1,-1,0},{1,1,0}};
    for(unsigned i=0;i<4;++i)std::memcpy(stream.data()+6*i,wall_quad[i],12);
    if(!surface_stream(stream,{0,0,0},wn,true))return 33;
    const auto wall=shadow_draw_trial::receiver(shadow_draw_trial::capture(stream));
    if(std::abs(wall.origin.z+0.005)>0.00001||std::abs(wall.edge_u.z)>0.00001||
        std::abs(wall.edge_v.z)>0.00001||shadow_projection::cross(wall.edge_u,wall.edge_v).z<=0)return 34;
    // A native wall contact at the crawler's height may be kept even
    // with essentially no separation from the wall. A far-below intro
    // hit, wrong-facing normal, ground or distant contact is rejected.
    const Point crawler{14.0f,136.9f,-13.1f},surface{14.0f,136.9f,-13.6165f};
    const Point outward{0,0,1};
    if(!nearby_wall_contact(crawler,surface,outward)||
        !nearby_wall_contact(surface,surface,outward)||
        nearby_wall_contact(crawler,surface,{0,0,-1})||
        nearby_wall_contact(crawler,surface,{0,1,0})||
        nearby_wall_contact(start,{wp[0],wp[1]-3,wp[2]},wn)||
        nearby_wall_contact(crawler,{surface[0],surface[1],surface[2]-2},outward))return 35;
    return 0;
}
