#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
static void reg(Vdp& v,unsigned r,Byte b){v.writeControl(b);v.writeControl(Byte(0x80|r));}
static void verify(int lines,int height,int before,Byte previous,Byte next){
    Vdp v;v.reset();
    if(height!=192){reg(v,0,0x06);reg(v,1,height==224?0x10:0x08);}
    assert(v.activeHeight()==height);
    v.scanline=before;assert(v.verticalCounter(lines)==previous);
    v.scanline=before+1;assert(v.verticalCounter(lines)==next);
    v.scanline=lines-1;assert(v.verticalCounter(lines)==0xff || (lines==262&&height==240));
    v.scanline=0;assert(v.verticalCounter(lines)==0);
}
int main(){
    verify(262,192,0xda,0xda,0xd5);
    verify(262,224,0xea,0xea,0xe5);
    verify(313,192,0xf2,0xf2,0xba);
    verify(313,224,0x102,0x02,0xca);
    verify(313,240,0x10a,0x0a,0xd2);
    // Line IRQ from reg10=0: each displayed line underflows; status read
    // acknowledges line and frame latches without erasing the VDP configuration.
    Vdp v;v.reset();reg(v,0,0x10);reg(v,1,0x20);reg(v,10,0);
    v.clock(228,262);assert(v.lineIrqPending&&v.irqAsserted());
    assert(v.readStatus()==0);assert(!v.lineIrqPending&&!v.irqAsserted());
    v.clock(228,262);assert(v.lineIrqPending);
    v.readStatus();v.clock(228*191,262);
    assert((v.status&0x80)!=0 && v.irqAsserted());
    v.readStatus();assert(!v.irqAsserted());
    std::cout<<"CP09 PAL/NTSC V counter transitions and interrupt status PASS\n";
}
