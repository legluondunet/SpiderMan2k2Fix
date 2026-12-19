#include "shadow_projection.h"
#include <array>
#include <limits>

using namespace shadow_projection;
static bool near(double a,double b) { return std::abs(a-b)<1e-10; }
int main() {
    // A horizontal receiver, downward oblique light.
    auto p=make_projector({{0,0,0},{4,0,0},{0,0,4}},{1,-2,0});
    Vec2 uv{};
    if(!p.valid||!project(p,{1,2,2},uv)||!near(uv.x,0.5)||!near(uv.y,0.5))return 1;
    if(make_projector({{0,0,0},{4,0,0},{0,0,4}},{1,0,0}).valid)return 2;
    if(make_projector({{0,0,0},{1,0,0},{2,0,0}},{0,-1,0}).valid)return 3;
    // Sloped, oblique receiver; projector solves the full basis.
    Receiver slope{{4,3,-2},{2,1,0},{1,0,2}};
    auto q=make_projector(slope,{0,-1,0});
    auto on=slope.origin+slope.edge_u*0.25+slope.edge_v*0.75;
    if(!q.valid||!project(q,on+Vec3{0,5,0},uv)||!near(uv.x,0.25)||!near(uv.y,0.75))return 4;
    // World positions projected into one mask, two triangles of a square.
    p=make_projector({{0,0,0},{1,0,0},{0,0,1}},{0,-1,0});
    std::array<std::uint8_t,16*16+2> raw{};
    raw.front()=raw.back()=17;
    Mask m{raw.data()+1,16*16,16,16};
    RasterBudget budget;
    const Vec3 strip[]{{0.25,1,0.25},{0.25,2,0.75},{0.75,3,0.25},{0.75,1,0.75}};
    const auto r=paint_strip(m,p,strip,4,budget);
    if(!r.accepted||r.covered!=2||r.invalid||
        std::count(raw.begin(),raw.end(),std::uint8_t(255))!=64)return 5;
    const auto first=raw;
    if(!paint_strip(m,p,strip,4,budget).accepted||raw!=first)return 6; // no compounding opacity
    if(paint_triangle(m,{0.25,0.25},{0.75,0.25},{0.25,0.75},budget)!=TriangleResult::covered||raw!=first)return 7;
    // Repeated entries, off-receiver triangles, malformed data and mask bounds.
    if(paint_triangle(m,{0,0},{0,0},{1,1},budget)!=TriangleResult::degenerate)return 8;
    if(paint_triangle(m,{-3,0},{-2,1},{-1,0},budget)!=TriangleResult::outside)return 9;
    if(paint_triangle(m,{-1,-1},{2,-1},{-1,2},budget)!=TriangleResult::covered||
        raw.front()!=17||raw.back()!=17)return 10;
    Mask bad{raw.data(),1,16,16};
    if(paint_strip(bad,p,strip,4,budget).accepted||paint_strip(m,p,strip,max_strip_vertices+1,budget).accepted)return 11;
    Vec3 invalid[]{{0,1,0},{0,1,1},{std::numeric_limits<double>::quiet_NaN(),1,0}};
    if(paint_strip(m,p,invalid,3,budget).invalid!=1)return 12;
    // Independent casters can share projection math with different positions.
    std::array<std::uint8_t,256> left{},right{};
    const Vec3 left_strip[]{{0,1,0},{0,1,0.5},{0.5,1,0}};
    const Vec3 right_strip[]{{0.5,1,0},{0.5,1,0.5},{1,1,0}};
    if(paint_strip({left.data(),left.size(),16,16},p,left_strip,3,budget).covered!=1||
        paint_strip({right.data(),right.size(),16,16},p,right_strip,3,budget).covered!=1||
        left==right)return 13;
    RasterBudget tiny{1};
    const auto before=left;
    if(paint_strip({left.data(),left.size(),16,16},p,left_strip,3,tiny).exhausted!=true||
        left!=before||tiny.remaining!=1)return 14;
    return 0;
}
