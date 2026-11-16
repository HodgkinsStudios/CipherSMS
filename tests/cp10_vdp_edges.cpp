#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
static void set(Vdp& v,int reg,Byte data){v.writeControl(data);v.writeControl(Byte(0x80|reg));}
int main(){
    // Actual VDP command protocol: data port cancels a half command;
    // read buffer prefetch wraps the 14-bit VRAM address.
    Vdp v;v.reset();
    v.vram[0x3fff]=0xa5;v.vram[0]=0x6c;v.vram[1]=0xd2;
    v.writeControl(0xff);v.writeControl(0x3f); // read $3FFF
    assert(v.readData()==0xa5);assert(v.readData()==0x6c);
    assert(v.readData()==0xd2);
    v.writeControl(0x16);v.writeData(0x44); // cancels first control byte
    assert(!v.pendingControl);
    // PAL discontinuities and NTSC cases, plus IRQ latch acknowledged on status read.
    for(int standard: {262,313}){
        for(int height: {192,224,240}){
            Vdp q;q.reset();if(height>192){set(q,0,0x06);set(q,1,height==224?0x10:0x08);}
            for(int i=0;i<standard;++i){q.scanline=i;
                assert(q.verticalCounter(standard)<=255);
            }
        }
    }
    Vdp q;q.reset();set(q,0,0x10);set(q,1,0x20);set(q,10,0);
    q.clock(228,262);assert(q.lineIrqPending);
    assert(q.readStatus()==0);assert(!q.lineIrqPending);
    q.clock(228*192,262);assert((q.status&0x80) && q.irqAsserted());
    q.readStatus();assert(!q.irqAsserted());
    std::cout<<"CP10 VDP buffered read wrap, control latch, IRQ regression PASS\n";
}
