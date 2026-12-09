#pragma once
#include <array>
#include <cstdint>
#include <algorithm>
#include <cmath>
#include "ui_quad.h"

namespace transition_history {
inline constexpr std::uint64_t interval_ms=100, before_ms=5000, after_ms=2000;
struct Group {
    bool text=false,known_tip=false,known_loading=false;
    int width=0,height=0,depth=0,row=0,glyph_height=0,uv_height=0;
    float z=0,rhw=0,du=0,dv=0;
    std::uint32_t color=0;
    ui_quad::Bounds bounds{};
    unsigned count=0;
    bool same(const Group& other) const noexcept {
        return text==other.text&&known_tip==other.known_tip&&known_loading==other.known_loading&&
               width==other.width&&height==other.height&&depth==other.depth&&row==other.row&&
               glyph_height==other.glyph_height&&uv_height==other.uv_height;
    }
    void merge(const Group& other) noexcept {
        bounds.l=(std::min)(bounds.l,other.bounds.l);
        bounds.t=(std::min)(bounds.t,other.bounds.t);
        bounds.r=(std::max)(bounds.r,other.bounds.r);
        bounds.b=(std::max)(bounds.b,other.bounds.b);
        if(count<1000000)++count;
    }
};
// Deliberately broader than the typography correction. This is diagnostic
// geometry only; never use this predicate to change game rendering.
inline bool describe(const ui_quad::Quad& q,const ui_quad::Bounds& b,int w,int h,
                     bool known_loading,bool known_tip,Group& out) noexcept {
    if(w<1||h<1||w>2048||h>2048||b.r<=b.l||b.b<=b.t||
       b.r<=0||b.b<=0||b.l>=w||b.t>=h||
       b.l<-2.f*w||b.r>3.f*w||b.t<-2.f*h||b.b>3.f*h||
       ui_quad::protected_projection_candidate(q))return false;
    float u0=q[0].u,u1=u0,v0=q[0].v,v1=v0;
    for(const auto& v:q) {
        if(!std::isfinite(v.u)||!std::isfinite(v.v)||v.u<-1||v.u>2||v.v<-1||v.v>2)return false;
        u0=(std::min)(u0,v.u);u1=(std::max)(u1,v.u);
        v0=(std::min)(v0,v.v);v1=(std::max)(v1,v.v);
    }
    const float du=u1-u0,dv=v1-v0,bw=b.r-b.l,bh=b.b-b.t;
    const bool text=bh>=.008f*h&&bh<=.15f*h&&bw<=.16f*h&&
                    du>=.002f&&du<=.5f&&dv>=.004f&&dv<=.5f;
    const bool artwork=bw>=.20f*w&&bh>=.12f*h;
    if(!text&&!artwork&&!known_loading)return false;
    out={};out.text=text||known_loading;out.known_loading=known_loading;out.known_tip=known_tip;
    out.width=w;out.height=h;out.depth=int(q[0].z*10000000.f+.5f);
    out.row=int(b.t/8.f);out.glyph_height=int(bh/4.f);out.uv_height=int(dv*1024.f+.5f);
    out.z=q[0].z;out.rhw=q[0].rhw;out.du=du;out.dv=dv;out.color=q[0].diffuse;
    out.bounds=b;out.count=1;return true;
}
struct Bucket {
    std::uint64_t first=0,last=0;
    bool used=false;
    std::array<Group,12> text{};
    std::array<Group,4> artwork{};
    unsigned text_count=0,art_count=0,overflow=0,presents=0,tip_presents=0,failed_presents=0;
    template<std::size_t N> void add_to(std::array<Group,N>& groups,unsigned& count,const Group& group) noexcept {
        for(unsigned i=0;i<count;++i)if(groups[i].same(group)){groups[i].merge(group);return;}
        if(count<N){groups[count++]=group;return;}
        // Preserve a recognized loading family even when other text filled
        // the diagnostic quota. Report discarded groups explicitly.
        if(group.known_loading)for(unsigned i=0;i<count;++i)
            if(!groups[i].known_loading){groups[i]=group;if(overflow<1000000)++overflow;return;}
        if(overflow<1000000)++overflow;
    }
    void add(const Group& g) noexcept {if(g.text)add_to(text,text_count,g);else add_to(artwork,art_count,g);}
    bool nonempty() const noexcept {return text_count||art_count||presents;}
};
class History {
    static constexpr std::size_t capacity=72;
    std::array<Bucket,capacity> buckets_{};
    std::size_t next_=0,size_=0;
    bool have_time_=false;
    std::uint64_t last_=0;
public:
    void reset() noexcept {next_=size_=0;have_time_=false;last_=0;}
    Bucket& at(std::uint64_t now) noexcept {
        if(have_time_&&now<last_)reset();
        have_time_=true;last_=now;
        if(size_) {
            auto& current=buckets_[(next_+capacity-1)%capacity];
            if(current.first/interval_ms==now/interval_ms){current.last=now;return current;}
        }
        auto& b=buckets_[next_];b={};b.used=true;b.first=b.last=now;
        next_=(next_+1)%capacity;if(size_<capacity)++size_;
        return b;
    }
    // Oldest to newest; a boundary bucket can contain up to 99 ms before
    // the requested range. Never replay a bucket after its last timestamp.
    template<class Emit> void visit(std::uint64_t from,std::uint64_t to,Emit emit) const {
        for(std::size_t i=0;i<size_;++i) {
            const auto& b=buckets_[(next_+capacity-size_+i)%capacity];
            if(b.last>=from&&b.first<=to&&b.nonempty())emit(b);
        }
    }
};
}
