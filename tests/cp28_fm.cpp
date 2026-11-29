#include "ciphersms/Core.hpp"
#include "../third_party/emu2413/emu2413.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <random>
#include <vector>
using namespace ciphersms;
static void reg(FmChip& f,Byte addr,Byte val){f.write(0xf0,addr);f.write(0xf1,val);}
static void reg(Machine& m,Byte addr,Byte val){m.writePort(0xf0,addr);m.writePort(0xf1,val);}
static void route(){
 Machine m;assert(m.fmMode()==FmMode::Off);m.writePort(0xf2,3);m.writePort(0x3e,0x0c);assert(m.readPort(0xf2)==255);
 m.setFmMode(FmMode::Japanese);assert(m.fm().psgAudible()&&!m.fm().fmAudible());m.writePort(0x3e,0x0c);
 for(int i=0;i<256;++i){m.writePort(0x12f2,Byte(i));assert((m.readPort(0x34f2)&31)==(i&3));assert(m.fm().psgAudible()==((i&3)==0||(i&3)==3));assert(m.fm().fmAudible()==bool(i&1));}
 m.writePort(0x3e,8);assert((m.readPort(0xf2)&31)==3);assert(m.readPort(0xf0)==m.readPort(0xdc));m.writePort(0xef,0x12);assert(m.fm().control()==3);m.reset();assert(m.fmMode()==FmMode::Japanese&&m.fm().control()==0);
 m.setFmMode(FmMode::MarkIII);m.writePort(0x3e,0x0c);for(int i=0;i<4;++i){m.writePort(0xf2,i);assert((m.readPort(0xf2)&7)==(i&1));assert(m.fm().psgAudible()==!(i&1));assert(m.fm().fmAudible()==bool(i&1));}
}
static void native(bool rhythm){
 FmChip f;f.configure(FmMode::Japanese);OPLL* ref=OPLL_new(3579552,49716);assert(ref&&!ref->conv);auto set=[&](Byte a,Byte v){reg(f,a,v);OPLL_writeReg(ref,a,v);};
 // All 9 melodic voices or 6 melodic voices + 5 percussion generators.
 const Byte custom[8]={0x71,0x61,0x1e,0x17,0xd0,0x78,0x00,0x17};for(int i=0;i<8;++i)set(i,custom[i]);
 for(int ch=0;ch<9;++ch){set(0x30+ch,Byte(ch*16+2));set(0x10+ch,Byte(0x80+ch*9));set(0x20+ch,Byte(0x17));}
 if(rhythm){set(0x36,3);set(0x37,0x34);set(0x38,0x45);set(0x0e,0x3f);}
 int sound=0;for(int n=0;n<25000;++n){if(n==15000){for(int ch=0;ch<9;++ch)set(0x20+ch,7);if(rhythm)set(0x0e,0x20);}const auto old=f.sample();f.clock(71);assert(f.sample()==old&&f.clocksToEdge()==1);f.clock(1);auto expected=OPLL_calc(ref);assert(f.sample()==expected);sound+=expected!=0;}
 assert(sound>5000);OPLL_delete(ref);std::printf("%s native reference: 25000 exact samples, %d nonzero\n",rhythm?"rhythm":"melodic",sound);
}
static void integral(bool pal){
 Machine m;m.videoStandard=pal?VideoStandard::PAL:VideoStandard::NTSC;m.setFmMode(FmMode::Japanese);FmChip f;f.configure(FmMode::Japanese);Psg p;p.reset();
 auto wr=[&](Byte a,Byte b){reg(m,a,b);reg(f,a,b);};wr(0x30,0x10);wr(0x10,0x80);wr(0x20,0x19);m.writePort(0x7f,0x88);p.write(0x88);m.writePort(0x7f,0x06);p.write(0x06);m.writePort(0x7f,0x90);p.write(0x90);
 uint64_t phase=0,area=0,freq=pal?3546893:3579545;std::vector<int16_t> expected;
 for(int block=0;block<400;++block){int n=(block*173)%997+1;Byte control=Byte((block/40)%4);m.writePort(0xf2,control);f.write(0xf2,control);m.clockDevices(n);for(int i=0;i<n;++i){int a=std::clamp((f.psgAudible()?int(p.sample()):0)+(f.fmAudible()?int(f.sample()):0),-32768,32767)+32768;uint64_t units=44100;while(units){auto take=std::min(units,freq-phase);phase+=take;area+=take*a;units-=take;if(phase==freq){expected.push_back(int((area+freq/2)/freq)-32768);phase=area=0;}}p.clock(1);f.clock(1);}}
 std::vector<int16_t> got(m.audioAvailable());assert(m.readAudio(got.data(),got.size())==got.size());assert(got==expected);std::printf("%s fractional mixed oracle: %zu exact samples\n",pal?"PAL":"NTSC",got.size());
}
static void states(){
 FmChip f;f.configure(FmMode::Japanese);std::mt19937 rand(2413);for(int n=0;n<1500;++n){auto addr=Byte(rand()%64),value=Byte(rand());reg(f,addr,value);f.clock(int(rand()%300));auto bytes=f.save();FmChip copy;if(!copy.load(bytes.data(),bytes.size())){std::fprintf(stderr,"FM restore fail n=%d reg=%02x val=%02x len=%zu\n",n,addr,value,bytes.size());std::FILE* file=std::fopen("/tmp/fmfailed.bin","wb");std::fwrite(bytes.data(),1,bytes.size(),file);std::fclose(file);assert(false);}assert(copy.save()==bytes);f.clock(911);copy.clock(911);assert(copy.save()==f.save());}
 auto bytes=f.save();auto broken=bytes;broken[2]=72;assert(!f.load(broken.data(),broken.size()));assert(f.save()==bytes);assert(!f.load(bytes.data(),bytes.size()-1));assert(f.save()==bytes);
 Machine m;m.setFmMode(FmMode::Japanese);reg(m,0x30,0x10);reg(m,0x10,0x80);reg(m,0x20,0x19);m.writePort(0xf2,1);m.clockDevices(18943);auto state=m.saveState();assert(state[8]==15);Machine restored;std::string error;assert(restored.loadState(state.data(),state.size(),error));assert(restored.saveState()==state);Machine copied=m;for(int i=0;i<20;++i){m.clockDevices(1379);restored.clockDevices(1379);copied.clockDevices(1379);}assert(m.saveState()==restored.saveState());assert(m.saveState()==copied.saveState());reg(copied,0x20,9);assert(copied.saveState()!=m.saveState());std::puts("1500 randomized register/restore/replay cases, active Machine v15 state, and deep copy passed");
}
int main(){route();native(false);native(true);integral(false);integral(true);states();}
