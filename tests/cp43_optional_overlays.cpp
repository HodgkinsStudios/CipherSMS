#include "ciphersms/Core.hpp"
#include "ciphersms/ciphersms.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <unistd.h>
using namespace ciphersms;
int main(){
    Cartridge c;c.rom.resize(0x10000);for(size_t i=0;i<c.rom.size();++i)c.rom[i]=Byte(i>>14);c.rom[0x123]=0xab;
    for(int m=0;m<=7;++m){c.setMapper(Mapper(m));c.romPatches.clear();auto v=c.read(0x123);c.romPatches={{0x123,0x42,v}};assert(c.read(0x123)==0x42);assert(c.read(0x124)!=0x42);c.romPatches={{0x123,0x42,int(v)^255}};assert(c.read(0x123)==v);c.romPatches={{0x123,0x42,-1}};assert(c.read(0x123)==0x42);}
    c.setMapper(Mapper::Sega);c.romPatches={{0x8000,0x55,-1}};c.control=8;c.cartridgeRam[0]=0x99;assert(c.read(0x8000)==0x99);c.control=0;assert(c.read(0x8000)==0x55);c.setMapper(Mapper::Codemasters);c.romPatches={{0xa000,0x55,-1}};c.codemastersRamEnabled=true;c.cartridgeRam[0]=0x99;assert(c.read(0xa000)==0x99);
    Psg p;p.reset();for(int i=0;i<4;++i)p.volume[i]=0;for(unsigned mask=0;mask<16;++mask){int want=0;for(int i=0;i<4;++i)if(mask&(1u<<i))want+=i==3?-4096:4096;assert(p.sampleMasked(mask)==want);}assert(p.sampleMasked(15)==p.sample());
    Machine m,n;m.psg().write(0x90);n.psg().write(0x90);n.setAudioMask(0);m.clockDevices(20000);n.clockDevices(20000);std::vector<int16_t> a(m.audioAvailable()),b(n.audioAvailable());m.readAudio(a.data(),a.size());n.readAudio(b.data(),b.size());assert(a.size()==b.size());for(auto x:a)assert(x==4096);for(auto x:b)assert(x==0);assert(m.psg().counters==n.psg().counters&&m.psg().wave==n.psg().wave);auto state=n.saveState();std::string e;assert(n.loadState(state.data(),state.size(),e)&&n.audioMask()==0);n.reset();assert(n.audioMask()==0);
    auto path=std::filesystem::temp_directory_path()/("ciphersms-rom-patch-"+std::to_string(getpid())+".sms");{std::ofstream o(path,std::ios::binary);o.write(reinterpret_cast<const char*>(c.rom.data()),c.rom.size());}
    auto* h=ciphersms_create();char err[256]{};assert(ciphersms_load_rom(h,path.c_str(),err,sizeof err));assert(ciphersms_get_audio_mask(h)==31);assert(ciphersms_set_audio_mask(h,7)&&ciphersms_get_audio_mask(h)==7);assert(!ciphersms_set_audio_mask(h,32));ciphersms_rom_patch patch{0x123,0x77,0xab};assert(ciphersms_set_rom_patches(h,&patch,1));assert(ciphersms_read_memory(h,0x123)==0x77);auto len=ciphersms_state_size(h);std::vector<uint8_t> buf(len);assert(ciphersms_save_state(h,buf.data(),len)==len);assert(ciphersms_load_state(h,buf.data(),len,err,sizeof err));assert(ciphersms_read_memory(h,0x123)==0x77);patch.address=0xc000;assert(!ciphersms_set_rom_patches(h,&patch,1));assert(ciphersms_read_memory(h,0x123)==0x77);assert(ciphersms_load_rom(h,path.c_str(),err,sizeof err));assert(ciphersms_read_memory(h,0x123)==0xab);ciphersms_destroy(h);std::filesystem::remove(path);
    std::cout<<"All eight mapper ROM overlays, SRAM bypass, compare/clear/validation, PSG mask clocks and state compatibility PASS\n";
}
