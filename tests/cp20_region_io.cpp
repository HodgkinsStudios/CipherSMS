#include "ciphersms/Core.hpp"
#include "ciphersms/ciphersms.h"
#include <cassert>
#include <iostream>
using namespace ciphersms;
int main(){
 for(auto region:{Region::Export,Region::Japan}){
  Machine m;m.reset();m.setRegion(region);
  // Every direction/level combination on both independent ports.
  for(unsigned control=0;control<256;++control){m.writePort(0x3f,Byte(control));
   for(unsigned levels=0;levels<4;++levels){m.setControllerTh(0,levels&1);m.setControllerTh(1,levels&2);
    Byte expected=0;for(unsigned p=0;p<2;++p){bool input=control&(2u<<(2*p));bool high=input?bool(levels&(1u<<p)):(region==Region::Export && bool(control&(0x20u<<(2*p))));if(high)expected|=Byte(0x40u<<p);}
    assert((m.readPort(0xdd)&0xc0)==expected);assert((m.readPort(0xc1)&0xc0)==expected);
   }
  }
  m.reset();m.clockDevices(80);auto h=m.vdp().horizontalCounter();assert(m.setControllerTh(1,false));assert(m.readPort(0x7f)==h);assert(!(m.readPort(0xdd)&0x80));
  m.clockDevices(30);m.setControllerTh(1,true);assert(m.readPort(0x7f)==h);
  m.setControllerTh(1,false);assert(m.readPort(0x7f)==m.vdp().horizontalCounter());
  m.writePort(0x3f,0xf7);h=m.readPort(0x7f);m.clockDevices(30);m.setControllerTh(1,true);m.setControllerTh(1,false);assert(m.readPort(0x7f)==h); // output isolates peripheral
  m.writePort(0x3f,0xff);assert(m.readPort(0x7f)==m.vdp().horizontalCounter());
  auto state=m.saveState();Machine restored;std::string error;assert(restored.loadState(state.data(),state.size(),error));assert(restored.region()==region);assert(restored.saveState()==state);assert(!(restored.readPort(0xdd)&0x80));restored.clearInputs();assert(restored.readPort(0xdd)&0x80);assert(!m.setControllerTh(2,false));
 }
 auto h=ciphersms_create();assert(h);assert(ciphersms_get_region(h)==0);assert(ciphersms_set_region(h,1));assert(ciphersms_get_region(h)==1);assert(!ciphersms_set_region(h,2));assert(ciphersms_set_controller_th(h,0,0));assert(!(ciphersms_read_port(h,0xdd)&0x40));assert(!ciphersms_set_controller_th(h,2,0));assert(!ciphersms_set_controller_th(h,0,2));ciphersms_destroy(h);
 std::cout<<"CP020 regional I/O 2048 direction/level combinations, peripheral TH edges and state/API PASS\n";
}
