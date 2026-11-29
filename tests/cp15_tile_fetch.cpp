// CP15: synthetic Mode 4 tile-row fetch and shifter/CRAM tests.
// These checks are intentionally independent of any game-specific behavior.
#include "ciphersms/Core.hpp"
#include <cstdint>
#include <iostream>
#include <stdexcept>
using namespace ciphersms;
static void ck(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
static std::uint32_t color(Byte v){return 0xff000000u|std::uint32_t((v&3)*85)<<16|
    std::uint32_t(((v>>2)&3)*85)<<8|std::uint32_t(((v>>4)&3)*85);}
static int cycle(int x){return 24+(x*2)/3;}
static void init(Vdp& v){
    v.reset();v.regs[0]=4;v.regs[1]=0x40;v.regs[2]=0xe;v.regs[5]=0x7e;
    v.vram[0x3f00]=0xd0;v.cram[1]=3;v.cram[2]=12;v.cram[16]=0;
    for(int row=0;row<8;++row){v.vram[row*4]=0xff;v.vram[32+row*4+1]=0xff;}
}
int main(){
    unsigned cases=0;
    // Forbid retroactive updates to a fetched 8-pixel tile, but allow the
    // next tile column to fetch new pattern bytes from the same tile.
    {
        Vdp v;init(v);
        v.clock(cycle(50),262);
        ck(v.framebuffer[48]==color(3),"initial tile row wrong");
        v.vram[0]=0;v.vram[1]=0xff;
        v.clock(228-cycle(50),262);
        ck(v.framebuffer[48]==color(3),"previous pixels changed");
        ck(v.framebuffer[53]==color(3),"pixel within already fetched tile mutated");
        ck(v.framebuffer[60]==color(12),"new tile failed to fetch modified pattern");
        ++cases;
    }
    // Unlike VRAM pattern bytes, CRAM changes are visible at the output DAC
    // as subsequent pixels are emitted, even within the SAME fetched tile.
    {
        Vdp v;init(v);v.clock(cycle(50),262);
        v.cram[1]=12;v.clock(228-cycle(50),262);
        ck(v.framebuffer[48]==color(3),"CRAM altered old pixel");
        ck(v.framebuffer[53]==color(12),"CRAM did not affect new pixel");
        ++cases;
    }
    // The name-table entry itself is fetched/latch-protected for the tile.
    {
        Vdp v;init(v);
        // tile 1 has bitplane 1 (index 2). Other entries select tile 0.
        v.clock(cycle(50),262);
        const unsigned ent=0x3800+6*2;
        v.vram[ent]=1;
        v.clock(228-cycle(50),262);
        ck(v.framebuffer[53]==color(3),"name-table write modified current tile");
        ck(v.framebuffer[60]==color(3),"next tile name-table entry changed unexpectedly");
        ++cases;
    }
    // Rendered result and flags must not depend on clock chunking.
    for(int scroll:{0,3,7,31,255}){
        Vdp a,b;init(a);init(b);a.latchedHScroll=Byte(scroll);b.latchedHScroll=Byte(scroll);
        for(int i=0;i<32;++i){a.vram[0x3800+i*2]=Byte(i&1);b.vram[0x3800+i*2]=Byte(i&1);}
        a.clock(228*3,262);for(int i=0;i<228*3;++i)b.clock(1,262);
        ck(a.framebuffer==b.framebuffer && a.status==b.status,"clock chunking altered tile fetch");
        ++cases;
    }
    // Palette selection + BG priority must use latched name attributes while
    // reading live CRAM. A direct whole-line renderer remains a useful static
    // reference when no midline VRAM mutations occur.
    for(int scroll:{0,1,8,63,128,255}){
        Vdp clocked,whole;init(clocked);init(whole);
        clocked.latchedHScroll=Byte(scroll);whole.latchedHScroll=Byte(scroll);
        for(int i=0;i<32;++i){
            const Word entry=Word((i&1)|((i%3==0)?0x0800:0)|((i%5==0)?0x1000:0));
            clocked.vram[0x3800+i*2]=whole.vram[0x3800+i*2]=Byte(entry);
            clocked.vram[0x3801+i*2]=whole.vram[0x3801+i*2]=Byte(entry>>8);
        }
        clocked.cram[17]=whole.cram[17]=0x30;
        clocked.clock(228,262);whole.renderScanline(0);
        for(int x=0;x<256;++x)
            ck(clocked.framebuffer[x]==whole.framebuffer[x],"static raster differs from direct renderer");
        ++cases;
    }
    // Scroll lock applies to tile columns >= 24 even with a nonzero
    // horizontal fine scroll. Its boundary is therefore 192 + fineScroll.
    for(int fine=0;fine<8;++fine){
        Vdp v;init(v);v.regs[0]|=0x80;
        v.latchedHScroll=Byte(fine);v.latchedVScroll=8;
        // y=0, fine-scroll line fetches name-table row1 before column 24,
        // and name-table row0 from column24 onward.
        for(int col=0;col<32;++col){
            v.vram[0x3800+col*2]=0; // tile0 red
            v.vram[0x3800+64+col*2]=1; // tile1 green
        }
        v.clock(228,262);
        ck(v.framebuffer[192+fine-1]==color(12),"right-lock activated before tile column 24");
        ck(v.framebuffer[192+fine]==color(3),"right-lock failed at tile column 24");
        ++cases;
    }
    std::cout<<"CP15 Mode4 background tile fetch/DAC: "<<cases<<" cases PASS\n";
}
