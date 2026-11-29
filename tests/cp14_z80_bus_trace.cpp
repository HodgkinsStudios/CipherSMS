// Independent CP14 Z80 bus-address verification for block I/O, immediate I/O,
// and ED-prefixed port instructions. Observer is C++ only; C ABI is unchanged.
#include "ciphersms/Core.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace ciphersms;
static void check(bool b,const char* what){if(!b)throw std::runtime_error(what);}
struct Event {Word address;bool write;std::uint64_t tstate;int vdpCycle;};
static void observe(void* user,Word p,bool write,std::uint64_t tstate,int cycle){
    static_cast<std::vector<Event>*>(user)->push_back({p,write,tstate,cycle});
}
static Machine fixture(){
    const auto path=std::filesystem::temp_directory_path()/"ciphersms_cp14_z80_trace.sms";
    std::vector<Byte> rom(32768);
    {std::ofstream f(path,std::ios::binary);f.write((const char*)rom.data(),rom.size());}
    Machine m;std::string e;check(m.loadRom(path,e),"synthetic ROM load failed");
    std::filesystem::remove(path);return m;
}
int main(){
    unsigned cases=0;
    // Ports are not merely 8-bit: B is driven onto the upper address pins.
    for(Byte op:{Byte(0xA2),Byte(0xAA),Byte(0xB2),Byte(0xBA),
                 Byte(0xA3),Byte(0xAB),Byte(0xB3),Byte(0xBB)})
    for(int b:{1,2,3,0x80,0xff}){
        Machine m=fixture();auto& c=const_cast<Z80&>(m.cpu());
        c.pc=0xc000;c.h=0xc1;c.l=0x20;c.b=Byte(b);c.c=0xe0;
        m.writeMemory(0xc000,0xed);m.writeMemory(0xc001,op);
        m.writeMemory(0xc120,0x51);m.writeMemory(0xc11f,0x51);
        std::vector<Event> events;m.setPortBusObserver(observe,&events);
        const bool isOutput=(op&3)==3;
        const int elapsed=m.stepCpu();
        const bool repeat=(op&0x10)!=0;
        check(elapsed==(repeat&&b!=1?21:16),"block I/O T-state mismatch");
        check(events.size()==1,"block I/O must issue one port event per step");
        const Word expected=Word(((isOutput?Byte(b-1):Byte(b))*256)|0xe0);
        check(events[0].address==expected,"incorrect full 16-bit bus address");
        check(events[0].write==isOutput,"incorrect bus direction");
        const int phase=isOutput?16:13;
        check(events[0].tstate==phase && events[0].vdpCycle==phase,
              "block I/O event at incorrect machine-cycle boundary");
        check(c.b==Byte(b-1),"block I/O B counter mismatch");
        check(c.pc==(repeat&&b!=1?0xc000:0xc002),"block I/O repeat PC mismatch");
        if(!isOutput)check(m.readMemory(0xc120)==0xff,"input byte write to RAM mismatch");
        ++cases;
    }
    for(const Byte op:{Byte(0xB2),Byte(0xB3)}){
        Machine m=fixture();auto& c=const_cast<Z80&>(m.cpu());
        c.pc=0xc000;c.h=0xc2;c.l=0x40;c.b=2;c.c=0xe0;
        m.writeMemory(0xc000,0xed);m.writeMemory(0xc001,op);
        m.writeMemory(0xc240,0x77);m.writeMemory(0xc241,0x55);
        std::vector<Event> ev;m.setPortBusObserver(observe,&ev);
        check(m.stepCpu()==21 && m.stepCpu()==16,"repeat I/O timing mismatch");
        check(ev.size()==2,"repeat I/O event count");
        const bool out=op==0xB3;
        check(ev[0].address==Word((out?1:2)*256+0xe0) &&
              ev[1].address==Word((out?0:1)*256+0xe0),"repeat I/O high-address bytes");
        const int phase=out?16:13;
        check(ev[0].tstate==phase && ev[1].tstate==phase+21,"repeat I/O absolute bus T-states");
        check(ev[0].vdpCycle==phase && ev[1].vdpCycle==phase+21,"repeat I/O video time");
        check(c.b==0 && c.pc==0xc002,"repeat I/O final register state");
        ++cases;
    }
    for(const Byte op:{Byte(0xdb),Byte(0xd3)}){
        Machine m=fixture();auto& c=const_cast<Z80&>(m.cpu());
        c.pc=0xc000;c.a=0x39;
        m.writeMemory(0xc000,op);m.writeMemory(0xc001,0xe0);
        std::vector<Event> ev;m.setPortBusObserver(observe,&ev);
        check(m.stepCpu()==11 && ev.size()==1,"immediate I/O event");
        check(ev[0].address==0x39e0 && ev[0].write==(op==0xd3),"immediate 16-bit address");
        check(ev[0].tstate==11 && ev[0].vdpCycle==11,"immediate I/O bus phase");
        ++cases;
    }
    for(const Byte op:{Byte(0x40),Byte(0x41)}){
        Machine m=fixture();auto& c=const_cast<Z80&>(m.cpu());
        c.pc=0xc000;c.b=0x44;c.c=0xe0;
        m.writeMemory(0xc000,0xed);m.writeMemory(0xc001,op);
        std::vector<Event> ev;m.setPortBusObserver(observe,&ev);
        check(m.stepCpu()==12 && ev.size()==1,"ED I/O event");
        check(ev[0].address==0x44e0 && ev[0].write==(op==0x41),"ED I/O full address");
        check(ev[0].tstate==12 && ev[0].vdpCycle==12,"ED I/O bus phase");
        ++cases;
    }
    std::cout<<"CP14 Z80 16-bit I/O trace and bus phase PASS: "<<cases<<" cases\n";
}
