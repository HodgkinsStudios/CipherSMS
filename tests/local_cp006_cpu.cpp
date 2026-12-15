#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
static int sign8(int x){return x<128?x:x-256;}
static int parity(int x){int bits=0;for(int i=0;i<8;++i)bits+=(x>>i)&1;return bits%2==0;}
int main(){
 Machine m;Machine::FlatBus bus;m.setFlatTestBus(&bus);m.reset();auto& c=const_cast<Z80&>(m.cpu());
 // Exhaust all reachable IFF combinations under one and two successive NMIs,
 // both RETN and RETI including all documented aliases, with SP wrap.
 unsigned nmiCases=0;
 for(bool enabled:{false,true})for(unsigned depth:{1u,2u,3u})for(unsigned ret:{0x45u,0x4du,0x55u,0x5du,0x65u,0x6du,0x75u,0x7du})for(Word sp:{Word(0),Word(0xc300)}){
  m.reset();c.pc=0xc123;c.sp=sp;c.r=0xff;c.iff1=c.iff2=enabled;c.f=0xa5;c.i=0x42;
  bus.ram[0x66]=0xed;bus.ram[0x67]=Byte(ret);bus.ram[0xc123]=0;
  for(unsigned j=0;j<depth;++j){Word before=c.pc;Byte r=c.r;m.requestNmi();assert(m.stepCpu()==11);assert(c.pc==0x66&&c.wz==0x66&&!c.iff1&&c.iff2==enabled&&c.f==0xa5);assert(c.sp==Word(sp-2*(j+1)));assert(bus.ram[c.sp]==Byte(before)&&bus.ram[Word(c.sp+1)]==Byte(before>>8));assert(c.r==Byte((r&128)|((r+1)&127)));}
  for(unsigned j=0;j<depth;++j){assert(m.stepCpu()==14);assert(c.iff1==enabled&&c.iff2==enabled&&c.f==0xa5);assert(c.pc==(j+1==depth?0xc123:0x66));}
  assert(c.sp==sp);++nmiCases;
 }
 std::cout<<"NMI/RETN cases: "<<nmiCases<<" PASS\n";
 // Independent arithmetic oracle: all accumulator/operand pairs and initial
 // carries, for all 8 ALU operations, each register and immediate encoding.
 m.reset(); unsigned aluCases=0;
 for(int immediate=0;immediate<2;++immediate)for(int op=0;op<8;++op)for(int a=0;a<256;++a)for(int b=0;b<256;++b)for(int cin=0;cin<2;++cin){
  c.pc=0xc000;c.a=Byte(a);c.b=Byte(b);c.f=Byte(0xfe|cin);c.wz=0x4567;c.r=0xff;c.q=false;
  bus.ram[0xc000]=Byte(immediate?0xc6+8*op:0x80+8*op);bus.ram[0xc001]=Byte(b);
  int in=(op==1||op==3)?cin:0, v=0, f=0;
  if(op<4||op==7){bool sub=op==2||op==3||op==7;int result=sub?a-b-in:a+b+in;int signedResult=sub?sign8(a)-sign8(b)-in:sign8(a)+sign8(b)+in;v=result&255;
   if(sub?(a%16<b%16+in):(a%16+b%16+in>=16))f|=16;
   if(result<0||result>255)f|=1;if(signedResult<-128||signedResult>127)f|=4;if(sub)f|=2;
  }else{v=op==4?(a&b):op==5?(a^b):(a|b);if(op==4)f|=16;if(parity(v))f|=4;}
  if(v>=128)f|=128;if(v==0)f|=64;f|=(op==7?b:v)&40;
  assert(m.stepCpu()==(immediate?7:4));assert(c.a==Byte(op==7?a:v)&&c.f==Byte(f)&&c.q&&c.r==0x80&&c.wz==0x4567&&c.pc==Word(0xc001+immediate));++aluCases;
 }
 std::cout<<"Exhaustive 8-bit ALU cases: "<<aluCases<<" PASS\n";
}
