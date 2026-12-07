#pragma once
#include <array>
#include <cstddef>
#include <cstring>
#include <cstdint>
#include <string>
namespace script_observation {
struct Signature {const char* name;std::size_t length;const char* prefix;const char* sha;};
inline constexpr std::size_t pause_count=5;
inline constexpr std::size_t combat_end=9;
inline constexpr std::array<Signature,10> signatures{{
    {"position_buttons",3460,"061dfcff071d8800881d0c0000009800011d803f00000a04","831b325ce1a3a06858e51b0e3ae225b8731f7f261ad07bea63c4c653d85ffe15"},
    {"kill_focus_top_level",208,"061dfcff092e00006900061dfcff071d1c00011d00000000","997a1251a7083dbfe741393e9acca1bbf97cec9291e1d1d8eef05a9ae45be9f9"},
    {"change_focus_top_level",690,"04210400061df4ff090500003300011d00000000061cf8ff","6f1ac4b73e360edc08f2a30d59dce8ab3d4eb3ba4759d6c5bec060a6438ebcb6"},
    {"change_focus_volume_level",582,"061df8ff092e00006900061df8ff071d3800011d00000000","bcf0907a92e09610306dd5671cbb393d8466b0674e5c3881e73c7fd67455fb1e"},
    {"change_focus_options_level",474,"061df8ff092e00006900061df8ff071d9400011d00000000","7d48d5c72cc037130c7ba04aa179edaf918cf0f3b274f96fbb7bf5c8a204ef88"},
    {"create_combo_list_objects",3456,"011d593f9a99011d003f0000011d4c3ecdcc011d1e3f52b8","9dc9fd665dfe0c699efa0b96bfc71e77b13081f4372e5ece81c837fe8b70c460"},
    {"create_combo_text",100,"04210400031d00000000061decff011d0c3fcdcc0a040100","1ceacfea00fda46b6e55fe491cf7d24079c23facdd37ab57602805ee79a314ce"},
    {"create_combo_buttons",2562,"011da33d0ad7011d003f0000011d383dec51011d803f0000","b9f72a51bceace6eebd954d6c0d24b6ac06ae6be5a0de4b045b52c31200976f2"},
    {"place_combo_list_widget",156,"061de8ff011d104100000a0400000100061de8ff061de8ff","41dafe4d86e3685807adccc5512d956b8a7b9a844e55d4f0c8bc30c7f032f8ee"},
    {"display_combo",210,"061df0ff061df8ff090500003c000a040100020000130502","1131ed9fbf379af83650e20d872d408f8e561edfd9ea5857eb2d40dca4c7cda3"}
}};
// ORIGIN_Z is the only alternate pause implementation observed in the
// complete installed-level audit. Its 69 targeted literal instructions,
// function lengths and descriptor ownership were independently checked
// against the supplied archive. Require the exact full script image and
// each exact function digest; never infer compatibility from shape alone.
inline constexpr std::size_t origin_z_size=239650;
inline constexpr const char* origin_z_sha="59b9e3ec0a1c79738afc00aa197a1046e38ad993e67c6bfbd7ccba0f6366566a";
struct OriginZFunction {std::size_t offset;const char* sha;};
inline constexpr std::array<OriginZFunction,10> origin_z_functions{{
    {81108,"3590b297237851a562389090fc998ba830761aecd756942fd33d8536d6853e6c"},
    {89258,"564027e43c872ce211cc7cf6cdbdc469df0dda232cf205733ba3fd257f72e315"},
    {89466,"affdd54da34d2618f214e14ed5aa4f0a1b4bb14d2d31d53e5666e1cedd6c4031"},
    {90156,"1732ad80cf5779aebd34665caf15efde5c125c0165733b0d5dff5d844cec09f2"},
    {90738,"3017fe5ba4552a795da8969af9a1f4c28bcf99aa9436642c4c60714af746fafd"},
    {93656,"df35a606507446d76a7839122c1fbab98847aece906eeaef77dc260b8e1d8902"},
    {97112,"627649f489de015f06a6983b99ecb647f02301730fcabb3396f04bd1b4ed02e1"},
    {97412,"97682023f761eda9a6dc5c54941ccd718b44c3387873d18e0929eb91e6928971"},
    {92226,"57ccd83db7ed0a85969d930ec02e30a0dd0f93a62093dadcb4a07612309bfdb5"},
    {92516,"dce301cdcef321b95785076c1d176542d1387382b650029d2f049793822bfbf2"}
}};
static_assert(origin_z_functions.size()==signatures.size());
inline unsigned char digit(char c) {return static_cast<unsigned char>(c<='9'?c-'0':c-'a'+10);}
struct Match {unsigned count=0;std::size_t offset=0;};
using Result=std::array<Match,signatures.size()>;
template<class Hash>
Result find(const unsigned char* bytes,std::size_t size,Hash hash) {
    Result out{};
    if(!bytes||size>2*1024*1024)return out;
    if(size==origin_z_size&&hash(bytes,size)==origin_z_sha) {
        for(std::size_t j=0;j<origin_z_functions.size();++j) {
            const auto& fn=origin_z_functions[j];
            const auto length=signatures[j].length;
            if(fn.offset>size||length>size-fn.offset||
               hash(bytes+fn.offset,length)!=fn.sha)return Result{};
            out[j]={1,fn.offset};
        }
        return out;
    }
    for(std::size_t j=0;j<signatures.size();++j) {
        const auto& sig=signatures[j];
        if(size<sig.length)continue;
        std::array<unsigned char,24> prefix{};
        for(std::size_t i=0;i<prefix.size();++i)
            prefix[i]=static_cast<unsigned char>((digit(sig.prefix[2*i])<<4)|digit(sig.prefix[2*i+1]));
        for(std::size_t i=0;i<=size-sig.length;++i) {
            if(bytes[i]!=prefix[0]||std::memcmp(bytes+i,prefix.data(),prefix.size())!=0)continue;
            if(hash(bytes+i,sig.length)!=sig.sha)continue;
            if(!out[j].count)out[j].offset=i;
            ++out[j].count;
        }
    }
    return out;
}
}
