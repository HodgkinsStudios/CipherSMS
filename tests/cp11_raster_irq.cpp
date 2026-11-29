#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
#include <stdexcept>
using namespace ciphersms;
namespace {
void reg(Vdp& v,int r,Byte data){v.writeControl(data);v.writeControl(Byte(0x80|r));}
void check(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
}
int main(){
    // Vblank flag transitions at the start of line 193/225/241;
    // VINT output precedes the flag at T226 on the preceding line.
    std::uint64_t cases=0;
    for(int lines: {262,313})for(int height: {192,224,240}){
        Vdp v;v.reset();reg(v,0,Byte(0x06));
        reg(v,1,Byte(0x20|(height==224?0x10:height==240?0x08:0)));
        check(v.activeHeight()==height,"extended video height incorrect");
        v.clock(height*228,lines);
        check(v.scanline==height && !(v.status&0x80),"Vblank raised too early");
        check(!v.irqAsserted(),"Frame IRQ asserted at start of first blank line");
        v.clock(225,lines);
        check(!v.irqAsserted(),"Frame IRQ asserted before T226");
        v.clock(1,lines);
        check(v.irqAsserted() && !(v.status&0x80),"VINT output must precede flag");
        v.clock(1,lines);
        check(!(v.status&0x80),"Vblank raised midline prematurely");
        v.clock(1,lines);
        check(v.scanline==height+1 && (v.status&0x80),"Vblank flag at wrong scanline");
        check(v.irqAsserted(),"Vblank interrupt not delivered");
        const Byte status=v.readStatus();
        check(status&0x80,"Status acknowledgement lost vblank flag");
        check(!v.irqAsserted(),"IRQ not cleared on status acknowledgement");
        v.clock((lines-height-1)*228,lines);
        check(v.scanline==0 && v.frames==1,"frame wrap incorrect");
        ++cases;
    }
    // H-IRQ downcounter retains its underflow at R10=0 and clears only on
    // status read. H-IRQ pending must be gated by R0 bit 4 dynamically.
    Vdp v;v.reset();reg(v,0,0x04);reg(v,10,0);
    v.clock(228,262);
    check(v.lineIrqPending && !v.irqAsserted(),"H pending / mask interaction");
    reg(v,0,0x14);
    check(v.irqAsserted(),"Enabling IRQ after pending should assert");
    reg(v,0,0x04);
    check(!v.irqAsserted() && v.lineIrqPending,"Disabling H-IRQ clears pending");
    reg(v,0,0x14);
    check(v.irqAsserted(),"Re-enable H-IRQ does not see pending flag");
    v.readStatus();check(!v.lineIrqPending && !v.irqAsserted(),"H-IRQ acknowledge");
    // H-counter F4..FF,00..93,E9..F3 discontinuities, stable across lines.
    Vdp h;h.reset();
    const int tests[][2]={{0,0xf4},{16,0x00},{213,0xe9},{227,0xf3}};
    for(auto& test:tests){h.scanlineCycles=test[0];
        check(h.horizontalCounter()==test[1],"H counter discontinuity mismatch");}
    std::cout<<"CP11 VBlank/H-IRQ/scanline boundary PASS: "<<cases
             <<" mode/region cases, H counter and IRQ gating\n";
}
