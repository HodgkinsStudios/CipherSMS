// CP14 Mode-4 SAT Y search: membership/row comes from the preceding line,
// not from a fresh 64-entry search every time CPU clock() is invoked.
#include "ciphersms/Core.hpp"
#include <cstdint>
#include <iostream>
#include <stdexcept>
using namespace ciphersms;
static void check(bool b,const char* text){if(!b)throw std::runtime_error(text);}
static void init(Vdp& v){
    v.reset();v.regs[0]=4;v.regs[1]=0x40;v.regs[2]=0xe;
    v.regs[5]=0x7e;v.regs[6]=0;
    // One opaque red sprite; tile 1 is separate from blank background tile 0.
    for(int row=0;row<8;++row)v.vram[32+row*4]=0xff;
    v.cram[17]=3;v.vram[0x3f00]=0;
    v.vram[0x3f01]=0xd0; // terminate after first sprite
    v.vram[0x3f80]=120;v.vram[0x3f81]=1;
}
int main(){
    constexpr std::uint32_t red=0xffff0000;
    unsigned cases=0;
    {
        Vdp v;init(v);
        v.clock(228,262); // line 0 searches SAT Y for upcoming line 1
        check(v.scanline==1 && v.spriteCandidateCount==1,"line 1 sprite not prefetched");
        v.vram[0x3f00]=100; // move Y away AFTER membership was latched
        v.clock(228,262);
        check(v.framebuffer[1*256+120]==red,"sprite disappeared after midline Y rewrite");
        ++cases;
    }
    {
        Vdp v;init(v);v.vram[0x3f00]=100;
        v.clock(228,262);
        check(v.spriteCandidateCount==0,"out-of-range Y incorrectly selected");
        v.vram[0x3f00]=0; // move Y onto line 1 AFTER Y search
        v.clock(228,262);
        check(v.framebuffer[1*256+120]!=red,"midline Y change retroactively inserted sprite");
        ++cases;
    }
    {
        Vdp a,b;init(a);init(b);
        a.clock(228,262);for(int i=0;i<228;++i)b.clock(1,262);
        a.vram[0x3f00]=100;b.vram[0x3f00]=100;
        a.clock(228,262);for(int i=0;i<228;++i)b.clock(1,262);
        check(a.framebuffer==b.framebuffer && a.status==b.status,
              "sprite prefetch differs with CPU clock chunk size");
        ++cases;
    }
    {
        Vdp v;init(v);
        for(int n=0;n<9;++n){v.vram[0x3f00+n]=0;v.vram[0x3f80+n*2]=255;}
        v.clock(228,262);
        check((v.status&0x40)!=0,"ninth invisible sprite did not latch overflow");
        check(v.spriteCandidateCount==8,"sprite Y pipeline selected more than eight");
        v.vram[0x3f08]=100;
        v.clock(228,262);
        check((v.status&0x40)!=0,"sprite overflow should remain until status read");
        check(v.readStatus()&0x40,"overflow not observable at status port");
        ++cases;
    }
    std::cout<<"CP14 Mode4 prior-scanline SAT Y prefetch PASS: "<<cases<<" cases\n";
}
