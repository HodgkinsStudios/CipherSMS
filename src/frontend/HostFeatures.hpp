#pragma once
#include "ciphersms/ciphersms.h"
#include <zlib.h>
#include <algorithm>
#include <cstdlib>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <deque>
#include <unistd.h>
namespace smsui {
namespace fs=std::filesystem;
using Bytes=std::vector<uint8_t>;
inline Bytes read(const fs::path& p,size_t limit=64*1024*1024){
    std::error_code ec; auto n=fs::file_size(p,ec); if(ec||!n||n>limit)return {};
    Bytes b(static_cast<size_t>(n));std::ifstream f(p,std::ios::binary);if(!f.read(reinterpret_cast<char*>(b.data()),b.size()))return {};return b;
}
inline bool atomicWrite(const fs::path& p,const Bytes& b){
    std::error_code ec;fs::create_directories(p.parent_path(),ec);if(ec)return false;
    std::string tmp=p.string()+".tmp-XXXXXX";int fd=mkstemp(tmp.data());if(fd<0)return false;
    FILE* f=fdopen(fd,"wb");bool ok=false;if(f){bool written=fwrite(b.data(),1,b.size(),f)==b.size();bool flushed=fflush(f)==0;bool closed=fclose(f)==0;ok=written&&flushed&&closed;}else close(fd);
    if(ok){fs::rename(tmp,p,ec);ok=!ec;}if(!ok)fs::remove(tmp,ec);return ok;
}
inline bool atomicText(const fs::path& p,const std::string& t){return atomicWrite(p,Bytes(t.begin(),t.end()));}
inline fs::path dataRoot(){const char* d=getenv("XDG_DATA_HOME");const char* h=getenv("HOME");return (d&&*d?fs::path(d):h&&*h?fs::path(h)/".local/share":fs::path("."))/"HodgkinsStudios/CipherSMS";}
inline std::string hex(unsigned x,int width){std::ostringstream o;o<<std::hex<<std::uppercase<<std::setw(width)<<std::setfill('0')<<x;return o.str();}
inline std::string safe(std::string s){for(char& c:s)if(!std::isalnum(static_cast<unsigned char>(c))&&c!='-'&&c!='_')c='_';if(s.size()>96)s.resize(96);return s.empty()?"SMS":s;}
inline std::string identity(const fs::path& p){auto b=read(p);if(b.empty())return {};return safe(p.stem().string())+"-"+hex(::crc32(0,b.data(),b.size()),8);}
inline Bytes snapshot(ciphersms_handle* h){size_t n=ciphersms_state_size(h);if(!n||n>4*1024*1024)return {};Bytes b(n);size_t got=ciphersms_save_state(h,b.data(),b.size());if(!got)return {};b.resize(got);return b;}
inline bool restore(ciphersms_handle* h,const Bytes& b,std::string& err){char e[512]{};bool ok=!b.empty()&&ciphersms_load_state(h,b.data(),b.size(),e,sizeof e);err=ok?"":*e?e:"Invalid or missing state";return ok;}
inline void put32(Bytes& b,uint32_t v){for(int i=0;i<4;++i)b.push_back(v>>(8*i));}
inline uint32_t get32(const uint8_t* p){return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
struct Cheat { bool ram=false; uint16_t address=0; uint8_t value=0; int compare=-1; };
// Game Gear/SMS-compatible Game Genie format, SMS Power! Development/GameGenie.
inline bool hexNumber(const std::string& s,unsigned& value){if(s.empty()||s.size()>8)return false;value=0;for(unsigned char c:s){unsigned d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:16;if(d>15)return false;value=(value<<4)|d;}return true;}
inline bool decodeGG(std::string s,Cheat& c){s.erase(std::remove(s.begin(),s.end(),'-'),s.end());if(s.size()!=6&&s.size()!=9)return false;unsigned n=0,v=0;if(!hexNumber(s.substr(0,6),n))return false;c={};c.value=n>>16;c.address=((n>>4)&0xfff)|((n&15)^15)<<12;if(c.address>=0xc000)return false;if(s.size()==9){if(!hexNumber(s.substr(6),v))return false;unsigned r=((v>>4)&0xf0)|(v&15);c.compare=((r>>2)|(r<<6))&255;c.compare^=0xba;}return true;}
inline std::string encodeGG(const Cheat& c){if(c.ram||c.address>=0xc000||c.compare< -1||c.compare>255)return {};std::string s=hex(c.value,2)+hex(c.address&0xfff,3)+hex((c.address>>12)^15,1);if(c.compare>=0){unsigned r=c.compare^0xba;r=((r<<2)|(r>>6))&255;s+=hex(r>>4,1)+hex((r>>4)^8,1)+hex(r&15,1);}s.insert(3,"-");if(s.size()>7)s.insert(7,"-");return s;}
inline bool decodePAR(std::string s,Cheat& c){s.erase(std::remove_if(s.begin(),s.end(),[](char x){return x=='-'||x==':';}),s.end());unsigned n;if((s.size()!=6&&s.size()!=8)||!hexNumber(s,n))return false;c={true,uint16_t(n>>8),uint8_t(n),-1};return c.address>=0xc000&&c.address<0xfff8;}
struct HistoryEntry {Bytes state;size_t raw=0,cursor=0;std::vector<int16_t> pcm;};
class History {
    std::deque<HistoryEntry> q;size_t bytes=0;static constexpr size_t limit=64*1024*1024;
    static size_t cost(const HistoryEntry& e){return e.state.size()+e.pcm.size()*2+sizeof e;}
public:
    size_t size()const{return q.size();}void clear(){q.clear();bytes=0;}
    void push(ciphersms_handle* h,const std::vector<int16_t>& pcm,size_t cursor){auto raw=snapshot(h);if(raw.empty())return;HistoryEntry e;e.raw=raw.size();e.cursor=cursor;e.pcm=pcm;uLongf cap=compressBound(raw.size());e.state.resize(cap);if(compress2(e.state.data(),&cap,raw.data(),raw.size(),1)!=Z_OK)return;e.state.resize(cap);e.state.shrink_to_fit();bytes+=cost(e);q.push_back(std::move(e));while(q.size()>600||bytes>limit){bytes-=cost(q.front());q.pop_front();}}
    bool pop(ciphersms_handle* h,size_t& cursor,std::vector<int16_t>& pcm){if(q.size()<2)return false;auto& e=q[q.size()-2];Bytes raw(e.raw);uLongf n=e.raw;std::string error;if(uncompress(raw.data(),&n,e.state.data(),e.state.size())!=Z_OK||n!=e.raw||!restore(h,raw,error)){clear();return false;}pcm=q.back().pcm;std::reverse(pcm.begin(),pcm.end());cursor=e.cursor;bytes-=cost(q.back());q.pop_back();return true;}
};
struct Movie {Bytes start;std::vector<uint16_t> frames;};
inline Bytes encodeMovie(const Movie& m){Bytes b{'C','S','M','T','A','S','1',0};put32(b,m.start.size());put32(b,m.frames.size());b.insert(b.end(),m.start.begin(),m.start.end());for(auto v:m.frames){b.push_back(v);b.push_back(v>>8);}put32(b,::crc32(0,b.data(),b.size()));return b;}
inline bool decodeMovie(const Bytes& b,Movie& m){if(b.size()<20||std::string(reinterpret_cast<const char*>(b.data()),7)!="CSMTAS1")return false;auto n=get32(b.data()+8),f=get32(b.data()+12);if(!n||n>4*1024*1024||f>1000000||uint64_t(n)+uint64_t(f)*2+20!=b.size()||get32(b.data()+b.size()-4)!=::crc32(0,b.data(),b.size()-4))return false;Movie v;v.start.assign(b.begin()+16,b.begin()+16+n);for(size_t i=16+n;i<b.size()-4;i+=2){uint16_t x=b[i]|uint16_t(b[i+1])<<8;if(x&0xe000)return false;v.frames.push_back(x);}m=std::move(v);return true;}
}
