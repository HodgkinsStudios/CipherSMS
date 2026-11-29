#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
#include <initializer_list>
#include <vector>
using namespace ciphersms;
struct Fixture {
 Machine m;
 Z80& c(){return const_cast<Z80&>(m.cpu());}
 void init(std::initializer_list<Byte> bytes){m.reset();auto& z=c();z.pc=0xc000;z.sp=0xc300;z.wz=0x2800;z.h=0xc1;z.l=0;z.ix=0xc100;z.iy=0xc100;z.a=0x55;z.b=0xc2;z.c=0xff;z.d=0xc4;z.e=0;int i=0;for(Byte b:bytes)m.writeMemory(Word(0xc000+i++),b);m.writeMemory(0xc100,0);m.writeMemory(0xc300,0x78);m.writeMemory(0xc301,0x56);}
 void step(int t){assert(m.stepCpu()==t);}
};
struct Refresh {Word address;Machine::RefreshKind kind;std::uint64_t time;int phase;};
static void observe(void* ctx,Word a,Machine::RefreshKind k,std::uint64_t t,int phase){static_cast<std::vector<Refresh>*>(ctx)->push_back({a,k,t,phase});}
int main(){Fixture f;
 // Direct and pair load/store, low-byte wrap asymmetry.
 f.init({0x02});f.step(7);assert(f.c().wz==0x5500);
 f.init({0x0a});f.step(7);assert(f.c().wz==0xc300);
 f.init({0x32,0xff,0xc4});f.step(13);assert(f.c().wz==0x5500);
 f.init({0x3a,0xff,0xc4});f.step(13);assert(f.c().wz==0xc500);
 f.init({0x22,0xff,0xc4});f.step(16);assert(f.c().wz==0xc500);
 f.init({0xed,0x4b,0xff,0xc4});f.step(20);assert(f.c().wz==0xc500);
 f.init({0xdd,0x7e,0xff});f.step(19);assert(f.c().wz==0xc0ff);
 f.init({0xfd,0x36,0x7f,0x33});f.step(19);assert(f.c().wz==0xc17f);
 f.init({0xdd,0xcb,0xff,0x46});f.step(20);assert(f.c().wz==0xc0ff);
 f.init({0x09});f.step(11);assert(f.c().wz==0xc101);
 f.init({0xed,0x42});f.step(15);assert(f.c().wz==0xc101);
 f.init({0xe3});f.step(19);assert(f.c().wz==0x5678);
 f.init({0xed,0x67});f.step(18);assert(f.c().wz==0xc101);
 // Branches (taken and not taken); JP (HL) leaves WZ untouched.
 f.init({0xca,0x34,0x12});f.step(10);assert(f.c().pc==0xc003&&f.c().wz==0x1234);
 f.init({0xc4,0x34,0x12});f.c().f=0x40;f.step(10);assert(f.c().pc==0xc003&&f.c().wz==0x1234);
 f.init({0x20,0x05});f.c().f=0x40;f.step(7);assert(f.c().wz==0x2800);
 f.init({0x20,0x05});f.step(12);assert(f.c().wz==0xc007);
 f.init({0xe9});f.step(4);assert(f.c().wz==0x2800);
 f.init({0xc9});f.step(10);assert(f.c().wz==0x5678);
 f.init({0xcf});f.step(11);assert(f.c().wz==8);
 f.init({0xdb,0xff});f.step(11);assert(f.c().wz==0x5600);
 f.init({0xd3,0xff});f.step(11);assert(f.c().wz==0x5500);
 f.init({0xed,0x40});f.step(12);assert(f.c().wz==0xc300);
 f.init({0xed,0xa1});f.step(16);assert(f.c().wz==0x2801);
 f.init({0xed,0xa9});f.step(16);assert(f.c().wz==0x27ff);
 f.init({0xed,0xa0});f.step(16);assert(f.c().wz==0x2800);
 f.init({0xed,0xa2});f.step(16);assert(f.c().wz==0xc300);
 f.init({0xed,0xa3});f.step(16);assert(f.c().wz==0xc200);
 // BIT (HL) uses WZ, not HL or the memory value.
 for(unsigned xy=0;xy<4;++xy){f.init({0xcb,0x46});Byte bits=Byte((xy&1?8:0)|(xy&2?32:0));f.c().wz=Word(bits<<8);f.m.writeMemory(0xc100,0x28^bits);f.step(12);assert(f.c().f==Byte(0x54|bits));}
 // SCF/CCF observe preceding flag-producing operation; POP AF does not set Q.
 f.init({0x37,0x3f});f.c().a=0;f.c().f=0x28;f.step(4);assert(f.c().f==0x29&&f.c().q);f.step(4);assert(f.c().f==0x10);
 f.init({0x04,0x37});f.c().b=0x27;f.c().a=0;f.step(4);assert((f.c().f&0x28)==0x28&&f.c().q);f.step(4);assert(f.c().f==1);
 f.init({0x04,0xdd,0x37});f.c().b=0x27;f.c().a=0;f.step(4);f.step(8);assert(f.c().f==0x29);
 f.init({0xf1,0x37});f.m.writeMemory(0xc300,0x28);f.m.writeMemory(0xc301,0);f.step(10);assert(!f.c().q);f.step(4);assert(f.c().f==0x29);
 f.init({0x08,0x37});f.c().aAlt=0;f.c().fAlt=0x28;f.step(4);assert(!f.c().q);f.step(4);assert(f.c().f==0x29);
 // Repeating vs final block iterations, visible on interrupt.
 f.init({0xed,0xb0});f.c().a=0x0a;f.c().b=0;f.c().c=2;f.step(21);assert(f.c().pc==0xc000&&f.c().wz==0xc001&&(f.c().f&0x28)==0);f.step(16);assert((f.c().f&0x28)==0x28);
 f.init({0xed,0xb1});f.c().b=0;f.c().c=2;f.step(21);assert(f.c().wz==0xc001&&(f.c().f&0x28)==0);
 f.init({0xed,0xb2});f.c().b=2;f.c().c=0x7f;f.step(21);assert(f.c().wz==0xc001&&(f.c().f&0x28)==0);
 // HALT retains PC; R increments and data fetched from next PC is ignored.
 std::vector<Refresh> events;using K=Machine::RefreshKind;
 f.init({0x76,0x3c});f.m.setRefreshObserver(observe,&events);f.c().i=0xa5;f.c().a=0x55;f.c().r=0xfe;f.step(4);f.step(4);assert(f.c().halted&&f.c().pc==0xc001&&f.c().a==0x55&&f.c().r==0x80);
 f.m.requestNmi();f.step(11);assert(!f.c().halted&&f.c().wz==0x66);
 assert(events.size()==3&&events[0].address==0xa5ff&&events[0].kind==K::Opcode&&events[0].time==4);
 assert(events[1].address==0xa580&&events[1].kind==K::Halt&&events[1].time==8);
 assert(events[2].address==0xa581&&events[2].kind==K::Nmi&&events[2].time==13);
 f.init({0xdd,0xcb,0,0x46});events.clear();f.m.setRefreshObserver(observe,&events);f.step(20);assert(events.size()==2&&events[0].time==4&&events[1].time==8);
 f.init({0});events.clear();f.m.setRefreshObserver(observe,&events);f.c().iff1=true;f.m.requestIrq();f.step(13);assert(events.size()==1&&events[0].kind==K::Irq&&events[0].time==7);
 f.m.setRefreshObserver(nullptr,nullptr);
 // Hidden CPU state is part of the save format, not reset on load.
 f.init({0x04,0x37});f.c().wz=0x2800;f.c().b=0x27;f.c().a=0;f.step(4);auto state=f.m.saveState();Machine restored;std::string err;assert(restored.loadState(state.data(),state.size(),err));assert(restored.cpu().wz==0x2800&&restored.cpu().q);assert(restored.stepCpu()==4);f.step(4);assert(restored.saveState()==f.m.saveState());
 std::cout<<"CP024 WZ, Q, interrupted repeat and HALT checks PASS\n";
}
