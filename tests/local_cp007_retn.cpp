#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
int main(){
 Machine m; Machine::FlatBus bus; m.setFlatTestBus(&bus); auto& c=const_cast<Z80&>(m.cpu());
 unsigned cases=0;
 for(unsigned op:{0x45u,0x4du,0x55u,0x5du,0x65u,0x6du,0x75u,0x7du})
 for(bool iff1:{false,true})for(bool iff2:{false,true})for(bool irq:{false,true})for(unsigned mode:{0u,1u,2u}){
  m.reset(); c.pc=0x66;c.sp=0xc000;c.iff1=iff1;c.iff2=iff2;c.interruptMode=mode;c.i=0x80;
  bus.ram[0x66]=0xed;bus.ram[0x67]=Byte(op);bus.ram[0xc000]=0x00;bus.ram[0xc001]=0x20;bus.ram[0x2000]=0;bus.ram[0x2001]=0;bus.ram[0x80ff]=0x34;bus.ram[0x8100]=0x12;
  assert(m.stepCpu()==14);assert(c.pc==0x2000&&c.iff1==iff2&&c.iff2==iff2);
  assert(c.eiDelay==unsigned(iff1!=iff2));
  c.irqPending=irq;
  if(irq&&iff2&&iff1==iff2){assert(m.stepCpu()==(mode==2?19:13));assert(c.pc==(mode==2?0x1234:0x38));}
  else {assert(m.stepCpu()==4);assert(c.pc==0x2001&&!c.eiDelay);c.irqPending=irq;if(irq&&iff2){assert(m.stepCpu()==(mode==2?19:13));assert(c.pc==(mode==2?0x1234:0x38));}else{assert(m.stepCpu()==4);assert(c.pc==0x2002);}}
  ++cases;
 }
 std::cout<<cases<<" RETN/RETI interrupt boundary cases PASS\n";
}
