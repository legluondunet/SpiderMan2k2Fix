// Read-only optical disc diagnostic. No game assets or runtime patches.
#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <regex>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using U = std::uint64_t;
using Sector = std::array<unsigned char, 2048>;

static void require(bool b, const char* message) {
    if (!b) throw std::runtime_error(message);
}
static std::string upper(std::string s) {
    for (auto& c : s) if (c >= 'a' && c <= 'z') c -= 32;
    return s;
}
static U frames(const std::string& m, const std::string& s, const std::string& f) {
    auto a = std::stoull(m), b = std::stoull(s), c = std::stoull(f);
    require(a <= 999 && b < 60 && c < 75, "Invalid CUE time");
    return (a * 60 + b) * 75 + c;
}
struct Track {
    fs::path file;
    unsigned number;
    std::string mode;
    std::optional<U> index0, index1;
    unsigned group;
};
struct Layout { fs::path file; U start, count; unsigned stride, offset, audio; };

static Layout layout(const fs::path& input) {
    if (upper(input.extension().u8string()) == ".ISO") {
        U size = fs::file_size(input);
        require(size % 2048 == 0, "ISO size is not a multiple of 2048");
        return {input, 0, size / 2048, 2048, 0, 0};
    }
    require(upper(input.extension().u8string()) == ".CUE", "Expected .iso or .cue");
    std::ifstream in(input);
    require(bool(in), "Cannot open CUE");
    const auto flags = std::regex::icase;
    const std::regex file_re(R"cue(^FILE\s+"([^"]+)"\s+BINARY\s*$)cue", flags);
    const std::regex track_re(R"(^TRACK\s+([0-9]{1,2})\s+(\S+)\s*$)", flags);
    const std::regex index_re(R"(^INDEX\s+(00|01)\s+([0-9]{1,3}):([0-9]{2}):([0-9]{2})\s*$)", flags);
    const std::regex metadata(R"(^(REM|CATALOG|TITLE|PERFORMER|SONGWRITER|FLAGS|ISRC|CDTEXTFILE|PREGAP|POSTGAP)(\s|$).*)", flags);
    std::string line; fs::path file; std::vector<Track> tracks; unsigned group=0;
    bool active=false; std::set<fs::path> files;
    while (std::getline(in,line)) {
        if (line.compare(0,3,"\xEF\xBB\xBF")==0) line.erase(0,3);
        auto p=line.find_first_not_of(" \t\r");
        if (p==std::string::npos) continue;
        line.erase(0,p);
        std::smatch m;
        if (std::regex_match(line,m,file_re)) {
            require(!group || active, "CUE FILE has no TRACK");
            auto name=m[1].str();
            // The currently supported layout uses sibling BIN files, not paths.
            require(name.find_first_of("/\\:")==std::string::npos && name!="." && name!="..", "CUE FILE must be a sibling BIN");
            file=input.parent_path()/fs::u8path(name);
            require(files.insert(file).second, "Repeated CUE FILE is unsupported");
            ++group; active=false;
        } else if (std::regex_match(line,m,track_re)) {
            require(group!=0, "TRACK before FILE");
            auto number=unsigned(std::stoul(m[1].str()));
            auto mode=upper(m[2].str());
            require(number==tracks.size()+1 && number<=99, "Nonsequential CUE tracks");
            require(mode=="MODE1/2048" || mode=="MODE1/2352" || mode=="AUDIO", "Unsupported track mode");
            tracks.push_back({file,number,mode,{}, {},group}); active=true;
        } else if (std::regex_match(line,m,index_re)) {
            require(active, "INDEX before TRACK");
            auto& t=tracks.back();
            auto& slot=m[1].str()=="00" ? t.index0 : t.index1;
            require(!slot, "Duplicate INDEX");
            slot=frames(m[2].str(),m[3].str(),m[4].str());
        } else {
            require(std::regex_match(line,metadata), "Unsupported CUE statement");
        }
    }
    require(in.eof() && active && !tracks.empty(), "Incomplete CUE");
    std::optional<Layout> result; unsigned audio=0;
    for (size_t i=0;i<tracks.size();++i) {
        const auto& t=tracks[i];
        require(bool(t.index1), "Missing INDEX 01");
        require(!t.index0 || *t.index0<=*t.index1, "Invalid INDEX order");
        unsigned stride=t.mode=="MODE1/2048"?2048:2352;
        U bytes=fs::file_size(t.file);
        require(bytes%stride==0, "BIN has incomplete sector");
        U end=bytes/stride;
        if (i && tracks[i-1].group==t.group) {
            const auto& previous=tracks[i-1];
            require((previous.mode=="MODE1/2048"?2048u:2352u)==stride, "Mixed sector sizes in one BIN");
            require(t.index0.value_or(*t.index1)>*previous.index1, "Overlapping CUE tracks");
        }
        if (i+1<tracks.size() && tracks[i+1].group==t.group) {
            const auto& next=tracks[i+1];
            require(bool(next.index1), "Missing next INDEX 01");
            end=next.index0.value_or(*next.index1);
            require(end<=bytes/stride, "Track boundary outside BIN");
        }
        require(*t.index1<end, "Empty or invalid track");
        if (t.mode=="AUDIO") { ++audio; continue; }
        require(!result, "Multiple data tracks are unsupported");
        result=Layout{t.file,*t.index1,end-*t.index1,stride,stride==2352?16u:0u,0};
    }
    require(bool(result), "No supported data track");
    result->audio=audio;
    return *result;
}

class Disc {
    std::ifstream stream;
public:
    Layout l;
    explicit Disc(const fs::path& path):l(layout(path)) {
        stream.open(l.file,std::ios::binary);
        require(bool(stream), "Cannot open data track");
    }
    Sector read(U sector) {
        require(sector<l.count, "Sector outside data track");
        stream.seekg(static_cast<std::streamoff>((l.start+sector)*l.stride));
        if (l.stride==2352) {
            std::array<unsigned char,16> h{};
            stream.read(reinterpret_cast<char*>(h.data()),h.size());
            require(bool(stream) && h[0]==0 && h[11]==0 && h[15]==1 &&
                    std::all_of(h.begin()+1,h.begin()+11,[](auto x){return x==255;}),
                    "Invalid MODE1 raw sector");
        }
        Sector b{};
        stream.read(reinterpret_cast<char*>(b.data()),b.size());
        require(bool(stream), "Short data sector");
        return b;
    }
};

static U dual32(const unsigned char* b) {
    U le=0,be=0;
    for (unsigned i=0;i<4;++i) {le|=U(b[i])<<(8*i);be=(be<<8)|b[4+i];}
    require(le==be, "ISO dual-endian field mismatch");
    return le;
}
static unsigned dual16(const unsigned char* b) {
    unsigned le=b[0]|unsigned(b[1])<<8, be=unsigned(b[2])<<8|b[3];
    require(le==be, "ISO block size mismatch");
    return le;
}
static void inspect(const fs::path& path) {
    Disc disc(path);
    std::optional<Sector> primary,joliet;
    bool ended=false;
    for (U i=16;i<disc.l.count && i<256;++i) {
        auto b=disc.read(i);
        require(std::string(reinterpret_cast<const char*>(b.data()+1),5)=="CD001" && b[6]==1, "Invalid ISO9660 volume descriptor");
        if (b[0]==1 && !primary) primary=b;
        if (b[0]==2 && b[88]=='%' && b[89]=='/' && (b[90]=='@'||b[90]=='C'||b[90]=='E')) joliet=b;
        if (b[0]==255) {ended=true;break;}
    }
    require(primary && ended, "Missing ISO9660 primary descriptor or terminator");
    const auto& b=joliet?*joliet:*primary;
    U blocks=dual32(b.data()+80);
    require(blocks>16 && blocks<=disc.l.count, "ISO volume exceeds data track");
    require(dual16(b.data()+128)==2048, "Unsupported ISO logical block size");
    const auto* root=b.data()+156;
    require(root[0]>=34 && root[1]==0 && (root[25]&2)!=0, "Invalid root directory record");
    U extent=dual32(root+2), length=dual32(root+10);
    require(length>0 && extent<blocks && (length+2047)/2048<=blocks-extent, "Root directory outside volume");
    std::cout<<"sector_size="<<disc.l.stride<<"\ndata_start="<<disc.l.start
             <<"\ndata_sectors="<<disc.l.count<<"\naudio_tracks="<<disc.l.audio
             <<"\nfilesystem="<<(joliet?"Joliet":"ISO9660")
             <<"\nvolume_blocks="<<blocks<<"\nroot_extent="<<extent<<"\nroot_bytes="<<length<<"\n";
}
static int run(const std::vector<fs::path>& args) {
    try {
        if (args.size()==2 && args[1]=="--help") {
            std::cout<<"SpiderMan2k2Fix research diagnostic\n--inspect-disc <image.iso|image.cue>\n";return 0;
        }
        require(args.size()==3 && args[1]=="--inspect-disc", "Usage: SpiderMan2k2Fix --inspect-disc <image.iso|image.cue>");
        inspect(args[2]);return 0;
    } catch (const std::exception& e) {std::cerr<<"SpiderMan2k2Fix: "<<e.what()<<"\n";return 1;}
}
#ifdef _WIN32
int wmain(int argc,wchar_t** argv) {std::vector<fs::path> args;for(int i=0;i<argc;++i) args.emplace_back(argv[i]);return run(args);}
#else
int main(int argc,char** argv) {std::vector<fs::path> args;for(int i=0;i<argc;++i) args.emplace_back(argv[i]);return run(args);}
#endif
