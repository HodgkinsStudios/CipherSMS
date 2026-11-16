// CP13: within-line Mode 4 sprite collision events and preceding-line SAT
// overflow, verified against an independent visible-pixel test fixture.
// Pixel-to-CPU phase remains provisional; check event ordering, status ack
// and chunk-size invariance rather than claiming real-console dot alignment.
#include "ciphersms/Core.hpp"
#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace ciphersms;
static void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
static void reg(Vdp& v,int r,Byte b){v.writeControl(b);v.writeControl(Byte(0x80|r));}
static void setup(Vdp& v){v.reset();reg(v,0,4);reg(v,1,0x40);reg(v,5,0x7e);v.cram[17]=0x3f;}
static void sprite(Vdp& v,int n,int y,int x,int pattern){
    v.vram[0x3f00+n]=Byte(y-1);
    v.vram[0x3f80+2*n]=Byte(x);
    v.vram[0x3f81+2*n]=Byte(pattern);
    v.vram[32*pattern]=0x80; // only first pixel of each sprite is opaque
}
static int cycleForPixel(int x){return 32+2*x/3;}
int main(){
    unsigned count=0;
    // Two separate pairs collide on the same line. A status acknowledgement
    // between those pixels should permit a second collision later that line.
    for(int first:{0,1,17,64,128,200,254}){
        Vdp v;setup(v);
        sprite(v,0,0,first,1);sprite(v,1,0,first,1);
        v.vram[0x3f02]=0xd0;
        const int event=cycleForPixel(first);
        v.clock(event-1,262);
        require(!(v.status&0x20),"sprite collision appeared before its pixel");
        v.clock(1,262);
        require(v.status&0x20,"sprite collision missing at its pixel");
        require(v.readStatus()&0x20,"sprite collision acknowledgement missing");
        v.clock(228-event,262);
        require(!(v.status&0x20),"acknowledged collision retriggered after pixel");
        ++count;
    }
    {
        Vdp v;setup(v);
        sprite(v,0,0,48,1);sprite(v,1,0,48,1);
        sprite(v,2,0,160,2);sprite(v,3,0,160,2);
        v.vram[0x3f04]=0xd0;
        v.clock(cycleForPixel(48),262);
        require(v.readStatus()&0x20,"first of two collisions was missed");
        v.clock(cycleForPixel(160)-cycleForPixel(48),262);
        require(v.readStatus()&0x20,"second collision did not relatch after ack");
        ++count;
    }
    // Nine transparent/offscreen sprites still trigger overflow during the
    // preceding line, and must not cause it to re-latch at render completion.
    for(int displayEnabled=0;displayEnabled<=1;++displayEnabled){
        Vdp v;setup(v);reg(v,1,displayEnabled?0x40:0);
        for(int i=0;i<9;++i){
            v.vram[0x3f00+i]=0; // each belongs to line 1
            v.vram[0x3f80+2*i]=255;
            v.vram[0x3f81+2*i]=0;
        }
        v.vram[0x3f09]=0xd0;
        v.clock(227,262);
        require(!(v.status&0x40),"SAT overflow detected before preceding-line boundary");
        v.clock(1,262);
        require(v.status&0x40,"SAT overflow not prefetched for next line");
        require(v.readStatus()&0x40,"SAT overflow status acknowledgement missing");
        v.clock(227,262);
        require(!(v.status&0x40),"sprite overflow incorrectly re-latched within the target line");
        v.clock(1,262);
        require(v.status&0x40,"next line with the same nine sprites should overflow again");
        ++count;
    }
    // Splitting a scanline clock must give the same status and framebuffer as
    // one large call, even if the call crosses a scanline boundary.
    {
        Vdp a,b;setup(a);setup(b);
        for(Vdp* v:{&a,&b}){
            sprite(*v,0,0,84,1);sprite(*v,1,0,84,1);
            v->vram[0x3f02]=0xd0;
        }
        a.clock(3*228+99,262);
        for(int i=0;i<3*228+99;++i)b.clock(1,262);
        require(a.status==b.status&&a.framebuffer==b.framebuffer&&
                a.scanline==b.scanline&&a.scanlineCycles==b.scanlineCycles,
                "sprite raster differed with clock chunking");
        ++count;
    }
    std::cout<<"CP13 sprite collision timing/overflow/status ack PASS: "<<count<<" cases\n";
}
