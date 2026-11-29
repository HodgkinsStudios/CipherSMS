#include "ciphersms/Core.hpp"
#include <cassert>
#include <algorithm>
#include <array>
#include <iostream>
using namespace ciphersms;

static void writeRegister(Vdp& v,Byte r,Byte value){v.writeControl(value);v.writeControl(Byte(0x80|r));}
int main(){
    // RGB222 palette, name table, 4-bit planar tile and backdrop / priority.
    Vdp v;v.reset();
    writeRegister(v,0,0x04); // Mode 4
    writeRegister(v,1,0x40); // Display on
    writeRegister(v,2,0x0e); // Name table $3800
    writeRegister(v,5,0x7e); // SAT $3f00
    v.vram[0x3f00]=0xd0; // Terminate sprites
    v.cram[1]=0x03; // red
    v.cram[16]=0x30; // backdrop blue
    v.vram[0x3802]=1; // Name-table column 1 uses blank tile 1
    v.vram[0]=0xff; // Tile 0 first row: plane zero is 1 at all 8 pixels
    v.renderScanline(0);
    assert(v.framebuffer[0]==0xffff0000u);
    assert(v.framebuffer[7]==0xffff0000u);
    assert(v.framebuffer[8]==0xff000000u); // tile palette zero, not backdrop
    assert(v.framebuffer[0]!=0xff000000u);
    writeRegister(v,0,0x24); // blank leftmost eight pixels
    v.renderScanline(0);
    assert(v.framebuffer[0]==0xff0000ffu);
    assert(v.framebuffer[8]==0xff000000u); // tile palette zero, not backdrop
    writeRegister(v,0,0x04);

    // Sprites: early sprite has priority; 9th active sprite overflows.
    v.vram[0x3f00]=0;
    v.vram[0x3f01]=0xd0;
    v.vram[0x3f80]=16;v.vram[0x3f81]=1;
    v.vram[32]=0xff; // tile 1 row zero, plane 0 -> index 1
    v.cram[17]=0x0c; // green
    v.renderScanline(1);
    assert(v.framebuffer[16+256]==0xff00ff00u);
    for(int n=0;n<9;++n){v.vram[0x3f00+n]=0;v.vram[0x3f80+2*n]=20+n;v.vram[0x3f81+2*n]=1;}
    v.vram[0x3f09]=0xd0;
    v.status=0;
    v.renderScanline(1);
    assert((v.status&0x40)!=0);
    assert((v.status&0x20)!=0); // overlapping sprites
    assert((v.readStatus()&0x60)==0x60);
    assert(v.status==0);

    v.reset();
    writeRegister(v,0,0x14); // line irq enabled; mode 4
    writeRegister(v,1,0x60); // vblank irq enabled, display on
    writeRegister(v,10,0);
    v.clock(228,262); // first line complete
    assert(v.scanline==1 && v.lineIrqPending && v.irqAsserted());
    v.readStatus();assert(!v.irqAsserted());
    v.clock(228*192,262);
    assert(v.scanline==193 && (v.status&0x80) && v.irqAsserted());
    assert((v.readStatus()&0x80)!=0);
    v.clock(228*69,262);
    assert(v.frames==1 && v.scanline==0);
    v.scanline=219;assert(v.verticalCounter(262)==0xd5); // NTSC jump at DA->D5 (219 => 213)
    v.scanline=241;assert(v.verticalCounter(262)==235);

    Psg p;p.reset();assert(p.sample()==0);
    p.write(0x80);p.write(0x04); // tone channel 0, period 64
    p.write(0x90); // volume 0 loud
    int16_t hi=0,lo=0;
    for(int n=0;n<130;++n){p.clock(16);const auto sample=p.sample();hi=std::max(hi,sample);lo=std::min(lo,sample);}
    assert(hi>0 && lo<0 && p.tonePeriods[0]==64);

    Machine m;
    m.clockDevices(10000);
    assert(m.audioAvailable()>100);
    std::array<int16_t,4096> samples{};
    const std::size_t n=m.readAudio(samples.data(),samples.size());
    assert(n>100 && m.audioAvailable()==0);
    m.setPauseButton(true);assert(m.cpu().nmiPending);
    m.setPauseButton(false);
    m.reset();assert(!m.cpu().nmiPending);
    std::cout<<"CP03 VDP mode-4, scanline/irq, PSG and audio queue tests PASS\n";
}
