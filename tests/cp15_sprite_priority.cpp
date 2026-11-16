#include "ciphersms/Core.hpp"
#include <cstdint>
#include <iostream>
#include <stdexcept>
using namespace ciphersms;
static void ck(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
static int cycle(int x){return 32+(x*2)/3;}
static void init(Vdp& v){
    v.reset();v.regs[0]=4;v.regs[1]=0x40;v.regs[2]=0xe;v.regs[5]=0x7e;
    v.cram[1]=3;v.cram[17]=12;v.cram[18]=48;
    for(int row=0;row<8;++row){
        v.vram[row*4]=0xff; // red BG
        v.vram[32+row*4]=0xff; // green sprite tile 1
        v.vram[64+row*4+1]=0xff; // blue sprite tile 2
    }
    v.vram[0x3f00]=0;v.vram[0x3f01]=0;
    v.vram[0x3f02]=0xd0; // two sprites on line 1
    v.vram[0x3f80]=40;v.vram[0x3f81]=1;
    v.vram[0x3f82]=40;v.vram[0x3f83]=2;
}
int main(){
    unsigned cases=0;
    // SAT order wins in sprite overlap, while collision remains set.
    {
        Vdp v;init(v);v.clock(228*2,262);
        ck(v.framebuffer[256+40]==0xff00ff00u,"first sprite priority lost");
        ck((v.status&0x20)!=0,"sprite collision missing");++cases;
    }
    // Background priority hides sprite pixels, but not collision detection.
    {
        Vdp v;init(v);v.vram[0x3800+5*2+1]=0x10;
        v.clock(228*2,262);
        ck(v.framebuffer[256+40]==0xffff0000u,"background priority must hide sprite");
        ck(v.status&0x20,"priority incorrectly suppressed collision");++cases;
    }
    // Leftmost column mask suppresses collisions wholly inside x=0..7.
    {
        Vdp v;init(v);v.regs[0]|=0x20;
        v.vram[0x3f80]=v.vram[0x3f82]=0;
        v.clock(228*2,262);
        ck(!(v.status&0x20),"masked x0..7 reported sprite collision");++cases;
    }
    // Collision becomes legal when the same sprites extend into x=8.
    {
        Vdp v;init(v);v.regs[0]|=0x20;
        v.vram[0x3f80]=v.vram[0x3f82]=6;
        v.clock(228+cycle(7),262);
        ck(!(v.status&0x20),"masked collision appeared too early");
        v.clock(cycle(9)-cycle(7),262);
        ck(v.status&0x20,"visible x8+ sprite collision missing");++cases;
    }
    // Hardware's preceding-line search caches membership, NOT the X/tile
    // bytes. Changing X/tile in the active line changes later sprite pixels.
    {
        Vdp v;init(v);v.vram[0x3f82]=180;
        v.clock(228+cycle(60),262);
        v.vram[0x3f82]=120;
        v.vram[0x3f83]=2;
        v.clock(228-cycle(60),262);
        ck(v.framebuffer[256+120]==0xff0000ffu,"live SAT X/tile not read on display line");
        ++cases;
    }
    // Split clock calls and one large clock call must agree across an IRQ and
    // sprite display boundary, including enlarged sprites.
    for(int zoom=0;zoom<2;++zoom)for(int size16=0;size16<2;++size16){
        Vdp a,b;init(a);init(b);
        a.regs[1]=b.regs[1]=Byte(0x40|zoom|(size16?2:0));
        a.clock(228*3,262);for(int i=0;i<228*3;++i)b.clock(1,262);
        ck(a.framebuffer==b.framebuffer && a.status==b.status,"sprite raster chunking mismatch");
        ++cases;
    }
    std::cout<<"CP15 Mode4 sprite priority/mask/live SAT: "<<cases<<" cases PASS\n";
}
