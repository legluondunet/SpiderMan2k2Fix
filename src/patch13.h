// Independent bounded decoder of the observed US 1.3 Wise delta format.
// No proprietary code or payload included.
#pragma once
#include "wise_levels.h"
#include <cstddef>
#include <cstdint>
#include <string>
namespace patch13 {
struct Target {
    const char* path;
    unsigned start,end,payload_size;
    std::uint32_t payload_crc;
    unsigned old_size;
    std::uint32_t old_crc;
    unsigned size;
    std::uint32_t crc;
    const char* sha;
    bool differential;
};
inline constexpr unsigned installer_size=3115657;
inline constexpr const char* installer_sha="888f32a79ac8e633ef154412fc230bdc5229a9e622225756cb4037ce951c9081";
inline constexpr const char* exe_sha="3d465f68d1595278ec7d7026a8194aafbc517a830ec4d7110bd1a70dc60c8572";
inline constexpr unsigned installed_files=3161;
inline constexpr std::uint64_t installed_bytes=1267446928;
inline constexpr std::array<Target,59> targets{{
    {"data/levels/SUBWAY_D.pkg",350697,369981,68770,0x2604316cu,15108740,0x006d8b50u,15109983,0xd3b83f2cu,"392a3371084e9747050ba0276c3808e09669d4ce36242cdbea9244556ec7a397",true},
    {"data/levels/SUBWAY_A.pkg",369981,387342,37306,0x82684049u,5754742,0x75c3d88eu,5755985,0x3f1e44b2u,"9a0264c4515e5900ad2e36cf0bb7b1021eff45e65b14c4e1d669f89f57a8cd8e",true},
    {"data/bonus/AIR.pkg",387342,398155,17924,0x9e9af4e1u,522844,0x3d38a0bau,524085,0xa0b08860u,"c1a833fb5f887a86b994f9d4e84092d37d6c8225a6b97e9df1cc341500034818",true},
    {"data/bonus/BOWLING.pkg",398155,411255,31181,0xc4b2f333u,11208304,0xadd8e966u,11209548,0x7c55e6b6u,"68c59b0df99c61623aa6a083a8ff3a283c6bbb70380288190b06acc74b68bbba",true},
    {"data/bonus/BRAWL1.pkg",411255,429680,50215,0x9e2476fbu,8818766,0xfc9cde39u,8820009,0x1946841cu,"7350599db8a388231b84d8905efda49e1a7df743e8ae52109a5068af29ac733d",true},
    {"data/bonus/ERIC1.pkg",429680,440534,18155,0xab8e8210u,724116,0x3ebdd37du,725354,0x7c04f7dbu,"f65598ac161054f33a57c5ab18b015ebcbb24e257f529c680841313d1601ba03",true},
    {"data/bonus/LEGAL.pkg",440534,440822,366,0x7f550813u,990379,0x55feb9d6u,990379,0x81781d9cu,"62c9a894913d268ab5d1a8c94f6ab762aa85759edad5ae622b8b07ff47290ba6",true},
    {"data/bonus/MENU.pkg",440822,447167,14284,0x2ef05d20u,16476726,0xddb10eafu,16477149,0x836c7cd9u,"c9e091fa4a765e20fb0daf10fc756d5aa569b5f371eee6b9333d55d40e285cf3",true},
    {"data/bonus/ORIGIN_X.pkg",447167,460571,26113,0x4fc0f976u,5119406,0x12f632bdu,5120643,0x64b68212u,"3c2e2e8e74e49894cb49abaee0a1cbb27c4903d3e67f7f5c8413c66e507aa4ed",true},
    {"data/bonus/PLATFORM.pkg",460571,471798,18585,0x67dbba03u,851942,0x504a7428u,853180,0xa5628bdau,"09b34c5629a6f0dfc38963f7a040d8fa1db573a265bd714e022be9f86af61749",true},
    {"data/bonus/RINGS1.pkg",471798,482677,18267,0x41b4fb76u,486016,0x223962c1u,487263,0x1504184eu,"6b287e5b2d7a2297d0e6f1d1cd3e8cd5060485812e9227106b4e5c7339fbf89c",true},
    {"data/bonus/START.pkg",482677,482873,208,0x32fedfe3u,985844,0xcac22395u,985844,0x944ca722u,"4f6f67c9fb3cb1e7dceb5b9b2a5ad31ca71740cf37340b7901c3ea5692a416bd",true},
    {"data/bonus/SWING1.pkg",482873,493488,18010,0x68c15721u,715065,0x767ec07fu,716302,0x638787e0u,"99b466a11385418dff1277cc6b40a557582ecd0e90988f07dc3f922400ef9d81",true},
    {"data/bonus/SWING2.pkg",493488,504293,18005,0xcab209d0u,638719,0xebb678f8u,639956,0x75cf1c0cu,"08d4448d1c4256965b6fe6aa5adced448f9685a88a94801b5dee3b40dfef1088",true},
    {"data/bonus/SWING3.pkg",504293,515015,17952,0x320d3953u,641235,0x08bc4effu,642471,0x3e40ed91u,"6ded40a2b96c3c1c61a2d1d57397a6d68c04e93c8ee89f44d6f6a0fc6fb5c52d",true},
    {"data/bonus/TARGET.pkg",515015,525987,18221,0x2351b948u,624466,0x5a4ec67du,625703,0x3014a6b5u,"3cb9f2dfb6133e6bf84516ee6d494a2c916b13c96a4f3f021316a0cf9c8d0ada",true},
    {"data/bonus/ZIP1.pkg",525987,536854,18223,0x538653a8u,694017,0x397a39f3u,695254,0x528349e9u,"4017d1a20c2f5b5761defc6f7a726d3027e563a65e2d0ee00ab3c31872f0ef45",true},
    {"data/bonus/ZIP2.pkg",536854,547821,18325,0xee70b102u,735198,0xb9f877f2u,736439,0x7874b846u,"8d7378b9d0999eb820f35d0de69eba1b032676a9e1cc5028495ca4f6555ad3f3",true},
    {"data/bonus/ZIP3.pkg",547821,558677,18284,0xe0676b8au,645526,0x2edd2ad6u,646763,0x12eb177eu,"dccf5bbe037100365dd503fe4b75e5ec41eda194bbf6d5e095935d1296346b22",true},
    {"data/COMMON.pkg",558677,559638,3821,0xd984dd3fu,121417205,0xed340b04u,121417205,0x4962cf54u,"7415453f4219c3e857f0519141c7edf65452fcdfcedf6dbcb85e70ccb4b4a787",true},
    {"data/heroes/BTGSPIDEY.pkg",559638,559768,141,0xce2ca58du,911279,0xe05cd353u,911279,0x5cde01bfu,"5a11eac96dc41fd9937417a6f966ee1eb1a517ff6a11e7c25d3c03f6b81cc444",true},
    {"data/heroes/COPSPIDEY.pkg",559768,559908,155,0x1e12591eu,309379,0x3c689f1bu,309379,0x148f0855u,"0061676ac35e65538d2639f415d2f99b3fce918c5596e91ab2e2be121892dd29",true},
    {"data/heroes/FREAKSPIDEY.pkg",559908,560077,188,0x5680d4f0u,1164185,0x44c1999eu,1164185,0x07812155u,"cc61def73a59db7b04a047da0481232a8e74dbcaf33fca52aa09989389777984",true},
    {"data/heroes/HELISPIDEY.pkg",560077,560227,167,0x111126ccu,305235,0xa86a7cc7u,305235,0x7169d24fu,"53a37ae699c63b3f21a5961e63923bb2fafa5c1c8ba6c6213a7304968308219d",true},
    {"data/heroes/PLRGOBLIN.pkg",560227,560362,148,0x40b3c43fu,315437,0x4ec9f5fcu,315437,0xe7e248acu,"6ae6f7b12cd8fcca3521f980ffdaa2d1797ef36ed5329c320f2726ae9fbcde19",true},
    {"data/heroes/PLRROSSGOBLIN.pkg",560362,560563,255,0x1faf6c06u,410932,0x9186f62eu,410932,0x68eadcbcu,"776eb4daf38807e4cba953d0d743660fe3c54b267a73354580c4bb7b18bcd589",true},
    {"data/heroes/SCISPIDEY.pkg",560563,560716,175,0x6722641fu,338652,0x1ae59113u,338652,0x7e9cf7b1u,"2261df72abff0448ca0d0f77431522f7639ff4b3ec4971c6e3ce0f62009f0d85",true},
    {"data/heroes/SHOCKSPIDEY.pkg",560716,560898,213,0xeb44bf01u,388485,0x004617f0u,388485,0x40f5d4fcu,"2e1126ef53b5d62d3e9a172d01d714a7f716c285974ca194bd8fa7bd47fff002",true},
    {"data/heroes/STHSPIDEY.pkg",560898,561054,173,0x5e7910d8u,317309,0xeb8f35bcu,317309,0x76ec5aa2u,"deec4b8ab901fac1366ab69cf81d4ff25b9ff1a55e0d531db278b4e2ad3724c8",true},
    {"data/heroes/THUGSPIDEY.pkg",561054,561208,173,0x0c0e25ccu,316569,0xe8d595d1u,316569,0x71fb7925u,"00ca3918a86531e48a97083f580507aee675846d945290786509c6166f81ed57",true},
    {"data/levels/ACME_E.pkg",561208,582574,68546,0x86bf9660u,17199442,0x55b469d0u,17200684,0x1f59f91fu,"7b27ad2268b5867b56c9206ffbbdfa3895557c204b837d68255b8909c5b990d9",true},
    {"data/levels/BRIDGE_A.pkg",582574,595393,22398,0xf1abec9cu,3447338,0xbe4a36afu,3448581,0x901e1f1au,"b37f46e9a45af8f1625293c4be7571a71769f7d9e6983abb0dbdbb07364838ba",true},
    {"data/levels/BRIDGE_C.pkg",595393,607240,20104,0x75f82dceu,1634196,0xc7ab7499u,1635439,0xaf8c59adu,"ac18826b6a0ea2beadc27f1a3e01c37b3118e3db7e0fb364d348ab563d6801ff",true},
    {"data/levels/BRIDGE_Z.pkg",607240,618611,19474,0xcfc8f497u,2607670,0x269ed6a3u,2608916,0x4329931cu,"d0e4ba15b067829473eb870ba217c46636ce06957b736967226e1407fac05c0c",true},
    {"data/levels/CATH_A.pkg",618611,631792,30557,0xc7f8ba57u,9363000,0xd5841af5u,9364243,0x3e2d3c16u,"4e2e96546ccc2177eb825549a54c9dfe3618ba62f71f17cb1be8a94e4ce8bac2",true},
    {"data/levels/CATH_B.pkg",631792,646055,26721,0x8289b843u,4463553,0xe47c818fu,4464796,0x684a67fbu,"4a25c99e4bebf962b5c90756059fcbb456b3a9b18830a9ed8033a8f250b183e7",true},
    {"data/levels/CATH_C.pkg",646055,659075,23105,0x909a04d3u,3223913,0x3953dfaeu,3225160,0xe6390867u,"5fd1ac4b08a66c02c8fde6b652a9fc994c98e94552659c5edd17563e82623c47",true},
    {"data/levels/CITY_B.pkg",659075,674626,36290,0x138f7476u,7811158,0x0738114du,7812405,0x990595b7u,"95ace9d17f702d11178351f6b3654a5c285f547e1b777bab0de34e9c20b6afa5",true},
    {"data/levels/CITY_D.pkg",674626,688472,35321,0xb2571075u,11432736,0x7f868787u,11433979,0x20f54866u,"480d5924e3812e9d6591614248b65029ee0b5b5631b6d2aa7bba3f46a5a7ebf4",true},
    {"data/levels/CITY_E.pkg",688472,701954,24757,0xc944adbau,4785078,0x110375f2u,4786320,0xb7b49874u,"68378698513efed36efd4f535d17941e02f959833585c2f41d928b83dd99b8f5",true},
    {"data/levels/CITY_Q.pkg",701954,713877,19910,0x6fa94daeu,615953,0x39d4c5c3u,617196,0xb122edc8u,"8fd7f081ea6c958afdb13d7e387fec71f9247dd8afb9687c77211c87004243a8",true},
    {"data/levels/CITY_R.pkg",713877,727093,25049,0x32df4521u,4569701,0x06ee7c02u,4570941,0xb8cb982fu,"98a3c07746e57ed433a17a0c3240d02291695f4f162011b507fab08907338556",true},
    {"data/levels/ORIGIN_A.pkg",727093,744909,55452,0x07670e92u,13006752,0x26341cf0u,13007988,0xa06d8205u,"e2a1e5d810b550842d4cf7b21bd9c1f946cbc401a62a1afeed5926176cf28c58",true},
    {"data/levels/ORIGIN_B.pkg",744909,762883,45798,0x14af792bu,8177863,0x092cec3bu,8179106,0xe4b952ffu,"8e439bb4e6739e6f712421c4b92ba1572bce62a6e2ab462868058b94c1f6e139",true},
    {"data/levels/ORIGIN_C.pkg",762883,776774,26402,0x401fa214u,4843184,0x8855545fu,4844427,0xa496df86u,"8d69977f8aaf21c64c8d5b96db9cf88de87e275521a51e8855ccbf47b6731a66",true},
    {"data/levels/ORIGIN_Z.pkg",776774,792073,36629,0x78f2b9cfu,9844228,0xd2e7ca11u,9845464,0x6d822d69u,"3e685b12666e1a78e83d272f7d0442178d021baae6af299087a5fc2a29669c4e",true},
    {"data/levels/OSCORPBX.pkg",792073,804650,21312,0xe8c71679u,2725568,0xac93abe7u,2726816,0x9b829ba4u,"23ca751832e57457e7862f832aa136511372f5acfc9047d5a0749786065c22e9",true},
    {"data/levels/OSCORP_B.pkg",804650,819556,27279,0xc8d2be8eu,3719885,0x96ee2a83u,3721128,0x204fdc01u,"a90d6adf09e1676595a0025f97faf8b00584aae6d14c170fe86509b4cb92ea0e",true},
    {"data/levels/OSCORP_E.pkg",819556,841667,77899,0x72c3c6c4u,22632875,0xd6ebb50cu,22634118,0x33af9c0fu,"6b1baceeb377864f377a849f001a5937bb752cfc31055d4b71bbe180d498db9b",true},
    {"data/levels/SCORP_B.pkg",841667,864566,91188,0x4e560173u,14621498,0x1d651654u,14622734,0xfa3283a0u,"8150987c23dd15881a3ab2a50d53e745cba2e886385025464c11d8fcef1a6b8a",true},
    {"data/levels/SCORP_C.pkg",864566,877210,21971,0xaeb1869eu,2688896,0x0f6d72d2u,2690137,0x6ce4e2c5u,"35beda0e59f08c1b819631e4ee9a3a787de934dd1cfa85865a4eacf3a9501e45",true},
    {"data/levels/SUBWAYAX.pkg",877210,894674,50305,0xc4435d23u,12040153,0x4d4e94fau,12041395,0x139eafe6u,"01fb507be83e353c3015b6adec1213bf48e1eccd94dd3b1996191fa207e26820",true},
    {"SpiderMan.exe",894674,2827492,5652480,0xc1c0f39cu,5660672,0x01ec38c4u,5652480,0xc1c0f39cu,"3d465f68d1595278ec7d7026a8194aafbc517a830ec4d7110bd1a70dc60c8572",false},
    {"Extra/anet.inf",2827492,2827707,298,0xb9631157u,0,0x00000000u,298,0xb9631157u,"6763782917d02677b6834577d4062befbfb4716aeaec25444c3166b776fb062d",false},
    {"Docs/License.rtf",127934,134094,17945,0xd3c921acu,0,0x00000000u,17945,0xd3c921acu,"fd488c9a6790ce27165df15e950cb3d5d956e592b57d90d9097023a940c33201",false},
    {"Docs/License.txt",2827707,2831797,9444,0x6f884ee1u,0,0x00000000u,9444,0x6f884ee1u,"434fc7de37c7be09abf710c994e4ed3d04329e71a2e5cf40f041d3c9ed288507",false},
    {"Docs/MSR.rtf",134094,136714,12641,0xc61cc640u,0,0x00000000u,12641,0xc61cc640u,"d38decb895498807552861de28d497d07e039a602278a102ec1033ff40e69714",false},
    {"Docs/Readme.rtf",2831797,2842083,41201,0x89dd3e23u,0,0x00000000u,41201,0x89dd3e23u,"a5691248e6bc8a43946c9683aca2bdc2b3b22c36a4f8f8ba0d31953f5b1aa629",false},
    {"Docs/Support.rtf",2842083,2868378,245440,0xe4d31ebdu,0,0x00000000u,245440,0xe4d31ebdu,"6796a9d83e075c2c12cc92307ebe136ef7236f6dd9d5744d87a7fceb4fd5a6c8",false},
}};
inline void check(bool valid,const char* message) {
    if(!valid) throw std::runtime_error(message);
}
inline std::uint32_t le32(const std::vector<unsigned char>& b,size_t pos) {
    check(pos<=b.size() && b.size()-pos>=4,"Truncated Wise delta header");
    std::uint32_t result=0;
    for(unsigned i=0;i<4;++i) result|=std::uint32_t(b[pos+i])<<(8*i);
    return result;
}
inline std::vector<unsigned char> reconstruct(const std::vector<unsigned char>& d,
                                               const std::vector<unsigned char>& old,
                                               unsigned expected_size,std::uint32_t expected_crc) {
    check(d.size()>=29 && d[0]==1 && le32(d,13)==25,"Unsupported Wise delta header");
    check(le32(d,5)==expected_crc && le32(d,9)==expected_size &&
          le32(d,21)==old.size() && old.size()<=128u*1024u*1024u &&
          expected_size<=128u*1024u*1024u && expected_size>0,"Wise delta input/output size or CRC header mismatch");
    check(crc32(0,old.data(),static_cast<uInt>(old.size()))==le32(d,17),"Wise original CRC mismatch");
    size_t i=29, n=le32(d,25);
    check(n<=d.size()-i,"Wise control stream outside payload");
    const size_t end=i+n;
    size_t literals=end;
    std::int64_t cursor=0;
    std::vector<unsigned char> out;
    out.reserve(expected_size);
    auto byte=[&](){check(i<end,"Truncated Wise control stream");return unsigned(d[i++]);};
    auto extend=[&](std::int64_t value,bool more) {
        if(more) {
            for(unsigned k=0;k<2;++k) {
                unsigned next=byte();
                value=value*128+(next&127);
                if(!(next&128)) return value;
            }
            value=value*256+byte();
        }
        return value;
    };
    while(out.size()<expected_size) {
        const unsigned a=byte();
        std::int64_t literal_count=0, copy_count=0, offset=0;
        if(a&128) {
            literal_count=extend(a&63,(a&64)!=0);
            const unsigned b=byte();
            copy_count=extend(b&63,(b&128)!=0)+3;
            if(!(b&64)) {
                const unsigned c=byte();
                const int v=int(c&127);
                offset=extend(v>63?v-128:v,(c&128)!=0);
            }
        } else {
            literal_count=a>>4;
            copy_count=(a&15)+3;
        }
        check(literal_count>=0 && std::uint64_t(literal_count)<=d.size()-literals &&
              std::uint64_t(literal_count)<=expected_size-out.size(),"Wise literal range invalid");
        out.insert(out.end(),d.begin()+literals,d.begin()+literals+size_t(literal_count));
        literals+=size_t(literal_count);
        if(out.size()==expected_size) break;
        // The literal count also advances the source cursor before the signed relative seek.
        cursor+=literal_count+offset;
        check(cursor>=0 && std::uint64_t(cursor)<=old.size() && copy_count>=3 &&
              std::uint64_t(copy_count)<=old.size()-size_t(cursor) &&
              std::uint64_t(copy_count)<=expected_size-out.size(),"Wise source copy range invalid");
        out.insert(out.end(),old.begin()+size_t(cursor),old.begin()+size_t(cursor+copy_count));
        cursor+=copy_count;
    }
    check(i==end && literals==d.size() && out.size()==expected_size,"Wise delta not consumed exactly");
    check(crc32(0,out.data(),static_cast<uInt>(out.size()))==expected_crc,"Wise updated CRC mismatch");
    return out;
}
}
