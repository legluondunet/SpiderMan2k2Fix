// Hash-locked metadata from the user-supplied original CD1 setup.
#pragma once
#include <array>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include <zlib.h>

namespace wise {
struct Level { const char* path; unsigned start, end, size; std::uint32_t crc; const char* sha; };
inline constexpr unsigned setup_size=39239685;
inline constexpr const char* setup_sha="b1192495b874acb8f26c28974540d2f2b6ed1a7f19f5c9d2bf54f4e011b45f11";
inline constexpr std::array<Level,11> levels{{
    {"data/levels/ACME_E.pkg", 5683752, 14617826, 17199442, 0x55b469d0u, "f1216785563f775f2310a36a4df0b5eb6a9cb1b5b79cca421407c609b4ecfec2"},
    {"data/levels/BRIDGE_A.pkg", 14617826, 16036240, 3447338, 0xbe4a36afu, "84a172c48dd421d9b86af99e787907ae38bfe347d83cd780850195b1ac594d14"},
    {"data/levels/BRIDGE_C.pkg", 16036240, 16581965, 1634196, 0xc7ab7499u, "a5226f55d8ec22d98c030519140f79b684d705c8a87dd289e2541418f0b438bb"},
    {"data/levels/BRIDGE_Z.pkg", 16581965, 17886936, 2607670, 0x269ed6a3u, "bdf41f16d06abf36c104963b28b823582f6ad1cde12d40e2c1efbf3462e66dd6"},
    {"data/levels/CATH_A.pkg", 17886936, 22733400, 9363000, 0xd5841af5u, "79143c642bd3128ba9bd4e8aa3656db15110b8936bbf586c2d0a2d0b8816e195"},
    {"data/levels/CATH_B.pkg", 22733400, 24889385, 4463553, 0xe47c818fu, "65de7735f543d61d94c3eade60755b4f4bb92284f3824543257ccfc7840daf10"},
    {"data/levels/CATH_C.pkg", 24889385, 26585914, 3223913, 0x3953dfaeu, "4ae3ad993137085782b2507c6ed1783d50e2feb5ca75d849c6efbfe3f048080f"},
    {"data/levels/CITY_B.pkg", 26585914, 30535568, 7811158, 0x0738114du, "9f16546bc2644b78e92b6ade5ec74151a9d4d86dbd13332ecea82115206fc4b7"},
    {"data/levels/CITY_D.pkg", 30535568, 36729179, 11432736, 0x7f868787u, "7f0f950df1ec9d6ac154fb31fb0a36e440616567eca1ffa3b5216241712e616c"},
    {"data/levels/CITY_E.pkg", 36729179, 39055994, 4785078, 0x110375f2u, "ff593095f9444fd12680a23f94d2696212bc5d8b5227f99ff8a27fd2e9b9b1db"},
    {"data/levels/CITY_Q.pkg", 39055994, 39200714, 615953, 0x39d4c5c3u, "636146f7fceda618ff6e913c0e8bee2ff962509ba939ca283e0a98c7f5404cea"},
}};
inline constexpr std::uint64_t extra_bytes=66584037;
inline constexpr std::uint64_t installed_bytes=1267080559;
inline constexpr unsigned installed_files=3155;
inline std::vector<unsigned char> decode(const unsigned char* input, unsigned length,
                                        unsigned size, std::uint32_t expected_crc) {
    if(length<5 || length>setup_size || size==0 || size>32u*1024u*1024u)
        throw std::runtime_error("Wise stream bounds invalid");
    const auto* trailer=input+length-4;
    std::uint32_t stored=0;
    for(unsigned i=0;i<4;++i) stored|=std::uint32_t(trailer[i])<<(8*i);
    if(stored!=expected_crc) throw std::runtime_error("Wise stream trailer CRC mismatch");
    std::vector<unsigned char> output(size+1);
    z_stream z{};
    z.next_in=const_cast<unsigned char*>(input);
    z.avail_in=length-4;
    z.next_out=output.data();
    z.avail_out=static_cast<uInt>(output.size());
    if(inflateInit2(&z,-MAX_WBITS)!=Z_OK) throw std::runtime_error("Wise inflate init failed");
    const int result=inflate(&z,Z_FINISH);
    const bool valid=result==Z_STREAM_END && z.total_out==size && z.avail_in==0;
    inflateEnd(&z);
    if(!valid) throw std::runtime_error("Wise stream size or boundary mismatch");
    output.resize(size);
    if(crc32(0,output.data(),size)!=expected_crc) throw std::runtime_error("Wise output CRC mismatch");
    return output;
}
}
