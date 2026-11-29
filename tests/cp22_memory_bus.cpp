#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
#include <vector>
#include <initializer_list>
using namespace ciphersms;
using K=Machine::MemoryBusKind;
struct E {Word a;Byte v;K k;std::uint64_t t;int phase;};
static void trace(void* p,Word a,Byte v,K k,std::uint64_t t,int phase){static_cast<std::vector<E>*>(p)->push_back({a,v,k,t,phase});}
struct Fixture {
 Machine m; std::vector<E> events;
 Z80& c(){return const_cast<Z80&>(m.cpu());}
 void init(std::initializer_list<Byte> code){m.reset();events.clear();auto& z=c();z.pc=0xc000;z.sp=0xc300;z.h=0xc1;z.l=0;z.ix=0xc100;z.iy=0xc100;z.a=0x55;z.b=1;z.c=0x7f;z.d=0xc2;z.e=0;int i=0;for(Byte x:code)m.writeMemory(Word(0xc000+i++),x);m.writeMemory(0xc100,0x12);m.writeMemory(0xc101,0x34);m.writeMemory(0xc300,0x78);m.writeMemory(0xc301,0x56);m.setMemoryBusObserver(trace,&events);}
 void step(int n){assert(m.stepCpu()==n);assert(c().tstates==unsigned(n));assert(m.vdp().scanlineCycles==n);}
 void check(std::initializer_list<E> expected){assert(expected.size()==events.size());int i=0;for(auto e:expected){auto a=events[i++];assert(e.a==a.a&&e.v==a.v&&e.k==a.k&&e.t==a.t&&a.phase==int(a.t));}}
};
#define O(a,v,t) E{a,v,K::Opcode,t,0}
#define R(a,v,t) E{a,v,K::Read,t,0}
#define W(a,v,t) E{a,v,K::Write,t,0}
int main(){Fixture f;
 f.init({0x36,0xab});f.step(10);f.check({O(0xc000,0x36,4),R(0xc001,0xab,7),W(0xc100,0xab,10)});
 f.init({0x22,0x00,0xc2});f.step(16);f.check({O(0xc000,0x22,4),R(0xc001,0,7),R(0xc002,0xc2,10),W(0xc200,0,13),W(0xc201,0xc1,16)});
 f.init({0x2a,0x00,0xc1});f.step(16);f.check({O(0xc000,0x2a,4),R(0xc001,0,7),R(0xc002,0xc1,10),R(0xc100,0x12,13),R(0xc101,0x34,16)});assert(f.c().h==0x34&&f.c().l==0x12);
 f.init({0xdd,0x34,0});f.step(23);f.check({O(0xc000,0xdd,4),O(0xc001,0x34,8),R(0xc002,0,11),R(0xc100,0x12,19),W(0xc100,0x13,23)});
 f.init({0xfd,0x36,1,0x8c});f.step(19);f.check({O(0xc000,0xfd,4),O(0xc001,0x36,8),R(0xc002,1,11),R(0xc003,0x8c,14),W(0xc101,0x8c,19)});
 f.init({0xcb,0x06});f.step(15);f.check({O(0xc000,0xcb,4),O(0xc001,6,8),R(0xc100,0x12,11),W(0xc100,0x24,15)});
 f.init({0xdd,0xcb,0,0x06});f.step(23);f.check({O(0xc000,0xdd,4),O(0xc001,0xcb,8),R(0xc002,0,11),R(0xc003,6,14),R(0xc100,0x12,19),W(0xc100,0x24,23)});
 f.init({0xdd,0xcb,0,0x46});f.step(20);f.check({O(0xc000,0xdd,4),O(0xc001,0xcb,8),R(0xc002,0,11),R(0xc003,0x46,14),R(0xc100,0x12,19)});
 f.init({0xed,0xa0});f.step(16);f.check({O(0xc000,0xed,4),O(0xc001,0xa0,8),R(0xc100,0x12,11),W(0xc200,0x12,14)});
 f.init({0xe3});f.step(19);f.check({O(0xc000,0xe3,4),R(0xc300,0x78,7),R(0xc301,0x56,10),W(0xc301,0xc1,14),W(0xc300,0,17)});assert(f.c().h==0x56&&f.c().l==0x78);
 f.init({0xdd,0xe3});f.step(23);f.check({O(0xc000,0xdd,4),O(0xc001,0xe3,8),R(0xc300,0x78,11),R(0xc301,0x56,14),W(0xc301,0xc1,18),W(0xc300,0,21)});assert(f.c().ix==0x5678);
 f.init({0xcd,0x00,0xc4});f.step(17);f.check({O(0xc000,0xcd,4),R(0xc001,0,7),R(0xc002,0xc4,10),W(0xc2ff,0xc0,14),W(0xc2fe,3,17)});
 f.init({0xc9});f.step(10);f.check({O(0xc000,0xc9,4),R(0xc300,0x78,7),R(0xc301,0x56,10)});
 f.init({0x10,0xfe});f.step(8);f.check({O(0xc000,0x10,4),R(0xc001,0xfe,8)});
 f.init({0});f.m.requestNmi();f.step(11);f.check({W(0xc2ff,0xc0,8),W(0xc2fe,0,11)});assert(f.c().pc==0x66);
 f.init({0});f.c().iff1=true;f.c().interruptMode=2;f.c().i=0xc1;f.m.writeMemory(0xc1ff,0x44);f.m.writeMemory(0xc200,0x33);f.m.requestIrq();f.step(19);f.check({W(0xc2ff,0xc0,10),W(0xc2fe,0,13),R(0xc1ff,0x44,16),R(0xc200,0x33,19)});assert(f.c().pc==0x3344);
 // Sweep base, CB, ED, DD, FD and both indexed CB instruction families.
 // A memory event must be chronological, within the instruction, and at
 // the corresponding VDP phase; total device clocks must equal elapsed T.
 unsigned cases=0;for(int family=0;family<7;++family)for(int op=0;op<256;++op){
   if(family==0)f.init({Byte(op),0,0,0,0});
   if(family==1)f.init({0xcb,Byte(op),0,0,0});
   if(family==2)f.init({0xed,Byte(op),0,0,0});
   if(family==3)f.init({0xdd,Byte(op),0,0,0,0});
   if(family==4)f.init({0xfd,Byte(op),0,0,0,0});
   if(family==5)f.init({0xdd,0xcb,0,Byte(op),0});
   if(family==6)f.init({0xfd,0xcb,0,Byte(op),0});
   int n=f.m.stepCpu();assert(n>0);assert(f.m.vdp().scanlineCycles==n);std::uint64_t last=0;for(auto e:f.events){assert(e.t>last&&e.t<=unsigned(n)&&e.phase==int(e.t));last=e.t;}++cases;
 }
 std::cout<<"CP022 memory bus exact sequences and "<<cases<<" opcode cases PASS\n";
}
