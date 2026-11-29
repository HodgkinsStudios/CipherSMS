#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
static void setup(Machine&m,Byte op,Byte port,Byte val,int prefix){m.reset();auto& c=const_cast<Z80&>(m.cpu());c.pc=0xc000;c.b=1;c.c=port;c.h=0xc1;c.l=0;int n=0;for(;n<prefix;++n)m.writeMemory(Word(0xc000+n),0xdd);m.writeMemory(Word(0xc000+n),0xed);m.writeMemory(Word(0xc001+n),op);m.writeMemory(0xc100,val);}
int main(){
 for(int prefix:{0,1,2})for(Byte op:{Byte(0xa2),Byte(0xaa),Byte(0xb2),Byte(0xba)}){
  // Blank IRQ occurs 13+prefix*4 T-states into INI, after the old 12-T phase.
  Machine m;setup(m,op,0xbf,0,prefix);m.vdp().scanline=192;m.vdp().scanlineCycles=228-(13+prefix*4);
  assert(m.stepCpu()==16+prefix*4);assert(m.readMemory(0xc100)&0x80);assert(!(m.vdp().status&0x80));assert(m.vdp().scanlineCycles==3);
  // One cycle later than the I/O read must not be observed by this read.
  setup(m,op,0xbf,0,prefix);m.vdp().scanline=192;m.vdp().scanlineCycles=228-(14+prefix*4);
  assert(m.stepCpu()==16+prefix*4);assert(!(m.readMemory(0xc100)&0x80));assert(m.vdp().status&0x80);
 }
 for(int prefix:{0,1,2})for(Byte op:{Byte(0xa3),Byte(0xab),Byte(0xb3),Byte(0xbb)}){
  Machine m;setup(m,op,0x7f,0x81,prefix);auto& p=m.psg();p.tonePeriods[0]=8;p.counters[0]=1;p.wave[0]=true;
  // Divider tick on the final I/O T-state must precede the write.
  p.divider=(16-(16+prefix*4)%16)%16;
  assert(m.stepCpu()==16+prefix*4);assert(p.tonePeriods[0]==1);assert(!p.wave[0]);assert(p.counters[0]==(prefix?7:8));
 }
 std::cout<<"CP020 block I/O final machine-cycle timing, prefixes, IRQ edges and PSG phase PASS\n";
}
