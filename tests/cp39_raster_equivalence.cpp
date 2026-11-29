// Exact raster scheduling and independent planar bit extraction checks.
#include "ciphersms/Core.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
using namespace ciphersms;
static Byte reference(const Vdp& v,int tile,int row,int x,bool sprite){
    unsigned result=0;
    for(unsigned plane=0;plane<4;++plane){
        unsigned addr=((tile&511)*32+(row&7)*4+plane)&0x3fff;
        if(v.model==VdpModel::SMS1){
            if(sprite)addr&=0x27ffu|((v.regs[6]&3u)<<11);
            else if(plane<2)addr&=0x003fu|(unsigned(v.regs[3])<<6);
            else addr&=0x07ffu|((v.regs[4]&7u)<<11);
        }
        result|=((v.vram[addr]>>(7-x))&1u)<<plane;
    }
    return Byte(result);
}
int main(){
    Vdp v;v.reset();v.regs[0]=4;v.regs[1]=0;v.cram[16]=63;
    unsigned intervals=0, rows=0;
    // Every legal single-line clock interval: white pixels must occur at
    // exactly the old scalar event test's positions, no extra or missing dots.
    for(int start=0;start<228;++start)for(int end=start+1;end<=228;++end){
        v.scanline=0;v.scanlineCycles=start;v.spriteCandidatesValid=true;v.spriteLineValid=true;v.spriteCandidateCount=0;v.spriteLineCount=0;
        std::fill_n(v.framebuffer.begin(),Vdp::Width,0x12345678u);
        v.clock(end-start,262);
        for(int x=0;x<Vdp::Width;++x){int at=24+2*x/3;assert(v.framebuffer[x]==((at>start&&at<=end)?0xffffffffu:0x12345678u));}
        ++intervals;
    }
    std::mt19937 rng(0x390039);
    for(unsigned model=0;model<2;++model){
        v.reset();v.model=VdpModel(model);v.regs[0]=4;v.regs[1]=0x40;v.regs[2]=15;v.regs[5]=0x7f;
        for(auto& b:v.vram)b=Byte(rng());
        for(int i=0;i<8192;++i){
            v.regs[3]=Byte(rng());v.regs[4]=Byte(rng());v.regs[6]=Byte(rng());
            const int tile=rng()%512, row=rng()%8;const bool flip=(i&1)!=0,vertical=(i&2)!=0;
            const unsigned entry=unsigned(tile)|(flip?0x200:0)|(vertical?0x400:0);
            const unsigned addr=0x3800;v.vram[addr]=Byte(entry);v.vram[addr+1]=Byte(entry>>8);v.backgroundFetch.valid=false;v.latchedHScroll=0;v.latchedVScroll=0;
            v.fetchBackgroundTile(row,0);
            for(int x=0;x<8;++x)assert(v.backgroundFetch.pixels[x]==reference(v,tile,vertical?7-row:row,flip?7-x:x,false));
            // Sprite fetch from SAT attr (SMS1 R5.0 set, same attr address).
            v.spriteCandidates[0]={0,Byte(row)};v.vram[0x3f80]=42;v.vram[0x3f81]=Byte(tile);
            v.fetchSpriteAt(0);const int st=(tile&255)|((v.regs[6]&4)?256:0);
            for(int x=0;x<8;++x)assert(v.spriteLineCache[0].pixels[x]==reference(v,st,row,x,true));
            rows+=2;
        }
    }
    std::cout<<"CP039: "<<intervals<<" raster intervals, "<<rows<<" planar rows PASS\n";
}
