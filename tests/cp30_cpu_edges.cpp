#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
namespace {
void init(Machine& m,Byte op){m.reset();auto& c=const_cast<Z80&>(m.cpu());c.pc=0xc000;c.sp=0xc300;c.i=0x21;c.r=0x80;c.iff1=c.iff2=true;c.interruptMode=1;m.writeMemory(0xc000,0xed);m.writeMemory(0xc001,op);m.writeMemory(0xc002,0);m.writeMemory(0xc003,0);}
void signal(void* ctx,Word address,Byte,Machine::MemoryBusKind kind,std::uint64_t,int){if(address==0xc001&&kind==Machine::MemoryBusKind::Opcode)static_cast<Machine*>(ctx)->requestIrq();}
}
int main(){
 // Exhaust every A and N/H/C combination. Independently construct
 // correction using decimal-digit thresholds, then calculate flags.
 Machine d;d.reset();d.writeMemory(0xc000,0x27);auto& c=const_cast<Z80&>(d.cpu());
 for(unsigned a=0;a<256;++a)for(unsigned n=0;n<2;++n)for(unsigned h=0;h<2;++h)for(unsigned cy=0;cy<2;++cy){
  c.pc=0xc000;c.a=Byte(a);c.f=Byte(n*2+h*16+cy);const unsigned low=a%16,high=a/16;
  const unsigned ones=(h||low>=10)?6:0;
  const bool carry=cy||high>=10||(high==9&&low>=10);
  const unsigned tens=carry?96:0;
  const auto result=Byte(n?int(a)-int(ones+tens):int(a)+int(ones+tens));
  unsigned bits=0;for(int k=0;k<8;++k)bits+=(result>>k)&1;
  const Byte flags=Byte((result&0xa8)|(result==0?0x40:0)|(bits%2==0?4:0)|(((a^result)&16)?16:0)|(n?2:0)|(carry?1:0));
  assert(d.stepCpu()==4&&c.a==result&&c.f==flags);
 }
 for(Byte op:{Byte(0x57),Byte(0x5f)}){
  // Assert INT during the actual second M1, rather than before instruction.
  Machine m;init(m,op);m.setMemoryBusObserver(signal,&m);assert(m.stepCpu()==9);m.setMemoryBusObserver(nullptr,nullptr);assert(m.cpu().pvIrqWindow&&(m.cpu().f&4));
  auto state=m.saveState();assert(state[8]==15);Machine restored;std::string error;assert(restored.loadState(state.data(),state.size(),error));assert(restored.cpu().pvIrqWindow);assert(m.stepCpu()==13&&restored.stepCpu()==13);assert(!m.cpu().pvIrqWindow&&!(m.cpu().f&4));assert(m.saveState()==restored.saveState());
  init(m,op);assert(m.stepCpu()==9);assert(m.stepCpu()==4&&!m.cpu().pvIrqWindow);m.requestIrq();assert(m.stepCpu()==13&&(m.cpu().f&4));
  init(m,op);assert(m.stepCpu()==9);m.requestNmi();assert(m.stepCpu()==11&&(m.cpu().f&4)&&!m.cpu().pvIrqWindow);
  init(m,op);auto& z=const_cast<Z80&>(m.cpu());z.iff1=false;z.iff2=true;assert(m.stepCpu()==9);m.requestIrq();assert(m.stepCpu()==4&&(m.cpu().f&4)&&!m.cpu().pvIrqWindow);
  // EI suppresses IRQ until the subsequent LD A,I/R completes.
  init(m,op);auto& e=const_cast<Z80&>(m.cpu());// execute EI in writable RAM
  e.pc=0xc010;m.writeMemory(0xc010,0xfb);m.writeMemory(0xc011,0xed);m.writeMemory(0xc012,op);e.iff1=e.iff2=false;m.requestIrq();assert(m.stepCpu()==4);assert(m.stepCpu()==9&&m.cpu().pvIrqWindow&&(m.cpu().f&4));assert(m.stepCpu()==13&&!(m.cpu().f&4));
 }
 std::cout<<"CP030 exhaustive DAA (2048 inputs), NMOS LD A,I/R IRQ window, EI/NMI/mask and v11 replay PASS\n";
}
