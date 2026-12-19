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
    constexpr unsigned char caller[]{0x8a,0x44,0x24,0x17,0x83,0xc4,0x0c,0x84,0xc0,0x74,0x11,
        0x8b,0x86,0x1c,0x01,0,0,0x85,0xc0,0x74,0x07};
    constexpr unsigned char entity[]{0x8b,0x47,0x60,0xc1,0xe8,0x13,0xa8,0x01,0x0f,0x84,0x1f,0x04,0,0};
    std::memcpy(image.data()+0xd6f7d,caller,sizeof(caller));
    std::memcpy(image.data()+0xd66da,entity,sizeof(entity));
    for(const auto& site:milestones)
        std::memcpy(image.data()+site.rva,site.original.data(),site.original.size());
    if(!milestones_guarded(base,read))return 15;
    const auto get32=[](const unsigned char* b) {
        std::uint32_t x=0;for(unsigned i=0;i<4;++i)x|=std::uint32_t(b[i])<<(8*i);return x;
    };
    for(const auto& site:milestones) {
        image[site.rva]^=1;if(milestones_guarded(base,read))return 16;image[site.rva]^=1;
        if(base+site.rva+5+get32(site.original.data()+1)!=base+site.target_rva)return 17;
        const auto stub=counter_stub(0x70000000,0x71000000,base+site.target_rva);
        if(stub[0]!=0x9c||stub[1]!=0xf0||stub[8]!=0x9d||stub[9]!=0xe9||
           get32(stub.data()+4)!=0x71000000||0x70000000u+14+get32(stub.data()+10)!=base+site.target_rva)return 18;
        const auto branch=redirect(site,base,0x70000000);
        if(branch[0]!=site.original[0]||base+site.rva+5+get32(branch.data()+1)!=0x70000000)return 19;
    }
    image[0xd6f7d]^=1;if(milestones_guarded(base,read))return 20;image[0xd6f7d]^=1;
    image[0xd66da]^=1;if(milestones_guarded(base,read))return 21;image[0xd66da]^=1;
    constexpr unsigned char quad_caller[]{0x8b,0xce,0xe8,0x81,0xd1,0xf2,0xff,0x8b,0x16,0x8b,0xce,0xff,0x92,0xdc,0,0};
    constexpr unsigned char quad_end[]{0x5f,0x5e,0x5b,0x81,0xc4,0xe0,0,0,0,0xc3};
    std::memcpy(image.data()+0xd6f92,quad_caller,sizeof(quad_caller));
    std::memcpy(image.data()+0xd6b07,quad_end,sizeof(quad_end));
    std::memcpy(image.data()+0x4c41bc,"ltishadow",10);
    if(!quad_skip_guarded(base,read))return 22;
    image[0xd6f99]^=1;if(quad_skip_guarded(base,read))return 23;image[0xd6f99]^=1;
    const auto skip=skip_quad_stub(0x70000000,0x71000000);
    if(skip[0]!=0x9c||skip[8]!=0x9d||skip[9]!=0xc3||skip[10]!=0x90||
       get32(skip.data()+4)!=0x71000000)return 24;
    // Validate both complete native target-switch signatures and all
    // generated x86 relative branches/stack argument replay.
    std::memcpy(image.data()+0x4022e5,offscreen_signature.data(),offscreen_signature.size());
    std::memcpy(image.data()+0x4025e0,restore_signature.data(),restore_signature.size());
    if(!passes_guarded(base,read)||passes_guarded(base+0x1000,read))return 25;
    for(const auto rva:{0x4022e5u,0x4025e0u}) {
        const auto count=rva==0x4022e5u?offscreen_signature.size():restore_signature.size();
        for(std::size_t i=0;i<count;++i) {
            image[rva+i]^=1;if(passes_guarded(base,read))return 26;image[rva+i]^=1;
        }
    }
    for(const auto rva:pass_rvas) {
        const unsigned char expected[]{0x52,0x50,0xff,0x51,0x7c};
        if(std::memcmp(image.data()+rva,expected,sizeof(expected)))return 27;
        const auto stub=pass_stub(0x70000000,0x71000000,base+rva+5);
        if(stub[0]!=0x52||stub[1]!=0x50||stub[2]!=0xe8||stub[7]!=0xe9||
           0x70000007u+get32(stub.data()+3)!=0x71000000u||
           0x7000000cu+get32(stub.data()+8)!=base+rva+5)return 28;
        const auto branch=pass_redirect(base+rva,0x70000000);
        if(branch[0]!=0xe9||base+rva+5+get32(branch.data()+1)!=0x70000000u)return 29;
    }
    std::memcpy(image.data()+0x225ca9,player_assign.data(),player_assign.size());
    std::memcpy(image.data()+0xad565,player_lookup.data(),player_lookup.size());
    std::memcpy(image.data()+0xd6f6a,mesh_submit.data(),mesh_submit.size());
    if(!player_guarded(base,read)||player_guarded(base+0x1000,read))return 30;
    for(const auto rva:{0x225ca9u,0xad565u,0xd6f6au}) {
        const auto count=rva==0x225ca9u?player_assign.size():
            rva==0xad565u?player_lookup.size():mesh_submit.size();
        for(std::size_t i=0;i<count;++i) {
            image[rva+i]^=1;if(player_guarded(base,read))return 31;image[rva+i]^=1;
        }
    }
    for(bool routine:{false,true}) {
        const auto stub=player_counter_stub(0x70000000,0x71000000,0x71000004,
            base+player_root_rva,routine,0x40574f);
        if(stub[0]!=0x9c||stub[8]!=0x3b||stub[9]!=(routine?0x0d:0x35)||
           stub[14]!=0x75||stub[15]!=7||stub[16]!=0xf0||stub[23]!=0x9d||stub[24]!=0xe9||
           get32(stub.data()+4)!=0x71000000||get32(stub.data()+10)!=base+player_root_rva||
           get32(stub.data()+19)!=0x71000004||0x7000001du+get32(stub.data()+25)!=0x40574f)return 32;
    }
    std::memcpy(image.data()+0xd6f49,skin_parameter_signature.data(),skin_parameter_signature.size());
    std::memcpy(image.data()+0x409c86,skin_matrix_signature.data(),skin_matrix_signature.size());
    std::memcpy(image.data()+0x409ce5,skin_vertex_signature.data(),skin_vertex_signature.size());
    std::memcpy(image.data()+skin_rva-4,skin_completion_signature.data(),skin_completion_signature.size());
    if(!skin_guarded(base,read)||skin_guarded(base+0x1000,read))return 33;
    for(const auto rva:{0xd6f49u,0x409c86u,0x409ce5u,skin_rva-4}) {
        const auto count=rva==0xd6f49u?skin_parameter_signature.size():
            rva==0x409c86u?skin_matrix_signature.size():
            rva==0x409ce5u?skin_vertex_signature.size():skin_completion_signature.size();
        for(std::size_t i=0;i<count;++i) {
            image[rva+i]^=1;if(skin_guarded(base,read))return 34;image[rva+i]^=1;
        }
    }
    const auto ss=skin_submit_stub(0x70000000,0x71000000,base+player_root_rva,
        0x71000004,0x71000008,0x7100000c,0x40574f);
    if(ss[0]!=0x9c||ss[14]!=0x75||16+ss[15]!=47||ss[47]!=0x9d||
        get32(ss.data()+25)!=0x71000008||get32(ss.data()+42)!=0x7100000c||
        0x70000000u+static_cast<std::uint32_t>(ss.size())+get32(ss.data()+49)!=0x40574f)return 35;
    const auto sc=skin_capture_stub(0x70000000,0x71000008,0x7100000c,0x71000010,
        0x71000014,0x72000000,0x7100001c,0x71000018,base+skin_rva+6);
    for(const auto at:{8,18,26,33,41,51,58})if(at+2+sc[at+1]!=100)return 36;
    if(sc[0]!=0x9c||sc[1]!=0x60||sc[100]!=0x61||sc[101]!=0x9d||
        get32(sc.data()+4)!=0x71000008||get32(sc.data()+22)!=0x7100000c||
        get32(sc.data()+76)!=skin_source||get32(sc.data()+81)!=0x72000000||
        get32(sc.data()+89)!=0x7100001c||get32(sc.data()+96)!=0x71000018||
        0x70000000u+static_cast<std::uint32_t>(sc.size())+get32(sc.data()+109)!=base+skin_rva+6)return 37;
    const auto branch=skin_redirect(base+skin_rva,0x70000000);
    if(branch[0]!=0xe9||branch[5]!=0x90||base+skin_rva+5+get32(branch.data()+1)!=0x70000000u)return 38;
    std::array<std::uint32_t,12> points{};
    const float a[]{1,2,-3},b[]{-1,4,0};
    std::memcpy(points.data(),a,12);std::memcpy(points.data()+6,b,12);
    const auto summary=summarize_skin(points.data(),2);
    if(summary.finite!=2||summary.lo[0]!=-1||summary.lo[2]!=-3||summary.hi[1]!=4||
        summary.hash==2166136261u||summarize_skin(points.data(),skin_max_vertices+1).finite!=0)return 39;
    std::memcpy(image.data()+0xd690b,receiver_alloc_signature.data(),receiver_alloc_signature.size());
    std::memcpy(image.data()+0xd692d,receiver_vertex_signature.data(),receiver_vertex_signature.size());
    std::memcpy(image.data()+0xd6af3,receiver_final_signature.data(),receiver_final_signature.size());
    std::memcpy(image.data()+skin_rva,receiver_mapping_signature.data(),receiver_mapping_signature.size());
    if(!receiver_guarded(base,read)||receiver_guarded(base+0x1000,read))return 40;
    for(const auto rva:{0xd690bu,0xd692du,0xd6af3u,skin_rva}) {
        const auto count=rva==0xd690bu?receiver_alloc_signature.size():rva==0xd692du?receiver_vertex_signature.size():
            rva==0xd6af3u?receiver_final_signature.size():receiver_mapping_signature.size();
        for(std::size_t i=0;i<count;++i) {
            image[rva+i]^=1;if(receiver_guarded(base,read))return 41;image[rva+i]^=1;
        }
    }
    const auto receiver=receiver_counter_stub(0x70000000,0x71000000,base+player_root_rva,
        0x72000000,0x71000018,0x40d193);
    if(receiver[0]!=0x9c||receiver[9]!=0x3d||receiver[14]!=0x75||16+receiver[15]!=52||
        receiver[16]!=0x60||receiver[17]!=0x8b||receiver[20]!=0x6c||receiver[23]!=0x74||
        25+receiver[24]!=51||receiver[42]!=0xe2||44+static_cast<std::int8_t>(receiver[43])!=36||
        receiver[51]!=0x61||receiver[52]!=0x9d||get32(receiver.data()+26)!=0x72000000||
        get32(receiver.data()+47)!=0x71000018||
        0x70000000u+static_cast<std::uint32_t>(receiver.size())+get32(receiver.data()+54)!=0x40d193)return 42;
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
