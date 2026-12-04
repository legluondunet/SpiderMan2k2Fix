#pragma once
#include <array>
#include <cstdint>
#include <istream>
#include <stdexcept>
#include <string>
#include <vector>
#include <set>
#include <sstream>
namespace script_index {
struct Entry {std::string name;std::uint64_t offset,size;};
inline std::uint32_t le(const unsigned char* p) {
    return std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|
           (std::uint32_t(p[2])<<16)|(std::uint32_t(p[3])<<24);
}
inline void need(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
inline std::string lower(std::string s){
    for(auto& c:s)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
    return s;
}
inline void read_at(std::istream& in,std::uint64_t pos,char* dst,std::size_t n) {
    in.clear();in.seekg(static_cast<std::streamoff>(pos));
    need(bool(in),"seek failed");in.read(dst,static_cast<std::streamsize>(n));
    need(bool(in)&&std::size_t(in.gcount())==n,"short read");
}
// Only the observed v8 contiguous layout. Unsupported layouts are reported,
// never silently interpreted or treated as a negative script result.
inline std::vector<Entry> index(std::istream& in,std::uint64_t bytes) {
    need(bytes>=12&&bytes<=512ull*1024*1024,"unsupported package size");
    std::array<unsigned char,12> h{};
    read_at(in,0,reinterpret_cast<char*>(h.data()),h.size());
    const auto version=le(h.data()),count=le(h.data()+4),payload=le(h.data()+8);
    need(version==8&&count>0&&count<=65536&&payload<=bytes,"unsupported package header");
    const auto base=bytes-payload,table_size=std::uint64_t(count)*48;
    need(base>=12+table_size,"invalid index extent");
    std::vector<Entry> out;out.reserve(count);
    std::set<std::string> names;
    std::uint64_t expected=0;
    for(std::uint32_t i=0;i<count;++i) {
        std::array<unsigned char,48> row{};
        read_at(in,base-table_size+std::uint64_t(i)*48,reinterpret_cast<char*>(row.data()),row.size());
        std::size_t n=0;while(n<40&&row[n])++n;
        need(n>0&&n<40,"invalid package entry name");
        for(std::size_t j=0;j<n;++j)need(row[j]>=32&&row[j]<127,"invalid package entry character");
        std::string name(reinterpret_cast<const char*>(row.data()),n);
        const auto size=le(row.data()+40),offset=le(row.data()+44);
        need(offset==expected&&std::uint64_t(size)<=payload-expected,"unsupported payload layout");
        need(names.insert(lower(name)).second,"duplicate entry name");
        out.push_back({name,base+offset,size});expected+=size;
    }
    need(expected==payload,"incomplete payload coverage");return out;
}
inline bool suffix(const std::string& n,const std::string& ext) {
    return n.size()>=ext.size()&&lower(n.substr(n.size()-ext.size()))==ext;
}
struct Summary {std::size_t strings=0,objects=0;bool pause_object=false,pause_literal=false;};
inline std::uint64_t number(const std::string& line) {
    need(!line.empty()&&line.size()<=9,"invalid numeric descriptor");
    std::uint64_t n=0;for(char c:line){need(c>='0'&&c<='9',"invalid numeric descriptor");n=n*10+unsigned(c-'0');}return n;
}
inline Summary describe(const std::string& bytes) {
    std::istringstream in(bytes);std::string line;
    auto next=[&](){need(bool(std::getline(in,line)),"truncated SX");if(!line.empty()&&line.back()=='\r')line.pop_back();return line;};
    need(next()=="strngtbl","unsupported SX header");
    auto n=number(next());need(n<=100000,"string table too large");
    std::vector<std::string> strings;strings.reserve(static_cast<std::size_t>(n));
    Summary result;result.strings=static_cast<std::size_t>(n);
    for(std::uint64_t i=0;i<n;++i) {
        auto q=next();need(q.size()>=2&&q.front()=='"'&&q.back()=='"',"unsupported SX string");
        q=lower(q.substr(1,q.size()-2));if(q.find("pause_menu")!=std::string::npos)result.pause_literal=true;
        strings.push_back(q);
    }
    need(next()=="scrobjs","missing SX object table");
    while(std::getline(in,line)) {
        if(!line.empty()&&line.back()=='\r')line.pop_back();
        if(line!="scrobj")continue;
        const auto id=number(next());need(id<strings.size(),"invalid object name index");
        ++result.objects;
        if(strings[static_cast<std::size_t>(id)]=="pause_menu")result.pause_object=true;
    }
    return result;
}
}
