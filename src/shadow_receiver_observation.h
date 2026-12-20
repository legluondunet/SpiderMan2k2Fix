#pragma once
#include "shadow_projection.h"
#include <array>
#include <cstring>
#include <vector>

namespace shadow_receiver_observation {
using namespace shadow_projection;

inline constexpr unsigned mask_size=128,max_mapped_vertices=32768,max_sections=128,max_references=65536;
inline constexpr unsigned shadow_peak_alpha=96;
inline constexpr int soft_radius=4;
using ShadowMask=std::array<std::uint8_t,mask_size*mask_size>;

// Two five-tap box passes per axis produce a separable triangular
// feather (radius four). Running sums keep the cost linear in texels;
// samples outside the texture are transparent.
template<unsigned Stride>
inline void box_filter(const ShadowMask& source,ShadowMask& target) noexcept {
    constexpr int n=static_cast<int>(mask_size),radius=soft_radius/2;
    for(int line=0;line<n;++line) {
        const unsigned start=Stride==1?line*mask_size:line;
        const auto sample=[&](int i) -> unsigned {
            return i>=0&&i<n?source[start+i*Stride]:0u;
        };
        unsigned sum=0;
        for(int i=-radius;i<=radius;++i)sum+=sample(i);
        for(int i=0;i<n;++i) {
            target[start+i*Stride]=static_cast<std::uint8_t>((sum+radius)/(2*radius+1));
            sum+=sample(i+radius+1);
            sum-=sample(i-radius);
        }
    }
}
inline void soften_mask(const ShadowMask& source,ShadowMask& target) noexcept {
    ShadowMask scratch{};
    box_filter<1>(source,scratch);
    box_filter<1>(scratch,target);
    box_filter<mask_size>(target,scratch);
    box_filter<mask_size>(scratch,target);
}
inline unsigned coverage_alpha(unsigned coverage,unsigned peak=shadow_peak_alpha) noexcept {
    return (coverage*std::min(peak,shadow_peak_alpha)+127u)/255u;
}
// The feather must fit inside the projected quad even when the native
// receiver is much smaller than the silhouette. Leave two additional
// transparent texels to keep the sampler away from the border.
inline void pad_fit_axis(double minimum,double maximum,double& lo,double& hi) noexcept {
    constexpr double rim=double(soft_radius+2)/mask_size;
    const double padding=(hi-lo)*rim/(1.0-2.0*rim);
    lo=std::min(lo,minimum-padding);
    hi=std::max(hi,maximum+padding);
}

struct Result {
    bool receiver_valid=false,topology_known=false,mask_valid=false,budget_exhausted=false;
    unsigned mapped=0,sections=0,strips=0,bad_strips=0,triangles=0,covered=0,degenerate=0,
        outside=0,invalid=0,pixels=0,projected_vertices=0,outside_vertices=0;
    std::uint32_t hash=2166136261u;
    Vec3 origin{},normal{};
    double width=0,height=0,quad_error=0;
    Vec2 uv_min{},uv_max{};
    bool fit_valid=false;
    Vec2 fit_min{},fit_max{};
    unsigned fitted_outside=0,border_pixels=0;
    Receiver fitted_receiver{};
};
inline Vec3 position(const std::uint32_t* words) noexcept {
    float v[3]{};
    std::memcpy(v,words,12);
    return {v[0],v[1],v[2]};
}

// A guarded reader for the candidate US 1.3 CPU-skin topology. This
// routine never dereferences native pointers directly and retains no
// addresses or proprietary geometry after returning.
template<class Read>
Result observe(std::uint32_t mesh,const std::uint32_t* skin,unsigned vertices,
    const std::uint32_t* quad,Read read,bool fit=false,
    std::array<std::uint8_t,mask_size*mask_size>* output=nullptr,Vec3 direction={0,-1,0}) {
    Result out{};
    if(output)output->fill(0);
    if(!skin||!quad||!vertices||vertices>max_strip_vertices)return out;
    const auto a=position(quad),b=position(quad+3),c=position(quad+6),d=position(quad+9);
    if(!finite(a)||!finite(b)||!finite(c)||!finite(d))return out;
    const Receiver receiver{a,c-a,b-a};
    out.origin=a;
    const auto u=receiver.edge_u,v=receiver.edge_v;
    out.width=std::sqrt(dot(u,u));out.height=std::sqrt(dot(v,v));
    const auto error=d-(a+u+v);
    out.quad_error=std::sqrt(dot(error,error));
    const auto normal=cross(u,v);
    const auto length=std::sqrt(dot(normal,normal));
    if(!std::isfinite(out.quad_error)||!std::isfinite(length)||length<=1e-12||
        out.quad_error>0.001*std::max(out.width,out.height))return out;
    out.normal=normal*(1/length);
    // Default vertical projection preserves the validated ground path.
    // The scripted wall path may supply the actual receiver normal instead.
    auto projector=make_projector(receiver,direction);
    if(!projector.valid)return out;
    out.receiver_valid=true;
    std::vector<Vec3> positions(vertices);
    for(unsigned i=0;i<vertices;++i) {
        positions[i]=position(skin+i*6);
        Vec2 p{};
        if(!project(projector,positions[i],p))continue;
        if(!out.projected_vertices)out.uv_min=out.uv_max=p;
        else {
            out.uv_min={std::min(out.uv_min.x,p.x),std::min(out.uv_min.y,p.y)};
            out.uv_max={std::max(out.uv_max.x,p.x),std::max(out.uv_max.y,p.y)};
        }
        ++out.projected_vertices;
        if(p.x<0||p.x>1||p.y<0||p.y>1)++out.outside_vertices;
    }
    if(fit) {
        // Keep the original footprint and extend only as needed. A margin
        // of four native UV percent gives a small transparent texture rim.
        // Never allow a bad skin/receiver pair to create a huge ground quad.
        if(out.projected_vertices!=vertices)return out;
        constexpr double margin=0.04,max_scale=4.0;
        out.fit_min={std::min(0.0,out.uv_min.x-margin),std::min(0.0,out.uv_min.y-margin)};
        out.fit_max={std::max(1.0,out.uv_max.x+margin),std::max(1.0,out.uv_max.y+margin)};
        pad_fit_axis(out.uv_min.x,out.uv_max.x,out.fit_min.x,out.fit_max.x);
        pad_fit_axis(out.uv_min.y,out.uv_max.y,out.fit_min.y,out.fit_max.y);
        const auto sx=out.fit_max.x-out.fit_min.x,sy=out.fit_max.y-out.fit_min.y;
        if(!finite(out.fit_min)||!finite(out.fit_max)||sx>max_scale||sy>max_scale)return out;
        out.fitted_receiver={a+u*out.fit_min.x+v*out.fit_min.y,u*sx,v*sy};
        projector=make_projector(out.fitted_receiver,direction);
        if(!projector.valid)return out;
        for(const auto& vertex:positions) {
            Vec2 uv{};
            if(!project(projector,vertex,uv)||uv.x<0||uv.x>1||uv.y<0||uv.y>1)
                ++out.fitted_outside;
        }
        out.fit_valid=out.fitted_outside==0;
        if(!out.fit_valid)return out;
    }
    const auto checked=[&](std::uint32_t at,void* dest,std::size_t n) {
        return at>=0x10000&&std::uint64_t(at)+n<=0x100000000ull&&read(at,dest,n);
    };
    std::array<std::uint32_t,0xf4/4> header{};
    if(!checked(mesh,header.data(),sizeof(header))||header[1]!=vertices)return out;
    std::uint32_t mapped=0;
    if(!checked(header[0],&mapped,sizeof(mapped))||!mapped||mapped>max_mapped_vertices)return out;
    const auto sections=header[0xec/4];
    if(!sections||sections>max_sections)return out;
    out.mapped=mapped;out.sections=sections;
    std::vector<std::uint32_t> mapping(mapped);
    std::vector<std::array<std::uint32_t,6>> table(sections);
    if(!checked(header[0x18/4],mapping.data(),mapping.size()*4)||
        !checked(header[0xf0/4],table.data(),table.size()*24))return out;
    out.topology_known=true;
    std::array<std::uint8_t,mask_size*mask_size> raster{};
    const Mask mask{raster.data(),raster.size(),mask_size,mask_size};
    RasterBudget budget;
    std::vector<Vec3> strip;
    unsigned references=0;
    for(const auto& section:table) {
        const auto first=section[0],count=section[1];
        if(!count)continue;
        if(count<3||count>max_strip_vertices||std::uint64_t(first)+count>mapped||
            count>max_references-references) {++out.bad_strips;continue;}
        references+=count;
        strip.clear();strip.reserve(count);
        bool complete=true;
        for(unsigned i=0;i<count;++i) {
            // The native copy at 0x809d57 reads an unsigned 16-bit index
            // from each four-byte mapping record; upper bits are not indices.
            const auto idx=mapping[first+i]&0xffffu;
            if(idx>=vertices){complete=false;break;}
            strip.push_back(positions[idx]);
        }
        if(!complete){++out.bad_strips;continue;}
        const auto result=paint_strip(mask,projector,strip.data(),strip.size(),budget);
        if(!result.accepted){++out.bad_strips;continue;}
        ++out.strips;
        out.triangles+=count-2;
        out.covered+=result.covered;out.degenerate+=result.degenerate;
        out.outside+=result.outside;out.invalid+=result.invalid;
        if(result.exhausted){out.budget_exhausted=true;break;}
    }
    out.mask_valid=out.strips>0&&!out.bad_strips&&!out.invalid&&!out.budget_exhausted&&out.projected_vertices==vertices;
    if(out.mask_valid) {
        for(unsigned y=0;y<mask_size;++y)for(unsigned x=0;x<mask_size;++x) {
            const auto p=raster[y*mask_size+x];
            if(p) {
                ++out.pixels;
                if(x==0||y==0||x==mask_size-1||y==mask_size-1)++out.border_pixels;
            }
            out.hash=(out.hash^p)*16777619u;
        }
        if(output)*output=raster;
    }
    return out;
}
} // namespace shadow_receiver_observation
