#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
static void set(Vdp& v,int reg,Byte data){v.writeControl(data);v.writeControl(Byte(0x80|reg));}
int main(){
    Vdp v;v.reset();set(v,0,0x04);set(v,1,0x40);set(v,5,0x7e); // SAT $3f00
    v.cram[17]=0x3f;
    // Sprite patterns are four independent bitplanes, 8 rows per 8x8 tile.
    v.vram[32]=0x80; // tile 1, row 0, first pixel colour index 1
    v.vram[0x3f00]=255;v.vram[0x3f01]=255;
    v.vram[0x3f80]=20;v.vram[0x3f81]=1;
    v.vram[0x3f82]=20;v.vram[0x3f83]=1;
    v.vram[0x3f02]=208; // 192-line mode SAT terminator
    v.renderScanline(0);
    assert(v.status&0x20); // two opaque sprite pixels overlap
    assert(v.framebuffer[20]==0xffffffffu);
    assert(v.readStatus()&0x20);assert(!(v.status&0x20));
    v.status=0;for(int n=0;n<9;++n){
        v.vram[0x3f00+n]=255;
        v.vram[0x3f80+2*n]=Byte(30+n*10);
        v.vram[0x3f81+2*n]=1;
    }
    v.vram[0x3f09]=208;
    v.renderScanline(0);assert(v.status&0x40); // ninth sprite rejected
    assert(v.framebuffer[30]==0xffffffffu);
    assert(v.framebuffer[110]!=0xffffffffu); // ninth wasn't rendered
    v.readStatus();assert(v.status==0);
    std::cout<<"CP10 sprite collision, eight-per-line limit and status ack PASS\n";
}
