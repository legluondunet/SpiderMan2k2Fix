#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace shadow_projection {

// Generic planar-shadow math. Coordinates, receiver extent and light direction
// are supplied by the caller; this file has no engine pointers or game assets.
struct Vec3 { double x=0,y=0,z=0; };
struct Vec2 { double x=0,y=0; };
inline Vec3 operator+(Vec3 a,Vec3 b) noexcept { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline Vec3 operator-(Vec3 a,Vec3 b) noexcept { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline Vec3 operator*(Vec3 a,double s) noexcept { return {a.x*s,a.y*s,a.z*s}; }
inline double dot(Vec3 a,Vec3 b) noexcept { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline Vec3 cross(Vec3 a,Vec3 b) noexcept {
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
inline bool finite(Vec3 a) noexcept {
    return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);
}
inline bool finite(Vec2 a) noexcept {
    return std::isfinite(a.x)&&std::isfinite(a.y)&&
        std::abs(a.x)<=1e6&&std::abs(a.y)<=1e6;
}
struct Receiver {
    Vec3 origin,edge_u,edge_v;
};
struct Projector {
    Vec3 origin,normal,direction,dual_u,dual_v;
    double denominator=0;
    bool valid=false;
};

// Build a mapping to receiver coordinates [0,1] x [0,1]. Oblique bases
// are accepted. Reject a degenerate receiver or a nearly parallel light.
inline Projector make_projector(Receiver r,Vec3 direction) noexcept {
    Projector p{};
    if(!finite(r.origin)||!finite(r.edge_u)||!finite(r.edge_v)||!finite(direction))return p;
    const auto uu=dot(r.edge_u,r.edge_u),vv=dot(r.edge_v,r.edge_v),uv=dot(r.edge_u,r.edge_v);
    const auto determinant=uu*vv-uv*uv;
    const auto dir2=dot(direction,direction);
    if(!std::isfinite(determinant)||determinant<=0||
        determinant<=1e-12*uu*vv||!std::isfinite(dir2)||dir2<=0)return p;
    p.origin=r.origin;
    p.normal=cross(r.edge_u,r.edge_v);
    p.direction=direction*(1/std::sqrt(dir2));
    p.denominator=dot(p.normal,p.direction);
    if(!std::isfinite(p.denominator)||std::abs(p.denominator)<=1e-6*std::sqrt(determinant))return {};
    p.dual_u=(r.edge_u*vv-r.edge_v*uv)*(1/determinant);
    p.dual_v=(r.edge_v*uu-r.edge_u*uv)*(1/determinant);
    p.valid=finite(p.normal)&&finite(p.direction)&&finite(p.dual_u)&&finite(p.dual_v);
    return p;
}

// Algebraic line-plane projection (not a visibility or receiver collision
// test). The runtime must separately reject unsuitable receivers/casters.
inline bool project(const Projector& p,Vec3 point,Vec2& result) noexcept {
    if(!p.valid||!finite(point))return false;
    const auto delta=point-p.origin;
    const auto t=-dot(delta,p.normal)/p.denominator;
    const auto hit=delta+p.direction*t;
    const Vec2 uv{dot(hit,p.dual_u),dot(hit,p.dual_v)};
    if(!finite(uv))return false;
    result=uv;return true;
}
inline constexpr unsigned max_mask_dimension=256,max_strip_vertices=8192;
struct Mask {
    std::uint8_t* data=nullptr;
    std::size_t capacity=0;
    unsigned width=0,height=0;
    bool valid() const noexcept {
        return data&&width&&height&&width<=max_mask_dimension&&height<=max_mask_dimension&&
            capacity>=std::size_t(width)*height;
    }
};
// Shared across all strips of one caster; discard a partially painted
// mask if the budget is exhausted. This bounds pathological triangle work.
struct RasterBudget { std::size_t remaining=262144; };
enum class TriangleResult { invalid,degenerate,outside,covered,budget_exhausted };
inline double edge(Vec2 a,Vec2 b,Vec2 q) noexcept {
    return (b.x-a.x)*(q.y-a.y)-(b.y-a.y)*(q.x-a.x);
}

// Two-sided binary coverage: overlapping triangles write the same value,
// rather than darkening the shadow repeatedly. Pixel-center coverage is
// clipped to the receiver. Softening/opacity is a separate compositing step.
inline TriangleResult paint_triangle(Mask m,Vec2 a,Vec2 b,Vec2 c,RasterBudget& budget) noexcept {
    if(!m.valid()||!finite(a)||!finite(b)||!finite(c))return TriangleResult::invalid;
    const auto area=edge(a,b,c);
    if(std::abs(area)<=1e-14)return TriangleResult::degenerate;
    const auto minx=std::min({a.x,b.x,c.x}),maxx=std::max({a.x,b.x,c.x});
    const auto miny=std::min({a.y,b.y,c.y}),maxy=std::max({a.y,b.y,c.y});
    if(maxx<0||maxy<0||minx>1||miny>1)return TriangleResult::outside;
    const auto x0=static_cast<unsigned>(std::floor(std::clamp(minx,0.0,1.0)*m.width));
    const auto x1=static_cast<unsigned>(std::ceil(std::clamp(maxx,0.0,1.0)*m.width));
    const auto y0=static_cast<unsigned>(std::floor(std::clamp(miny,0.0,1.0)*m.height));
    const auto y1=static_cast<unsigned>(std::ceil(std::clamp(maxy,0.0,1.0)*m.height));
    const auto work=std::size_t(x1-x0)*(y1-y0);
    if(work>budget.remaining)return TriangleResult::budget_exhausted;
    budget.remaining-=work;
    bool covered=false;
    const double sign=area>0?1:-1;
    for(unsigned y=y0;y<y1;++y)for(unsigned x=x0;x<x1;++x) {
        const Vec2 q{(x+0.5)/m.width,(y+0.5)/m.height};
        if(sign*edge(a,b,q)>=-1e-12&&sign*edge(b,c,q)>=-1e-12&&sign*edge(c,a,q)>=-1e-12) {
            m.data[std::size_t(y)*m.width+x]=255;
            covered=true;
        }
    }
    return covered?TriangleResult::covered:TriangleResult::outside;
}
struct StripResult {
    unsigned covered=0,degenerate=0,outside=0,invalid=0;
    bool accepted=false,exhausted=false;
};

// Each native strip must be passed separately, never joined to another strip.
// Repeated strip vertices naturally produce degenerate triangles.
// If any vertices are invalid, a runtime consumer must fall back rather
// than treating the partially painted mask as a verified silhouette.
inline StripResult paint_strip(Mask m,const Projector& p,const Vec3* positions,
    std::size_t count,RasterBudget& budget) noexcept {
    StripResult out{};
    if(!m.valid()||!p.valid||!positions||count<3||count>max_strip_vertices)return out;
    out.accepted=true;
    Vec2 a{},b{};
    bool good_a=project(p,positions[0],a),good_b=project(p,positions[1],b);
    for(std::size_t i=2;i<count;++i) {
        Vec2 c{};
        const bool good_c=project(p,positions[i],c);
        const auto result=good_a&&good_b&&good_c?paint_triangle(m,a,b,c,budget):TriangleResult::invalid;
        switch(result) {
        case TriangleResult::covered:++out.covered;break;
        case TriangleResult::degenerate:++out.degenerate;break;
        case TriangleResult::outside:++out.outside;break;
        case TriangleResult::invalid:++out.invalid;break;
        case TriangleResult::budget_exhausted:out.exhausted=true;return out;
        }
        a=b;b=c;good_a=good_b;good_b=good_c;
    }
    return out;
}
} // namespace shadow_projection
