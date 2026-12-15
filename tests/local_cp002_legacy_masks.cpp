#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
int main(){
    unsigned cases=0;
    Vdp v;
    for(int model=0;model<2;++model)for(unsigned pm=0;pm<4;++pm)for(unsigned cm=0;cm<128;++cm){
        v.reset();v.model=VdpModel(model);v.regs[0]=2;v.regs[1]=0x40;
        v.regs[2]=7;v.regs[3]=Byte(0x80|cm);v.regs[4]=Byte(pm);v.regs[5]=0x7e;
        v.vram[0x3f00]=0xd0;
        for(unsigned third=0;third<3;++third)for(unsigned tile:{0u,7u,8u,31u,64u,127u,255u})for(unsigned py:{0u,7u}){
            const unsigned y=third*64+py,name=0x1c00+(y/8)*32;
            v.vram[name]=Byte(tile);
            // Independent character-index reference rather than byte-address masks.
            const unsigned character=third*256+tile;
            const unsigned pchar=model?character:character&(255u+pm*256u);
            const unsigned cchar=model?character:character&(7u+cm*8u);
            const unsigned pa=pchar*8+py,ca=0x2000+cchar*8+py;
            v.vram[pa]=0x80;v.vram[ca]=0x92;
            v.renderScanline(y);
            assert(v.framebuffer[y*256]==0xffff0000u);
            assert(v.framebuffer[y*256+1]==0xff00aa00u);
            v.vram[pa]=0;v.vram[ca]=0;v.vram[name]=0;
            ++cases;
        }
    }
    std::cout<<"Local CP002 Graphics II table masks: "<<cases<<" cases PASS\n";
}
