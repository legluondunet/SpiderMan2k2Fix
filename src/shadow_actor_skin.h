#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace shadow_actor_skin {
// Layout of the mesh source consumed by the US 1.3 CPU skin routine.
// Expand positions only: the shadow projector does not use normals.
using Matrix=std::array<float,16>;
struct Vertex {
    std::array<float,3> position,normal;
    std::array<std::int16_t,4> bones;
    std::array<float,4> weights;
};
static_assert(sizeof(Vertex)==48&&offsetof(Vertex,bones)==24&&offsetof(Vertex,weights)==32);
inline Matrix multiply(const Matrix& a,const Matrix& b) noexcept {
    Matrix c{};
    for(unsigned i=0;i<4;++i)for(unsigned j=0;j<4;++j)
        for(unsigned k=0;k<4;++k)c[i*4+j]+=a[i*4+k]*b[k*4+j];
    return c;
}
inline bool position(const Vertex& v,const Matrix* matrices,unsigned bones,
                     std::array<float,3>& p) noexcept {
    p={};
    for(float x:v.position)if(!std::isfinite(x))return false;
    float sum=0;
    for(unsigned i=0;i<4;++i) {
        const float weight=v.weights[i];
        if(!std::isfinite(weight)||weight<0||weight>1.001f)return false;
        if(weight==0)continue;
        if(v.bones[i]<0||unsigned(v.bones[i])>=bones)return false;
        const auto& m=matrices[v.bones[i]];
        for(unsigned j=0;j<3;++j) {
            const float x=v.position[0]*m[j]+v.position[1]*m[4+j]+
                v.position[2]*m[8+j]+m[12+j];
            p[j]+=x*weight;
        }
        sum+=weight;
    }
    // Reject malformed/unsupported data rather than casting a wrong shadow.
    if(sum<0.98f||sum>1.02f)return false;
    for(float x:p)if(!std::isfinite(x))return false;
    return true;
}
enum class Result { ok, read_failed, unsupported, invalid_matrix, invalid_vertex, budget };
inline constexpr unsigned max_vertices=8192,max_bones=256,max_frame_vertices=24000;
template<class Read>
Result expand(std::uint32_t mesh,std::uint32_t pose,Read read,
              unsigned& budget,std::vector<std::uint32_t>& out,unsigned& vertices) {
    vertices=0;out.clear();
    std::array<std::uint32_t,0xec/4> header{};
    if(!read(mesh,header.data(),sizeof(header)))return Result::read_failed;
    const auto count=header[1],source=header[2],bones=header[0xe4/4],bind=header[0xe8/4];
    if(!count||count>max_vertices||!bones||bones>max_bones||
       source<0x10000||bind<0x10000||pose<0x10000)return Result::unsupported;
    if(count>budget)return Result::budget;
    budget-=count;
    std::vector<Matrix> inverse(bones),animated(bones);
    std::vector<Vertex> input(count);
    if(!read(bind,inverse.data(),inverse.size()*sizeof(Matrix))||
       !read(pose,animated.data(),animated.size()*sizeof(Matrix))||
       !read(source,input.data(),input.size()*sizeof(Vertex)))return Result::read_failed;
    for(unsigned i=0;i<bones;++i) {
        inverse[i]=multiply(inverse[i],animated[i]);
        for(float x:inverse[i])if(!std::isfinite(x))return Result::invalid_matrix;
    }
    out.resize(std::size_t(count)*6);
    for(unsigned i=0;i<count;++i) {
        std::array<float,3> p{};
        if(!position(input[i],inverse.data(),bones,p)) {
            out.clear();return Result::invalid_vertex;
        }
        std::memcpy(out.data()+std::size_t(i)*6,p.data(),sizeof(p));
    }
    vertices=count;
    return Result::ok;
}
}
