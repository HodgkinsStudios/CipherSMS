#include "ciphersms/Core.hpp"
#include "ciphersms/ciphersms.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <vector>
#include <filesystem>
#include <chrono>
using namespace ciphersms;
struct Files {
    std::filesystem::path root=std::filesystem::temp_directory_path()/("ciphersms-cp27-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    Files(){assert(std::filesystem::create_directory(root));}
    ~Files(){std::error_code e;std::filesystem::remove_all(root,e);}
    std::filesystem::path make(const char* name,unsigned n,Byte val,bool header=false){auto path=root/name;std::ofstream f(path,std::ios::binary);if(header){std::vector<Byte> h(512,0xcd);f.write(reinterpret_cast<const char*>(h.data()),h.size());}std::vector<Byte> b(n,val);for(unsigned i=0;i<n;i+=0x2000)b[i]=Byte(val+(i/0x2000));f.write(reinterpret_cast<const char*>(b.data()),b.size());f.close();assert(f);return path;}
};
int main(){
    Files f;auto card=f.make("card.sms",0x8000,0x20),small=f.make("small.sms",0x2000,0x60,true),exp=f.make("exp.sms",0xc000,0x40),cart=f.make("cart.sms",0x10000,0x10),bios=f.make("bios.sms",0x2000,0x80),bad=f.make("bad.sms",0x4001,0x99);std::string e;
    Machine m;assert(!m.supportsExecution());assert(m.loadMedia(MediaSlot::Card,card,e));assert(m.supportsExecution()&&!m.hasRom());assert(m.memoryControl()==0xc8);assert(m.readMemory(0)==0x20&&m.readMemory(0x7fff)==0x20&&m.readMemory(0x6000)==0x23&&m.readMemory(0x8000)==0xff);
    assert(m.loadRom(cart,e));assert(m.loadMedia(MediaSlot::Expansion,exp,e));assert(m.readMemory(0)==0x20);
    assert(m.loadBios(bios,e));assert(m.readMemory(0)==0x80);assert(m.readMemory(0x2000)==0x21);
    // Single selected media; BIOS may independently overlay its decoded region.
    for(unsigned mirror=0;mirror<64;mirror+=2){m.writePort(Word(0x7a00|mirror),0xc8);assert(m.readMemory(0)==0x20&&m.readMemory(0x4000)==0x22&&m.readMemory(0x8000)==0xff);m.writePort(Word(mirror),0xa8);assert(m.readMemory(0)==0x10&&m.readMemory(0x4000)==0x12&&m.readMemory(0x8000)==0x14);m.writePort(Word(mirror),0x68);assert(m.readMemory(0)==0x40&&m.readMemory(0x4000)==0x42&&m.readMemory(0x8000)==0x44);m.writePort(Word(mirror),0xe8);assert(m.readMemory(0)==0xff&&m.readMemory(0xbfff)==0xff);}
    m.writePort(0x3e,0x08);assert(m.readMemory(0)==0x20);m.writePort(0x3e,0x28);assert(m.readMemory(0)==0x10);m.writePort(0x3e,0x60|8);assert(m.readMemory(0)==0x40);
    // No writes to ROM, no inactive-cartridge latch writes, work RAM mirrors.
    m.writePort(0x3e,0xc8);m.writeMemory(0,0xa5);m.writeMemory(0xffff,3);assert(m.readMemory(0)==0x20&&m.readMemory(0xdfff)==3);assert(m.cartridge().banks[2]==2);
    m.writePort(0x3e,0xa8);m.writeMemory(0xffff,3);assert(m.cartridge().banks[2]==3&&m.readMemory(0x8000)==0x16);
    // Failed load is atomic and v9 requires identical attached media.
    const auto state=m.saveState();assert(state[8]==15);assert(!m.loadMedia(MediaSlot::Card,bad,e));assert(m.saveState()==state);
    Machine q;assert(q.loadRom(cart,e)&&q.loadBios(bios,e)&&q.loadMedia(MediaSlot::Expansion,exp,e)&&q.loadMedia(MediaSlot::Card,small,e));const auto prior=q.saveState();assert(!q.loadState(state.data(),state.size(),e));assert(q.saveState()==prior);assert(q.loadMedia(MediaSlot::Card,card,e));assert(q.loadState(state.data(),state.size(),e));assert(q.saveState()==state);
    q.ejectMedia(MediaSlot::Card);assert(!q.hasMedia(MediaSlot::Card));q.ejectMedia(MediaSlot::Expansion);assert(!q.hasMedia(MediaSlot::Expansion));
    assert(q.loadMedia(MediaSlot::Card,small,e));q.writePort(0x3e,0xc8);for(unsigned a=0;a<0x8000;++a)assert(q.readMemory(Word(a))==0x60);assert(q.readMemory(0x8000)==0xff);
    auto h=ciphersms_create();assert(h);char err[512]{};assert(!ciphersms_load_media(h,2,card.string().c_str(),err,sizeof err));assert(ciphersms_load_media(h,0,card.string().c_str(),err,sizeof err));assert(ciphersms_has_media(h,0)&&ciphersms_supports_playback(h));assert(ciphersms_read_memory(h,0)==0x20);assert(ciphersms_eject_media(h,0)&&!ciphersms_supports_playback(h));assert(!ciphersms_eject_media(h,2));ciphersms_destroy(h);
    std::cout<<"CP027 external media selectors/mirrors/priority, atomic media identity, C API PASS\n";
}
