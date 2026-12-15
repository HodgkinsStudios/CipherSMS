#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
int main(){
    unsigned cases=0;
    // Reference-model search counts intersecting entries irrespective of colour,
    // X or blanking; only first four shift pixels. Not physical hardware proof.
    for(auto model:{VdpModel::SMS1,VdpModel::SMS2})
    for(int mode:{0,1,2,3})for(bool enabled:{false,true})
    for(int size:{8,16})for(int zoom:{1,2})for(int count=0;count<=6;++count)
    for(bool transparent:{false,true})for(bool overlap:{false,true}){
        Vdp v;v.reset();v.model=model;v.regs[0]=mode==2?2:0;
        v.regs[1]=Byte((enabled?64:0)|(mode==1?16:mode==3?8:0)|(size==16?2:0)|(zoom==2?1:0));
        v.regs[2]=1;v.regs[5]=0x7e;v.regs[6]=4;v.regs[7]=0;
        for(int i=0;i<32;++i)v.vram[0x3f00+i*4]=0xd0;
        for(int i=0;i<count;++i){auto a=0x3f00+i*4;v.vram[a]=0;v.vram[a+1]=Byte(overlap?32:32+i*32);v.vram[a+2]=4;v.vram[a+3]=(transparent&&i==0)?0:15;}
        for(int i=0;i<32;++i)v.vram[0x2020+i]=255;
        v.renderLegacyScanline(1);
        bool overflow=mode!=1&&count>4;
        bool collision=mode!=1&&enabled&&overlap&&std::min(count,4)-(transparent&&count?1:0)>=2;
        assert(bool(v.status&0x40)==overflow);assert(bool(v.status&0x20)==collision);
        if(overflow)assert((v.status&31)==4);
        if(!enabled)for(int x=0;x<256;++x)assert(v.framebuffer[256+x]==0xff000000u);
        assert((v.readStatus()&0x60)==((overflow?0x40:0)|(collision?0x20:0)));assert(v.status==0);
        v.scanline=1;v.scanlineCycles=0;v.clock(228,262);
        assert(bool(v.status&0x40)==overflow);assert(bool(v.status&0x20)==collision);
        ++cases;
    }
    std::cout<<cases<<" legacy display/search/overflow/collision combinations PASS\n";
}
