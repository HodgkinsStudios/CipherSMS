// CP12: independent instruction-vs-port-bus timing oracle.
// Generate CPU instructions in work RAM and position VDP at known H/V edges.
#include "ciphersms/Core.hpp"
#include <filesystem>
#include <fstream>
#include <vector>
#include <stdexcept>
#include <iostream>
using namespace ciphersms;
static void check(bool v,const char* msg){if(!v)throw std::runtime_error(msg);}
static Machine machine(){
    const auto p=std::filesystem::temp_directory_path()/"ciphersms_cp12_bus.sms";
    const std::vector<Byte> rom(0x8000);
    {std::ofstream f(p,std::ios::binary);f.write((const char*)rom.data(),rom.size());}
    Machine m;std::string e;if(!m.loadRom(p,e))throw std::runtime_error(e);
    std::filesystem::remove(p);return m;
}
static Z80& cpu(Machine& m){return const_cast<Z80&>(m.cpu());}
int main(){
    unsigned count=0;
    // OUT (3Fh),A raises TH, latching H *after* its 11-T-state I/O bus
    // cycle rather than at instruction fetch time.
    {
        Machine m=machine();auto& c=cpu(m);c.pc=0xc000;c.a=0xff;m.writePort(0x3f,0xdd);
        m.writeMemory(0xc000,0xd3);m.writeMemory(0xc001,0x3f);
        m.vdp().scanlineCycles=220;
        const Byte before=m.vdp().horizontalCounter();
        check(m.stepCpu()==11,"OUT immediate timing");
        check(m.vdp().scanlineCycles==3&&m.vdp().scanline==1,"OUT VDP elapsed cycles");
        check(m.vdp().latchedHCounter==m.vdp().horizontalCounter(),"OUT TH latch occurred before bus cycle");
        check(m.vdp().latchedHCounter!=before,"OUT TH latch didn't advance");
        ++count;
    }
    // The VBlank flag is raised while IN (BFh) is executing. A read at the
    // end of its I/O bus cycle must see the pending bit and acknowledge it.
    {
        Machine m=machine();auto& c=cpu(m);c.pc=0xc000;c.a=0;
        m.writeMemory(0xc000,0xdb);m.writeMemory(0xc001,0xbf);
        auto& v=m.vdp();v.scanline=192;v.scanlineCycles=222;
        check(m.stepCpu()==11,"IN immediate timing");
        check(c.a&0x80,"IN status did not observe late frame IRQ");
        check(!(v.status&0x80),"IN status failed to acknowledge frame IRQ");
        check(v.scanline==193&&v.scanlineCycles==5,"IN VDP elapsed cycles");
        ++count;
    }
    // ED 41 OUT (C),B and ED 40 IN B,(C) run in 12 T-states. With ignored
    // DD prefix they run in 16, and the bus still samples the final phase.
    for(int prefix=0;prefix<2;++prefix){
        Machine m=machine();auto& c=cpu(m);c.pc=0xc000;c.b=0xff;c.c=0x3f;m.writePort(0x3f,0xdd);
        m.writeMemory(0xc000,Byte(prefix?0xdd:0xed));
        m.writeMemory(0xc001,Byte(prefix?0xed:0x41));
        if(prefix)m.writeMemory(0xc002,0x41);
        m.vdp().scanlineCycles=220;
        check(m.stepCpu()==(prefix?16:12),"ED OUT timing");
        check(m.vdp().latchedHCounter==m.vdp().horizontalCounter(),"ED OUT TH phase");
        ++count;
    }
    {
        Machine m=machine();auto& c=cpu(m);c.pc=0xc000;c.b=0;c.c=0xbf;
        m.writeMemory(0xc000,0xed);m.writeMemory(0xc001,0x40);
        m.vdp().scanline=192;m.vdp().scanlineCycles=221;
        check(m.stepCpu()==12,"ED IN timing");
        check(c.b&0x80,"ED IN status did not observe frame IRQ");
        check(!(m.vdp().status&0x80),"ED IN acknowledgement");
        ++count;
    }
    // PSG write at OUT's port phase: a divider tick just before the write
    // must use the previous tone period, not the newly latched value.
    {
        Machine m=machine();auto& c=cpu(m);c.pc=0xc000;c.a=0x81;
        m.writeMemory(0xc000,0xd3);m.writeMemory(0xc001,0x7f);
        Psg& p=m.psg();p.tonePeriods[0]=8;p.counters[0]=1;
        p.wave[0]=true;p.divider=8; // a tick occurs after 8 of the 11 cycles
        check(m.stepCpu()==11,"PSG OUT immediate timing");
        check(p.divider==3&&p.tonePeriods[0]==1,"PSG phase and data latch");
        check(p.wave[0]==false,"PSG write occurred before the previous-period tick");
        ++count;
    }
    // Repeated block input must clock only the early 13-T-state bus phase
    // before the port read, then all leftover 8 T-states (21 total).
    {
        Machine m=machine();auto& c=cpu(m);c.pc=0xc000;c.b=2;c.c=0xbf;
        c.h=0xc1;c.l=0;
        m.writeMemory(0xc000,0xed);m.writeMemory(0xc001,0xb2); // INIR
        m.vdp().scanline=192;m.vdp().scanlineCycles=220;
        check(m.stepCpu()==21,"INIR repeat T-states");
        check(m.readMemory(0xc100)&0x80,"INIR port read occurred before frame IRQ");
        check(c.b==1&&c.pc==0xc000,"INIR did not repeat");
        check(m.vdp().scanlineCycles==13,"INIR remaining cycles lost or doubled");
        ++count;
    }
    std::cout<<"CP12 port-bus/VDP temporal ordering PASS: "<<count<<" cases\n";
}
