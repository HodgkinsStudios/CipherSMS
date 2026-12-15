#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
// Reference coordinate conversion: compare raw SAT Y against F0 before
// compensating the one-line sprite coordinate offset (MAME 315_5124).
static int rowFor(unsigned raw,int y,int height,int zoom){
    int delta=y-1-int(raw)+(raw>=0xf0?256:0);
    return delta>=0&&delta<height*zoom?delta/zoom:-1;
}
int main(){
    Vdp v; unsigned cases=0,legacy=0;
    for(auto model:{VdpModel::SMS1,VdpModel::SMS2})for(int display:{192,224,240}){
        if(model==VdpModel::SMS1&&display!=192)continue;
        v.reset();v.model=model;v.regs[0]=display==192?4:6;v.regs[5]=0x7f;v.regs[6]=3;v.regs[2]=15;v.regs[3]=255;v.regs[4]=7;
        v.cram[17]=63;v.vram[32]=0xff;
        for(int row=0;row<16;++row)v.vram[32+(row/8)*32+(row%8)*4]=255;
        for(int size:{8,16})for(int zoom:{1,2}){
            v.regs[1]=Byte(0x40|(display==224?0x10:display==240?8:0)|(size==16?2:0)|(zoom==2?1:0));
            assert(v.activeHeight()==display);
            for(unsigned raw=0;raw<256;++raw){
                // 64 entries, first nine candidates identical; use the rest
                // at Y=0 (only examine them through the count cap).
                v.vram.fill(0);for(int r=0;r<16;++r)v.vram[64+r*4]=255;
                for(int n=0;n<64;++n){v.vram[0x3f00+n]=Byte(raw);v.vram[0x3f80+2*n]=20;v.vram[0x3f81+2*n]=2;}
                for(int y=0;y<display;++y){
                    const int row=(display==192&&raw==0xd0)?-1:rowFor(raw,y,size,zoom);
                    v.status=0;v.prepareSpriteLine(y);
                    assert(v.spriteCandidateCount==(row<0?0:8));
                    assert(bool(v.status&0x40)==(row>=0));
                    assert(v.spriteOverflowAt(y)==(row>=0));
                    if(row>=0)for(int n=0;n<8;++n)assert(v.spriteCandidates[n].row==row);
                    ++cases;
                }
                // Explicit rendered-pixel checks at both wrap boundaries.
                if(raw>=0xee)for(int y:{0,1,7,15,16,31,display-1}){
                    int row=rowFor(raw,y,size,zoom);v.status=0;v.renderScanline(y);
                    assert((v.framebuffer[y*256+20]==0xffffffffu)==(row>=0));
                    assert(bool(v.status&0x20)==(row>=0));
                    v.scanline=y;v.scanlineCycles=0;v.backgroundFetch.valid=false;v.status=0;v.prepareSpriteLine(y);v.clock(196,313);
                    assert((v.framebuffer[y*256+20]==0xffffffffu)==(row>=0));
                    assert(bool(v.status&0x20)==(row>=0));
                }
            }
        }
    }
    for(auto model:{VdpModel::SMS1,VdpModel::SMS2})for(int size:{8,16})for(int zoom:{1,2}){
        v.reset();v.model=model;v.regs[0]=0;v.regs[1]=Byte(0x40|(size==16?2:0)|(zoom==2?1:0));v.regs[5]=0x7e;v.regs[6]=0;
        for(int n=0;n<32;++n){v.vram[0x3f00+n*4]=0xd0;}v.vram[0x3f01]=20;v.vram[0x3f02]=4;v.vram[0x3f03]=15;
        for(int i=32;i<64;++i)v.vram[i]=255;
        for(unsigned raw=0xee;raw<=0xff;++raw)for(int y=0;y<32;++y){
            v.vram[0x3f00]=Byte(raw);v.renderLegacyScanline(y);
            assert((v.framebuffer[y*256+20]==0xffffffffu)==(rowFor(raw,y,size,zoom)>=0));++legacy;
        }
    }
    std::cout<<cases<<" Mode 4 coordinate/overflow cases, "<<legacy<<" legacy edge cases PASS\n";
}
