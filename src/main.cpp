// Portable installer, verified runtime launcher and diagnostics.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "license_text.h"
#include "installer_dialog_policy.h"
#ifndef SPIDERMAN2K2FIX_VERSION
#define SPIDERMAN2K2FIX_VERSION "development"
#endif
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <map>
#include <regex>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#ifdef _MSC_VER
// Enable the v6 common controls implementation (including task dialogs).
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#pragma comment(lib, "shell32.lib")
#endif
#include <bcrypt.h>
#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif
#include <dinput.h>
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <endpointvolume.h>
#include <mmsystem.h>
#include "runtime_payload.h"
#include "sdl3_probe.h"
#include "graphics_settings.h"
#include "video_information.h"
#include "graphics_plan.h"
#include "window_observations.h"
#include "d3d8_probe.h"
#include "audio_focus_probe.h"
#include "wise_levels.h"
#include "patch13.h"
#include "movie_fix.h"
#include "native_fps_patch.h"
#include "launch_profiles.h"
#include "hd_test.h"
#include "movie_scale_patch.h"
#include "ui_quad_patch.h"
#include "script_observer_patch.h"
#include "pause_typography_patch.h"
#include "loading_screen_patch.h"
#include "mouse_input_patch.h"
#include "native_gamepad_mapping_patch.h"
#include "keyboard_defaults_patch.h"
#include "native_font_patch.h"
#include "loading_settings.h"
#include "vibration_settings.h"
#include "fov_test.h"
#include "menu_resources.h"
#include "script_index.h"
#include "screenshot.h"
#include "screenshot_patch.h"
#include <thread>
#include <exception>
#include <cwchar>
#endif
#include <memory>
#include <functional>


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
static void require_detail(bool b,const std::string& message) {
    if(!b) throw std::runtime_error(message);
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
struct Layout { fs::path file; U start, count; unsigned stride, offset, audio; std::vector<Track> tracks; };

static Layout layout(const fs::path& input) {
    if (upper(input.extension().u8string()) == ".ISO") {
        U size = fs::file_size(input);
        require(size % 2048 == 0, "ISO size is not a multiple of 2048");
        return {input, 0, size / 2048, 2048, 0, 0, {}};
    }
    require(upper(input.extension().u8string()) == ".CUE", "Expected .iso or .cue");
    std::ifstream in(input);
    require(bool(in), "Cannot open CUE");
    const auto flags = std::regex::icase;
    const std::regex file_re(R"cue(^FILE\s+"([^"]+)"\s+BINARY\s*$)cue", flags);
    const std::regex track_re(R"(^TRACK\s+([0-9]{1,2})\s+(\S+)\s*$)", flags);
    const std::regex index_re(R"(^INDEX\s+(0[01]|[01])\s+([0-9]{1,3}):([0-9]{2}):([0-9]{2})\s*$)", flags);
    const std::regex metadata(R"(^(REM|CATALOG|TITLE|PERFORMER|SONGWRITER|FLAGS|ISRC|CDTEXTFILE|PREGAP|POSTGAP)(\s|$).*)", flags);
    std::string line; fs::path file; std::vector<Track> tracks; unsigned group=0;
    bool active=false; std::set<fs::path> files;
    unsigned line_number=0;
    while (std::getline(in,line)) {
        ++line_number;
        // Handle CRLF explicitly even when running with a non-Windows text stream.
        if(!line.empty() && line.back()=='\r') line.pop_back();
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
            auto& slot=std::stoul(m[1].str())==0 ? t.index0 : t.index1;
            require(!slot, "Duplicate INDEX");
            slot=frames(m[2].str(),m[3].str(),m[4].str());
        } else {
            require_detail(std::regex_match(line,metadata), "Unsupported CUE statement at line "+std::to_string(line_number));
        }
    }
    require(in.eof() && active && !tracks.empty(), "Incomplete CUE");
    std::optional<Layout> result; unsigned audio=0;
    for (size_t i=0;i<tracks.size();++i) {
        const auto& t=tracks[i];
        require(bool(t.index1), "Missing INDEX 01");
        require(!t.index0 || *t.index0<=*t.index1, "Invalid INDEX order");
        unsigned stride=t.mode=="MODE1/2048"?2048:2352;
        std::error_code ec;
        auto filename=t.file.filename().u8string();
        require_detail(fs::is_regular_file(t.file,ec) && !ec, "Missing or inaccessible CUE data file: "+filename);
        U bytes=fs::file_size(t.file,ec);
        require_detail(!ec,"Cannot read CUE data file size: "+filename);
        require_detail(bytes%stride==0, "Raw image has incomplete sector: "+filename+
            " (bytes="+std::to_string(bytes)+", sector_size="+std::to_string(stride)+")");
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
            require_detail(end<=bytes/stride, "Track boundary outside BIN: track "+std::to_string(t.number)+" end="+std::to_string(end)+" file_sectors="+std::to_string(bytes/stride));
        }
        require_detail(*t.index1<end, "Empty or invalid track: track "+std::to_string(t.number)+" index01="+std::to_string(*t.index1)+" end="+std::to_string(end));
        if (t.mode=="AUDIO") { ++audio; continue; }
        require(!result, "Multiple data tracks are unsupported");
        result=Layout{t.file,*t.index1,end-*t.index1,stride,stride==2352?16u:0u,0,{}};
    }
    require(bool(result), "No supported data track");
    result->audio=audio;
    result->tracks=tracks;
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
        require_detail(sector<l.count, "Sector outside data track: LBA "+std::to_string(sector));
        stream.seekg(static_cast<std::streamoff>((l.start+sector)*l.stride));
        if (l.stride==2352) {
            std::array<unsigned char,16> h{};
            stream.read(reinterpret_cast<char*>(h.data()),h.size());
            require_detail(bool(stream) && h[0]==0 && h[11]==0 && h[15]==1 &&
                    std::all_of(h.begin()+1,h.begin()+11,[](auto x){return x==255;}),
                    "Invalid MODE1 raw sector at LBA "+std::to_string(sector)+" (file sector "+std::to_string(l.start+sector)+")");
        }
        Sector b{};
        stream.read(reinterpret_cast<char*>(b.data()),b.size());
        require_detail(bool(stream), "Short data sector at LBA "+std::to_string(sector));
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

struct Entry { std::string path; U extent,length; bool directory; };
struct Volume { U blocks,extent,length; bool joliet; std::string label; bool single_volume; unsigned primary_set,primary_seq,joliet_set,joliet_seq; };
static Volume volume(Disc& disc,bool prefer_joliet=true) {
    std::optional<Sector> primary,joliet;
    bool ended=false;
    for (U i=16;i<disc.l.count && i<256;++i) {
        auto b=disc.read(i);
        require_detail(std::string(reinterpret_cast<const char*>(b.data()+1),5)=="CD001" && b[6]==1, "Invalid ISO9660 volume descriptor at LBA "+std::to_string(i));
        if (b[0]==1 && !primary) primary=b;
        if (b[0]==2 && b[88]=='%' && b[89]=='/' && (b[90]=='@'||b[90]=='C'||b[90]=='E')) joliet=b;
        if (b[0]==255) {ended=true;break;}
    }
    require(primary && ended, "Missing ISO9660 primary descriptor or terminator");
    const bool selected_joliet=prefer_joliet && bool(joliet);
    const auto& b=selected_joliet?*joliet:*primary;
    U blocks=dual32(b.data()+80);
    require_detail(blocks>16 && blocks<=disc.l.count, "ISO volume size invalid: declared_blocks="+std::to_string(blocks)+" data_sectors="+std::to_string(disc.l.count));
    require(dual16(b.data()+128)==2048, "Unsupported ISO logical block size");
    const auto* root=b.data()+156;
    require(root[0]>=34 && root[1]==0 && (root[25]&2)!=0 && !(root[25]&128) &&
            root[26]==0 && root[27]==0, "Invalid root directory record");
    U extent=dual32(root+2), length=dual32(root+10);
    require(length>0 && extent<blocks && (length+2047)/2048<=blocks-extent, "Root directory outside volume");
    std::string label(reinterpret_cast<const char*>(primary->data()+40),32);
    while(!label.empty() && (label.back()==' ' || label.back()=='\0')) label.pop_back();
    for(auto& c:label) if(static_cast<unsigned char>(c)<32 || static_cast<unsigned char>(c)>=127) c='?';
    // Legacy mastering may leave these dual-endian fields unspecified (zero).
    // Only consistent values 0 or 1 can describe this local single-disc layout.
    auto local=[](const Sector& d) {
        auto field_ok=[&](unsigned at) {
            unsigned le=unsigned(d[at])|(unsigned(d[at+1])<<8);
            unsigned be=(unsigned(d[at+2])<<8)|unsigned(d[at+3]);
            return le==be && le<=1;
        };
        return field_ok(120)&&field_ok(124);
    };
    auto le=[](const Sector& d,unsigned at){return unsigned(d[at])|(unsigned(d[at+1])<<8);};
    return {blocks,extent,length,selected_joliet,label,local(*primary)&&local(b),
            le(*primary,120),le(*primary,124),le(b,120),le(b,124)};
}
static void inspect(const fs::path& path) {
    Disc disc(path);
    auto v=volume(disc);
    std::cout<<"sector_size="<<disc.l.stride<<"\ndata_start="<<disc.l.start
             <<"\ndata_sectors="<<disc.l.count<<"\naudio_tracks="<<disc.l.audio
             <<"\nfilesystem="<<(v.joliet?"Joliet":"ISO9660")
             <<"\nvolume_blocks="<<v.blocks<<"\nroot_extent="<<v.extent<<"\nroot_bytes="<<v.length<<"\n"
             <<"primary_volume_set_size="<<v.primary_set<<"\nprimary_volume_sequence="<<v.primary_seq
             <<"\nselected_volume_set_size="<<v.joliet_set<<"\nselected_volume_sequence="<<v.joliet_seq
             <<"\nlocal_volume_metadata_compatible="<<v.single_volume<<"\n";
}
static void utf8(std::string& s,unsigned c) {
    require(c>0 && !(c>=0xd800 && c<=0xdfff), "Invalid Joliet UCS-2");
    if (c<128) s+=char(c);
    else if(c<2048) {s+=char(0xc0|(c>>6));s+=char(0x80|(c&63));}
    else {s+=char(0xe0|(c>>12));s+=char(0x80|((c>>6)&63));s+=char(0x80|(c&63));}
}
static std::string filename(const unsigned char* p,unsigned n,bool joliet,bool dir) {
    std::string name;
    if(joliet) {
        require(n%2==0,"Odd Joliet identifier length");
        for(unsigned i=0;i<n;i+=2) utf8(name,unsigned(p[i])*256+p[i+1]);
    } else {
        for(unsigned i=0;i<n;++i) {require(p[i]>=32 && p[i]<127,"Invalid ISO identifier");name+=char(p[i]);}
    }
    if(!dir) {
        auto sem=name.rfind(';');
        if(sem!=std::string::npos && sem+1<name.size() &&
           std::all_of(name.begin()+sem+1,name.end(),[](char c){return c>='0'&&c<='9';})) {
            name.resize(sem);
            if(!name.empty() && name.back()=='.') name.pop_back();
        }
    }
    require(!name.empty() && name!="." && name!=".." && name.find_first_of("/\\:<>\"|?*")==std::string::npos &&
            name.back()!='.' && name.back()!=' ', "Unsafe file identifier");
    for(unsigned char c:name) require(c>=32 && c!=127,"Control character in file identifier");
    auto stem=upper(name.substr(0,name.find('.')));
    while(!stem.empty() && stem.back()==' ') stem.pop_back();
    require(stem!="CON" && stem!="PRN" && stem!="AUX" && stem!="NUL" &&
        !(stem.size()==4 && (stem.substr(0,3)=="COM" || stem.substr(0,3)=="LPT") &&
          stem[3]>='0' && stem[3]<='9'),"Reserved Windows name");
    return name;
}
class Catalog {
    Disc& disc;
    Volume v;
    std::set<U> dirs;
    std::set<std::string> paths;
    U visited_bytes=0;
    void walk(U extent,U length,const std::string& prefix,unsigned depth) {
        require(depth<=32 && length>0 && length<=64*1024*1024 &&
            visited_bytes+length<=128*1024*1024, "Directory traversal limit exceeded");
        visited_bytes+=length;
        require(dirs.insert(extent).second,"Repeated directory extent");
        for(U offset=0;offset<length;offset+=2048) {
            auto b=disc.read(extent+offset/2048);
            unsigned limit=unsigned(std::min<U>(2048,length-offset));
            for(unsigned pos=0;pos<limit;) {
                unsigned size=b[pos];
                if(!size) break;
                require(size>=34 && size<=limit-pos,"Invalid directory record length");
                const auto* p=b.data()+pos;
                unsigned n=p[32], flags=p[25]; bool dir=(flags&2)!=0;
                require(n>0 && 33+n+(n%2==0?1:0)<=size,"Invalid identifier length");
                const unsigned record_offset=pos;
                pos+=size;
                const unsigned seq_le=unsigned(p[28])|(unsigned(p[29])<<8);
                const unsigned seq_be=(unsigned(p[30])<<8)|unsigned(p[31]);
                const bool special=n==1 && (p[33]==0 || p[33]==1);
                // Dot records do not supply file contents. Ordinary zero
                // sequences require coherent local-volume descriptors (zero or one).
                const bool zero_compatible=v.joliet && seq_le==0 && seq_be==0 &&
                    ((special && dir) || v.single_volume);
                const bool valid_sequence=(seq_le==1 && seq_be==1) || zero_compatible;
                if(p[1] || p[26] || p[27] || (flags&128) || !valid_sequence) {
                    std::string name;
                    if(special) name=p[33]==0?".":"..";
                    else {
                        try {name=filename(p+33,n,v.joliet,dir);}
                        catch(const std::exception&) {name="<invalid identifier>";}
                    }
                    std::string reason;
                    if(p[1]) reason+=" extended_attributes";
                    if(p[26] || p[27]) reason+=" interleaved";
                    if(flags&128) reason+=" multi_extent";
                    if(seq_le!=seq_be) reason+=" volume_sequence_endian_mismatch";
                    else if(!valid_sequence) reason+=" unsupported_volume_sequence";
                    throw std::runtime_error("Unsupported ISO directory record: "+prefix+name+
                        "; reason="+reason+
                        "; directory_lba="+std::to_string(extent+offset/2048)+
                        "; record_offset="+std::to_string(record_offset)+
                        "; extended_attribute_blocks="+std::to_string(p[1])+
                        "; flags="+std::to_string(flags)+
                        "; file_unit_size="+std::to_string(p[26])+
                        "; interleave_gap_size="+std::to_string(p[27])+
                        "; volume_sequence_le="+std::to_string(seq_le)+
                        "; volume_sequence_be="+std::to_string(seq_be)+
                        "; primary_set_size="+std::to_string(v.primary_set)+
                        "; primary_sequence="+std::to_string(v.primary_seq)+
                        "; selected_set_size="+std::to_string(v.joliet_set)+
                        "; selected_sequence="+std::to_string(v.joliet_seq)+
                        "; local_volume_metadata_compatible="+std::to_string(v.single_volume));
                }
                if(zero_compatible) ++zero_sequence_records;
                U e=dual32(p+2),l=dual32(p+10);
                if(special) {
                    require(dir,"Invalid special directory entry");
                    require(e<=v.blocks && (l+2047)/2048<=v.blocks-e,"Special directory extent outside volume");
                    continue;
                }
                auto path=prefix+filename(p+33,n,v.joliet,dir);
                const U sectors=(l+2047)/2048;
                const bool within_volume=e<=v.blocks && sectors<=v.blocks-e;
                if(!within_volume) {
                    // A legacy Joliet image with zero sequence metadata may
                    // understate its volume size. Never extend the data track,
                    // relax directory bounds, or interpret audio as MODE1 data.
                    const bool local_raw_file=!dir && l>0 && e>=16 &&
                        v.joliet && v.single_volume && zero_sequence_records>0 &&
                        disc.l.stride==2352 && e<disc.l.count && sectors<=disc.l.count-e;
                    require_detail(local_raw_file,
                        "File extent outside volume: "+path+" extent="+std::to_string(e)+
                        " bytes="+std::to_string(l)+" volume_blocks="+std::to_string(v.blocks)+
                        " data_sectors="+std::to_string(disc.l.count));
                    // Validate every sector in the portion outside the declared
                    // volume before treating the catalog as usable. All sectors
                    // are checked again during hashing/extraction.
                    for(U sector=std::max(e,v.blocks);sector<e+sectors;++sector)
                        disc.read(sector);
                    ++extended_file_extents;
                    extended_end=std::max(extended_end,e+sectors);
                }
                require(path.size()<=4096 && entries.size()<100000,"Catalog limit exceeded");
                require_detail(paths.insert(upper(path)).second,"Duplicate case-insensitive path: "+path);
                entries.push_back({path,e,l,dir});
                if(dir) walk(e,l,path+"/",depth+1);
            }
        }
    }
public:
    std::vector<Entry> entries;
    U zero_sequence_records=0,extended_file_extents=0,extended_end=0;
    explicit Catalog(Disc& d,bool prefer_joliet=true):disc(d),v(volume(d,prefer_joliet)) {walk(v.extent,v.length,"",0);}
};
static void list_disc(const fs::path& path) {
    Disc disc(path); Catalog c(disc);
    if(c.zero_sequence_records) std::cerr<<"Joliet compatibility: zero_volume_sequence_records="<<c.zero_sequence_records<<"\n";
    if(c.extended_file_extents) std::cerr<<"Joliet compatibility: extended_file_extents="<<c.extended_file_extents<<" extended_end="<<c.extended_end<<" data_sectors="<<disc.l.count<<"\n";
    for(const auto& e:c.entries) if(!e.directory) std::cout<<e.path<<"\t"<<e.length<<"\n";
}
using Files=std::map<std::string,Entry>;
static Files setup_files(const Catalog& c) {
    Files result;
    for(const auto& e:c.entries) {
        auto key=upper(e.path);
        if(e.directory || key.compare(0,11,"SETUP/DATA/")!=0) continue;
        auto name=e.path.substr(11);
        // Initial installer plan supports only ASCII paths for deterministic Windows case folding.
        for(unsigned char ch:name) require(ch<128,"Non-ASCII game path needs additional validation");
        result.emplace(key.substr(11),Entry{name,e.extent,e.length,false});
    }
    return result;
}
static bool same_contents(Disc& a,const Entry& x,Disc& b,const Entry& y) {
    if(x.length!=y.length) return false;
    for(U offset=0;offset<x.length;offset+=2048) {
        auto s=a.read(x.extent+offset/2048),t=b.read(y.extent+offset/2048);
        const auto n=static_cast<std::ptrdiff_t>(std::min<U>(2048,x.length-offset));
        if(!std::equal(s.begin(),s.begin()+n,t.begin())) return false;
    }
    return true;
}
static int role(const Files& files) {
    bool exe=files.count("SPIDERMAN.EXE")!=0;
    bool one=exe && files.count("GAME.INI") && files.count("BINKW32.DLL") && files.count("DATA/COMMON.PKG");
    bool movies=false,animatic=false;
    for(const auto& f:files) {
        if(f.first.compare(0,7,"MOVIES/")==0 && f.first.size()>11 && f.first.substr(f.first.size()-4)==".BIK") movies=true;
        if(f.first.compare(0,9,"ANIMATIC/")==0 && f.first.size()>13 && f.first.substr(f.first.size()-4)==".BIK") animatic=true;
    }
    bool two=movies && animatic;
    return one!=two ? (one?1:2):0;
}

struct MergePlan {
    Disc a,b;
    Disc* cd1;
    Disc* cd2;
    Files x,y;
    std::optional<Entry> setup;
    int ra,rb;
    U total=0,duplicates=0;
    std::set<std::string> names;
    MergePlan(const fs::path& first,const fs::path& second):a(first),b(second),cd1(&a),cd2(&b) {
        Catalog ca(a),cb(b);
        if(ca.zero_sequence_records || cb.zero_sequence_records)
            std::cout<<"zero_volume_sequence_records="<<ca.zero_sequence_records+cb.zero_sequence_records<<"\n";
        if(ca.extended_file_extents || cb.extended_file_extents)
            std::cout<<"extended_file_extents="<<ca.extended_file_extents+cb.extended_file_extents<<"\n";
        x=setup_files(ca);y=setup_files(cb);
        ra=role(x);rb=role(y);
        require((ra==1 && rb==2)||(ra==2 && rb==1),"Expected one candidate PC CD1 and one candidate PC CD2");
        if(ra==2) {std::swap(x,y);std::swap(cd1,cd2);}
        const auto& catalog=ra==1?ca:cb;
        for(const auto& e:catalog.entries)
            if(!e.directory && upper(e.path)=="SETUP.EXE") setup=e;
    for(const auto& f:x) {names.insert(f.first);total+=f.second.length;}
    for(const auto& f:y) {
        auto it=x.find(f.first);
        if(it!=x.end()) {
            require(same_contents(*cd1,it->second,*cd2,f.second),"Conflicting duplicate file across CDs");
            ++duplicates;
        } else {names.insert(f.first);total+=f.second.length;}
    }
    for(const auto& name:names) for(auto p=name.find('/');p!=std::string::npos;p=name.find('/',p+1))
        require(!names.count(name.substr(0,p)),"File/directory conflict across CDs");

    }
    void report() const {
        std::cout<<"candidate_cd1_argument="<<(ra==1?1:2)<<"\ncandidate_cd2_argument="<<(ra==1?2:1)
                 <<"\ncd1_files="<<x.size()<<"\ncd2_files="<<y.size()
                 <<"\nidentical_duplicates="<<duplicates<<"\nmerged_files="<<names.size()
                 <<"\nmerged_bytes="<<total<<"\n";
    }
};
static void plan(const fs::path& first,const fs::path& second) {
    MergePlan p(first,second);p.report();
}
#ifdef _WIN32
static const char* reference_sha="9bb50a9810798e3a2e83d659852ff578241dcc8e25941a7331a1290c51a60a38";
static std::string profile(const std::string& hash) {
    if(hash==reference_sha) return "PC-20020410-A";
    if(hash==patch13::exe_sha) return "PC-US-1.3";
    if(hash=="5d0e4cca4d83c330dd3381eccd4f026acedcc88ef10e21c3fde7e62f2524b5cd") return "PC-20020508-B";
    if(hash=="b5c92cf22571feb00186e966d0d0062e8d4cd8e8b1439c2a0c83404ffca1c126") return "PC-20020509-C";
    return "unknown";
}
static void crypto_ok(NTSTATUS status) {require(status>=0,"Windows SHA-256 or random generator failed");}
static std::string hex(const unsigned char* bytes,size_t size) {
    static const char digits[]="0123456789abcdef";
    std::string result;result.reserve(size*2);
    for(size_t i=0;i<size;++i) {result+=digits[bytes[i]>>4];result+=digits[bytes[i]&15];}
    return result;
}
class Sha256 {
    BCRYPT_ALG_HANDLE alg=nullptr;
    BCRYPT_HASH_HANDLE hash=nullptr;
    std::vector<unsigned char> storage;
    void close() {
        if(hash) {BCryptDestroyHash(hash);hash=nullptr;}
        if(alg) {BCryptCloseAlgorithmProvider(alg,0);alg=nullptr;}
    }
public:
    Sha256() {
        try {
            crypto_ok(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0));
            DWORD n=0,got=0;
            crypto_ok(BCryptGetProperty(alg,BCRYPT_OBJECT_LENGTH,reinterpret_cast<PUCHAR>(&n),sizeof(n),&got,0));
            require(got==sizeof(n) && n>0 && n<1024*1024,"Unexpected SHA-256 object size");
            storage.resize(n);
            crypto_ok(BCryptCreateHash(alg,&hash,storage.data(),n,nullptr,0,0));
        } catch(...) {close();throw;}
    }
    Sha256(const Sha256&)=delete;
    Sha256& operator=(const Sha256&)=delete;
    ~Sha256(){close();}
    void add(unsigned char* b,unsigned n) {if(n) crypto_ok(BCryptHashData(hash,b,n,0));}
    std::string finish() {
        std::array<unsigned char,32> bytes{};
        crypto_ok(BCryptFinishHash(hash,bytes.data(),static_cast<ULONG>(bytes.size()),0));
        return hex(bytes.data(),bytes.size());
    }
};
static std::string disc_sha(Disc& disc,const Entry& entry) {
    Sha256 h;
    for(U offset=0;offset<entry.length;offset+=2048) {
        auto b=disc.read(entry.extent+offset/2048);
        h.add(b.data(),unsigned(std::min<U>(2048,entry.length-offset)));
    }
    return h.finish();
}
static std::string file_sha(const fs::path& path) {
    std::ifstream in(path,std::ios::binary);require(bool(in),"Cannot open extracted file for verification");
    Sha256 h;std::array<unsigned char,65536> buf{};
    while(in) {
        in.read(reinterpret_cast<char*>(buf.data()),buf.size());
        h.add(buf.data(),unsigned(in.gcount()));
    }
    require(in.eof() && !in.bad(),"Error reading extracted file");
    return h.finish();
}
static bool occupied(const fs::path& path) {
    auto attr=GetFileAttributesW(path.c_str());
    if(attr!=INVALID_FILE_ATTRIBUTES) return true;
    auto err=GetLastError();
    require(err==ERROR_FILE_NOT_FOUND || err==ERROR_PATH_NOT_FOUND,"Cannot check destination path");
    return false;
}
class Stage {
    fs::path path_;
    bool committed=false;
public:
    explicit Stage(const fs::path& parent) {
        for(int i=0;i<16;++i) {
            std::array<unsigned char,16> random{};
            crypto_ok(BCryptGenRandom(nullptr,random.data(),static_cast<ULONG>(random.size()),BCRYPT_USE_SYSTEM_PREFERRED_RNG));
            auto candidate=parent/fs::u8path(".spiderman2k2fix-stage-"+hex(random.data(),random.size()));
            if(fs::create_directory(candidate)) {path_=candidate;return;}
        }
        throw std::runtime_error("Cannot create unique staging directory");
    }
    Stage(const Stage&)=delete;
    Stage& operator=(const Stage&)=delete;
    ~Stage() {
        if(!committed) {
            std::error_code ec;fs::remove_all(path_,ec);
            if(ec) std::cerr<<"Warning: could not remove temporary extraction directory\n";
        }
    }
    const fs::path& path() const {return path_;}
    void publish(const fs::path& dest) {
        // No REPLACE_EXISTING: an existing destination always fails.
        require(MoveFileExW(path_.c_str(),dest.c_str(),MOVEFILE_WRITE_THROUGH)!=0,
                "Cannot publish extraction; destination may already exist");
        committed=true;
    }
};
static std::string copy_entry(Disc& disc,const Entry& entry,const fs::path& root) {
    auto dest=root/fs::u8path(entry.path);
    fs::create_directories(dest.parent_path());
    require(!occupied(dest),"Unexpected duplicate during extraction");
    std::ofstream out(dest,std::ios::binary|std::ios::trunc);
    require(bool(out),"Cannot create extracted file");
    Sha256 h;
    for(U offset=0;offset<entry.length;offset+=2048) {
        auto b=disc.read(entry.extent+offset/2048);
        auto n=unsigned(std::min<U>(2048,entry.length-offset));
        out.write(reinterpret_cast<const char*>(b.data()),n);
        require(bool(out),"Error writing extracted file");
        h.add(b.data(),n);
    }
    out.close();require(bool(out),"Error closing extracted file");
    auto digest=h.finish();
    require(fs::file_size(dest)==entry.length && file_sha(dest)==digest,"Extracted file failed read-back verification");
    return digest;
}
static fs::path executable_dir();
static std::vector<unsigned char> read_exact(const fs::path& path,unsigned size) {
    auto attr=GetFileAttributesW(path.c_str());
    require(attr!=INVALID_FILE_ATTRIBUTES && !(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)),
            "Missing or unsafe required file");
    require(fs::file_size(path)==size,"Required file size mismatch");
    std::vector<unsigned char> data(size);
    std::ifstream in(path,std::ios::binary);
    in.read(reinterpret_cast<char*>(data.data()),size);
    require(bool(in) && in.peek()==std::char_traits<char>::eof() && !in.bad(),"Required file read failed");
    return data;
}
static std::string bytes_sha(std::vector<unsigned char>& data) {
    Sha256 hash;hash.add(data.data(),static_cast<unsigned>(data.size()));return hash.finish();
}
// Give missing or invalid source media errors one consistent recovery guide.
static std::string installation_input_message(std::string reason) {
    if(!reason.empty() && reason.back()!='.')reason+='.';
    return reason+
        "\n\nSpiderMan2k2Fix requires the following files for a first-time installation:"
        "\n\n- Spider-Man (2002), original US English PC edition: CD 1 and CD 2 disc images"
        " (CUE/BIN or ISO format)."
        "\n- Official, unmodified US 1.3 update: stm_patch_v1.3.exe."
        "\n\nPlace all these files in the same folder as SpiderMan2k2Fix.exe, then run SpiderMan2k2Fix again.";
}
// Check the official update before examining or extracting the disc contents.
static std::vector<unsigned char> load_official_update() {
    const auto path=executable_dir()/L"stm_patch_v1.3.exe";
    const std::string name="stm_patch_v1.3.exe";
    const auto update_error=[&](const std::string& reason) {
        return installation_input_message(reason+": "+name);
    };
    const auto attr=GetFileAttributesW(path.c_str());
    if(attr==INVALID_FILE_ATTRIBUTES) {
        const auto error=GetLastError();
        if(error==ERROR_FILE_NOT_FOUND || error==ERROR_PATH_NOT_FOUND)
            throw std::runtime_error(update_error("Missing required official US 1.3 update"));
        throw std::runtime_error(update_error("Cannot access required official US 1.3 update"));
    }
    require_detail(!(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DEVICE)),
                   update_error("Not a regular update file"));
    std::error_code ec;
    const auto size=fs::file_size(path,ec);
    require_detail(!ec,update_error("Cannot read update size"));
    require_detail(size==patch13::installer_size,
                   update_error("Incorrect update file size"));
    std::vector<unsigned char> patch;
    try {
        patch=read_exact(path,patch13::installer_size);
    } catch(const std::runtime_error&) {
        throw std::runtime_error(update_error("Cannot safely read update file"));
    }
    require_detail(bytes_sha(patch)==patch13::installer_sha,
                   update_error("Incorrect update checksum (SHA-256)"));
    return patch;
}
static void extract(const fs::path& first,const fs::path& second,const fs::path& requested,
                    const std::string& expected,bool research,bool portable=false) {
    require(expected.size()==64 && std::all_of(expected.begin(),expected.end(),[](char c){
        return (c>='0'&&c<='9')||(c>='a'&&c<='f');}),"Expected lowercase SHA-256");
    const auto patch=research?std::vector<unsigned char>{}:load_official_update();
    MergePlan p(first,second);
    const auto& exe=p.x.at("SPIDERMAN.EXE");
    const auto digest=disc_sha(*p.cd1,exe);
    std::cout<<"executable_sha256="<<digest<<"\nexecutable_profile="<<profile(digest)<<"\n";
    if(research)require(digest==expected,"Executable SHA-256 does not match expected reference");
    else {
        require_detail(digest==expected,installation_input_message(
            "The game executable does not match the supported US English PC edition (SHA-256 mismatch)"));
    }
    if(!research) {
        require_detail(profile(digest)=="PC-20020410-A",installation_input_message("Executable is not supported"));
        // Preserve the initial A-specific installation requirements; disc role alone does not establish a matched pair.
        require(p.x.count("TEXTURE.DAT") && p.y.count("SPIDERMAN.EXE"),
                "Reference A disc layout not verified; inspect the original pair first");
    }
    std::vector<unsigned char> setup_bytes;
    if(!research) {
        require(p.x.size()==3108 && p.y.size()==37 && p.names.size()==3144 &&
            p.total==1200496522ULL && p.duplicates==1,
            "Reference A inventory differs from observed baseline; run --inspect-cd first");
        require(p.setup && p.setup->length==wise::setup_size,"Unsupported CD1 Setup.exe size or missing file");
        setup_bytes.resize(wise::setup_size);
        Sha256 setup_hash;
        for(U offset=0;offset<p.setup->length;offset+=2048) {
            auto b=p.cd1->read(p.setup->extent+offset/2048);
            auto n=unsigned(std::min<U>(2048,p.setup->length-offset));
            std::copy_n(b.data(),n,setup_bytes.data()+static_cast<size_t>(offset));
            setup_hash.add(b.data(),n);
        }
        require(setup_hash.finish()==wise::setup_sha,"Unsupported CD1 Setup.exe SHA-256");
        for(const auto& level:wise::levels)
            require(p.names.insert(upper(level.path)).second,"Embedded level conflicts with disc file");
        p.total+=wise::extra_bytes;
        require(p.names.size()==wise::installed_files && p.total==wise::installed_bytes,"Updated reference inventory mismatch");
        std::cout<<"wise_setup_sha256="<<wise::setup_sha<<"\nwise_embedded_levels="<<wise::levels.size()<<"\n";
    }
    // All output must be placed beneath an existing parent, not over an installation.
    auto absolute=fs::absolute(requested).lexically_normal();
    require(!absolute.filename().empty() && absolute.filename()!="." && absolute.filename()!="..",
            "Destination must be a new directory");
    auto parent=fs::canonical(absolute.parent_path());
    require(fs::is_directory(parent),"Destination parent is not a directory");
    auto dest=parent/absolute.filename();
    require(!occupied(dest),"Destination already exists; no files changed");
    std::map<std::string,std::string> patch_paths;
    if(!research) {
        std::map<std::string,std::string> original_paths;
        for(const auto& f:p.x) original_paths.emplace(f.first,f.second.path);
        for(const auto& f:p.y) original_paths.emplace(f.first,f.second.path);
        for(const auto& level:wise::levels) original_paths.emplace(upper(level.path),level.path);
        for(const auto& t:patch13::targets) {
            auto key=upper(t.path);
            auto it=original_paths.find(key);
            if(t.old_size) {
                require(it!=original_paths.end(),"Missing original patch target");
                patch_paths.emplace(key,it->second);
                p.total-=t.old_size;
            } else {
                require(p.names.insert(key).second,"Unexpected preexisting new patch file");
                patch_paths.emplace(key,t.path);
            }
            p.total+=t.size;
        }
        require(p.names.size()==patch13::installed_files && p.total==patch13::installed_bytes,"Patched inventory mismatch");
        std::cout<<"patch13_sha256="<<patch13::installer_sha<<"\npatch13_targets="<<patch13::targets.size()<<"\n";
    }
    require(fs::space(parent).available>=std::max<U>(p.total,research?p.total:wise::installed_bytes)+1024*1024,
            "Insufficient free space for extraction");
    fs::path state=parent/L"state", docs=parent/L"docs", ini=parent/L"SpiderMan2k2Fix.ini";
    if(portable) {
        require(upper(dest.filename().u8string())=="GAME","Portable game directory must be game");
        require(!occupied(state) && !occupied(docs) && !occupied(ini) &&
                !occupied(parent/L"spiderman2002") && !occupied(parent/L"spiderman2k2fix"),
                "Existing or legacy portable layout; no files changed");
    }
    Stage stage(parent);
    std::unique_ptr<Stage> metadata;
    std::ofstream receipt;
    if(portable) {
        metadata=std::make_unique<Stage>(parent);
        auto support=metadata->path();
        fs::create_directories(support/L"state");
        fs::create_directories(support/L"docs");
        receipt.open(support/L"state"/L"installation.tsv",std::ios::binary);
        require(bool(receipt),"Cannot create installation receipt");
        const std::string installed_hash=research?digest:patch13::exe_sha;
        receipt<<"schema=1\nstatus=data_extracted_not_launched\nprofile="<<profile(installed_hash)
               <<"\nexecutable_sha256="<<installed_hash<<"\nfiles="<<p.names.size()
               <<"\nbytes="<<p.total<<"\npath\tbytes\tsha256\n";
        std::ofstream config(metadata->path()/L"SpiderMan2k2Fix.ini",std::ios::binary);
        config<<graphics::default_ini;
        config.close();require(bool(config),"Cannot create initial configuration");
        std::ofstream readme(support/L"docs"/L"installation.txt",std::ios::binary);
        readme<<(research?"Research data extraction only.\r\n":"Official US 1.3 update applied and verified.\r\n")
              <<"No runtime patch applied in game, launch or CDDA extraction yet.\r\n"
              <<"The installation receipt records extracted data, not a fully authenticated disc edition.\r\n";
        readme.close();require(bool(readme),"Cannot create installation notes");
    }
    U done=0;
    auto copy=[&](Disc& disc,const Entry& e,bool executable) {
        auto copied=copy_entry(disc,e,stage.path());
        if(executable) require(copied==expected,"Executable changed after source verification");
        if(portable && !patch_paths.count(upper(e.path))) {receipt<<e.path<<"\t"<<e.length<<"\t"<<copied<<"\n";require(bool(receipt),"Cannot write installation receipt");}
        ++done;
        if(done%100==0 || done==p.names.size()) {
            std::cout<<"extracted="<<done<<"/"<<p.names.size()<<"\n";
        }
    };
    for(const auto& f:p.x) copy(*p.cd1,f.second,f.first=="SPIDERMAN.EXE");
    for(const auto& f:p.y) if(!p.x.count(f.first)) copy(*p.cd2,f.second,false);
    if(!research) for(const auto& level:wise::levels) {
        require(level.start<level.end && level.end<=setup_bytes.size(),"Embedded level bounds invalid");
        auto data=wise::decode(setup_bytes.data()+level.start,level.end-level.start,level.size,level.crc);
        Sha256 hash;hash.add(data.data(),level.size);
        require(hash.finish()==level.sha,"Embedded level SHA-256 mismatch");
        auto target=stage.path()/fs::u8path(level.path);
        fs::create_directories(target.parent_path());
        require(!occupied(target),"Unexpected embedded level destination");
        std::ofstream out(target,std::ios::binary|std::ios::trunc);
        require(bool(out),"Cannot create embedded level");
        out.write(reinterpret_cast<const char*>(data.data()),level.size);
        out.close();require(bool(out),"Cannot write embedded level");
        require(fs::file_size(target)==level.size && file_sha(target)==level.sha,"Embedded level read-back failed");
        // All eleven embedded levels are patch destinations; receipt records their final bytes below.
        ++done;
        std::cout<<"wise_extracted="<<level.path<<"\n";
    }
    if(!research) {
        require(done==wise::installed_files,"Incomplete original extraction");
        setup_bytes.clear();setup_bytes.shrink_to_fit();
        unsigned patched=0;
        for(const auto& t:patch13::targets) {
            require(t.start<t.end && t.end<=patch.size(),"Patch stream bounds invalid");
            auto payload=wise::decode(patch.data()+t.start,t.end-t.start,t.payload_size,t.payload_crc);
            const auto& relative=patch_paths.at(upper(t.path));
            auto target=stage.path()/fs::u8path(relative);
            std::vector<unsigned char> data;
            if(t.old_size) {
                auto old=read_exact(target,t.old_size);
                require(crc32(0,old.data(),t.old_size)==t.old_crc,"Original patch target CRC mismatch");
                if(t.differential) data=patch13::reconstruct(payload,old,t.size,t.crc);
                else {
                    require(bytes_sha(old)==reference_sha,"Original executable SHA-256 mismatch");
                    data=std::move(payload);
                }
            } else {
                require(!occupied(target),"Unexpected new patch target");
                data=std::move(payload);++done;
            }
            require(data.size()==t.size && crc32(0,data.data(),t.size)==t.crc &&
                    bytes_sha(data)==t.sha,"Patched file differs from official output reference");
            fs::create_directories(target.parent_path());
            std::ofstream out(target,std::ios::binary|std::ios::trunc);
            require(bool(out),"Cannot create staged patched file");
            out.write(reinterpret_cast<const char*>(data.data()),t.size);
            out.close();require(bool(out),"Cannot write staged patched file");
            require(fs::file_size(target)==t.size && file_sha(target)==t.sha,"Patched file read-back failed");
            if(portable) {
                receipt<<relative<<"\t"<<t.size<<"\t"<<t.sha<<"\n";
                require(bool(receipt),"Cannot write patched receipt");
            }
            ++patched;
            std::cout<<"patch13_verified="<<relative<<"\n";
        }
        require(patched==patch13::targets.size(),"Incomplete official update");
        std::cout<<"patch13_verified_files="<<patched<<"\npatch13_result=official_output_match\n";
    }
    require(done==p.names.size(),"Incomplete extraction");
    if(portable) {
        receipt.close();require(bool(receipt),"Cannot close installation receipt");
        const std::array<std::pair<fs::path,fs::path>,3> publications{{
            {metadata->path()/L"state",state},
            {metadata->path()/L"docs",docs},
            {metadata->path()/L"SpiderMan2k2Fix.ini",ini}
        }};
        size_t published=0;
        try {
            for(const auto& item:publications) {
                require(MoveFileExW(item.first.c_str(),item.second.c_str(),MOVEFILE_WRITE_THROUGH)!=0,
                        "Cannot publish portable metadata");
                ++published;
            }
            stage.publish(dest);
        } catch(...) {
            while(published>0) {
                const auto& item=publications[--published];
                if(!MoveFileExW(item.second.c_str(),item.first.c_str(),MOVEFILE_WRITE_THROUGH))
                    std::cerr<<"Warning: metadata rollback failed; inspect destination before retrying\n";
            }
            throw;
        }
    } else stage.publish(dest);
    std::cout<<"extracted_files="<<done<<"\nextracted_bytes="<<p.total<<"\n";
    std::cout<<"result=data_extracted_not_launched\n";
}

static fs::path executable_dir() {
    std::vector<wchar_t> b(32768);
    auto n=GetModuleFileNameW(nullptr,b.data(),static_cast<DWORD>(b.size()));
    require(n>0 && n<b.size(),"Cannot locate launcher directory");
    return fs::path(std::wstring(b.data(),n)).parent_path();
}
static std::string field(std::string s) {
    for(char& c:s) if(c=='\r'||c=='\n'||c=='\t'||c=='\0') c='?';
    return s;
}
static bool is_image(const fs::path& path) {
    auto ext=upper(path.extension().u8string());
    return ext==".ISO"||ext==".CUE";
}
static void add_images(const fs::path& path,std::set<fs::path>& images) {
    if(fs::is_directory(path)) {
        for(const auto& item:fs::directory_iterator(path)) {
            if(item.is_regular_file() && is_image(item.path())) images.insert(fs::canonical(item.path()));
        }
    } else {
        require(fs::is_regular_file(path)&&is_image(path),"Expected ISO, CUE or a directory containing images");
        images.insert(fs::canonical(path));
    }
}

static std::pair<fs::path,fs::path> discover_pair(const fs::path& dir) {
    std::set<fs::path> images;
    add_images(dir,images);
    std::vector<fs::path> one,two;
    unsigned unreadable=0;
    for(const auto& image:images) {
        // Fail closed on unreadable images rather than silently choose another edition.
        int cd=0;
        try {
            Disc disc(image); Catalog catalog(disc); cd=role(setup_files(catalog));
        } catch(const std::exception& e) {
            std::cerr<<"Unreadable image: "<<field(image.filename().u8string())<<"\n"
                     <<"reason="<<(dynamic_cast<const fs::filesystem_error*>(&e)?"filesystem operation failed":field(e.what()))<<"\n";
            ++unreadable;
            continue;
        }
        if(cd==1) one.push_back(image);
        else if(cd==2) two.push_back(image);
        else std::cout<<"Ignored non-candidate image: "<<field(image.filename().u8string())<<"\n";
    }
    require(unreadable==0,"One or more disc images could not be read; check the images and their referenced files");
    require(!one.empty() || !two.empty(),"No compatible game disc images found");
    require(!one.empty(),"Could not identify the CD 1 disc image");
    require(!two.empty(),"Could not identify the CD 2 disc image");
    require(one.size()==1 && two.size()==1,
            "Multiple candidate game disc images found; keep only the matching CD 1 and CD 2 in the folder");
    std::cout<<"cd1="<<field(one.front().filename().u8string())<<"\ncd2="<<field(two.front().filename().u8string())<<"\n";
    return {one.front(),two.front()};
}
static void automatic_plan() {
    auto p=discover_pair(executable_dir());
    plan(p.first,p.second);
}
static void automatic_install() {
    auto dir=executable_dir();
    require(!occupied(dir/L"game") && !occupied(dir/L"state") && !occupied(dir/L"docs") &&
            !occupied(dir/L"spiderman2002") && !occupied(dir/L"spiderman2k2fix") &&
            !occupied(dir/L"SpiderMan2k2Fix.ini"),
            "Existing or incomplete installation; no files changed");
    std::pair<fs::path,fs::path> p;
    try {
        p=discover_pair(dir);
    } catch(const fs::filesystem_error&) {
        throw; // keep filesystem access failures distinct
    } catch(const std::runtime_error& ex) {
        throw std::runtime_error(installation_input_message(ex.what()));
    }
    extract(p.first,p.second,dir/L"game",reference_sha,false,true);
}


static bool valid_digest(const std::string& s) {
    return s.size()==64 && std::all_of(s.begin(),s.end(),[](char c){
        return (c>='0'&&c<='9')||(c>='a'&&c<='f');});
}
static U decimal(const std::string& s) {
    require(!s.empty() && s.size()<=16 && std::all_of(s.begin(),s.end(),[](char c){return c>='0'&&c<='9';}),
            "Invalid receipt number");
    return std::stoull(s);
}
static void safe_directory(const fs::path& p) {
    auto attr=GetFileAttributesW(p.c_str());
    require(attr!=INVALID_FILE_ATTRIBUTES && (attr&FILE_ATTRIBUTE_DIRECTORY) &&
        !(attr&FILE_ATTRIBUTE_REPARSE_POINT),"Missing or unsafe installation directory");
}
static bool regular_file(const fs::path& p) {
    auto attr=GetFileAttributesW(p.c_str());
    return attr!=INVALID_FILE_ATTRIBUTES && !(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DEVICE));
}
static fs::path receipt_path(const std::string& name) {
    require(!name.empty() && name.size()<=4096,"Invalid receipt path");
    fs::path result;
    size_t start=0;
    for(;;) {
        auto end=name.find('/',start);
        auto part=name.substr(start,end==std::string::npos?end:end-start);
        require(!part.empty() && part.size()<=255,"Invalid receipt path component");
        for(unsigned char c:part) require(c>=32 && c<127,"Invalid receipt path character");
        filename(reinterpret_cast<const unsigned char*>(part.data()),unsigned(part.size()),false,true);
        result/=fs::u8path(part);
        if(end==std::string::npos) break;
        start=end+1;
    }
    require(!result.has_root_path(),"Receipt path must be relative");
    return result;
}
struct ReceiptEntry {std::string name,digest;U bytes;fs::path path;};
static int verify_installation(const fs::path& dir,bool require_reference=false,bool for_runtime=false) {
    auto game=dir/L"game", state=dir/L"state";
    safe_directory(game);safe_directory(state);
    auto receipt=state/L"installation.tsv";
    require(regular_file(receipt) && fs::file_size(receipt)<=32*1024*1024,"Missing or invalid installation receipt");
    require(regular_file(dir/L"SpiderMan2k2Fix.ini"),"Missing or unsafe launcher configuration");
    std::ifstream in(receipt,std::ios::binary);
    require(bool(in),"Cannot read installation receipt");
    auto line=[&](){
        std::string s;require(bool(std::getline(in,s)),"Truncated installation receipt");
        require(s.size()<=8192,"Receipt line exceeds limit");
        if(!s.empty() && s.back()=='\r')s.pop_back();
        return s;
    };
    auto value=[&](const std::string& key){
        auto s=line();require(s.compare(0,key.size(),key)==0,"Invalid receipt header");
        return s.substr(key.size());
    };
    require(line()=="schema=1" && line()=="status=data_extracted_not_launched","Unsupported receipt schema or status");
    auto declared_profile=value("profile="), exe_hash=value("executable_sha256=");
    require(valid_digest(exe_hash) && declared_profile==profile(exe_hash),"Inconsistent executable identity in receipt");
    U count=decimal(value("files=")), total=decimal(value("bytes="));
    require(count>0 && count<=100000,"Invalid receipt file count");
    require(line()=="path\tbytes\tsha256","Invalid receipt columns");
    std::map<std::string,ReceiptEntry> entries;
    U sum=0;
    for(U i=0;i<count;++i) {
        auto row=line();auto a=row.find('\t'),b=a==std::string::npos?a:row.find('\t',a+1);
        require(a!=std::string::npos && b!=std::string::npos && row.find('\t',b+1)==std::string::npos,"Invalid receipt row");
        auto name=row.substr(0,a),hash=row.substr(b+1);auto bytes=decimal(row.substr(a+1,b-a-1));
        require(valid_digest(hash) && bytes<=0xffffffffULL,"Invalid receipt file metadata");
        auto path=receipt_path(name);
        require(entries.emplace(upper(name),ReceiptEntry{name,hash,bytes,path}).second,"Duplicate receipt path");
        sum+=bytes;
    }
    require(in.peek()==std::char_traits<char>::eof() && !in.bad() && sum==total,"Receipt counts or size mismatch");
    for(const auto& item:entries) for(auto p=item.first.find('/');p!=std::string::npos;p=item.first.find('/',p+1))
        require(!entries.count(item.first.substr(0,p)),"Receipt file/directory conflict");
    auto exe=entries.find("SPIDERMAN.EXE");
    require(exe!=entries.end() && exe->second.digest==exe_hash,"Executable missing or inconsistent in receipt");
    bool supported=exe_hash==patch13::exe_sha && count==patch13::installed_files && total==patch13::installed_bytes &&
        exe->second.bytes==5652480 && entries.count("GAME.INI") && entries.count("BINKW32.DLL") &&
        entries.count("TEXTURE.DAT") && entries.count("DATA/COMMON.PKG");
    for(const auto& target:patch13::targets) {
        auto it=entries.find(upper(target.path));
        if(it==entries.end() || it->second.bytes!=target.size || it->second.digest!=target.sha) supported=false;
    }
    if(require_reference) require(supported,"Unsupported or incomplete installation reference; fresh extraction required for native launch");
    if(for_runtime) require(!entries.count("FIX.DLL"),"Original file conflicts with managed runtime DLL");
    std::cout<<"executable_profile="<<declared_profile<<"\nreference_inventory_match="<<(supported?1:0)<<"\n";
    U verified=0,mutable_count=0,errors=0;
    for(const auto& item:entries) {
        const auto& e=item.second;
        try {
            auto current=game;
            for(const auto& component:e.path.parent_path()) {current/=component;safe_directory(current);}
            auto target=game/e.path;
            require(regular_file(target),"Missing or unsafe file");
            if(item.first=="GAME.INI") {
                // The original game can rewrite its settings. Keep it; report presence only.
                ++mutable_count;
                continue;
            }
            require(fs::file_size(target)==e.bytes,"File size mismatch");
            require(file_sha(target)==e.digest,"SHA-256 mismatch");
            ++verified;
        } catch(const std::exception& ex) {
            ++errors;
            std::cerr<<"verify_error="<<field(e.name)<<"\t"
                     <<(dynamic_cast<const fs::filesystem_error*>(&ex)?"filesystem operation failed":field(ex.what()))<<"\n";
        }
    }
    std::cout<<"verified_files="<<verified<<"\nmutable_presence_only="<<mutable_count<<"\nverification_errors="<<errors
             <<"\nresult="<<(errors?"verification_failed":(supported?"receipt_integrity_ok":"receipt_integrity_ok_reference_not_confirmed"))<<"\n";
    return errors?1:0;
}
class TeeBuffer:public std::streambuf {
    std::streambuf *a,*b;
protected:
    int_type overflow(int_type c) override {
        if(traits_type::eq_int_type(c,traits_type::eof())) return traits_type::not_eof(c);
        auto y=b->sputc(traits_type::to_char_type(c));
        a->sputc(traits_type::to_char_type(c)); // console mirror is best effort
        return traits_type::eq_int_type(y,traits_type::eof())?traits_type::eof():c;
    }
    std::streamsize xsputn(const char* s,std::streamsize n) override {
        auto y=b->sputn(s,n);a->sputn(s,n);return y;
    }
    int sync() override {a->pubsync();return b->pubsync();}
public:
    TeeBuffer(std::streambuf* x,std::streambuf* y):a(x),b(y){}
};
class RedirectLog {
    // Capture the original console once; nested maintenance logs must not
    // write their contents into the surrounding runtime journal.
    static std::streambuf* console_out(){static auto* p=std::cout.rdbuf();return p;}
    static std::streambuf* console_err(){static auto* p=std::cerr.rdbuf();return p;}
    std::streambuf *oldout,*olderr;
    TeeBuffer out,err;
public:
    explicit RedirectLog(std::ostream& log):oldout(std::cout.rdbuf()),olderr(std::cerr.rdbuf()),
        out(console_out(),log.rdbuf()),err(console_err(),log.rdbuf()) {
        std::cout.rdbuf(&out);std::cerr.rdbuf(&err);
    }
    ~RedirectLog() {
        std::cout.flush();std::cerr.flush();
        std::cout.rdbuf(oldout);std::cerr.rdbuf(olderr);
    }
};
static bool running_under_wine();
// Keep real terminals, redirected shell invocations and CI noninteractive.
// Desktop launchers under Wine can inherit pipes even without a terminal.
static bool interactive_install_dialog() {
    wchar_t disabled[2]{};
    installer_dialog::Context c{};
    c.disabled=GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_NO_ERROR_DIALOG",disabled,2)==1 &&
        disabled[0]==L'1';
    c.wine=running_under_wine();
    DWORD mode=0;
    c.input_console=GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE),&mode)!=0;
    c.output_console=GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE),&mode)!=0;
    c.error_console=GetConsoleMode(GetStdHandle(STD_ERROR_HANDLE),&mode)!=0;
    DWORD pid=0;
    const auto count=GetConsoleProcessList(&pid,1);
    c.has_console=count!=0;
    c.own_console=count==1 && pid==GetCurrentProcessId();
    if(c.wine) {
        const auto present=[](const wchar_t* name) {
            return GetEnvironmentVariableW(name,nullptr,0)>1;
        };
        c.graphical_session=present(L"DISPLAY")||present(L"WAYLAND_DISPLAY");
        c.terminal_hint=present(L"TERM");
        c.automation=present(L"CI");
    }
    return installer_dialog::should_show(c);
}
static constexpr wchar_t project_url[]=L"https://github.com/legluondunet/SpiderMan2k2Fix";
static constexpr wchar_t install_error_title[]=L"SpiderMan2k2Fix - Installation error";
static constexpr wchar_t support_message[]=
    L"If you encounter a problem with SpiderMan2k2Fix, please report it on the project's GitHub page:";
static void open_project_page(HWND parent) {
    // Open only the fixed project URL, never a URL supplied by an error message.
    const auto result=ShellExecuteW(parent,L"open",project_url,nullptr,nullptr,SW_SHOWNORMAL);
    if(reinterpret_cast<INT_PTR>(result)<=32) {
        const auto text=std::wstring(L"Could not open the default browser.\n\n")+project_url;
        MessageBoxW(parent,text.c_str(),L"SpiderMan2k2Fix",MB_OK|MB_ICONWARNING);
    }
}
static HRESULT CALLBACK install_failure_callback(HWND hwnd,UINT notification,WPARAM,LPARAM data,LONG_PTR) {
    if(notification==TDN_CREATED)SetForegroundWindow(hwnd);
    if(notification==TDN_HYPERLINK_CLICKED && data &&
       std::wcscmp(reinterpret_cast<const wchar_t*>(data),project_url)==0) {
        open_project_page(hwnd);
    }
    return S_OK;
}
static void show_install_failure(const std::string& reason) {
    const int size=MultiByteToWideChar(CP_UTF8,0,reason.c_str(),-1,nullptr,0);
    std::wstring wide=L"Installation could not be completed.";
    if(size>0) {
        std::wstring converted(static_cast<size_t>(size),L'\0');
        if(MultiByteToWideChar(CP_UTF8,0,reason.c_str(),-1,converted.data(),size)==size) {
            converted.resize(static_cast<size_t>(size-1));
            wide=std::move(converted);
        }
    }
    const auto footer=std::wstring(support_message)+L"\n<A HREF=\""+project_url+L"\">"+project_url+L"</A>";
    // Task dialogs provide a real, keyboard-accessible hyperlink. Resolve the
    // API dynamically so older common controls or Wine can still show errors.
    HMODULE controls=LoadLibraryW(L"comctl32.dll");
    if(controls) {
        const auto task_dialog=reinterpret_cast<decltype(&TaskDialogIndirect)>(
            GetProcAddress(controls,"TaskDialogIndirect"));
        if(task_dialog) {
            TASKDIALOGCONFIG dialog{};
            dialog.cbSize=sizeof(dialog);
            dialog.dwFlags=TDF_ENABLE_HYPERLINKS|TDF_ALLOW_DIALOG_CANCELLATION;
            dialog.dwCommonButtons=TDCBF_OK_BUTTON;
            dialog.pszWindowTitle=install_error_title;
            dialog.pszMainIcon=TD_ERROR_ICON;
            dialog.pszMainInstruction=L"Installation failed.";
            dialog.pszContent=wide.c_str();
            dialog.pszFooter=footer.c_str();
            dialog.pfCallback=install_failure_callback;
            const auto result=task_dialog(&dialog,nullptr,nullptr,nullptr);
            FreeLibrary(controls);
            if(SUCCEEDED(result))return;
        }else FreeLibrary(controls);
    }
    // Preserve the installation error and a browser-opening action even if
    // the host cannot display a task dialog. Never open it automatically.
    const auto fallback=std::wstring(L"Installation failed.\n\n")+wide+L"\n\n"+
        support_message+L"\n"+project_url+L"\n\nOpen the project's GitHub page now?";
    if(MessageBoxW(nullptr,fallback.c_str(),install_error_title,
                   MB_YESNO|MB_DEFBUTTON2|MB_ICONERROR|MB_SETFOREGROUND)==IDYES)
        open_project_page(nullptr);
}
static int logged_action(const char* action,const std::function<int()>& fn,bool installer=false,
                         bool enabled=true,std::string* failure=nullptr) {
    if(!enabled)return fn();
    auto dir=executable_dir(), final=dir/(installer?L"SpiderMan2k2Fix_installer.log":L"SpiderMan2k2Fix.log");
    auto attrs=GetFileAttributesW(final.c_str());
    require(attrs==INVALID_FILE_ATTRIBUTES || !(attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)),
        "Unsafe log path");
    Stage stage(dir);
    auto temporary=stage.path()/L"action.log";
    std::ofstream log(temporary,std::ios::binary);
    require(bool(log),"Cannot create action log");
    int status=1;
    {
        RedirectLog redirect(log);
        SYSTEMTIME now{};GetSystemTime(&now);
        std::cout<<"SpiderMan2k2Fix "<<(installer?"installer":"runtime")<<" log schema=1\nutc="<<now.wYear<<"-"<<now.wMonth<<"-"<<now.wDay
                 <<"T"<<now.wHour<<":"<<now.wMinute<<":"<<now.wSecond<<"Z\naction="<<action<<"\n"
                 <<"launcher_version="<<SPIDERMAN2K2FIX_VERSION<<"\n";
        try {status=fn();}
        catch(const std::exception& ex) {
            const auto* reason=dynamic_cast<const fs::filesystem_error*>(&ex)?"filesystem operation failed":ex.what();
            std::cerr<<"SpiderMan2k2Fix: "<<reason<<"\n";
            if(failure)*failure=reason;
        }
        std::cout<<"exit_code="<<status<<"\n";
    }
    log.close();
    const bool published=bool(log) && MoveFileExW(temporary.c_str(),final.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
    if(!published)
        std::cerr<<"Warning: could not publish action log; action exit code remains "<<status<<"\n";
    return status;
}


static unsigned number16le(const unsigned char* p) {return unsigned(p[0])|(unsigned(p[1])<<8);}
static unsigned number16be(const unsigned char* p) {return (unsigned(p[0])<<8)|unsigned(p[1]);}
static U number32le(const unsigned char* p) {
    U n=0;for(unsigned i=0;i<4;++i)n|=U(p[i])<<(8*i);return n;
}
static U number32be(const unsigned char* p) {
    U n=0;for(unsigned i=0;i<4;++i)n=(n<<8)|p[i];return n;
}
static void descriptor_report(Disc& disc,std::ostream& out) {
    out<<"[VOLUME_DESCRIPTORS]\n";
    for(U i=16;i<disc.l.count && i<256;++i) {
        auto b=disc.read(i);
        require(std::string(reinterpret_cast<const char*>(b.data()+1),5)=="CD001" && b[6]==1,
                "Invalid volume descriptor during diagnostic");
        if(b[0]==255) {out<<"descriptor_end_lba="<<i<<"\n";return;}
        if(b[0]!=1 && b[0]!=2) continue;
        const bool joliet=b[0]==2 && b[88]=='%' && b[89]=='/' && (b[90]=='@'||b[90]=='C'||b[90]=='E');
        const auto* r=b.data()+156;
        out<<"descriptor_lba="<<i<<"\ttype="<<(b[0]==1?"primary":(joliet?"joliet":"supplementary"))
           <<"\tblocks_le="<<number32le(b.data()+80)<<"\tblocks_be="<<number32be(b.data()+84)
           <<"\tset_le="<<number16le(b.data()+120)<<"\tset_be="<<number16be(b.data()+122)
           <<"\tsequence_le="<<number16le(b.data()+124)<<"\tsequence_be="<<number16be(b.data()+126)
           <<"\tblock_size_le="<<number16le(b.data()+128)<<"\tblock_size_be="<<number16be(b.data()+130)
           <<"\troot_extent_le="<<number32le(r+2)<<"\troot_extent_be="<<number32be(r+6)
           <<"\troot_bytes_le="<<number32le(r+10)<<"\troot_bytes_be="<<number32be(r+14)
           <<"\troot_sequence_le="<<number16le(r+28)<<"\troot_sequence_be="<<number16be(r+30)<<"\n";
    }
    out<<"descriptor_end=missing\n";
}
static void primary_catalog_report(Disc& disc,std::ostream& out) {
    out<<"[PRIMARY_CATALOG]\n";
    try {
        Catalog c(disc,false);
        U files=0,bytes=0;
        for(const auto& e:c.entries) if(!e.directory){++files;bytes+=e.length;}
        out<<"primary_catalog_status=ok\nprimary_catalog_files="<<files<<"\nprimary_catalog_bytes="<<bytes<<"\n";
    } catch(const std::exception& e) {
        out<<"primary_catalog_status=unsupported\nprimary_catalog_error="<<field(e.what())<<"\n";
    }
}
static const std::array<std::uint32_t,256>& edc_table() {
    static const auto table=[](){
        std::array<std::uint32_t,256> t{};
        for(unsigned i=0;i<256;++i) {
            std::uint32_t v=i;
            for(unsigned bit=0;bit<8;++bit) v=(v>>1)^((v&1)?0xd8018001u:0u);
            t[i]=v;
        }
        return t;
    }();
    return table;
}
static std::uint32_t mode1_edc(const unsigned char* p) {
    const auto& t=edc_table();
    std::uint32_t crc=0;
    for(unsigned i=0;i<2064;++i) crc=(crc>>8)^t[(crc^p[i])&255];
    return crc;
}

// CD-ROM Mode 1 product-code parity over GF(256), polynomial 0x11d.
// Recompute the canonical P and Q bytes in memory; never repair the image.
struct GfTables {
    std::array<unsigned char,256> twice{},divide_by_three{};
    GfTables() {
        for(unsigned i=0;i<256;++i) {
            unsigned v=i<<1;
            if(v&256)v^=0x11d;
            twice[i]=static_cast<unsigned char>(v);
            divide_by_three[i^v]=static_cast<unsigned char>(i);
        }
    }
};
static void parity_rows(const unsigned char* source,unsigned major,unsigned minor,
                        unsigned major_step,unsigned minor_step,unsigned char* dest) {
    static const GfTables gf;
    const unsigned size=major*minor;
    for(unsigned m=0;m<major;++m) {
        unsigned index=(m/2)*major_step+(m%2);
        unsigned char a=0,b=0;
        for(unsigned j=0;j<minor;++j) {
            const auto v=source[index];
            index+=minor_step;
            if(index>=size)index-=size;
            a=gf.twice[a^v];b^=v;
        }
        a=gf.divide_by_three[gf.twice[a]^b];
        dest[m]=a;dest[m+major]=a^b;
    }
}
static std::pair<bool,bool> mode1_ecc(const std::array<unsigned char,2352>& sector) {
    auto computed=sector;
    parity_rows(computed.data()+12,86,24,2,86,computed.data()+2076);
    parity_rows(computed.data()+12,52,43,86,88,computed.data()+2248);
    return {std::equal(computed.begin()+2076,computed.begin()+2248,sector.begin()+2076),
            std::equal(computed.begin()+2248,computed.end(),sector.begin()+2248)};
}

static void raw_sector_report(const Layout& l,std::ostream& out) {
    out<<"[RAW_DATA_TRACK]\n";
    if(l.stride!=2352) {out<<"raw_scan_status=not_applicable_cooked_data\n";return;}
    std::ifstream in(l.file,std::ios::binary);
    require(bool(in),"Cannot open raw track for diagnostic");
    in.seekg(static_cast<std::streamoff>(l.start*2352));
    require(bool(in),"Cannot seek to raw track start");
    std::array<unsigned char,2352> b{};
    U checked=0,bad_header=0,bad_edc=0,read_errors=0,ecc_checked=0,bad_p=0,bad_q=0,edc_ok_ecc_bad=0;
    // Examples are capped to keep logs small. No changes to the source image.
    std::vector<U> header_examples,edc_examples,ecc_examples;
    for(U sector=0;sector<l.count;++sector) {
        in.read(reinterpret_cast<char*>(b.data()),b.size());
        if(!in) {++read_errors;break;}
        ++checked;
        bool header=b[0]==0 && b[11]==0 && b[15]==1 &&
            std::all_of(b.begin()+1,b.begin()+11,[](auto x){return x==255;});
        if(!header) {
            ++bad_header;
            if(header_examples.size()<16)header_examples.push_back(sector);
            continue;
        }
        const bool edc_ok=mode1_edc(b.data())==number32le(b.data()+2064);
        if(!edc_ok) {
            ++bad_edc;
            if(edc_examples.size()<16)edc_examples.push_back(sector);
        }
        const auto parity=mode1_ecc(b);
        ++ecc_checked;
        if(!parity.first)++bad_p;
        if(!parity.second)++bad_q;
        if(!parity.first || !parity.second) {
            if(edc_ok)++edc_ok_ecc_bad;
            if(ecc_examples.size()<16)ecc_examples.push_back(sector);
        }
    }
    out<<"raw_scan_status="<<(checked==l.count?"complete":"partial")
       <<"\nraw_sectors_checked="<<checked<<"\nraw_invalid_mode1_headers="<<bad_header
       <<"\nraw_edc_mismatches="<<bad_edc<<"\nraw_read_errors="<<read_errors<<"\n";
    for(auto s:header_examples)out<<"raw_invalid_header_example_lba="<<s<<"\n";
    for(auto s:edc_examples)out<<"raw_edc_mismatch_example_lba="<<s<<"\n";
    out<<"raw_ecc_checked="<<ecc_checked<<"\nraw_ecc_p_mismatches="<<bad_p
       <<"\nraw_ecc_q_mismatches="<<bad_q<<"\nraw_edc_ok_ecc_mismatch="<<edc_ok_ecc_bad<<"\n";
    for(auto s:ecc_examples)out<<"raw_ecc_mismatch_example_lba="<<s<<"\n";
    // EDC anomalies are reported separately from extracted-file readability:
    // they are not proof of damage or a specific copy protection.
}

static bool report_image(const fs::path& path,std::ostream& out) {
    out<<"\n[CD]\nimage="<<field(path.filename().u8string())<<"\n";
    try {
        out<<"image_bytes="<<fs::file_size(path)<<"\nimage_sha256="<<file_sha(path)<<"\n";
        Disc disc(path);
        out<<"sector_size="<<disc.l.stride<<"\ndata_start="<<disc.l.start
           <<"\ndata_sectors="<<disc.l.count<<"\naudio_tracks="<<disc.l.audio<<"\n";
        std::set<fs::path> bins;
        for(const auto& t:disc.l.tracks) {
            out<<"track="<<t.number<<"\t"<<t.mode<<"\t"<<field(t.file.filename().u8string())
               <<"\tindex00="<<(t.index0?std::to_string(*t.index0):"none")
               <<"\tindex01="<<*t.index1<<"\n";
            if(bins.insert(t.file).second) {
                out<<"bin="<<field(t.file.filename().u8string())<<"\t"<<fs::file_size(t.file)
                   <<"\t"<<file_sha(t.file)<<"\n";
            }
        }
        raw_sector_report(disc.l,out);
        descriptor_report(disc,out);
        primary_catalog_report(disc,out);
        out<<"[SELECTED_CATALOG]\n";
        auto v=volume(disc);
        out<<"volume_label="<<field(v.label)<<"\nfilesystem="<<(v.joliet?"Joliet":"ISO9660")
           <<"\nvolume_blocks="<<v.blocks<<"\nprimary_volume_set_size="<<v.primary_set
           <<"\nprimary_volume_sequence="<<v.primary_seq<<"\nselected_volume_set_size="<<v.joliet_set
           <<"\nselected_volume_sequence="<<v.joliet_seq<<"\nlocal_volume_metadata_compatible="<<v.single_volume<<"\n";
        Catalog catalog(disc);
        out<<"zero_volume_sequence_records="<<catalog.zero_sequence_records<<"\n"
           <<"extended_file_extents="<<catalog.extended_file_extents<<"\nextended_end="<<catalog.extended_end<<"\n";
        auto setup=setup_files(catalog);
        int cd=role(setup);
        out<<"candidate_cd="<<(cd?std::to_string(cd):"unknown")<<"\n";
        auto executable=setup.find("SPIDERMAN.EXE");
        if(executable!=setup.end()) {
            auto h=disc_sha(disc,executable->second);
            out<<"executable_bytes="<<executable->second.length<<"\nexecutable_sha256="<<h
               <<"\nexecutable_profile="<<profile(h)<<"\n";
        }
        U bytes=0,count=0,setup_bytes=0,errors=0;
        for(const auto& f:setup) setup_bytes+=f.second.length;
        out<<"setup_files="<<setup.size()<<"\nsetup_bytes="<<setup_bytes
           <<"\n[FILES]\npath\tbytes\tsha256\n";
        for(const auto& e:catalog.entries) if(!e.directory) {
            ++count;bytes+=e.length;
            std::string h;
            try {h=disc_sha(disc,e);}
            catch(const std::exception&) {h="READ_ERROR";++errors;}
            out<<field(e.path)<<"\t"<<e.length<<"\t"<<h<<"\n";
        }
        out<<"[SUMMARY]\nfiles="<<count<<"\nbytes="<<bytes<<"\nfile_read_errors="<<errors
           <<"\nstatus="<<(errors?"partial":"ok")<<"\n";
        return errors==0;
    } catch(const std::exception& e) {
        // Do not put absolute paths from filesystem exceptions in a shareable log.
        out<<"error="<<(dynamic_cast<const fs::filesystem_error*>(&e)?"filesystem operation failed":field(e.what()))
           <<"\nstatus=error\n";
        return false;
    }
}
static int inspect_cd(const std::vector<fs::path>& args) {
    auto dir=executable_dir();
    std::set<fs::path> images;
    if(args.size()==2) add_images(dir,images);
    else for(size_t i=2;i<args.size();++i) add_images(args[i],images);
    require(!images.empty(),"No ISO or CUE images found");
    auto log=dir/L"SpiderMan2k2Fix_inspect-cd.log";
    // Create a fresh report; existing regular logs may be replaced, not reparse points.
    auto attrs=GetFileAttributesW(log.c_str());
    require(attrs==INVALID_FILE_ATTRIBUTES || !(attrs&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY)),
            "Inspection log path is not a regular file");
    std::ofstream out(log,std::ios::binary|std::ios::trunc);
    require(bool(out),"Cannot create inspection log beside executable");
    out<<"SpiderMan2k2Fix CD inspection schema=1\nimages="<<images.size()<<"\n"
       <<"Hashes identify files, not authenticated regional editions.\n";
    unsigned failures=0,number=0;
    for(const auto& image:images) {
        std::cout<<"Inspecting CD "<<++number<<"/"<<images.size()<<": "<<field(image.filename().u8string())<<std::endl;
        if(!report_image(image,out)) ++failures;
        out.flush();require(bool(out),"Cannot write inspection log");
    }
    out<<"\n[RUN]\nfailed_or_partial_images="<<failures<<"\n";
    out.close();require(bool(out),"Cannot close inspection log");
    std::cout<<"Report: SpiderMan2k2Fix_inspect-cd.log (beside executable)\n";
    return failures?1:0;
}


static void runtime_abi_check(const fs::path& dll) {
    // Only the bundled, hash-validated DLL is loaded into the launcher.
    HMODULE module=LoadLibraryExW(dll.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
    require_detail(module!=nullptr,"Cannot load bundled fix.dll; win32_error="+std::to_string(GetLastError()));
    using Abi=unsigned (__cdecl*)();
    auto abi=reinterpret_cast<Abi>(GetProcAddress(module,"SpiderMan2k2FixRuntimeAbi"));
    const bool valid=abi && abi()==1 && GetProcAddress(module,"SpiderMan2k2FixDrawMovie") &&
        GetProcAddress(module,"SpiderMan2k2FixFramePace");
    auto plan_fn=reinterpret_cast<graphics::PlanFn>(GetProcAddress(module,"SpiderMan2k2FixPlanPresentation"));
    graphics::PlanV1 actual{};
    bool graphics_ok=false;
    if(valid && plan_fn) {
        const auto expected=graphics::make_plan(1920,1080,{graphics::Aspect::classic,60});
        graphics_ok=plan_fn(1920,1080,1,60,&actual,sizeof(actual))==1 &&
            actual.size==expected.size && actual.scene_x==expected.scene_x && actual.scene_y==expected.scene_y &&
            actual.scene_w==expected.scene_w && actual.scene_h==expected.scene_h &&
            actual.hud_x==expected.hud_x && actual.hud_y==expected.hud_y &&
            actual.hud_w==expected.hud_w && actual.hud_h==expected.hud_h &&
            actual.fps==60 && actual.interval_ns==16666667 && actual.projection_x_multiplier==1.0;
        graphics_ok=graphics_ok && plan_fn(1920,1080,0,60,&actual,sizeof(actual))==1 &&
            actual.scene_w==1920 && actual.hud_w==1440 && actual.projection_x_multiplier==0.75;
        graphics_ok=graphics_ok && plan_fn(1920,1080,0,0,&actual,sizeof(actual))==1 &&
            actual.fps==0 && actual.interval_ns==0 && actual.scene_w==1920 &&
            plan_fn(1920,1080,0,120,&actual,sizeof(actual))==0 &&
            plan_fn(1920,1080,2,60,&actual,sizeof(actual))==0 &&
            plan_fn(1920,1080,0,60,&actual,0)==0;
    }
    FreeLibrary(module);
    require(valid,"Unexpected bundled runtime ABI");
    require(graphics_ok,"Bundled runtime graphics plan ABI self-test failed");
    std::cout<<"runtime_graphics_plan_abi=ok\n";
}
static void deploy_runtime(const fs::path& game,bool separate_update_log=true) {
    safe_directory(game);
    require(runtime_payload_size>0 && runtime_payload_size<16*1024*1024,"Invalid bundled runtime size");
    Sha256 sha;
    // BCrypt accepts a non-const pointer but does not mutate hash input.
    sha.add(const_cast<unsigned char*>(runtime_payload),static_cast<unsigned>(runtime_payload_size));
    auto expected=sha.finish();
    auto target=game/L"fix.dll";
    if(occupied(target)) {
        require(regular_file(target),"Unsafe managed DLL path");
        if(fs::file_size(target)==runtime_payload_size && file_sha(target)==expected) {
            runtime_abi_check(target);
            std::cout<<"runtime_dll=unchanged\nruntime_abi=1\nruntime_sha256="<<expected<<"\n";
            return;
        }
    }
    auto update=[&](){
    Stage stage(game);
    auto staged=stage.path()/L"fix.dll";
    std::ofstream out(staged,std::ios::binary|std::ios::trunc);
    require(bool(out),"Cannot stage bundled fix.dll");
    out.write(reinterpret_cast<const char*>(runtime_payload),static_cast<std::streamsize>(runtime_payload_size));
    out.close();
    require(bool(out)&&fs::file_size(staged)==runtime_payload_size && file_sha(staged)==expected,"Bundled fix.dll failed read-back");
    runtime_abi_check(staged);
    // Replace only this managed file. No .bak, .old or persistent backup.
    require(MoveFileExW(staged.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0,
            "Cannot publish bundled fix.dll; launch refused");
    require(regular_file(target) && file_sha(target)==expected,"Published fix.dll failed verification");
    std::cout<<"runtime_dll=installed_or_updated\nruntime_abi=1\nruntime_sha256="<<expected<<"\n";
    return 0;
    };
    if(separate_update_log) {
        require(logged_action("update-runtime",update,true)==0,"Runtime installation or update failed; see installer log");
        std::cout<<"runtime_dll=installed_or_updated\nruntime_abi=1\nruntime_sha256="<<expected<<"\n";
    }else update();
}
// Publish only managed SDL3 files, with exact embedded bytes and
// read-back verification. No system DLL lookup or user downloads.
static void deploy_sdl3(const fs::path& game) {
    safe_directory(game);
    auto publish=[&](const wchar_t* name,const unsigned char* data,std::size_t size) {
        require(size>0&&size<16*1024*1024,"Invalid bundled SDL3 payload");
        Sha256 sha;sha.add(const_cast<unsigned char*>(data),static_cast<unsigned>(size));
        const auto digest=sha.finish();
        const auto target=game/name;
        if(occupied(target)) {
            require(regular_file(target),"Unsafe managed SDL3 path");
            if(fs::file_size(target)==size&&file_sha(target)==digest)return;
        }
        Stage stage(game);
        const auto staged=stage.path()/name;
        std::ofstream out(staged,std::ios::binary|std::ios::trunc);
        require(bool(out),"Cannot stage bundled SDL3");
        out.write(reinterpret_cast<const char*>(data),static_cast<std::streamsize>(size));
        out.close();
        require(bool(out)&&regular_file(staged)&&fs::file_size(staged)==size&&file_sha(staged)==digest,
                "SDL3 staged payload verification failed");
        require(MoveFileExW(staged.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0,
                "Cannot publish bundled SDL3");
        require(regular_file(target)&&file_sha(target)==digest,"Published SDL3 failed verification");
    };
    publish(L"SDL3-LICENSE.txt",sdl3_license_payload,sdl3_license_payload_size);
    publish(L"SDL3.dll",sdl3_payload,sdl3_payload_size);
    std::cout<<"sdl3_runtime_payload=verified version=3.4.18 architecture=x86\n";
}
static int probe_sdl3(bool smoke) {
    const auto root=executable_dir();
    safe_directory(root);
    Stage stage(root);
    auto write_payload=[&](const wchar_t* name,const unsigned char* data,std::size_t size) {
        require(size>0&&size<16*1024*1024,"Invalid bundled SDL3 payload");
        const auto target=stage.path()/name;
        std::ofstream out(target,std::ios::binary|std::ios::trunc);
        require(bool(out),"Cannot stage SDL3 payload");
        out.write(reinterpret_cast<const char*>(data),static_cast<std::streamsize>(size));
        out.close();
        Sha256 sha;sha.add(const_cast<unsigned char*>(data),static_cast<unsigned>(size));
        require(bool(out)&&regular_file(target)&&fs::file_size(target)==size&&file_sha(target)==sha.finish(),
                "SDL3 payload read-back failed");
    };
    write_payload(L"SDL3.dll",sdl3_payload,sdl3_payload_size);
    write_payload(L"SDL3-LICENSE.txt",sdl3_license_payload,sdl3_license_payload_size);
    return run_sdl3_probe(stage.path()/L"SDL3.dll",smoke);
}
static int runtime_check() {
    auto root=executable_dir();
    if(verify_installation(root,false,true)!=0)return 1;
    deploy_runtime(root/L"game");
    std::cout<<"runtime_check=launcher_abi_ok\nruntime_loaded_in_game=0\n";
    return 0;
}
// Read-only launch environment report. Never changes media checks or mounts discs.
static bool running_under_wine() {
    const auto ntdll=GetModuleHandleW(L"ntdll.dll");
    return ntdll && GetProcAddress(ntdll,"wine_get_version");
}
static void report_launch_environment() {
    const bool wine=running_under_wine();
    std::cout<<"runtime_environment="<<(wine?"Wine":"Windows native")<<"\n"
             <<"proton_environment_hint="<<(GetEnvironmentVariableW(L"STEAM_COMPAT_DATA_PATH",nullptr,0)>0?1:0)<<"\n";
    // Avoid system error dialogs for empty optical drives. Do not query
    // unrelated disks, serial numbers, or disclose volume labels.
    DWORD previous=0;
    if(!SetThreadErrorMode(SEM_FAILCRITICALERRORS,&previous)) {
        std::cout<<"optical_scan_status=unavailable\n";
        return;
    }
    struct RestoreMode {DWORD mode;~RestoreMode(){SetThreadErrorMode(mode,nullptr);}} restore{previous};
    const DWORD drives=GetLogicalDrives();
    if(!drives) {
        std::cout<<"optical_scan_status=unavailable\n";
        return;
    }
    unsigned optical=0,readable=0,disc2=0,unreadable=0;
    for(unsigned i=0;i<26;++i) {
        if(!(drives&(1u<<i)))continue;
        wchar_t root[]={static_cast<wchar_t>(L'A'+i),L':',L'\\',0};
        if(GetDriveTypeW(root)!=DRIVE_CDROM)continue;
        ++optical;
        wchar_t volume[MAX_PATH+1]{};
        if(!GetVolumeInformationW(root,volume,MAX_PATH+1,nullptr,nullptr,nullptr,nullptr,0)) {
            ++unreadable;continue;
        }
        ++readable;
        if(CompareStringOrdinal(volume,-1,L"STM_DISK2",-1,TRUE)==CSTR_EQUAL)++disc2;
    }
    std::cout<<"optical_scan_status=ok\noptical_drives="<<optical
             <<"\noptical_readable_volumes="<<readable
             <<"\noptical_unreadable_volumes="<<unreadable
             <<"\noptical_cd2_label_matches="<<disc2<<"\n"
             <<"optical_label_authentication=not_performed\n";
}
static graphics::Settings read_graphics_settings(const fs::path& root) {
    const auto ini=root/L"SpiderMan2k2Fix.ini";
    require(regular_file(ini),"Missing or unsafe launcher configuration");
    auto read=[&](const wchar_t* key,const wchar_t* fallback) {
        wchar_t value[64]{};
        auto n=GetPrivateProfileStringW(L"Graphics",key,fallback,value,64,ini.c_str());
        require(n<63,"Graphics setting too long");
        std::string result;
        for(DWORD i=0;i<n;++i) {
            require(value[i]<128,"Invalid graphics setting characters");
            result+=static_cast<char>(value[i]);
        }
        return result;
    };
    return graphics::parse(read(L"AspectRatio",L"auto"),read(L"FPSLimit",L"0"));
}
// Add the two missing keys to existing launcher INIs only in the explicit
// loading trial. Read and validate both values first; never replace an
// existing value, section, or other setting.
static loading_settings::Settings read_loading_settings(const fs::path& root) {
    const auto ini=root/L"SpiderMan2k2Fix.ini";
    require(regular_file(ini),"Missing or unsafe launcher configuration");
    loading_settings::Settings result;
    struct Entry {const wchar_t* key;unsigned* value;bool missing=false;};
    Entry entries[]={{L"LoadingTipsDuration",&result.tips_ms},{L"LoadingWaitDuration",&result.wait_ms}};
    for(auto& entry:entries) {
        wchar_t value[64]{};
        auto n=GetPrivateProfileStringW(L"Features",entry.key,L"__missing__",value,64,ini.c_str());
        // Distinguish an absent key from a user-entered invalid sentinel.
        if(std::wcscmp(value,L"__missing__")==0) {
            n=GetPrivateProfileStringW(L"Features",entry.key,L"__absent__",value,64,ini.c_str());
            if(std::wcscmp(value,L"__absent__")==0){entry.missing=true;continue;}
        }
        require_detail(n<63&&loading_settings::parse(std::wstring_view(value,n),*entry.value),
            std::string("Features.")+(entry.value==&result.tips_ms?"LoadingTipsDuration":"LoadingWaitDuration")+
            " must be an integer from 0 to 30000 milliseconds");
    }
    for(const auto& entry:entries)if(entry.missing) {
        const auto value=std::to_wstring(*entry.value);
        require(WritePrivateProfileStringW(L"Features",entry.key,value.c_str(),ini.c_str())!=0,
                "Cannot add missing loading duration to launcher INI");
        wchar_t check[64]{};
        GetPrivateProfileStringW(L"Features",entry.key,L"",check,64,ini.c_str());
        require(value==check,"Loading duration INI read-back mismatch");
    }
    return result;
}
// The launcher INI is authoritative. Migrate only the missing key and
// reject invalid values without changing other user preferences.
static unsigned read_vibration_setting(const fs::path& root) {
    const auto ini=root/L"SpiderMan2k2Fix.ini";
    require(regular_file(ini),"Missing or unsafe launcher configuration");
    wchar_t value[32]{};
    auto n=GetPrivateProfileStringW(vibration_settings::section,vibration_settings::key,L"__missing__",value,32,ini.c_str());
    if(std::wcscmp(value,L"__missing__")==0) {
        n=GetPrivateProfileStringW(vibration_settings::section,vibration_settings::key,L"__absent__",value,32,ini.c_str());
        if(std::wcscmp(value,L"__absent__")==0) {
            require(WritePrivateProfileStringW(vibration_settings::section,vibration_settings::key,L"1",ini.c_str())!=0,
                    "Cannot add Features.Vibration to launcher INI");
            n=GetPrivateProfileStringW(vibration_settings::section,vibration_settings::key,L"",value,32,ini.c_str());
        }
    }
    unsigned enabled=1;
    require(n<31&&vibration_settings::parse(std::wstring_view(value,n),enabled),
            "Features.Vibration must be 0 or 1");
    return enabled;
}
static void report_graphics_plan(const graphics::Settings& settings) {
    std::cout<<"graphics_fullscreen_borderless_requested=1\n"
             <<"graphics_aspect_ratio="<<(settings.aspect==graphics::Aspect::automatic?"auto":"4:3")<<"\n"
             <<"graphics_fps_limit_requested="<<settings.fps<<"\n"
             <<"graphics_frame_budget_ns="<<graphics::frame_budget_ns(settings.fps)<<"\n"
             <<"graphics_applied_in_game=0\n";
    // Report the primary monitor's current display mode, not a fixed 1080p target.
    DEVMODEW mode{};mode.dmSize=sizeof(mode);
    if(!EnumDisplaySettingsW(nullptr,ENUM_CURRENT_SETTINGS,&mode) ||
       mode.dmPelsWidth<4 || mode.dmPelsHeight<3 ||
       mode.dmPelsWidth>65535 || mode.dmPelsHeight>65535) {
        std::cout<<"graphics_display_plan=unavailable\n";
        return;
    }
    const int width=static_cast<int>(mode.dmPelsWidth),height=static_cast<int>(mode.dmPelsHeight);
    const auto plan=graphics::make_plan(width,height,settings);
    std::cout<<"graphics_display_plan=primary_monitor\n"
             <<"graphics_desktop="<<width<<"x"<<height<<"\n"
             <<"graphics_scene_rect="<<plan.scene_x<<","<<plan.scene_y<<","<<plan.scene_w<<","<<plan.scene_h<<"\n"
             <<"graphics_hud_rect="<<plan.hud_x<<","<<plan.hud_y<<","<<plan.hud_w<<","<<plan.hud_h<<"\n";
}
static int diagnose_graphics() {
    report_graphics_plan(read_graphics_settings(executable_dir()));
    return 0;
}
static int diagnose_launch() {
    const auto root=executable_dir();
    report_launch_environment();
    if(verify_installation(root,true,true)!=0)return 1;
    report_graphics_plan(read_graphics_settings(root));
    std::cout<<"diagnostic_result=reference_installation_ok\n"
             <<"game_process_started=0\n";
    return 0;
}
// Compare original CD2 movie/animatic assets with their extracted copies.
// This is an offline content audit, not a trace of in-game file accesses.
static int audit_cd2_resources(const fs::path& image) {
    const auto game=executable_dir()/L"game";
    safe_directory(game);
    Disc disc(image); Catalog catalog(disc);
    const auto files=setup_files(catalog);
    require(role(files)==2,"Expected a candidate PC CD2 image");
    std::cout<<"cd2_resource_audit_schema=1\ngame_process_started=0\n"
             <<"runtime_file_access_observed=0\nmedia_authentication=not_tested\n";
    U movies=0,animatics=0,matched=0,errors=0,bytes=0;
    for(const auto& item:files) {
        const auto& key=item.first;
        const auto& entry=item.second;
        if(key.size()<5 || key.substr(key.size()-4)!=".BIK")continue;
        if(key.compare(0,7,"MOVIES/")==0)++movies;
        else if(key.compare(0,9,"ANIMATIC/")==0)++animatics;
        else continue;
        bytes+=entry.length;
        try {
            const auto relative=receipt_path(entry.path);
            auto dir=game;
            for(const auto& part:relative.parent_path()){dir/=part;safe_directory(dir);}
            const auto local=game/relative;
            require(regular_file(local),"Missing or unsafe local resource");
            require(fs::file_size(local)==entry.length,"Resource size mismatch");
            require(file_sha(local)==disc_sha(disc,entry),"Resource content mismatch");
            ++matched;
            std::cout<<"cd2_resource_match="<<field(entry.path)<<"\t"<<entry.length<<"\n";
        } catch(const std::exception& e) {
            ++errors;
            std::cout<<"cd2_resource_error="<<field(entry.path)<<"\t"
                     <<(dynamic_cast<const fs::filesystem_error*>(&e)?"filesystem operation failed":field(e.what()))<<"\n";
        }
    }
    std::cout<<"cd2_movie_files="<<movies<<"\ncd2_animatic_files="<<animatics
             <<"\ncd2_resource_bytes="<<bytes<<"\ncd2_resource_matches="<<matched
             <<"\ncd2_resource_errors="<<errors
             <<"\ncd2_resource_audit_result="<<(errors?"failed":"all_compared_resources_match")<<"\n";
    return errors?1:0;
}
// Read-only media diagnosis. Do not mount, eject, play audio, modify
// CD state, or decide whether the original game's authentication passes.
static int diagnose_media() {
    const auto root=executable_dir(),game=root/L"game";
    std::cout<<"media_probe_schema=1\ngame_process_started=0\n";
    if(verify_installation(root,true,true)!=0)return 1;
    auto local=[&](const char* label,const fs::path& path) {
        const bool present=regular_file(path);
        std::cout<<label<<"_present="<<present<<"\n";
        if(present)std::cout<<label<<"_bytes="<<fs::file_size(path)<<"\n";
    };
    local("local_texture_dat",game/L"texture.dat");
    local("local_dna_movie",game/L"movies"/L"DNA.bik");
    report_launch_environment();
    struct Module {
        HMODULE h=LoadLibraryExW(L"winmm.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        ~Module(){if(h)FreeLibrary(h);}
    } module;
    using Send=MCIERROR (WINAPI*)(MCIDEVICEID,UINT,DWORD_PTR,DWORD_PTR);
    auto send=module.h?reinterpret_cast<Send>(GetProcAddress(module.h,"mciSendCommandW")):nullptr;
    if(!send){std::cout<<"media_mci=unavailable\n";return 0;}
    DWORD previous=0;
    if(!SetThreadErrorMode(SEM_FAILCRITICALERRORS,&previous)) {
        std::cout<<"media_mci=error_mode_unavailable\n";return 0;
    }
    struct RestoreMode {DWORD mode;~RestoreMode(){SetThreadErrorMode(mode,nullptr);}} restore{previous};
    const DWORD drives=GetLogicalDrives();
    unsigned optical=0,opened=0,queried=0;
    for(unsigned i=0;i<26;++i) {
        if(!(drives&(1u<<i)))continue;
        wchar_t drive[]={static_cast<wchar_t>(L'A'+i),L':',L'\\',0};
        if(GetDriveTypeW(drive)!=DRIVE_CDROM)continue;
        ++optical;
        // Query media descriptors only; not the expected disc signature.
        drive[2]=0;
        MCI_OPEN_PARMSW open{};
        open.lpstrDeviceType=MAKEINTRESOURCEW(MCI_DEVTYPE_CD_AUDIO);
        open.lpstrElementName=drive;
        const auto open_error=send(0,MCI_OPEN,
            MCI_OPEN_TYPE|MCI_OPEN_TYPE_ID|MCI_OPEN_ELEMENT|MCI_OPEN_SHAREABLE|MCI_WAIT,
            reinterpret_cast<DWORD_PTR>(&open));
        std::cout<<"media_optical_index="<<optical<<" mci_open_error="<<open_error;
        if(!open_error) {
            ++opened;
            MCI_STATUS_PARMS status{};
            status.dwItem=MCI_STATUS_NUMBER_OF_TRACKS;
            auto error=send(open.wDeviceID,MCI_STATUS,MCI_STATUS_ITEM|MCI_WAIT,
                reinterpret_cast<DWORD_PTR>(&status));
            std::cout<<" mci_track_query_error="<<error;
            if(!error){++queried;std::cout<<" track_count="<<status.dwReturn;}
            MCI_GENERIC_PARMS close{};
            auto close_error=send(open.wDeviceID,MCI_CLOSE,MCI_WAIT,reinterpret_cast<DWORD_PTR>(&close));
            std::cout<<" mci_close_error="<<close_error;
        }
        std::cout<<"\n";
    }
    std::cout<<"media_mci_optical="<<optical<<"\nmedia_mci_opened="<<opened
             <<"\nmedia_mci_track_queries="<<queried
             <<"\nmedia_authentication=not_tested\nmedia_probe_result=completed\n";
    return 0;
}

// The reference original executable recognizes -w. This is a separate,
// opt-in experiment using its own windowed mode and ordinary window-manager
// APIs. No DLL injection, process-memory access, elevation or display-mode change.
using NativeMode=launch_profiles::Mode;
struct GameWindowSearch {DWORD pid;HWND match=nullptr;unsigned count=0;};
static BOOL CALLBACK find_game_window(HWND hwnd,LPARAM data) {
    auto& search=*reinterpret_cast<GameWindowSearch*>(data);
    DWORD pid=0;
    GetWindowThreadProcessId(hwnd,&pid);
    if(pid!=search.pid||!IsWindowVisible(hwnd)||GetWindow(hwnd,GW_OWNER))return TRUE;
    wchar_t cls[64]{};
    if(!GetClassNameW(hwnd,cls,64)||CompareStringOrdinal(cls,-1,L"Spider-Man",-1,TRUE)!=CSTR_EQUAL)
        return TRUE;
    search.match=hwnd;++search.count;return TRUE;
}
static HWND unique_game_window(DWORD pid) {
    GameWindowSearch search{pid};
    if(!EnumWindows(find_game_window,reinterpret_cast<LPARAM>(&search)))return nullptr;
    return search.count==1?search.match:nullptr;
}
static bool query_game_window(HWND hwnd,graphics::WindowGeometry& result) {
    RECT outer{},client{};
    if(!GetWindowRect(hwnd,&outer)||!GetClientRect(hwnd,&client))return false;
    SetLastError(ERROR_SUCCESS);
    auto style=GetWindowLongPtrW(hwnd,GWL_STYLE);
    if(!style&&GetLastError()!=ERROR_SUCCESS)return false;
    result={outer.left,outer.top,outer.right,outer.bottom,client.right-client.left,
            client.bottom-client.top,static_cast<std::uint32_t>(style)};
    return true;
}
static void report_game_window(HWND hwnd,const char* stage) {
    RECT outer{},client{};
    if(!GetWindowRect(hwnd,&outer)||!GetClientRect(hwnd,&client)) {
        std::cout<<"game_window_"<<stage<<"=unavailable\n";return;
    }
    const auto style=static_cast<DWORD>(GetWindowLongPtrW(hwnd,GWL_STYLE));
    std::cout<<"game_window_"<<stage<<"_outer="<<(outer.right-outer.left)<<"x"<<(outer.bottom-outer.top)
             <<"\ngame_window_"<<stage<<"_client="<<client.right<<"x"<<client.bottom
             <<"\ngame_window_"<<stage<<"_style=0x"<<std::hex<<style<<std::dec<<"\n";
}
static void observe_or_resize_game_window(HANDLE process,DWORD pid,NativeMode mode,graphics::Aspect aspect) {
    HWND stable=nullptr;ULONGLONG since=0;
    const auto deadline=GetTickCount64()+20000;
    while(GetTickCount64()<deadline) {
        if(WaitForSingleObject(process,100)!=WAIT_TIMEOUT)break;
        HWND hwnd=unique_game_window(pid);
        if(!hwnd||IsIconic(hwnd)){stable=nullptr;continue;}
        const auto now=GetTickCount64();
        if(hwnd!=stable){stable=hwnd;since=now;continue;}
        if(now-since<2000)continue;
        report_game_window(hwnd,"initial");
        if(mode==NativeMode::windowed) {
            std::cout<<"game_window_experiment=observed_native_window\n";
            return;
        }
        MONITORINFO info{};info.cbSize=sizeof(info);
        if(!GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&info)) {
            std::cout<<"game_window_experiment=monitor_unavailable\n";return;
        }
        RECT old{};
        if(!GetWindowRect(hwnd,&old)) {
            std::cout<<"game_window_experiment=window_unavailable\n";return;
        }
        SetLastError(ERROR_SUCCESS);
        const auto previous=GetWindowLongPtrW(hwnd,GWL_STYLE);
        if(!previous&&GetLastError()!=ERROR_SUCCESS) {
            std::cout<<"game_window_experiment=style_unavailable\n";return;
        }
        if(!(previous&WS_CAPTION)) {
            // Expected original -w window has a caption. Do not modify a
            // different or already changed window.
            std::cout<<"game_window_experiment=unexpected_initial_style\n";return;
        }
        if(unique_game_window(pid)!=hwnd) {
            std::cout<<"game_window_experiment=window_changed\n";return;
        }
        const LONG_PTR style=(previous&~static_cast<LONG_PTR>(WS_CAPTION|WS_THICKFRAME|WS_SYSMENU|WS_MINIMIZEBOX|WS_MAXIMIZEBOX))
                             |WS_POPUP;
        SetLastError(ERROR_SUCCESS);
        if(!SetWindowLongPtrW(hwnd,GWL_STYLE,style)&&GetLastError()!=ERROR_SUCCESS) {
            std::cout<<"game_window_experiment=style_request_refused\n";return;
        }
        const auto& m=info.rcMonitor;
        const auto rect=graphics::scene(int(m.right-m.left),int(m.bottom-m.top),aspect);
        const long x=m.left+rect.x,y=m.top+rect.y;
        if(!SetWindowPos(hwnd,nullptr,x,y,rect.w,rect.h,
                         SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED|SWP_ASYNCWINDOWPOS)) {
            if(unique_game_window(pid)==hwnd) {
                SetWindowLongPtrW(hwnd,GWL_STYLE,previous);
                SetWindowPos(hwnd,nullptr,old.left,old.top,old.right-old.left,old.bottom-old.top,
                             SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED|SWP_ASYNCWINDOWPOS);
            }
            std::cout<<"game_window_experiment=position_request_refused\n";return;
        }
        if(WaitForSingleObject(process,600)!=WAIT_TIMEOUT||unique_game_window(pid)!=hwnd) {
            std::cout<<"game_window_experiment=window_changed_after_request\n";return;
        }
        report_game_window(hwnd,"after_request");
        graphics::WindowGeometry actual{};
        const bool full=query_game_window(hwnd,actual)&&
                        graphics::covers_monitor(actual,x,y,x+rect.w,y+rect.h);
        if(aspect==graphics::Aspect::classic)
            std::cout<<"game_window_experiment="<<(full?"classic_geometry_confirmed":"classic_geometry_not_confirmed")
                     <<"\ngraphics_classic_output="<<rect.w<<"x"<<rect.h<<"\n";
        else
            std::cout<<"game_window_experiment="<<(full?"borderless_geometry_confirmed":"borderless_geometry_not_confirmed")<<"\n";
        // Never retry if the window manager or game declines the request.
        // This confirms window geometry only, not the D3D backbuffer or FOV.
        return;
    }
    std::cout<<"game_window_experiment=no_unique_stable_window\n";
}
// Read-only observation of the owned launch throughout gameplay. No repeated
// window positioning, focus manipulation, or assumptions about render FPS.

// Opt-in, external audio-session telemetry for the actual game process.
// Only peak/state/volume/mute metadata is queried: no audio recording,
// endpoint changes, game memory access, injection or forced playback.
template<class T> struct AudioProbeCom {
    T* p=nullptr;
    ~AudioProbeCom(){if(p)p->Release();}
    AudioProbeCom()=default;
    AudioProbeCom(const AudioProbeCom&)=delete;
    AudioProbeCom& operator=(const AudioProbeCom&)=delete;
};
class GameAudioProbe {
    using Init=HRESULT (WINAPI*)(LPVOID,DWORD);
    using Uninit=void (WINAPI*)();
    using Create=HRESULT (WINAPI*)(REFCLSID,LPUNKNOWN,DWORD,REFIID,LPVOID*);
    HMODULE ole_=nullptr;
    Uninit uninit_=nullptr;
    bool initialized_=false;
    AudioProbeCom<IMMDeviceEnumerator> devices_;
    DWORD pid_;
    ULONGLONG start_=GetTickCount64();
    unsigned samples_=0,matched_samples_=0,meter_samples_=0,errors_=0,losses_=0,returns_=0;
    bool have_focus_=false,focused_=false;
public:
    explicit GameAudioProbe(DWORD pid):pid_(pid) {
        std::cout<<"game_audio_probe_schema=1\n"
                 <<"game_audio_probe_source=render_session_metadata\n"
                 <<"game_audio_probe_records_pcm=0\n"
                 <<"game_audio_probe_scope=game_pid_only\n";
        ole_=LoadLibraryExW(L"ole32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!ole_){std::cout<<"game_audio_probe_init=ole32_unavailable\n";return;}
        const auto init=reinterpret_cast<Init>(GetProcAddress(ole_,"CoInitializeEx"));
        uninit_=reinterpret_cast<Uninit>(GetProcAddress(ole_,"CoUninitialize"));
        const auto create=reinterpret_cast<Create>(GetProcAddress(ole_,"CoCreateInstance"));
        if(!init||!uninit_||!create){std::cout<<"game_audio_probe_init=exports_unavailable\n";return;}
        const HRESULT hr=init(nullptr,COINIT_MULTITHREADED);
        if(FAILED(hr)){std::cout<<"game_audio_probe_com_hr=0x"<<std::hex<<static_cast<unsigned long>(hr)<<std::dec<<"\n";return;}
        initialized_=true;
        const GUID clsid={0xbcde0395,0xe52f,0x467c,{0x8e,0x3d,0xc4,0x57,0x92,0x91,0x69,0x2e}};
        const HRESULT result=create(clsid,nullptr,CLSCTX_INPROC_SERVER,__uuidof(IMMDeviceEnumerator),
                                     reinterpret_cast<void**>(&devices_.p));
        std::cout<<"game_audio_probe_enumerator_hr=0x"<<std::hex<<static_cast<unsigned long>(result)<<std::dec<<"\n";
        if(FAILED(result)&&devices_.p){devices_.p->Release();devices_.p=nullptr;}
    }
    ~GameAudioProbe() {
        std::cout<<"game_audio_probe_summary samples="<<samples_
                 <<" matched_samples="<<matched_samples_<<" meter_samples="<<meter_samples_
                 <<" query_errors="<<errors_<<" focus_losses="<<losses_<<" focus_returns="<<returns_<<"\n";
        if(devices_.p){devices_.p->Release();devices_.p=nullptr;}
        if(initialized_)uninit_();
        if(ole_)FreeLibrary(ole_);
    }
    void sample() {
        DWORD foreground=0;
        GetWindowThreadProcessId(GetForegroundWindow(),&foreground);
        const bool focus=foreground==pid_;
        const char* event="none";
        if(!have_focus_){have_focus_=true;event="initial";}
        else if(focused_!=focus){
            if(focus){++returns_;event="return";}else{++losses_;event="loss";}
        }
        focused_=focus;
        ++samples_;
        unsigned endpoints=0,matched=0,active=0,inactive=0,expired=0,meters=0,mutes=0,volumes=0,errors=0;
        float peak=0.0f,min_volume=1.0f,max_volume=0.0f;
        HRESULT scan=E_NOTIMPL;
        if(devices_.p) {
            AudioProbeCom<IMMDeviceCollection> collection;
            scan=devices_.p->EnumAudioEndpoints(eRender,DEVICE_STATE_ACTIVE,&collection.p);
            UINT count=0;
            if(SUCCEEDED(scan)&&collection.p)scan=collection.p->GetCount(&count);
            if(SUCCEEDED(scan)&&collection.p) {
                for(UINT i=0;i<count;++i) {
                    AudioProbeCom<IMMDevice> device;
                    if(FAILED(collection.p->Item(i,&device.p))||!device.p){++errors;continue;}
                    ++endpoints;
                    AudioProbeCom<IAudioSessionManager2> manager;
                    if(FAILED(device.p->Activate(__uuidof(IAudioSessionManager2),CLSCTX_INPROC_SERVER,nullptr,
                                               reinterpret_cast<void**>(&manager.p)))||!manager.p){++errors;continue;}
                    AudioProbeCom<IAudioSessionEnumerator> list;
                    int n=0;
                    if(FAILED(manager.p->GetSessionEnumerator(&list.p))||!list.p||
                       FAILED(list.p->GetCount(&n))){++errors;continue;}
                    for(int j=0;j<n;++j) {
                        AudioProbeCom<IAudioSessionControl> control;
                        AudioProbeCom<IAudioSessionControl2> identity;
                        if(FAILED(list.p->GetSession(j,&control.p))||!control.p||
                           FAILED(control.p->QueryInterface(__uuidof(IAudioSessionControl2),
                               reinterpret_cast<void**>(&identity.p)))||!identity.p){++errors;continue;}
                        DWORD session_pid=0;
                        // S_FALSE / cross-process session ownership is not a
                        // reliable exact PID match; accept S_OK only.
                        if(identity.p->GetProcessId(&session_pid)!=S_OK||session_pid!=pid_)continue;
                        ++matched;
                        AudioSessionState state{};
                        if(SUCCEEDED(control.p->GetState(&state))){
                            if(state==AudioSessionStateActive)++active;
                            else if(state==AudioSessionStateInactive)++inactive;
                            else if(state==AudioSessionStateExpired)++expired;
                        }else ++errors;
                        AudioProbeCom<IAudioMeterInformation> meter;
                        float level=0.0f;
                        if(SUCCEEDED(control.p->QueryInterface(__uuidof(IAudioMeterInformation),
                              reinterpret_cast<void**>(&meter.p)))&&meter.p&&
                           SUCCEEDED(meter.p->GetPeakValue(&level))){
                            ++meters;peak=std::max(peak,level);
                        }else ++errors;
                        AudioProbeCom<ISimpleAudioVolume> volume;
                        if(SUCCEEDED(control.p->QueryInterface(__uuidof(ISimpleAudioVolume),
                              reinterpret_cast<void**>(&volume.p)))&&volume.p){
                            BOOL muted=FALSE;float v=0.0f;
                            if(SUCCEEDED(volume.p->GetMute(&muted))){if(muted)++mutes;}else ++errors;
                            if(SUCCEEDED(volume.p->GetMasterVolume(&v))){
                                ++volumes;min_volume=std::min(min_volume,v);max_volume=std::max(max_volume,v);
                            }else ++errors;
                        }else ++errors;
                    }
                }
            }else ++errors;
        }
        if(matched)++matched_samples_;
        if(meters)++meter_samples_;
        errors_+=errors;
        std::cout<<"game_audio_sample_ms="<<GetTickCount64()-start_
                 <<" focus="<<focus<<" focus_event="<<event
                 <<" scan_hr=0x"<<std::hex<<static_cast<unsigned long>(scan)<<std::dec
                 <<" endpoints="<<endpoints<<" sessions="<<matched<<" active="<<active
                 <<" inactive="<<inactive<<" expired="<<expired<<" meter_count="<<meters;
        if(meters)std::cout<<" peak="<<peak;
        else std::cout<<" peak=unavailable";
        std::cout<<" volume_count="<<volumes<<" muted_sessions="<<mutes;
        if(volumes)std::cout<<" min_volume="<<min_volume<<" max_volume="<<max_volume;
        std::cout<<" query_errors="<<errors<<"\n"<<std::flush;
    }
};

// Launcher-owned, nonactivating black margins. Never cover the game client,
// steal focus, change display mode, or remain visible after game focus loss.
class ClassicMargins {
    std::array<HWND,4> windows{};
    RECT last{};
    bool visible=false,failed=false,registered=false;
    unsigned shown=0,hidden=0;
    HINSTANCE instance=GetModuleHandleW(nullptr);
    static constexpr wchar_t name[]=L"SpiderMan2k2Fix.ClassicMargin";
    static LRESULT CALLBACK window_proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
        if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATEANDEAT;
        if(msg==WM_CLOSE)return 0;
        return DefWindowProcW(hwnd,msg,wp,lp);
    }
    void fail() {
        hide();
        if(!failed)std::cout<<"classic_margins_error=window_request_failed\n";
        failed=true;
    }
public:
    ~ClassicMargins() {
        hide();
        for(auto hwnd:windows)if(hwnd)DestroyWindow(hwnd);
        if(registered)UnregisterClassW(name,instance);
    }
    void pump() {
        MSG msg{};
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
            if(msg.message==WM_QUIT){hide();failed=true;continue;}
            TranslateMessage(&msg);DispatchMessageW(&msg);
        }
    }
    void hide() {
        if(!visible)return;
        for(auto hwnd:windows)if(hwnd)ShowWindow(hwnd,SW_HIDE);
        visible=false;++hidden;
    }
    void update(const RECT& monitor) {
        if(failed)return;
        if(visible&&EqualRect(&last,&monitor))return;
        hide();
        if(!registered) {
            WNDCLASSW cls{};
            cls.lpfnWndProc=window_proc;cls.hInstance=instance;
            cls.hbrBackground=reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
            cls.lpszClassName=name;
            if(!RegisterClassW(&cls)){fail();return;}
            registered=true;
        }
        const auto bars=graphics::classic_margins(int(monitor.right-monitor.left),int(monitor.bottom-monitor.top));
        bool any=false;
        for(size_t i=0;i<bars.size();++i) {
            const auto& b=bars[i];
            if(b.w==0||b.h==0)continue;
            if(!windows[i])windows[i]=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,
                name,L"",WS_POPUP,monitor.left+b.x,monitor.top+b.y,b.w,b.h,nullptr,nullptr,instance,nullptr);
            if(!windows[i]){fail();return;}
            // Mark visible before showing, so a partially failed request is
            // also cleaned up by hide().
            visible=true;
            if(!SetWindowPos(windows[i],HWND_TOPMOST,monitor.left+b.x,monitor.top+b.y,b.w,b.h,
                             SWP_NOACTIVATE|SWP_SHOWWINDOW)){fail();return;}
            InvalidateRect(windows[i],nullptr,TRUE);
            UpdateWindow(windows[i]);
            any=true;
        }
        if(any){last=monitor;++shown;}
    }
    void report() {
        hide();
        std::cout<<"classic_margins_show_cycles="<<shown<<"\nclassic_margins_hide_cycles="<<hidden
                 <<"\nclassic_margins_failed="<<failed<<"\n";
    }
};
// Temporary z-order promotion for the confirmed classic game client only.
// Preserve an existing topmost state and undo only our own promotion.
class ClassicForegroundOrder {
    HWND promoted=nullptr;
    DWORD pid;
    unsigned raised=0,restored=0,errors=0;
    bool owns(HWND hwnd) const {
        DWORD owner=0;
        return hwnd&&IsWindow(hwnd)&&GetWindowThreadProcessId(hwnd,&owner)&&owner==pid;
    }
public:
    explicit ClassicForegroundOrder(DWORD game_pid):pid(game_pid){}
    ~ClassicForegroundOrder(){release();}
    void release() {
        if(!promoted)return;
        if(!owns(promoted)){promoted=nullptr;return;}
        if(!SetWindowPos(promoted,HWND_NOTOPMOST,0,0,0,0,
                         SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOOWNERZORDER)) {
            ++errors;return;
        }
        promoted=nullptr;++restored;
    }
    void update(HWND hwnd) {
        if(promoted&&promoted!=hwnd)release();
        if(promoted||!owns(hwnd)||GetForegroundWindow()!=hwnd)return;
        SetLastError(ERROR_SUCCESS);
        const auto ex=GetWindowLongPtrW(hwnd,GWL_EXSTYLE);
        if(!ex&&GetLastError()!=ERROR_SUCCESS){++errors;return;}
        if(ex&WS_EX_TOPMOST)return;
        if(!SetWindowPos(hwnd,HWND_TOPMOST,0,0,0,0,
                         SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOOWNERZORDER)) {
            ++errors;return;
        }
        promoted=hwnd;++raised;
        // Handle a focus transition that occurred during the request.
        if(GetForegroundWindow()!=hwnd)release();
    }
    void report() {
        release();
        std::cout<<"classic_game_topmost_raise="<<raised<<"\nclassic_game_topmost_restore="<<restored
                 <<"\nclassic_game_topmost_errors="<<errors<<"\n";
    }
};
// Capture only the visible client rectangle of the focused game.
// Use screen coordinates in a temporary per-monitor DPI context instead
// of the legacy window DC (which can be scaled or black under Direct3D).
// No focus change, clipboard, or capture of pixels outside that rectangle.
static void capture_game_png(HWND hwnd,DWORD pid,const fs::path& root) noexcept {
    try {
        DWORD owner=0;GetWindowThreadProcessId(hwnd,&owner);
        if(owner!=pid||GetForegroundWindow()!=hwnd||IsIconic(hwnd))return;
        // Optional entry points keep the launcher compatible with Wine
        // versions that do not implement per-monitor DPI awareness.
        using SetDpi=HANDLE (WINAPI*)(HANDLE);
        using GetDpi=UINT (WINAPI*)(HWND);
        const auto user=GetModuleHandleW(L"user32.dll");
        const auto set_dpi=reinterpret_cast<SetDpi>(GetProcAddress(user,"SetThreadDpiAwarenessContext"));
        const auto get_dpi=reinterpret_cast<GetDpi>(GetProcAddress(user,"GetDpiForWindow"));
        struct DpiScope {
            SetDpi set;HANDLE previous=nullptr;
            explicit DpiScope(SetDpi f):set(f) {
                if(set) {previous=set(reinterpret_cast<HANDLE>(static_cast<INT_PTR>(-4)));
                    if(!previous)previous=set(reinterpret_cast<HANDLE>(static_cast<INT_PTR>(-3)));}
            }
            ~DpiScope(){if(previous)set(previous);}
        } dpi_scope(set_dpi);
        const UINT dpi=get_dpi?get_dpi(hwnd):0;
        RECT rect{};
        if(!GetClientRect(hwnd,&rect))throw std::runtime_error("client_rect");
        POINT tl{rect.left,rect.top},br{rect.right,rect.bottom};
        if(!ClientToScreen(hwnd,&tl)||!ClientToScreen(hwnd,&br))throw std::runtime_error("client_to_screen");
        const auto w=br.x-tl.x,h=br.y-tl.y;
        MONITORINFO mi{};mi.cbSize=sizeof(mi);
        if(!GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONULL),&mi)||
           !screenshot::contained(tl.x,tl.y,br.x,br.y,mi.rcMonitor.left,mi.rcMonitor.top,mi.rcMonitor.right,mi.rcMonitor.bottom))
            throw std::runtime_error("client_not_on_one_monitor");
        if(w<=0||h<=0||w>8192||h>8192||std::uint64_t(w)*h>16777216)
            throw std::runtime_error("client_size");
        struct Capture {
            HWND hwnd; HDC source=nullptr,mem=nullptr; HBITMAP bitmap=nullptr; HGDIOBJ old=nullptr;
            ~Capture(){if(mem&&old&&old!=HGDI_ERROR)SelectObject(mem,old);
                if(bitmap)DeleteObject(bitmap);if(mem)DeleteDC(mem);if(source)ReleaseDC(hwnd,source);}
        } g{nullptr};
        g.source=GetDC(nullptr);
        if(!g.source)throw std::runtime_error("screen_dc");
        g.mem=CreateCompatibleDC(g.source);
        if(!g.mem)throw std::runtime_error("memory_dc");
        BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth=w;info.bmiHeader.biHeight=-h;
        info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
        void* bits=nullptr;
        g.bitmap=CreateDIBSection(g.mem,&info,DIB_RGB_COLORS,&bits,nullptr,0);
        if(!g.bitmap||!bits)throw std::runtime_error("dib");
        g.old=SelectObject(g.mem,g.bitmap);
        if(!g.old||g.old==HGDI_ERROR)throw std::runtime_error("select_bitmap");
        if(GetForegroundWindow()!=hwnd||IsIconic(hwnd))return;
        if(!BitBlt(g.mem,0,0,w,h,g.source,tl.x,tl.y,SRCCOPY)||!GdiFlush())
            throw std::runtime_error("bitblt");
        RECT check{};POINT check_tl{},check_br{};
        if(GetForegroundWindow()!=hwnd||IsIconic(hwnd)||!GetClientRect(hwnd,&check))return;
        check_tl={check.left,check.top};check_br={check.right,check.bottom};
        if(!ClientToScreen(hwnd,&check_tl)||!ClientToScreen(hwnd,&check_br)||
           check_tl.x!=tl.x||check_tl.y!=tl.y||check_br.x!=br.x||check_br.y!=br.y)return;
        if(screenshot::all_black(static_cast<const unsigned char*>(bits),unsigned(w),unsigned(h)))
            throw std::runtime_error("black_frame");
        auto png=screenshot::encode_png(static_cast<const unsigned char*>(bits),unsigned(w),unsigned(h));
        const auto dir=root/L"screenshots";
        if(!CreateDirectoryW(dir.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)
            throw std::runtime_error("create_directory");
        const DWORD attr=GetFileAttributesW(dir.c_str());
        if(attr==INVALID_FILE_ATTRIBUTES||!(attr&FILE_ATTRIBUTE_DIRECTORY)||(attr&FILE_ATTRIBUTE_REPARSE_POINT))
            throw std::runtime_error("invalid_screenshots_directory");
        SYSTEMTIME now{};GetLocalTime(&now);
        wchar_t name[96]{};
        for(unsigned n=0;n<100;++n) {
            std::swprintf(name,96,L"SpiderMan2k2Fix-%04u%02u%02u-%02u%02u%02u-%03u-%02u.png",
                unsigned(now.wYear),unsigned(now.wMonth),unsigned(now.wDay),
                unsigned(now.wHour),unsigned(now.wMinute),unsigned(now.wSecond),unsigned(now.wMilliseconds),n);
            const auto path=dir/name;
            HANDLE out=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(out==INVALID_HANDLE_VALUE){
                if(GetLastError()==ERROR_FILE_EXISTS||GetLastError()==ERROR_ALREADY_EXISTS)continue;
                throw std::runtime_error("create_png");
            }
            DWORD written=0;
            const bool ok=WriteFile(out,png.data(),static_cast<DWORD>(png.size()),&written,nullptr)&&written==png.size();
            CloseHandle(out);
            if(!ok){DeleteFileW(path.c_str());throw std::runtime_error("write_png");}
            std::cout<<"screenshot=saved file=screenshots/"<<path.filename().u8string()
                     <<" size="<<w<<"x"<<h<<" source=visible_game_client"
                     <<" dpi="<<dpi<<" per_monitor_context="<<(dpi_scope.previous!=nullptr)<<"\n"<<std::flush;
            return;
        }
        throw std::runtime_error("filename_collision");
    }catch(const std::exception& e){std::cout<<"screenshot=failed reason="<<e.what()<<"\n"<<std::flush;}
    catch(...){std::cout<<"screenshot=failed reason=unknown\n"<<std::flush;}
}
static DWORD observe_game_lifetime(HANDLE process,DWORD pid,bool trace_audio=false,graphics::Aspect aspect=graphics::Aspect::automatic,
                                   bool runtime_screenshot=false) {
    std::optional<GameAudioProbe> audio;
    if(trace_audio)audio.emplace(pid);
    graphics::WindowObservations observations;
    unsigned monitor_samples=0,full_samples=0,classic_samples=0,display_changes=0;
    std::optional<ClassicMargins> margins;
    std::optional<ClassicForegroundOrder> classic_order;
    if(aspect==graphics::Aspect::classic){margins.emplace();classic_order.emplace(pid);}
    unsigned prev_width=0,prev_height=0,prev_refresh=0;
    bool have_display=false;
    DWORD wait=WAIT_TIMEOUT;
    screenshot::Key screenshot_key;
    const auto screenshot_root=executable_dir();
    ULONGLONG next_observation=GetTickCount64()+(margins?100:500);
    while((wait=WaitForSingleObject(process,20))==WAIT_TIMEOUT) {
        HWND foreground=GetForegroundWindow();
        DWORD foreground_owner=0;GetWindowThreadProcessId(foreground,&foreground_owner);
        if(!runtime_screenshot&&screenshot_key.sample(foreground_owner==pid,(GetAsyncKeyState(VK_F9)&0x8000)!=0)) {
            const auto game_window=unique_game_window(pid);
            if(game_window==foreground)capture_game_png(game_window,pid,screenshot_root);
        }
        if(GetTickCount64()<next_observation)continue;
        next_observation=GetTickCount64()+(margins?100:500);
        if(margins)margins->pump();
        if(audio)audio->sample();
        auto hwnd=unique_game_window(pid);
        graphics::WindowGeometry geometry{};
        if(!hwnd||IsIconic(hwnd)||!query_game_window(hwnd,geometry)) {
            if(margins)margins->hide();
            if(classic_order)classic_order->release();
            observations.missing();continue;
        }
        DWORD foreground_pid=0;
        GetWindowThreadProcessId(GetForegroundWindow(),&foreground_pid);
        const auto changes=observations.changes;
        observations.sample(geometry,foreground_pid==pid);
        if(observations.changes!=changes && observations.changes<=16)
            report_game_window(hwnd,"geometry_changed");
        MONITORINFOEXW info{};info.cbSize=sizeof(info);
        if(margins&&foreground_pid!=pid)margins->hide();
        if(classic_order&&GetForegroundWindow()!=hwnd)classic_order->release();
        if(GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),
                            reinterpret_cast<MONITORINFO*>(&info))) {
            ++monitor_samples;
            const auto& m=info.rcMonitor;
            if(graphics::covers_monitor(geometry,m.left,m.top,m.right,m.bottom))++full_samples;
            const bool classic_ok=aspect==graphics::Aspect::classic&&graphics::covers_classic_scene(geometry,m.left,m.top,m.right,m.bottom);
            if(classic_ok)++classic_samples;
            if(margins) {
                if(classic_ok&&GetForegroundWindow()==hwnd) {
                    margins->update(m);
                    classic_order->update(hwnd);
                } else {
                    margins->hide();
                    classic_order->release();
                }
            }
            DEVMODEW display{};display.dmSize=sizeof(display);
            if(EnumDisplaySettingsW(info.szDevice,ENUM_CURRENT_SETTINGS,&display)) {
                if(have_display&&(prev_width!=display.dmPelsWidth||prev_height!=display.dmPelsHeight||
                                  prev_refresh!=display.dmDisplayFrequency))++display_changes;
                prev_width=display.dmPelsWidth;prev_height=display.dmPelsHeight;prev_refresh=display.dmDisplayFrequency;
                have_display=true;
            }
        } else {
            if(margins)margins->hide();
            if(classic_order)classic_order->release();
        }
    }
    if(margins)margins->report();
    if(classic_order)classic_order->report();
    std::cout<<"game_window_observation_samples="<<observations.samples
             <<"\ngame_window_observation_absent_samples="<<observations.absent
             <<"\ngame_window_geometry_changes="<<observations.changes
             <<"\ngame_window_focus_losses_observed="<<observations.focus_losses
             <<"\ngame_window_focus_returns_observed="<<observations.focus_returns
             <<"\ngame_window_monitor_samples="<<monitor_samples
             <<"\ngame_window_borderless_samples="<<full_samples
             <<"\ngame_window_classic_samples="<<classic_samples
             <<"\ngame_window_display_mode_changes_observed="<<display_changes
             <<"\ngame_window_internal_backbuffer=unknown\n"
             <<"game_window_present_fps=unknown\n";
    return wait;
}
// Keep the verified original executable and its receipt unchanged. The
// derived file is opt-in and never replaces an existing path.

// US 1.3, explicit test only. The original WM_ACTIVATEAPP loss path
// pauses all sounds, but the D3D_OK return path skips the matching resume.
// Track our own outstanding focus pause in verified writable .idata padding.
// All new branches and the flag address are image-relative (no new relocations).
static void apply_audio_focus_test(std::vector<unsigned char>& image) {
    require(image.size()==movie_fix::image_size,"Audio focus test image size mismatch");
    auto replace=[&](size_t offset,const std::vector<unsigned char>& before,
                     const std::vector<unsigned char>& after) {
        require(before.size()==after.size()&&offset<=image.size()&&
                before.size()<=image.size()-offset,"Audio focus test patch bounds");
        require(std::equal(before.begin(),before.end(),image.begin()+offset),
                "Audio focus test original bytes mismatch");
        std::copy(after.begin(),after.end(),image.begin()+offset);
    };
    require(image[0x509300]==0,"Audio focus test flag storage mismatch");
    replace(0x2a0,{0x30,0x20,0,0},{0x00,0x24,0,0});
    replace(0x42f6ae,{0xe8,0x85,0xd1,0xbd,0xff},{0xe8,0x6d,0xf1,0xfe,0xff});
    replace(0x401db9,{0xe9,0x17,0x72,0xc0,0xff},{0xe9,0x20,0,0,0});
    // 0x81e820: on focus loss, acquire one pause contribution only.
    replace(0x41e820,std::vector<unsigned char>(28,0xcc),{
        0xe8,0,0,0,0,0x5a,0x80,0xba,0xdb,0xca,0x08,0x01,0,0x75,0x0c,
        0xc6,0x82,0xdb,0xca,0x08,0x01,0x01,0xe9,0xfd,0xdf,0xbe,0xff,0xc3});
    // 0x801dbe: D3D_OK only, resume if a focus pause is pending.
    // 0x801dde: preserve the old reset-tail resume, clearing our flag.
    std::vector<unsigned char> padding(50,0xcc);
    padding[0]=0xc3;padding[1]=0x90;
    replace(0x401dbe,padding,{
        0x85,0xc0,0x75,0x1b,0xe8,0,0,0,0,0x5a,
        0x80,0xba,0x39,0x95,0x0a,0x01,0,0x74,0x0c,
        0xc6,0x82,0x39,0x95,0x0a,0x01,0,0xe9,0xf8,0x71,0xc0,0xff,0xc3,
        0xe8,0,0,0,0,0x5a,0xc6,0x82,0x1d,0x95,0x0a,0x01,0,
        0xe9,0xe5,0x71,0xc0,0xff});
}

// US 1.3: local media compatibility. Only applies to a verified derived image.
static void apply_local_media_fix(std::vector<unsigned char>& image) {
    constexpr size_t offset=0x42e907;
    require(image.size()==movie_fix::image_size,"Local media fix image size mismatch");
    require(image[offset]==0x74,"Local media fix original byte mismatch");
    image[offset]=0xeb;
    std::cout<<"local_media_fix_applied=1\n";
}

class DerivedGameImage {
    fs::path path_;
    std::string digest_;
    bool hd_=false,audio_=false;
public:
    DerivedGameImage()=default;
    DerivedGameImage(const DerivedGameImage&)=delete;
    DerivedGameImage& operator=(const DerivedGameImage&)=delete;
    void prepare(const fs::path& original,std::optional<hd_test::Size> hd,
                 const launch_profiles::Options& options,bool correct_movie,unsigned fps_cap) {
        auto image=read_exact(original,static_cast<unsigned>(movie_fix::image_size));
        require(bytes_sha(image)==patch13::exe_sha,"Movie test requires exact official US 1.3");
        if(correct_movie) {
            movie_fix::apply(image);
            require(bytes_sha(image)==movie_fix::output_sha,"Movie test output SHA-256 mismatch");
        }
        audio_=options.audio_fix;
        require(!hd||correct_movie,"HD experiment requires bounded movie correction");
        if(audio_) {
            apply_audio_focus_test(image);
            const char* expected=correct_movie?"4117e7aee1b067d52981bf351cfc11474957ee90b5d4f0b58392ac166c5b4029":"32ec572600c68740e50afe8c6927871a0811fb56e88f24c8a13790031f012bec";
            require(bytes_sha(image)==expected,"Audio focus test output SHA-256 mismatch");
            std::cout<<"audio_focus_test_applied=1\naudio_focus_test_scope=paired_focus_resume_on_d3d_ok\n";
        }
        hd_=hd.has_value();
        require(!options.ui_test||hd_,"UI quad test requires HD");
        require(!options.fov_trial||hd_,"FOV trial requires HD");
        if(hd) {
            hd_test::apply(image,*hd);
            movie_scale_patch::apply(image,audio_);
            // Preserve explicit reference launches while validating the
            // resolution-independent native video source in standard play.
            if((options.integrated&&(hd->width>640||hd->height>480))||hd->width>2048||hd->height>2048) {
                movie_scale_patch::compact_source(image);
                std::cout<<"movie_decode_canvas=640x480 source_texture_expected=1024x512\n";
            }
            if(options.ui_test) {
                ui_quad_patch::apply(image);
                script_observer_patch::apply(image);
                if(options.global_font_trial&&options.integrated) {
                    pause_typography_patch::apply(image);
                    loading_screen_patch::apply(image);
                    screenshot_patch::apply(image);
                    std::cout<<"screenshot_policy=runtime_backbuffer_png native_bmp_call=disabled movie_present_hook=installed atlas_lifetime=frame_local\n";
                    std::cout<<"loading_read_trial=1 mode=last_presented_frame\n";
                    std::cout<<"pause_typography_trial=0\npause_typography_scope=observer_only\n";
                }
                std::cout<<"script_observer_requested=1\nscript_observer_mode="
                         <<(options.global_font_trial&&options.integrated&&!options.original_ui?"guarded_menu_resource_trial":"read_only")<<"\n";
                std::cout<<"ui_quad_test_requested=1\nui_quad_test_initial="<<(options.original_ui?"off":"on")<<"\nui_quad_test_toggle=disabled_session_fixed\nui_widget_anchor_test_requested=1\n";
            }
            if(options.fov_trial) {
                fov_test::apply(image);
                // Use the verified lateral visibility corrections whenever
                // the widened projection is active. Native rejection and
                // portal traversal remain enabled; no diagnostic bypasses.
                fov_test::apply_visibility(image);
                fov_test::apply_entity_angle(image,hd->width,hd->height);
                std::cout<<"portal_culling_trial=native scope=world_sector_selection mesh_visibility=unchanged\n";
                std::cout<<"entity_culling_trial=lateral_planes_corrected"
                    <<" scope=world_entity_render_list distance_fading=unchanged mesh_visibility=unchanged\n";
                std::cout<<"entity_culling_aspect="<<hd->width<<":"<<hd->height
                    <<" rejection=preserved vertical_planes=unchanged special_projection=native\n";
                std::cout<<"fov_trial_applied=1\nfov_trial_scope=projection_and_visibility"
                    <<"\nfov_culling_corrected=1\nfov_culling_mode=corrected"
                    <<"\nfov_culling_source=active_projection_matrix stages=sphere_and_box\n";
            }
            if(audio_)std::cout<<"audio_focus_hd_combined=1\n";
            std::cout<<"movie_scale_import_requested=1\n";
        }
        if(options.local_media) {
            apply_local_media_fix(image);
            if(!correct_movie&&!audio_&&!hd_) {
                require(bytes_sha(image)=="e7c919a09c0d443e7b8df00646574f985dea289b0810fd21310f9189885d1b51",
                        "Local media fix output SHA-256 mismatch");
            }
        }
        if(options.integrated) {
            require(options.global_font_trial,"Mouse input requires the global font profile");
            mouse_input_patch::apply(image);
            std::cout<<"mouse_input_trial=applied directinput_state=neutral absolute_axis=native_state cursor_visibility=game_client_only_requested\n";

            native_gamepad_mapping_patch::apply(image);
            wchar_t poll_value[16]{};
            const DWORD poll_length=GetEnvironmentVariableW(L"SPIDERMAN2K2FIX_JOYSTICK_POLL",poll_value,16);
            require(poll_length<16,"Invalid SPIDERMAN2K2FIX_JOYSTICK_POLL value");
            const std::wstring poll_mode=poll_length?poll_value:L"isolated";
            require(poll_mode==L"isolated"||poll_mode==L"native",
                "SPIDERMAN2K2FIX_JOYSTICK_POLL must be isolated or native");
            const bool joystick_isolated=poll_mode==L"isolated"&&mouse_input_patch::isolate_joystick_poll(image);
            std::cout<<"joystick_poll_trial="<<(joystick_isolated?"applied":(poll_mode==L"native"?"disabled":"blocked_padding"))
                <<" buffer_size=272 native_conversion=preserved\n";
            keyboard_defaults_patch::apply(image);
            std::cout<<"keyboard_defaults=modern scope=derived_executable existing_saved_bindings_preserved=1\n";
            std::cout<<"native_gamepad_mapping_trial=applied scope=joystick_logical_object_lookup native_poll="
                <<(joystick_isolated?"joystick_bypassed":"unchanged")<<" keyboard=unchanged\n";
        }
        if(options.global_font_trial) {
            require(hd&&options.ui_test,"Global native font trial requires isolated typography");
            const unsigned mapped_width=options.original_ui?0u:hd->width;
            native_font_patch::apply(image,hd->height,mapped_width);
            std::cout<<"global_font_trial=applied scope=native_metrics_render_wrap reference_height=768 target_height="<<hd->height<<" scale="<<native_font_patch::scale(hd->height)
                <<" scale_x="<<native_font_patch::horizontal_scale(hd->height,mapped_width)
                <<" centered_ui="<<(!options.original_ui)<<"\n";
        }
        if(native_fps_patch::apply(image,fps_cap)) {
            std::cout<<"native_fps_cap=applied nominal_limit="<<fps_cap
                     <<" timer=qpc wait=sleep_then_short_spin simulation_delta=measured native_timer_fallback=1\n";
        }
        digest_=bytes_sha(image);
        auto target=original.parent_path()/(options.global_font_trial?L"SpiderMan.hd-global-font-test.exe":options.fov_trial?L"SpiderMan.hd-fov-test.exe":options.ui_test?L"SpiderMan.hd-ui-test.exe":audio_&&hd_?L"SpiderMan.hd-audio-test.exe":audio_?L"SpiderMan.audio-test.exe":hd_?L"SpiderMan.hd-test.exe":correct_movie?L"SpiderMan.movie-test.exe":L"SpiderMan.local-runtime.exe");
        require(!occupied(target),"Movie test file already exists; no files replaced");
        Stage stage(original.parent_path());
        auto staged=stage.path()/L"movie-test.exe";
        std::ofstream out(staged,std::ios::binary);
        out.write(reinterpret_cast<const char*>(image.data()),static_cast<std::streamsize>(image.size()));
        out.close();require(bool(out),"Cannot write movie test executable");
        require(file_sha(staged)==digest_,"Derived test read-back mismatch");
        require(MoveFileExW(staged.c_str(),target.c_str(),MOVEFILE_WRITE_THROUGH)!=0,
                "Cannot publish movie test executable");
        path_=std::move(target);
        std::cout<<"movie_test_sha256="<<digest_<<"\nmovie_test_original_unchanged=1\n";
    }
    const fs::path& path() const {return path_;}
    ~DerivedGameImage() {
        if(path_.empty())return;
        try {
            if(regular_file(path_)&&file_sha(path_)==digest_&&DeleteFileW(path_.c_str())) {
                std::cout<<"movie_test_cleanup=removed\n";return;
            }
        } catch(...) {}
        std::cerr<<"movie_test_cleanup=not_removed; inspect "<<path_.filename().u8string()<<" before retry\n";
    }
};
// Pass a private per-launch trace destination only to the HD child.
// No shared runtime log is opened by the DLL while the launcher owns it.
class ChildTraceEnvironment {
    const wchar_t* key;
    std::wstring previous;
    bool had_previous=false,changed=false;
public:
    ChildTraceEnvironment(const wchar_t* variable,const wchar_t* value):key(variable) {
        SetLastError(ERROR_SUCCESS);
        const DWORD length=GetEnvironmentVariableW(key,nullptr,0);
        had_previous=length!=0 || GetLastError()!=ERROR_ENVVAR_NOT_FOUND;
        if(length) {
            previous.resize(length);
            const DWORD written=GetEnvironmentVariableW(key,previous.data(),length);
            require(written<length,"Cannot read movie trace environment");
            previous.resize(written);
        }
        changed=SetEnvironmentVariableW(key,value)!=0;
        require(changed,"Cannot set movie trace environment");
    }
    ChildTraceEnvironment(const ChildTraceEnvironment&)=delete;
    ~ChildTraceEnvironment() {
        if(changed&&!SetEnvironmentVariableW(key,had_previous?previous.c_str():nullptr))
            std::cerr<<"movie_trace_environment_restore=failed\n";
    }
};
static void merge_movie_trace(const fs::path& path) {
    // All trace lines are generated by the managed DLL, never by game assets.
    // Keep diagnostics bounded and do not follow a replaced reparse point.
    try {
        if(!regular_file(path)){std::cout<<"movie_runtime_trace=unavailable\n";return;}
        std::ifstream in(path,std::ios::binary);
        if(!in){std::cout<<"movie_runtime_trace=unavailable\n";return;}
        constexpr size_t limit=2*1024*1024; // bounded runtime trace, including all F7 capture quotas
        std::string bytes(limit,'\0');
        in.read(bytes.data(),static_cast<std::streamsize>(bytes.size()));
        bytes.resize(static_cast<size_t>(in.gcount()));
        if(bytes.empty()){std::cout<<"movie_runtime_trace=empty\n";return;}
        std::cout<<"movie_runtime_trace=begin\n";
        std::cout.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));
        if(bytes.back()!='\n')std::cout<<"\n";
        if(in.peek()!=std::char_traits<char>::eof())std::cout<<"movie_runtime_trace_truncated=1\n";
        std::cout<<"movie_runtime_trace=end\n";
    }catch(...){std::cout<<"movie_runtime_trace=unavailable\n";}
}

// Native US 1.3 custom detail preset: use the engine's own INI fields.
// Only HD experiments select this preset until visual validation.
static void configure_hd_quality(const fs::path& game) {
    const auto ini=game/L"game.ini";
    require(regular_file(ini),"HD quality configuration requires local game.ini");
    using Setting=video_information::Setting;
    const auto& values=video_information::quality_settings;
    auto matches=[](const fs::path& path,const Setting& setting) {
        wchar_t value[32]{};
        const auto n=GetPrivateProfileStringW(L"Flags",setting.key,L"",value,32,path.c_str());
        return n>0&&n<31&&std::wstring(value)==setting.value;
    };
    bool changed=false;
    for(const auto& setting:values)if(!matches(ini,setting))changed=true;
    if(changed) {
        const auto original_hash=file_sha(ini);
        Stage stage(game);
        auto staged=stage.path()/L"game.ini";
        fs::copy_file(ini,staged);
        require(file_sha(staged)==original_hash,"game.ini changed while staging HD quality");
        for(const auto& setting:values)
            require(WritePrivateProfileStringW(L"Flags",setting.key,setting.value,staged.c_str())!=0,
                    "Cannot write staged HD quality settings");
        WritePrivateProfileStringW(nullptr,nullptr,nullptr,staged.c_str());
        for(const auto& setting:values)
            require(matches(staged,setting),"Staged HD quality setting readback mismatch");
        require(regular_file(ini)&&file_sha(ini)==original_hash,"game.ini changed while configuring HD quality");
        require(MoveFileExW(staged.c_str(),ini.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0,
                "Cannot publish HD quality configuration");
        WritePrivateProfileStringW(nullptr,nullptr,nullptr,ini.c_str());
        for(const auto& setting:values)
            require(matches(ini,setting),"HD quality setting publication mismatch");
    }
    std::cout<<"hd_quality_ini="<<(changed?"updated":"unchanged")<<"\n";
    for(const auto& setting:values)
        std::cout<<"hd_quality_"<<setting.label<<"="<<std::stoi(std::wstring(setting.value))<<"\n";
    std::cout<<"hd_quality_engine_verified=0\nhd_quality_menu_locked=0\n";
}

// The original US 1.3 loader (0x823190) reads [KEYBOARD] values
// from Game.ini after copying the built-in defaults. Migrate the exact
// legacy profile, not individually matched keys of a custom profile.
static void migrate_legacy_keyboard(const fs::path& game) {
    using namespace keyboard_defaults_patch;
    const auto ini=game/L"game.ini";
    if(!regular_file(ini)){std::cout<<"keyboard_migration=no_ini\n";return;}
    std::array<int,19> effective{};
    const auto read_profile=[&](const fs::path& path) {
        std::array<int,19> values{};
        for(std::size_t i=0;i<values.size();++i)
            values[i]=static_cast<int>(GetPrivateProfileIntW(L"KEYBOARD",ini_keys[i],modern[i],path.c_str()));
        return values;
    };
    effective=read_profile(ini);
    const auto report=[&](const char* status,const std::array<int,19>& values) {
        std::cout<<"keyboard_migration="<<status<<" ids=";
        for(std::size_t i=0;i<values.size();++i)std::cout<<(i?",":"")<<values[i];
        std::cout<<"\n";
    };
    if(!legacy_profile(effective)){report("preserved",effective);return;}
    const auto original_hash=file_sha(ini);
    Stage stage(game);
    const auto staged=stage.path()/L"game.ini";
    fs::copy_file(ini,staged);
    require(file_sha(staged)==original_hash&&legacy_profile(read_profile(staged)),
            "Keyboard settings changed while staging migration");
    for(std::size_t i=0;i<modern.size();++i) {
        if(modern[i]==original[i])continue;
        const auto value=std::to_wstring(modern[i]);
        require(WritePrivateProfileStringW(L"KEYBOARD",ini_keys[i],value.c_str(),staged.c_str())!=0,
                "Cannot stage modern keyboard setting");
    }
    WritePrivateProfileStringW(nullptr,nullptr,nullptr,staged.c_str());
    const auto updated=read_profile(staged);
    require(std::equal(updated.begin(),updated.end(),modern.begin()),"Keyboard migration readback mismatch");
    require(regular_file(ini)&&file_sha(ini)==original_hash,"Game.ini changed during keyboard migration");
    // Never overwrite an earlier backup.
    const auto backup=game/L"game.ini.keyboard-legacy.bak";
    if(!fs::exists(backup)) {
        fs::copy_file(ini,backup);
        require(file_sha(backup)==original_hash,"Keyboard migration backup mismatch");
    }else {
        require(regular_file(backup)&&file_sha(backup)==original_hash,
                "Existing keyboard backup differs; original settings preserved");
    }
    require(MoveFileExW(staged.c_str(),ini.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0,
            "Cannot publish modern keyboard settings");
    WritePrivateProfileStringW(nullptr,nullptr,nullptr,ini.c_str());
    require(read_profile(ini)==updated,"Keyboard migration publication mismatch");
    report("legacy_converted",updated);
}
static int native_launch(launch_profiles::Profile profile,
                         launch_profiles::Variant variant=launch_profiles::Variant::normal,
                         bool diagnostics=true,bool notify_install_failure=false) {
    auto options=launch_profiles::make(profile,variant);
    const auto root=executable_dir(), game=root/L"game";
    bool global_font_gameplay=options.global_font_gameplay();
    require(!options.global_font_trial||options.font_reference,"Global font trial requires isolated reference mode");
    require(!global_font_gameplay||(!options.original_ui&&options.audio_fix&&(!options.force_classic||options.integrated)),"Global font gameplay trial requires mapped widescreen UI and audio fix");
    require(!options.font_reference||(options.hd&&options.ui_test&&(options.original_ui||options.global_font_trial)&&(!options.fov_trial||global_font_gameplay)&&(!options.integrated||global_font_gameplay)),"Font reference requires isolated typography or combined global menu trial");
    require(!options.integrated||global_font_gameplay,"Loading holds require the combined global font profile");
    const bool fresh=!occupied(game);
    if(fresh) {
        std::string reason;
        int status=1;
        try {
            status=logged_action("automatic-install",[&]{
                automatic_install();
                if(verify_installation(root,true,true)!=0)return 1;
                deploy_runtime(game,false);
                return 0;
            },true,true,notify_install_failure?&reason:nullptr);
        } catch(const std::exception& ex) {
            if(notify_install_failure)
                show_install_failure(dynamic_cast<const fs::filesystem_error*>(&ex)?
                    "Cannot create or write installation files. Check folder permissions.":ex.what());
            throw;
        }
        if(status!=0) {
            if(notify_install_failure)
                show_install_failure(reason.empty()?"Installation could not be completed.":reason);
            return status;
        }
        std::cout<<"automatic_install=completed\n";
    } else if(verify_installation(root,true,true)!=0)return 1;
    // Fresh installations were already fully verified before deploy_runtime.
    auto settings=read_graphics_settings(root);
    std::optional<hd_test::Size> desktop,modern_classic_target;
    if(options.standard) {
        DEVMODEW display{};display.dmSize=sizeof(display);
        require(EnumDisplaySettingsW(nullptr,ENUM_CURRENT_SETTINGS,&display)!=0,"Cannot read primary display mode");
        desktop=hd_test::Size{display.dmPelsWidth,display.dmPelsHeight};
        const auto selected_profile=graphics::standard_profile(settings.aspect,desktop->width,desktop->height);
        options=launch_profiles::resolve_standard(selected_profile==graphics::LaunchProfile::combined_widescreen);
        global_font_gameplay=options.global_font_gameplay();
        if(selected_profile==graphics::LaunchProfile::combined_widescreen) {
            std::cout<<"standard_launch_profile=combined_widescreen\n";
        } else {
            const bool fallback=selected_profile==graphics::LaunchProfile::classic_fallback;
            const auto render=fallback?graphics::RenderSize{1024,768}:
                graphics::classic_render_size(desktop->width,desktop->height);
            modern_classic_target=hd_test::Size{render.width,render.height};
            std::cout<<"standard_launch_profile="<<(fallback?"classic_fallback":
                selected_profile==graphics::LaunchProfile::classic_native?"classic_native":"classic_requested")<<"\n";
            if(fallback)
                std::cerr<<"Desktop dimensions outside the validated widescreen envelope; using the modernized 1024x768 4:3 profile.\n";
        }
    }
    // Apply the INI setting directly in both modernized aspect profiles.
    // Explicit native/reference launches retain their original timing.
    const unsigned fps_cap=options.integrated?settings.fps:0u;
    if(!fps_cap)std::cout<<"native_fps_cap=disabled timer=native reason="
        <<(settings.fps?"reference_profile":"ini_zero")<<"\n";
    const auto loading=options.integrated?read_loading_settings(root):loading_settings::Settings{};
    const auto vibration=options.integrated?read_vibration_setting(root):1u;
    if(options.integrated)std::cout<<"vibration_ini="<<vibration<<"\n";
    if(options.integrated)std::cout<<"loading_tips_duration_ms="<<loading.tips_ms<<"\nloading_wait_duration_ms="<<loading.wait_ms<<"\n";
    const bool classic=options.mode==NativeMode::borderless&&options.policy!=movie_fix::Policy::disabled&&
        (options.force_classic||(!options.font_reference&&settings.aspect==graphics::Aspect::classic));
    if(options.font_reference) {
        settings.aspect=classic?graphics::Aspect::classic:graphics::Aspect::automatic;
        std::cout<<"font_reference=1 scope="<<(global_font_gameplay?"global_font_gameplay":"native_ui_geometry")<<" profile="<<(classic?(modern_classic_target?"modern_classic":"1024x768"):"desktop")<<" typography=off\n";
    }
    if(classic) {
        require((!options.ui_test||options.font_reference)&&!options.fov_trial,"Classic reference mode excludes widescreen/UI typography trials; set AspectRatio=auto for those tests");
        settings.aspect=graphics::Aspect::classic;
        options.hd=true;
    }
    const auto window_aspect=classic?graphics::Aspect::classic:graphics::Aspect::automatic;
    report_graphics_plan(settings);
    std::optional<hd_test::Size> target;
    if(options.hd) {
        std::cout<<"hd_experiment_platform="<<(running_under_wine()?"wine":"windows_native")<<"\n";
        if(!desktop) {
            DEVMODEW display{};display.dmSize=sizeof(display);
            require(EnumDisplaySettingsW(nullptr,ENUM_CURRENT_SETTINGS,&display)!=0,"Cannot read primary display mode");
            desktop=hd_test::Size{display.dmPelsWidth,display.dmPelsHeight};
        }
        target=classic?modern_classic_target.value_or(hd_test::Size{1024,768}):*desktop;
        if(classic)std::cout<<"graphics_classic_reference="<<target->width<<"x"<<target->height
            <<"\ngraphics_classic_original_ui="<<(!options.integrated)
            <<"\ngraphics_classic_integrated="<<options.integrated<<"\n";
        require(hd_test::supported(*target),"HD experiment requires a primary display within 640x480..5120x2160");
        std::cout<<"hd_experiment=1\nhd_backbuffer_requested="<<target->width<<"x"<<target->height<<"\nhd_backbuffer_verified=0\n";
    }
    if(options.fov_trial) {
        require(target&&fov_test::eligible(int(target->width),int(target->height),settings.aspect),
                "FOV trial requires auto aspect and HD widescreen above 4:3 through 2.4:1");
    }
    if(!fresh)deploy_runtime(game);
    if(options.integrated)deploy_sdl3(game);
    auto exe=game/L"SpiderMan.exe";
    require(regular_file(exe) && file_sha(exe)==patch13::exe_sha,"US 1.3 game executable changed; launch refused");
    DerivedGameImage derived_image;
    const bool corrected=movie_fix::enabled(options.policy,running_under_wine(),options.hd);
    std::cout<<"movie_fix_policy="<<movie_fix::policy_name(options.policy)<<"\nmovie_fix_applied="<<corrected<<"\n";
    if(options.hd)std::cout<<"movie_fix_required_by_hd=1\n";
    std::cout<<"local_media_fix_requested="<<options.local_media<<"\n";
    if(corrected||options.audio_fix||options.local_media) {
        derived_image.prepare(exe,target,options,corrected,fps_cap);exe=derived_image.path();
    }
    if(options.integrated)migrate_legacy_keyboard(game);
    if(options.hd)configure_hd_quality(game);
    STARTUPINFOW startup{};startup.cb=sizeof(startup);
    PROCESS_INFORMATION process{};
    std::wstring command=L"\""+exe.wstring()+L"\"";
    command+=L" -w";
    SetProcessDPIAware();
    std::cout<<"launch_mode="<<(options.mode==NativeMode::windowed?"native_windowed":"native_borderless")
        <<"\nruntime_import_requested="<<(options.hd?1:0)<<"\n"
        <<"runtime_loaded_in_game="<<(options.hd?"not_observed":"0")<<"\n"
        <<"game_native_windowed_argument=1\ngraphics_aspect_applied=0\ngraphics_fps_cap_applied="<<(fps_cap?1:0)<<"\n";
    report_launch_environment();
    std::cout<<std::flush;
    std::optional<Stage> trace_stage;
    fs::path trace_file;
    if(launch_profiles::runtime_trace(options,diagnostics)) {
        trace_stage.emplace(root);
        trace_file=trace_stage->path()/L"movie-runtime.log";
        std::ofstream trace(trace_file,std::ios::binary);
        require(bool(trace),"Cannot create private movie trace");
        trace.close();
        require(bool(trace),"Cannot close private movie trace");
    }
    auto started=GetTickCount64();
    std::cout<<"game_launch_tick_ms="<<started<<"\n";
    BOOL created=FALSE;
    DWORD create_error=0;
    {
        std::optional<ChildTraceEnvironment> env,aspect_env,ui_env,loading_env,tip_duration_env,wait_duration_env,video_lock_env,sdl3_env,sdl3_menu_env,global_geometry_env,screenshot_env,vibration_ini_env,fps_limit_env;
        fps_limit_env.emplace(L"SPIDERMAN2K2FIX_FRAME_CAP",fps_cap?L"60":L"0");
        if(options.hd) {
            // Explicitly mask any inherited trace path when Log=0.
            env.emplace(L"SPIDERMAN2K2FIX_MOVIE_TRACE",trace_stage?trace_file.c_str():L"");
            const bool automatic=settings.aspect==graphics::Aspect::automatic;
            aspect_env.emplace(L"SPIDERMAN2K2FIX_MOVIE_ASPECT",automatic?L"auto":L"4:3");
            std::cout<<"movie_aspect_requested="<<(automatic?"auto":"4:3")<<"\n";
            if(options.ui_test)ui_env.emplace(L"SPIDERMAN2K2FIX_UI_MODE",options.original_ui?L"original":L"corrected");
            global_geometry_env.emplace(L"SPIDERMAN2K2FIX_GLOBAL_FONT_GEOMETRY",global_font_gameplay?L"on":L"off");
            if(global_font_gameplay)std::cout<<"global_font_gameplay=1 geometry_plans=read_only legacy_font_scaling=off\n";
            loading_env.emplace(L"SPIDERMAN2K2FIX_LOADING_TRIAL",options.integrated?L"on":L"off");
            video_lock_env.emplace(L"SPIDERMAN2K2FIX_VIDEO_LOCK_TRIAL",options.integrated?L"on":L"off");
            sdl3_env.emplace(L"SPIDERMAN2K2FIX_SDL3_TRIAL",options.integrated?L"on":L"off");
            sdl3_menu_env.emplace(L"SPIDERMAN2K2FIX_SDL3_MENU_TRIAL",options.integrated?L"on":L"off");
            if(options.integrated)std::cout<<"sdl3_runtime_trial=frontend_events native_mapping=isolated\n";
            if(options.integrated)std::cout<<"video_menu_lock_trial=1 visual_redesign=0\n";
            if(options.integrated) {
                screenshot_env.emplace(L"SPIDERMAN2K2FIX_SCREENSHOT_ROOT",root.c_str());
                vibration_ini_env.emplace(L"SPIDERMAN2K2FIX_VIBRATION_INI",(root/L"SpiderMan2k2Fix.ini").c_str());
                tip_duration_env.emplace(L"SPIDERMAN2K2FIX_LOADING_TIPS_MS",std::to_wstring(loading.tips_ms).c_str());
                wait_duration_env.emplace(L"SPIDERMAN2K2FIX_LOADING_WAIT_MS",std::to_wstring(loading.wait_ms).c_str());
            }
        }
        created=CreateProcessW(exe.c_str(),command.data(),nullptr,nullptr,FALSE,0,nullptr,game.c_str(),&startup,&process);
        if(!created)create_error=GetLastError();
    }
    if(!created) {
        std::cout<<"game_process_started=0\n";
        throw std::runtime_error("Cannot start original game; win32_error="+std::to_string(create_error));
    }
    CloseHandle(process.hThread);
    std::cout<<"game_process_started=1\n"<<std::flush;
    DWORD wait=WAIT_FAILED;
    observe_or_resize_game_window(process.hProcess,process.dwProcessId,options.mode,window_aspect);
    std::cout<<std::flush;
    wait=observe_game_lifetime(process.hProcess,process.dwProcessId,options.trace_audio,window_aspect,options.integrated&&options.hd&&options.ui_test&&options.global_font_trial);
    DWORD exit_code=0;
    const bool ok=wait==WAIT_OBJECT_0 && GetExitCodeProcess(process.hProcess,&exit_code);
    CloseHandle(process.hProcess);
    if(trace_stage&&wait==WAIT_OBJECT_0)merge_movie_trace(trace_file);
    require(ok,"Cannot read original game exit status");
    std::cout<<"game_exit_code="<<exit_code<<"\n"
             <<"game_elapsed_ms="<<(GetTickCount64()-started)<<"\n";
    return exit_code==0?0:1;
}

// The standard entry point selects its profile after installation and
// reading the user's INI. Explicit research commands retain their exact
// previous behavior. Standard launch does not enable the audio probe.
static int standard_launch(bool keyboard_probe=false,bool diagnostics=true,bool notify_install_failure=false) {
    ChildTraceEnvironment probe(L"SPIDERMAN2K2FIX_MENU_KEYBOARD_PROBE",keyboard_probe?L"on":L"off");
    return native_launch(launch_profiles::Profile::standard,launch_profiles::Variant::normal,diagnostics,notify_install_failure);
}

// Static PE32 import report. Never maps, loads or executes the inspected image.
class PeImports {
    std::vector<unsigned char> data;
    struct Section {U va,virtual_size,raw,size,flags;};
    std::vector<Section> sections;
    U headers=0, directory=0, directory_size=0, delay_directory=0,image_base=0;
    void bounds(U off,U count) const {
        require(off<=data.size() && count<=data.size()-off,"PE field outside file");
    }
    U u16(U off) const {bounds(off,2);return number16le(data.data()+off);}
    U u32(U off) const {bounds(off,4);return number32le(data.data()+off);}
    U raw(U rva,U count) const {
        require(rva<=0xffffffffULL && count<=0x100000000ULL-rva,"PE RVA overflow");
        if(rva<headers && count<=headers-rva){bounds(rva,count);return rva;}
        std::optional<U> offset;
        for(const auto& section:sections) {
            if(rva<section.va)continue;
            U delta=rva-section.va;
            if(delta>=std::max(section.virtual_size,section.size))continue;
            require(delta<=section.size && count<=section.size-delta,"PE RVA not backed by file data");
            require(!offset.has_value(),"Ambiguous PE RVA");
            offset=section.raw+delta;
        }
        require(offset.has_value(),"Unmapped PE RVA");
        bounds(*offset,count);return *offset;
    }
    std::string name(U rva) const {
        std::string result;
        for(U i=0;i<512;++i) {
            unsigned char c=data[static_cast<std::size_t>(raw(rva+i,1))];
            if(!c){require(!result.empty(),"Empty PE import name");return result;}
            require(c>=32 && c<127,"Invalid PE import name");
            result+=static_cast<char>(c);
        }
        throw std::runtime_error("Unterminated PE import name");
    }
public:
    explicit PeImports(const fs::path& path) {
        require(regular_file(path),"PE input must be a regular file");
        const auto size=fs::file_size(path);
        require(size>=64 && size<=64*1024*1024,"Unsupported PE file size");
        data.resize(static_cast<size_t>(size));
        std::ifstream in(path,std::ios::binary);
        in.read(reinterpret_cast<char*>(data.data()),static_cast<std::streamsize>(size));
        require(bool(in),"Cannot read PE file");
        require(u16(0)==0x5a4d,"Missing MZ signature");
        U pe=u32(60);
        require(pe>=64 && u32(pe)==0x4550 && u16(pe+4)==0x14c,"Expected x86 PE image");
        U count=u16(pe+6), optsize=u16(pe+20), opt=pe+24;
        require(count>0 && count<=96 && optsize>=112,"Invalid PE header dimensions");
        bounds(opt,optsize);
        require(u16(opt)==0x10b,"Expected PE32 optional header");
        headers=u32(opt+60);image_base=u32(opt+28);
        require(headers>=opt+optsize+count*40 && headers<=data.size(),"Invalid PE header size");
        U directories=u32(opt+92);
        require(directories<= (optsize-96)/8,"Truncated PE data directory");
        if(directories>1){directory=u32(opt+104);directory_size=u32(opt+108);}
        if(directories>13)delay_directory=u32(opt+96+13*8);
        for(U i=0;i<count;++i) {
            U off=opt+optsize+i*40;
            Section s{u32(off+12),u32(off+8),u32(off+20),u32(off+16),u32(off+36)};
            if(s.size)bounds(s.raw,s.size);
            require(s.va+std::max(s.size,s.virtual_size)<=0x100000000ULL,"PE section RVA overflow");
            sections.push_back(s);
        }
    }
    void report(std::ostream& out) const {
        out<<"pe_import_report_schema=1\nstatic_imports_only=1\ndelay_import_directory_present="<<(delay_directory!=0)<<"\n";
        U modules=0,symbols=0;
        bool d3d8=false,d3dcreate=false;
        if(directory || directory_size) {
            require(directory && directory_size>=20 && directory_size<=20*4096,"Invalid PE import directory");
            bool terminated=false;
            for(U pos=0;pos+20<=directory_size;pos+=20) {
                U off=raw(directory+pos,20);
                U lookup=u32(off),stamp=u32(off+4),forwarder=u32(off+8),dll=u32(off+12),iat=u32(off+16);
                if(!(lookup|stamp|forwarder|dll|iat)){terminated=true;break;}
                require(dll && iat,"Invalid PE import descriptor");
                auto module=name(dll);++modules;
                const bool graphics=upper(module)=="D3D8.DLL";
                d3d8=d3d8||graphics;
                out<<"module="<<module<<"\n";
                U table=lookup?lookup:iat;
                bool end=false;
                for(U i=0;i<65536;++i) {
                    U item=u32(raw(table+i*4,4));
                    if(!item){end=true;break;}
                    require(symbols<65536,"Too many PE import symbols");++symbols;
                    if(item&0x80000000ULL) {
                        require((item&0x7fff0000ULL)==0,"Invalid ordinal import");
                        out<<"  ordinal="<<(item&0xffff)<<"\n";
                    } else {
                        raw(item,2);
                        auto symbol=name(item+2);
                        d3dcreate=d3dcreate||(graphics&&symbol=="Direct3DCreate8");
                        out<<"  name="<<symbol<<"\n";
                    }
                }
                require(end,"Unterminated PE import table");
            }
            require(terminated,"Unterminated PE import descriptors");
        }
        out<<"import_modules="<<modules<<"\nimport_symbols="<<symbols
           <<"\nd3d8_static_import="<<d3d8<<"\ndirect3dcreate8_static_import="<<d3dcreate
           <<"\nresult=pe_import_report_ok\n";
    }

    // Byte-pattern candidates, not an instruction decoder. Exact reference
    // image only; never load it or read another process's memory.
    void report_audio_calls(std::ostream& out) const {
        std::map<U,std::string> slots,thunks;
        require(directory&&directory_size>=20&&directory_size<=20*4096,"Invalid audio import directory");
        bool terminated=false;
        for(U pos=0;pos+20<=directory_size;pos+=20) {
            U off=raw(directory+pos,20);
            U lookup=u32(off),stamp=u32(off+4),forwarder=u32(off+8),dll=u32(off+12),iat=u32(off+16);
            if(!(lookup|stamp|forwarder|dll|iat)){terminated=true;break;}
            require(dll&&iat,"Invalid PE import descriptor");
            auto module=upper(name(dll));
            if(module!="BINKW32.DLL"&&module!="DSOUND.DLL")continue;
            U table=lookup?lookup:iat;
            bool end=false;
            for(U i=0;i<65536;++i) {
                U item=u32(raw(table+i*4,4));
                if(!item){end=true;break;}
                std::string symbol;
                if(item&0x80000000ULL)symbol="ordinal_"+std::to_string(item&0xffff);
                else {raw(item,2);symbol=name(item+2);}
                U va=image_base+iat+i*4;
                require(va<=0xffffffffULL,"IAT VA overflow");
                slots.emplace(va,module+"!"+symbol);
                out<<"audio_import="<<module<<"!"<<symbol<<" iat_va=0x"<<std::hex<<va<<std::dec<<"\n";
            }
            require(end,"Unterminated audio import table");
        }
        require(terminated,"Unterminated PE import descriptors");
        // Find absolute indirect jump thunks first. Code section scanning
        // does not assume every byte is an instruction boundary.
        for(const auto& section:sections) {
            if(!(section.flags&0x20000000ULL))continue;
            const U n=std::min(section.size,section.virtual_size);
            for(U i=0;i+6<=n;++i) {
                const auto off=static_cast<std::size_t>(section.raw+i); // section bounds checked at load
                if(data[off]!=0xff||data[off+1]!=0x25)continue;
                auto it=slots.find(u32(off+2));
                if(it!=slots.end())thunks.emplace(image_base+section.va+i,it->second);
            }
        }
        unsigned candidates=0,reported=0;
        constexpr unsigned limit=4096;
        for(const auto& section:sections) {
            if(!(section.flags&0x20000000ULL))continue;
            const U n=std::min(section.size,section.virtual_size);
            for(U i=0;i+5<=n;++i) {
                const auto off=static_cast<std::size_t>(section.raw+i); // section bounds checked at load
                const U va=image_base+section.va+i;
                const std::string* symbol=nullptr;
                const char* kind=nullptr;
                if(i+6<=n&&data[off]==0xff&&(data[off+1]==0x15||data[off+1]==0x25)) {
                    auto it=slots.find(u32(off+2));
                    if(it!=slots.end()){symbol=&it->second;kind=data[off+1]==0x15?"indirect_call":"indirect_jump";}
                } else if(data[off]==0xe8||data[off]==0xe9) {
                    const U target=(va+5+u32(off+1))&0xffffffffULL;
                    auto it=thunks.find(target);
                    if(it!=thunks.end()){symbol=&it->second;kind=data[off]==0xe8?"relative_call_to_thunk":"relative_jump_to_thunk";}
                }
                if(!symbol)continue;
                ++candidates;
                if(reported>=limit)continue;
                ++reported;
                out<<"audio_call_candidate="<<*symbol<<" kind="<<kind
                   <<" va=0x"<<std::hex<<va<<" file_offset=0x"<<off<<std::dec<<"\n";
            }
        }
        out<<"audio_import_slots="<<slots.size()<<"\naudio_jump_thunks="<<thunks.size()
           <<"\naudio_candidates="<<candidates<<"\naudio_candidates_reported="<<reported
           <<"\naudio_candidates_truncated="<<(candidates>reported)
           <<"\naudio_call_scan_method=byte_pattern_not_disassembly\n";
    }

};
static int inspect_imports(const fs::path& path) {
    require(regular_file(path),"PE input must be a regular file");
    require(fs::file_size(path)<=64*1024*1024,"PE input too large");
    const auto hash=file_sha(path);
    PeImports pe(path);
    require(file_sha(path)==hash,"PE input changed during inspection");
    std::cout<<"executable_sha256="<<hash<<"\nexecutable_profile="<<profile(hash)<<"\n";
    pe.report(std::cout);
    return 0;
}
static int inspect_menu_resources(const std::vector<fs::path>& paths) {
    std::cout<<"menu_resource_scan_schema=1\nscan_mode=literal_ascii_read_only\ngame_process_started=0\n";
    for(std::size_t i=0;i<paths.size();++i) {
        const auto& path=paths[i];
        require(regular_file(path),"Menu resource input must be a regular file");
        const auto size=fs::file_size(path);
        require(size<=menu_resources::max_bytes,"Menu resource input exceeds scan limit");
        std::ifstream in(path,std::ios::binary);
        require(bool(in),"Cannot open menu resource");
        const auto report=menu_resources::scan(in);
        require(report.bytes==size&&fs::file_size(path)==size,"Resource size changed during scan");
        std::cout<<"package_index="<<i+1<<" name="<<path.filename().u8string()<<" bytes="<<report.bytes<<"\n";
        for(std::size_t j=0;j<menu_resources::markers.size();++j) {
            const auto& hit=report.hits[j];
            std::cout<<"marker="<<menu_resources::markers[j]<<" count="<<hit.count<<" offsets=";
            for(std::size_t k=0;k<hit.stored;++k)std::cout<<(k?",":"")<<hit.first[k];
            std::cout<<"\n";
        }
    }
    std::cout<<"scan_complete=1\nabsence_is_not_proof=1\n";
    return 0;
}
static int inspect_script_index(const fs::path& data) {
    safe_directory(data);
    std::cout<<"script_index_schema=1\nmode=read_only_metadata\ngame_process_started=0\n";
    std::vector<fs::path> paths;
    for(const auto& dir:{data,data/L"bonus",data/L"levels"}) {
        if(!fs::exists(dir))continue;
        safe_directory(dir);
        for(const auto& item:fs::directory_iterator(dir))
            if(upper(item.path().extension().u8string())==".PKG"&&regular_file(item.path()))paths.push_back(item.path());
    }
    std::sort(paths.begin(),paths.end());
    require(!paths.empty()&&paths.size()<=512,"Unexpected package count");
    unsigned supported=0,failed=0,found=0;
    for(const auto& path:paths) {
        const auto label=path.lexically_relative(data).generic_u8string();
        try {
            const auto size=fs::file_size(path);
            std::ifstream in(path,std::ios::binary);
            require(bool(in),"Cannot open package");
            const auto entries=script_index::index(in,size);
            ++supported;
            unsigned scripts=0;
            for(const auto& e:entries) {
                if(!script_index::suffix(e.name,".sx")&&!script_index::suffix(e.name,".sxl")&&!script_index::suffix(e.name,".scn"))continue;
                std::cout<<"resource package="<<label<<" entry="<<e.name<<" offset="<<e.offset<<" size="<<e.size<<"\n";
                if(!script_index::suffix(e.name,".sx"))continue;
                ++scripts;
                try {
                    require(e.size<=8*1024*1024,"SX exceeds metadata limit");
                    std::string bytes(static_cast<std::size_t>(e.size),'\0');
                    script_index::read_at(in,e.offset,bytes.data(),bytes.size());
                    const auto desc=script_index::describe(bytes);
                    std::cout<<"sx package="<<label<<" entry="<<e.name<<" strings="<<desc.strings<<" objects="<<desc.objects
                             <<" pause_object="<<desc.pause_object<<" pause_literal="<<desc.pause_literal<<"\n";
                    if(desc.pause_object)++found;
                }catch(const std::exception& e){++failed;std::cout<<"sx_error package="<<label<<" reason="<<e.what()<<"\n";}
            }
            std::cout<<"package_index_ok="<<label<<" entries="<<entries.size()<<" sx_count="<<scripts<<"\n";
        }catch(const std::exception& e){++failed;std::cout<<"package_index_error="<<label<<" reason="<<e.what()<<"\n";}
    }
    std::cout<<"packages="<<paths.size()<<" supported_indexes="<<supported<<" errors="<<failed
             <<" pause_object_matches="<<found<<"\nscan_complete=1\nabsence_is_not_proof=1\n";
    return failed?1:0;
}
static int inspect_audio_calls() {
    const auto path=executable_dir()/L"game"/L"SpiderMan.exe";
    require(regular_file(path)&&fs::file_size(path)==movie_fix::image_size&&
            file_sha(path)==patch13::exe_sha,"Audio call scan requires original US 1.3");
    PeImports pe(path);
    require(file_sha(path)==patch13::exe_sha,"PE input changed during inspection");
    std::cout<<"audio_call_scan_schema=1\nexecutable_profile=PC-US-1.3\n"
             <<"executable_sha256="<<patch13::exe_sha<<"\ngame_process_started=0\n";
    pe.report_audio_calls(std::cout);
    return 0;
}
// Isolated decoder probe. Only the exact original Bink DLL and known movie
// are accepted. No game execution, D3D surface, replacement DLL or image dump.
static int probe_bink_cpu() {
    const auto game=executable_dir()/L"game";
    safe_directory(game);safe_directory(game/L"movies");
    const auto dll=game/L"binkw32.dll", movie=game/L"movies"/L"Treyarch.bik";
    require(regular_file(dll) && fs::file_size(dll)==310835 &&
        file_sha(dll)=="bd0a03a8b98534148fd2918d1ec3bddbf5f2d873495935f21c78450842e341bb",
        "Bink probe requires the original US DLL");
    require(regular_file(movie) && fs::file_size(movie)==3760156 &&
        file_sha(movie)=="f6450a3effac6bc228706a046195d7bd24174739eb96e1fe11510a7bd2ab1bb4",
        "Bink probe requires original movies/Treyarch.bik");
    struct RestoreDirectory {
        fs::path old=fs::current_path();
        ~RestoreDirectory(){std::error_code ec;fs::current_path(old,ec);}
    } restore;
    fs::current_path(game);
    struct Module {
        HMODULE handle;
        ~Module(){if(handle)FreeLibrary(handle);}
    } module{LoadLibraryExW(dll.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32)};
    require(module.handle!=nullptr,"Cannot load original Bink DLL");
    using Open=void* (WINAPI*)(const char*,unsigned);
    using Close=void (WINAPI*)(void*);
    using DoFrame=int (WINAPI*)(void*);
    using NextFrame=void (WINAPI*)(void*);
    using Copy=int (WINAPI*)(void*,void*,int,unsigned,unsigned,unsigned,unsigned);
    using Sound=int (WINAPI*)(void*,int);
    auto open=reinterpret_cast<Open>(GetProcAddress(module.handle,"_BinkOpen@8"));
    auto close=reinterpret_cast<Close>(GetProcAddress(module.handle,"_BinkClose@4"));
    auto decode=reinterpret_cast<DoFrame>(GetProcAddress(module.handle,"_BinkDoFrame@4"));
    auto next=reinterpret_cast<NextFrame>(GetProcAddress(module.handle,"_BinkNextFrame@4"));
    auto copy=reinterpret_cast<Copy>(GetProcAddress(module.handle,"_BinkCopyToBuffer@28"));
    auto sound=reinterpret_cast<Sound>(GetProcAddress(module.handle,"_BinkSetSoundOnOff@8"));
    require(open && close && decode && next && copy && sound,"Original Bink ABI missing");
    // BinkDX8SurfaceType in the pinned DLL maps D3DFMT_X8R8G8B8 (22) to 9.
    constexpr unsigned width=640,height=427,frames=314,pitch=1024*4,surface_height=512,format=9;
    std::cout<<"bink_cpu_probe=1\nbink_movie=Treyarch.bik\nbink_output_format="<<format
             <<"\nbink_output_pitch="<<pitch<<"\nbink_output_height="<<surface_height
             <<"\nbink_audio_enabled=0\nbink_d3d_used=0\n"<<std::flush;
    for(bool game_order:{false,true}) {
        struct Movie {
            void* handle;
            Close close;
            ~Movie(){if(handle)close(handle);}
        } clip{open("movies\\Treyarch.bik",0),close};
        require(clip.handle!=nullptr,"BinkOpen failed");
        sound(clip.handle,0);
        std::vector<unsigned char> pixels(size_t(pitch)*surface_height+64,0);
        std::fill(pixels.end()-64,pixels.end(),static_cast<unsigned char>(0xa5));
        unsigned visible_frames=0,max_nonblack=0;
        std::cout<<"bink_order="<<(game_order?"decode-next-copy":"decode-copy-next")<<"\n"<<std::flush;
        for(unsigned i=1;i<=frames;++i) {
            const int decode_result=decode(clip.handle);
            if(game_order)next(clip.handle);
            const int copy_result=copy(clip.handle,pixels.data(),pitch,surface_height,0,0,format);
            require(std::all_of(pixels.end()-64,pixels.end(),[](unsigned char v){return v==0xa5;}),
                    "Bink output guard changed");
            unsigned nonblack=0,peak=0;
            for(unsigned y=0;y<height;++y)for(unsigned x=0;x<width;++x) {
                const auto* px=pixels.data()+size_t(y)*pitch+x*4;
                const unsigned v=std::max<unsigned>(px[0],std::max<unsigned>(px[1],px[2]));
                if(v>16)++nonblack;
                peak=std::max(peak,v);
            }
            if(nonblack)++visible_frames;
            max_nonblack=std::max(max_nonblack,nonblack);
            if(i==1||i==30||i==60||i==90||i==120||i==150||i==180||i==210||i==240||i==270||i==300||i==frames)
                std::cout<<"bink_frame="<<i<<" nonblack_pixels="<<nonblack<<" peak_rgb="<<peak
                         <<" decode_result="<<decode_result<<" copy_result="<<copy_result<<"\n"<<std::flush;
            if(!game_order)next(clip.handle);
        }
        std::cout<<"bink_frames_tested="<<frames<<"\nbink_visible_frames="<<visible_frames
                 <<"\nbink_max_nonblack_pixels="<<max_nonblack<<"\n"<<std::flush;
    }
    std::cout<<"bink_cpu_probe_result=completed\n";
    return 0;
}


struct HotplugDevices {
    std::array<GUID,64> ids{};
    unsigned count=0;
    bool truncated=false;
};
static BOOL CALLBACK hotplug_enum_callback(const DIDEVICEINSTANCEW* instance,void* context) {
    auto& devices=*static_cast<HotplugDevices*>(context);
    if(devices.count==devices.ids.size()){devices.truncated=true;return DIENUM_STOP;}
    devices.ids[devices.count++]=instance->guidInstance;
    return DIENUM_CONTINUE;
}

// Standalone DirectInput8 device-lifetime observation. No original game or
// input-state capture; this is not a reproduction of the engine's input loop.
static int probe_controller_hotplug() {
    struct Module {
        HMODULE h;
        ~Module(){if(h)FreeLibrary(h);}
    } module{LoadLibraryExW(L"dinput8.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32)};
    require(module.h!=nullptr,"System DirectInput8 unavailable");
    using Factory=HRESULT (WINAPI*)(HINSTANCE,DWORD,REFIID,LPVOID*,LPUNKNOWN);
    auto create=reinterpret_cast<Factory>(GetProcAddress(module.h,"DirectInput8Create"));
    require(create!=nullptr,"DirectInput8Create unavailable");
    const GUID iid={0xbf798031,0x483a,0x4da2,{0xaa,0x99,0x5d,0x64,0xed,0x36,0x97,0x00}};
    struct Input {
        IDirectInput8W* p=nullptr;
        ~Input(){if(p)p->Release();}
    } input;
    const HRESULT init=create(GetModuleHandleW(nullptr),DIRECTINPUT_VERSION,iid,
        reinterpret_cast<void**>(&input.p),nullptr);
    std::cout<<"controller_probe=directinput8_device_lifetime\n"
             <<"game_process_started=0\ninput_state_captured=0\n"
             <<"factory_hr=0x"<<std::hex<<static_cast<unsigned long>(init)<<std::dec<<"\n";
    require(SUCCEEDED(init)&&input.p,"DirectInput8Create failed");
    struct HeldDevice {
        IDirectInputDevice8W* p=nullptr;
        ~HeldDevice(){if(p)p->Release();}
    } held;
    GUID tracked{};
    bool tracking=false,was_attached=false,saw_detach=false,saw_return=false;
    unsigned enumerations=0,errors=0;
    const auto start=GetTickCount64();
    std::cout<<"Connect one controller, disconnect it, then reconnect it. Test lasts 45 seconds.\n"<<std::flush;
    while(GetTickCount64()-start<45000) {
        HotplugDevices devices;
        // A noncapturing lambda may use the wrong calling convention on x86.
        const HRESULT en=input.p->EnumDevices(DI8DEVCLASS_GAMECTRL,
            hotplug_enum_callback,&devices,DIEDFL_ATTACHEDONLY);
        ++enumerations;
        if(FAILED(en))++errors;
        if(!tracking&&SUCCEEDED(en)&&devices.count) {
            tracked=devices.ids[0];
            const HRESULT hr=input.p->CreateDevice(tracked,&held.p,nullptr);
            std::cout<<"initial_create_hr=0x"<<std::hex<<static_cast<unsigned long>(hr)<<std::dec<<"\n";
            if(SUCCEEDED(hr)&&held.p){tracking=true;was_attached=true;}
            else ++errors;
        }
        bool attached=false;
        if(tracking&&SUCCEEDED(en)&&!devices.truncated) {
            for(unsigned i=0;i<devices.count;++i)
                if(IsEqualGUID(devices.ids[i],tracked))attached=true;
            if(was_attached&&!attached)saw_detach=true;
            if(!was_attached&&attached&&saw_detach)saw_return=true;
            was_attached=attached;
        }
        std::cout<<"sample_ms="<<GetTickCount64()-start
                 <<" enum_hr=0x"<<std::hex<<static_cast<unsigned long>(en)<<std::dec
                 <<" attached_count="<<devices.count<<" enum_truncated="<<devices.truncated;
        if(tracking) {
            DIDEVCAPS caps{};caps.dwSize=sizeof(caps);
            const HRESULT status=input.p->GetDeviceStatus(tracked);
            const HRESULT cap=held.p->GetCapabilities(&caps);
            std::cout<<" tracked_present="<<(SUCCEEDED(en)&&!devices.truncated?(attached?1:0):-1)
                     <<" device_status_hr=0x"<<std::hex<<static_cast<unsigned long>(status)
                     <<" held_caps_hr=0x"<<static_cast<unsigned long>(cap)<<std::dec;
        }
        std::cout<<"\n"<<std::flush;
        Sleep(500);
    }
    std::cout<<"tracked_device="<<tracking<<" detach_observed="<<saw_detach
             <<" same_guid_return_observed="<<saw_return
             <<" enumerations="<<enumerations<<" enumeration_or_create_errors="<<errors
             <<"\ncontroller_probe_result=completed\n";
    return 0;
}

static void identify(const fs::path& path) {
    auto hash=file_sha(path);
    std::cout<<"executable_sha256="<<hash<<"\nexecutable_profile="<<profile(hash)<<"\n";
}
#endif
#ifdef _WIN32
static bool runtime_log_enabled() {
    const auto ini=executable_dir()/L"SpiderMan2k2Fix.ini";
    if(!regular_file(ini))return false;
    return GetPrivateProfileIntW(L"Debug",L"Log",0,ini.c_str())==1;
}
#endif
static int run(const std::vector<fs::path>& args) {
    try {
        if(args.size()==2 && args[1]=="--version") {
            std::cout<<"SpiderMan2k2Fix "<<SPIDERMAN2K2FIX_VERSION<<"\n";return 0;
        }
        if(args.size()==2 && args[1]=="--license") {
            for (const char* chunk : project_license::chunks) std::cout << chunk;
            return 0;
        }
        if(args.size()==2 && args[1]=="--help") {
            std::cout<<"SpiderMan2k2Fix "<<SPIDERMAN2K2FIX_VERSION<<"\n--version\n--license\n--inspect-cd [image-or-directory ...]\n--inspect-disc <image>\n--list-disc <image>\n--plan-install [image1 image2]\n--identify-exe <file>\n--inspect-imports [file]\n--install-only [image1 image2 new-directory]\n--verify\n--diagnose-launch\n--diagnose-media\n--audit-cd2-resources [image]\n--launch-windowed\n--launch-borderless\n--launch-standard-test\n--launch-movie-fix\n--launch-original\n--launch-hd\n--launch-classic\n--diagnose-font-reference [--classic]\n--launch-global-font-test [--classic]\n--launch-global-font-ui-test\n--launch-global-font-gameplay-test\n--launch-global-font-sdl3-test\n--launch-ui-test [--original-ui]\n--launch-fov-test [--original-ui]\n--diagnose-graphics\n--probe-d3d8\n--probe-bink-cpu\n--probe-movie-copy\n--probe-movie-scale\n--probe-audio-focus\n--diagnose-audio [--hd]\n--launch-audio-fix [--hd]\n--inspect-audio-calls\n--inspect-menu-resources [package]\n--inspect-script-index\n--probe-controller-hotplug\n--probe-sdl3\n--runtime-check\n(no arguments: install if absent, verify, select standard borderless profile)\n";return 0;
        }
        if(args.size()==3 && args[1]=="--inspect-disc") inspect(args[2]);
        else if(args.size()==3 && args[1]=="--list-disc") list_disc(args[2]);
        else if(args.size()==4 && args[1]=="--plan-install") plan(args[2],args[3]);
#ifdef _WIN32
        else if(args.size()==1) {
            const bool diagnostics=runtime_log_enabled();
            const bool notify_install_failure=interactive_install_dialog();
            return logged_action("native-launch",[=]{return standard_launch(false,diagnostics,notify_install_failure);},false,diagnostics);
        }
        else if((args.size()==2 || args.size()==3) && args[1]=="--inspect-imports") return logged_action("inspect-imports",[&]{return inspect_imports(args.size()==3?args[2]:executable_dir()/L"game"/L"SpiderMan.exe");});
        else if(args.size()==2&&args[1]=="--inspect-script-index") return logged_action("inspect-script-index",[]{return inspect_script_index(executable_dir()/L"game"/L"data");});
        else if((args.size()==2||args.size()==3)&&args[1]=="--inspect-menu-resources") return logged_action("inspect-menu-resources",[&]{
            if(args.size()==3)return inspect_menu_resources({args[2]});
            const auto data=executable_dir()/L"game"/L"data";
            return inspect_menu_resources({data/L"COMMON.pkg",data/L"bonus"/L"MENU.pkg"});
        });
        else if(args.size()==2 && args[1]=="--inspect-audio-calls") return logged_action("inspect-audio-calls",[]{return inspect_audio_calls();});
        else if(args.size()==2 && (args[1]=="--probe-sdl3"||args[1]=="--probe-sdl3-smoke"))
            return logged_action("probe-sdl3",[&]{return probe_sdl3(args[1]=="--probe-sdl3-smoke");});
        else if(args.size()==2 && args[1]=="--probe-controller-hotplug") return logged_action("probe-controller-hotplug",[]{return probe_controller_hotplug();});
        else if(args.size()==2 && args[1]=="--probe-audio-focus") return logged_action("probe-audio-focus",[]{return run_audio_focus_probe();});
        else if(args.size()==2 && args[1]=="--probe-movie-scale") return logged_action("probe-movie-scale",[]{return run_d3d8_movie_scale_probe();});
        else if(args.size()==2 && args[1]=="--probe-movie-copy") return logged_action("probe-movie-copy",[]{return run_d3d8_movie_copy_probe();});
        else if(args.size()==2 && args[1]=="--probe-bink-cpu") return logged_action("probe-bink-cpu",[]{return probe_bink_cpu();});
        else if(args.size()==2 && args[1]=="--probe-d3d8") return logged_action("probe-d3d8",[]{return run_d3d8_probe(read_graphics_settings(executable_dir()));});
        else if(args.size()==2 && args[1]=="--diagnose-graphics") return logged_action("diagnose-graphics",[]{return diagnose_graphics();});
        else if((args.size()==2 || (args.size()==3 && args[2]=="--hd")) && args[1]=="--diagnose-audio") return logged_action("diagnose-audio",[&]{return native_launch(launch_profiles::Profile::audio_diagnostic,args.size()==3?launch_profiles::Variant::hd:launch_profiles::Variant::normal);});
        else if((args.size()==2 || (args.size()==3 && args[2]=="--hd")) && args[1]=="--launch-audio-fix") return logged_action("launch-audio-fix",[&]{return native_launch(launch_profiles::Profile::audio_fix,args.size()==3?launch_profiles::Variant::hd:launch_profiles::Variant::normal);});
        else if(args.size()==2 && args[1]=="--launch-windowed") return logged_action("launch-windowed",[]{return native_launch(launch_profiles::Profile::windowed);},false,runtime_log_enabled());
        else if(args.size()==2 && args[1]=="--launch-movie-fix") return logged_action("launch-movie-fix",[]{return native_launch(launch_profiles::Profile::forced_movie);});
        else if((args.size()==2||(args.size()==3&&args[2]=="--original-ui")) && args[1]=="--launch-fov-test") return logged_action("launch-fov-test",[&]{return native_launch(launch_profiles::Profile::fov_reference,args.size()==3?launch_profiles::Variant::original_ui:launch_profiles::Variant::normal);});
        else if((args.size()==2||(args.size()==3&&args[2]=="--original-ui")) && args[1]=="--launch-ui-test") return logged_action("launch-ui-test",[&]{return native_launch(launch_profiles::Profile::ui_reference,args.size()==3?launch_profiles::Variant::original_ui:launch_profiles::Variant::normal);});
        else if(args.size()==2&&args[1]=="--launch-global-font-sdl3-test") return logged_action("launch-global-font-sdl3-test",[]{return native_launch(launch_profiles::Profile::combined_reference);});
        else if(args.size()==2&&args[1]=="--launch-global-font-gameplay-test") return logged_action("launch-global-font-gameplay-test",[]{return native_launch(launch_profiles::Profile::gameplay_reference);});
        else if(args.size()==2&&args[1]=="--launch-global-font-ui-test") return logged_action("launch-global-font-ui-test",[]{return native_launch(launch_profiles::Profile::font_ui_reference);});
        else if((args.size()==2||(args.size()==3&&args[2]=="--classic"))&&args[1]=="--launch-global-font-test") return logged_action("launch-global-font-test",[&]{return native_launch(launch_profiles::Profile::font_native_reference,args.size()==3?launch_profiles::Variant::classic:launch_profiles::Variant::normal);});
        else if((args.size()==2||(args.size()==3&&args[2]=="--classic"))&&args[1]=="--diagnose-font-reference") return logged_action("diagnose-font-reference",[&]{return native_launch(launch_profiles::Profile::native_reference,args.size()==3?launch_profiles::Variant::classic:launch_profiles::Variant::normal);});
        else if(args.size()==2 && args[1]=="--launch-classic") return logged_action("launch-classic",[]{return native_launch(launch_profiles::Profile::classic_reference);});
        else if(args.size()==2 && args[1]=="--launch-hd") return logged_action("launch-hd",[]{return native_launch(launch_profiles::Profile::hd_reference);});
        else if(args.size()==2 && args[1]=="--launch-original") return logged_action("launch-original",[]{return native_launch(launch_profiles::Profile::original);});
        else if(args.size()==2&&args[1]=="--launch-standard-test") return logged_action("launch-standard-test",[]{return standard_launch(true);});
        else if(args.size()==2 && args[1]=="--launch-borderless") {
            const bool diagnostics=runtime_log_enabled();
            return logged_action("launch-borderless",[=]{return standard_launch(false,diagnostics);},false,diagnostics);
        }
        else if((args.size()==2 || args.size()==3) && args[1]=="--audit-cd2-resources")
            return logged_action("audit-cd2-resources",[&]{return audit_cd2_resources(args.size()==3?args[2]:discover_pair(executable_dir()).second);});
        else if(args.size()==2 && args[1]=="--diagnose-media") return logged_action("diagnose-media",[]{return diagnose_media();});
        else if(args.size()==2 && args[1]=="--diagnose-launch") return logged_action("diagnose-launch",[]{return diagnose_launch();});
        else if(args.size()==2 && args[1]=="--runtime-check") return logged_action("runtime-check",[]{return runtime_check();});
        else if(args.size()==2 && args[1]=="--plan-install") automatic_plan();
        else if(args.size()==2 && args[1]=="--install-only") return logged_action("install-only",[]{automatic_install();return 0;},true);
        else if(args.size()==2 && args[1]=="--verify") return logged_action("verify",[]{return verify_installation(executable_dir());});
        else if(args.size()>=2 && args[1]=="--inspect-cd") return inspect_cd(args);
        else if(args.size()==3 && args[1]=="--identify-exe") identify(args[2]);
        else if(args.size()==5 && args[1]=="--install-only") return logged_action("install-only-explicit",[&]{extract(args[2],args[3],args[4],reference_sha,false);return 0;},true);
        // Explicit research-only extraction with a caller-provided digest. Never patches or launches.
        else if((args.size()==6 || (args.size()==7 && args[6]=="--portable")) && args[1]=="--research-extract") extract(args[2],args[3],args[4],args[5].u8string(),true,args.size()==7);
#endif
        else throw std::runtime_error("Invalid arguments; use --help");
        return 0;
    } catch (const std::exception& e) {std::cerr<<"SpiderMan2k2Fix: "<<e.what()<<"\n";return 1;}
}
#ifdef _WIN32
int wmain(int argc,wchar_t** argv) {std::vector<fs::path> args;for(int i=0;i<argc;++i) args.emplace_back(argv[i]);return run(args);}
#else
int main(int argc,char** argv) {std::vector<fs::path> args;for(int i=0;i<argc;++i) args.emplace_back(argv[i]);return run(args);}
#endif
