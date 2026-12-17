#include "video_mode_observation.h"
#include "shadow_observation.h"
#include <vector>
int main() {
    using namespace video_mode_observation;
    if(storage_bits(20)!=24||storage_bits(21)!=32||storage_bits(22)!=32||
       storage_bits(23)!=16||storage_bits(24)!=16||storage_bits(25)!=16||
       storage_bits(26)!=16||storage_bits(0)!=0||storage_bits(75)!=0)return 1;
    Observer o;
    Sample s{};s.available=true;s.surface.format=22;s.surface.width=1920;s.surface.height=1080;
    s.viewport_w=1920;s.viewport_h=1080;
    if(!o.due(100,0)||!o.record(100,0,s)||o.due(1099,0))return 2;
    if(!o.due(1100,0)||o.record(1100,0,s)||o.due(1101,0))return 3;
    if(!o.due(1101,1)||!o.record(1101,1,s)||o.due(1102,1))return 4;
    s.surface.height=1200;
    if(!o.record(2101,1,s))return 5;
    s.available=false;s.query_result=0x88760868u;s.surface={};
    if(!o.record(3101,1,s)||o.record(4101,1,s))return 6;
    if(!o.due(1,1)||o.record(1,1,s))return 7;
    // Explicit F7 samples are bounded independently of ordinary HUD logs.
    for(unsigned i=2;i<=29;++i)if(!o.record(i,i,s))return 8;
    if(o.due(99999,30))return 9;
    // Test the read-only shadow probe on a synthetic 32-bit image.
    constexpr std::uint32_t base=0x400000,p=0xc00000,table=0xc01000;
    std::vector<unsigned char> image(0x802000);
    const auto put=[&](std::uint32_t address,std::uint32_t value){
        std::memcpy(image.data()+address-base,&value,4);
    };
    const auto read=[&](std::uint32_t address,void* out,std::size_t size) noexcept {
        if(address<base||std::uint64_t(address-base)+size>image.size())return false;
        std::memcpy(out,image.data()+address-base,size);return true;
    };
    using namespace shadow_observation;
    const unsigned char routine[]{0xa0,0x78,0x3e,0x8c,0x00,0x81,0xec,0xe0,0,0,0,0x53,0x33,0xdb,0x56,0x57};
    const unsigned char gate[]{0xa1,0x24,0x7a,0xb7,0,0x83,0xc4,0x08,0x8b,0x48,0x38,0x81,0xe1,0xc0,0,0,0,0x83,0xf9,0x40,0x76,0x2a};
    std::memcpy(image.data()+routine_rva,routine,sizeof(routine));
    std::memcpy(image.data()+gate_rva,gate,sizeof(gate));
    if(!guarded(base,read))return 10;
    image[routine_rva]^=1;if(guarded(base,read))return 11;image[routine_rva]^=1;
    put(base+flag_rva,1);put(base+mode_rva,p);
    put(p,1920);put(p+4,1080);put(p+0x24,75);put(p+0x38,0x80);
    put(p+0x43c,table);put(p+0x44c,21);put(p+0x450,0);put(p+0x454,1);
    put(table,1024);put(table+4,768);put(table+8,22);put(table+12,21);
    auto shadow=sample(base,read);
    if(!shadow.flag_known||shadow.flag!=1||!shadow.mode_known||shadow.detail!=2||
       !shadow.entry_known||shadow.mode_texture!=21||shadow.windowed_texture!=21||
       shadow.depth_format!=75||shadow.engine_w!=1920||shadow.mode_h!=768)return 12;
    put(p+0x450,1);if(sample(base,read).entry_known)return 13;
    put(base+mode_rva,0);if(sample(base,read).mode_known)return 14;
    return 0;
}
