#pragma once
#include "movie_scale_patch.h"
#include "graphics_settings.h"
#include <array>
#include <cstring>

namespace native_font_patch {
// US 1.3, original image SHA verified by the launcher before any patch.
// The font-only globals are initialized to 1.0 at VA 0x7aee5d/67.
// Their readers include glyph advance, width/height metrics and wrapping.
// Put the factor into both globals; for the renderer apply it to the
// native scale arguments instead of its three partial metric products.
// This also scales the glyph's baseline terms and avoids double scaling.
// Existing absolute operand relocation entries stay at the same offsets.
inline constexpr std::size_t init=0x3aee5d,entry=0x3ae790,cave=0x3ae740;
inline constexpr std::uint32_t x_global=0x946ad8,y_global=0x946b44,one=0x896048;
inline constexpr std::array<unsigned char,20> init_original{
    0xc7,0x05,0xd8,0x6a,0x94,0x00,0x00,0x00,0x80,0x3f,
    0xc7,0x05,0x44,0x6b,0x94,0x00,0x00,0x00,0x80,0x3f};
inline constexpr std::array<unsigned char,10> entry_original{
    0x8a,0x44,0x24,0x0b,0x81,0xec,0xe4,0x00,0x00,0x00};
inline constexpr std::array<unsigned char,10> entry_branch{
    0xe9,0xab,0xff,0xff,0xff,0x90,0x90,0x90,0x90,0x90};
// Assembled GNU as --32 at VA 0x7ae740; call/pop derives the relocated
// base, preserves EAX, uses a balanced x87 stack, then replays prologue.
// Caller args +0x18/+0x1c = scale X/Y; after push EAX +0x1c/+0x20.
inline constexpr std::array<unsigned char,51> thunk{
    0x50,0xe8,0,0,0,0,0x58,0xd9,0x44,0x24,0x1c,
    0xd8,0x88,0x92,0x83,0x19,0,0xd9,0x5c,0x24,0x1c,
    0xd9,0x44,0x24,0x20,0xd8,0x88,0xfe,0x83,0x19,0,
    0xd9,0x5c,0x24,0x20,0x58,
    0x8a,0x44,0x24,0x0b,0x81,0xec,0xe4,0,0,0,
    0xe9,0x27,0,0,0};
struct Product {std::size_t at;std::uint32_t address;};
inline constexpr std::array<Product,3> render_products{{
    {0x3ae8d2,x_global},{0x3ae8f7,y_global},{0x3aea23,x_global}}};
inline constexpr std::array<Product,3> metric_products{{
    {0x3aeb8b,x_global},{0x3aec10,y_global},{0x3aec90,x_global}}};
inline float scale(unsigned height) {
    if(height<480||height>graphics::max_render_height)throw std::runtime_error("Unsupported native font reference height");
    return static_cast<float>(height)/768.f;
}
// The centered 4:3 quad map multiplies X by canvas_width/viewport_width
// and Y by canvas_height/viewport_height. Since canvas_width is exactly
// 4/3 canvas_height, the native pre-map scales below produce the same
// physical factor canvas_height/768 on both axes after that map.
// A zero width denotes the unmapped native-reference experiment.
inline float horizontal_scale(unsigned height,unsigned mapped_viewport_width=0) {
    const auto y=scale(height);
    if(!mapped_viewport_width)return y;
    if(mapped_viewport_width<640||mapped_viewport_width>graphics::max_render_width)
        throw std::runtime_error("Unsupported native font mapped viewport width");
    return static_cast<float>(mapped_viewport_width)/1024.f;
}
inline std::uint32_t bits(float v) noexcept {
    static_assert(sizeof(float)==sizeof(std::uint32_t));
    std::uint32_t result;std::memcpy(&result,&v,sizeof(result));return result;
}
inline bool product_matches(const std::vector<unsigned char>& b,Product p,unsigned char opcode) {
    return b[p.at]==opcode&&b[p.at+1]==(opcode==0xd9?0x05:0x0d)&&
           movie_scale_patch::get32(b,p.at+2)==p.address;
}
inline void apply(std::vector<unsigned char>& b,unsigned height,unsigned mapped_viewport_width=0) {
    using namespace movie_scale_patch;
    const auto factor_x=bits(horizontal_scale(height,mapped_viewport_width));
    const auto factor_y=bits(scale(height));
    if(b.size()!=movie_fix::image_size||
       !std::equal(init_original.begin(),init_original.end(),b.begin()+init)||
       !std::equal(entry_original.begin(),entry_original.end(),b.begin()+entry)||
       !std::all_of(b.begin()+cave,b.begin()+entry,[](unsigned char v){return v==0xcc;})||
       get32(b,one-0x400000)!=0x3f800000u)
        throw std::runtime_error("US 1.3 native font signature mismatch");
    for(auto p:render_products)if(!product_matches(b,p,0xd8))
        throw std::runtime_error("US 1.3 font render product mismatch");
    for(auto p:metric_products)if(!product_matches(b,p,p.at==0x3aec90?0xd9:0xd8))
        throw std::runtime_error("US 1.3 font metric product mismatch");
    // All guards above run before writing. At reference size preserve
    // the complete image exactly, including floating point evaluation.
    if(factor_x==0x3f800000u&&factor_y==0x3f800000u)return;
    put32(b,init+6,factor_x);put32(b,init+16,factor_y);
    for(auto p:render_products)put32(b,p.at+2,one);
    std::copy(thunk.begin(),thunk.end(),b.begin()+cave);
    std::copy(entry_branch.begin(),entry_branch.end(),b.begin()+entry);
}
}
