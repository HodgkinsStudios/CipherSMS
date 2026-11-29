// CP019: byteplane shifter freezes once an individual sprite begins output;
// prior VRAM changes may still be observed by sprites later in the scanline.
#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
static int cycle(int x){return 24+(x*2)/3;}
static void init(Vdp& v){
    v.reset();v.regs[0]=4;v.regs[1]=0x40;v.regs[5]=0x7e;
    v.cram[17]=3;v.cram[18]=12;
    v.vram[0x3f00]=0;v.vram[0x3f01]=0;v.vram[0x3f02]=0xd0;
    v.vram[0x3f80]=40;v.vram[0x3f81]=1;
    v.vram[0x3f82]=160;v.vram[0x3f83]=2;
    for(int row=0;row<8;++row){v.vram[32+row*4]=0xff;v.vram[64+row*4+1]=0xff;}
}
int main(){
    Vdp a;init(a);a.clock(228+cycle(43),262);
    assert(a.spriteLineFetched[0]);assert(!a.spriteLineFetched[1]);
    // Existing sprite 0 has shifted at x40; its remaining row is latched.
    // Future sprite 1 is not yet fetched and sees its new X and bitplanes.
    a.vram[32+4]=0; a.vram[32+4+1]=0xff;
    a.vram[0x3f82]=112; a.vram[0x3f83]=1;
    a.clock(cycle(113)-cycle(43),262);
    assert(a.spriteLineFetched[1]);
    a.clock(228-cycle(113),262);
    assert(a.framebuffer[256+45]==0xffff0000u);
    assert(a.framebuffer[256+112]==0xffff0000u);
    assert(a.framebuffer[256+160]!=0xff00ff00u);
    // A post-fetch tile pattern mutation cannot alter the rest of this row.
    Vdp b;init(b);b.vram[0x3f80]=100;b.vram[0x3f81]=1;
    b.clock(228+cycle(102),262);assert(b.spriteLineFetched[0]);
    b.vram[32+4]=0;b.vram[32+4+1]=0xff;
    b.clock(228-cycle(102),262);
    assert(b.framebuffer[256+107]==0xffff0000u);
    // The clock scheduler must be chunk invariant with frozen sprite fetches.
    Vdp whole,sliced;init(whole);init(sliced);
    whole.clock(3*228,262);
    for(int i=0;i<3*228;++i)sliced.clock(1,262);
    assert(whole.framebuffer==sliced.framebuffer&&whole.status==sliced.status);
    std::cout<<"CP019 per-sprite shifter snapshot / chunk invariance PASS\n";
}
