#include "ciphersms/Core.hpp"
#include "ciphersms/ciphersms.h"
#include <cassert>
#include <cstdio>
using namespace ciphersms;
int main(){
 for(auto region:{Region::Export,Region::Japan}){
  Machine m;m.setRegion(region);m.reset();m.input().player1.up=true;m.input().player1.button2=true;m.input().player2.left=true;
  const auto dc=m.readPort(0xdc),dd=m.readPort(0xdd);assert(dc!=255&&dd!=255);
  for(unsigned a=0xc0;a<=0xff;++a){const auto want=(region==Region::Export||a==0xc0||a==0xc1||a==0xdc||a==0xdd)?((a&1)?dd:dc):255;assert(m.readPort(Word(0x4500+a))==want);}
  for(unsigned a=0;a<64;a+=2){m.writePort(0x3e,8);m.writePort(Word(a+0xa500),12);assert(m.memoryControl()==((region==Region::Export||a==0x3e)?12:8));}
  for(unsigned a=1;a<64;a+=2){m.writePort(0x3e,8);m.writePort(0x3f,0xff);m.writePort(Word(a+0x1d00),0x55);assert((m.readPort(0xdd)&0xc0)==((region==Region::Export||a==0x3f)?0:0xc0));}
  m.writePort(0x3e,0xc);for(unsigned a=0xc0;a<=0xff;++a)assert(m.readPort(Word(a))==255);
  m.setFmMode(FmMode::Japanese);m.writePort(0xf2,3);m.writePort(0x3e,0xc);assert((m.readPort(0xf2)&31)==3);m.writePort(0x3e,8);
  assert(m.readPort(0xf0)==(region==Region::Japan?255:m.readPort(0xdc)));
 }
 for(auto standard:{VideoStandard::NTSC,VideoStandard::PAL}){
  Machine m;m.videoStandard=standard;m.setRegion(Region::Japan);m.setFmMode(FmMode::Japanese);
  m.input().player1={true,false,false,false,true,true};m.input().player2=m.input().player1;
  for(unsigned mask=0;mask<16;++mask){assert(m.setRapidFireMask(mask));
   for(unsigned i=0;i<4096;i+=17){m.vdp().frames=i/(standard==VideoStandard::PAL?313:262);m.vdp().scanline=i%(standard==VideoStandard::PAL?313:262);
    const unsigned phase=i&256;auto gate=[&](unsigned bit){return bool((mask&(1u<<bit))&&phase);};
    assert(bool(m.readPort(0xdc)&0x10)==gate(0));assert(bool(m.readPort(0xdc)&0x20)==gate(1));assert(bool(m.readPort(0xdd)&4)==gate(2));assert(bool(m.readPort(0xdd)&8)==gate(3));
    assert(!(m.readPort(0xdc)&1));assert(!(m.readPort(0xdc)&0x40));assert(m.rapidFireLed()==(!mask||!(i&2048)));
    m.writePort(0xf2,3);assert(m.readPort(0xf2)==Byte(3|((i>>4)&0x80)|((i>>1)&0x40)|((i<<2)&0x20)));
   }
  }
  assert(!m.setRapidFireMask(16));assert(m.setRapidFireMask(15));m.setLightPhaser(0,true);m.setLightPhaserAim(0,20,30,true);assert(!(m.readPort(0xdc)&0x10));
  m.setLightPhaser(0,false);m.setAnalogDevice(0,AnalogDevice::Paddle);m.setPaddlePosition(0,0x72);assert(!(m.readPort(0xdc)&0x10));
  auto state=m.saveState();assert(state[8]==15);Machine restored;std::string e;assert(restored.loadState(state.data(),state.size(),e));assert(restored.saveState()==state);assert(restored.rapidFireMask()==15);m.clockDevices(12347);restored.clockDevices(12347);assert(m.saveState()==restored.saveState());m.reset();assert(m.rapidFireMask()==0&&m.rapidFireLed());m.setRegion(Region::Export);assert(!m.setRapidFireMask(1));assert(m.setRapidFireMask(0));
 }
 auto h=ciphersms_create();assert(h);assert(ciphersms_get_rapid_fire(h)==0);assert(ciphersms_get_rapid_fire_led(h)==1);assert(!ciphersms_set_rapid_fire(h,1));assert(ciphersms_set_region(h,1));assert(ciphersms_set_rapid_fire(h,9));assert(ciphersms_get_rapid_fire(h)==9);assert(!ciphersms_set_rapid_fire(h,16));ciphersms_reset(h);assert(!ciphersms_get_rapid_fire(h));ciphersms_destroy(h);
 std::puts("CP031 Japanese I/O decoding, all port mirrors, 7712 rapid-fire mask/phase cases, FM counter and deterministic state passed");
}
