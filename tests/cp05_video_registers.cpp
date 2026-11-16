#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
static void reg(Vdp& v,unsigned r,Byte d){v.writeControl(d);v.writeControl(Byte(0x80|r));}
int main(){
    Vdp v;v.reset();
    reg(v,0,0x14);reg(v,1,0x60);reg(v,10,0x02);
    // IRQ downcount uses one scanline past the visible active area.
    v.clock(228*192,262);assert(v.scanline==192);
    v.readStatus();v.lineIrqPending=false;
    v.lineCounter=0;
    v.clock(228,262);
    assert(v.scanline==193&&v.lineIrqPending);
    v.readStatus();v.clock(228,262);
    assert(v.scanline==194&&v.lineCounter==2);
    // Setting unused registers should not mutate the VDP state.
    v.reset();reg(v,11,0xff);reg(v,15,0xfa);
    assert(v.regs[11]==0&&v.regs[15]==0);
    // Data writes set read buffer; CRAM writes obey 32-byte mirroring.
    v.writeControl(0x03);v.writeControl(0xc0);
    v.writeData(0x3f);assert(v.cram[3]==0x3f && v.readBuffer==0x3f);
    v.writeControl(0x23);v.writeControl(0xc0);
    v.writeData(0x15);assert(v.cram[3]==0x15);
    // VDP I/O control write's pending byte is cancelled by a port data write.
    v.writeControl(0x9a);v.writeData(0x54);assert(!v.pendingControl);
    std::cout<<"CP05 port sequencer, IRQ line, register mask PASS\n";
}
