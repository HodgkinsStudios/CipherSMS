#include "ciphersms/Core.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
using namespace ciphersms;
static void reg(Vdp& v,unsigned n,Byte b){v.writeControl(b);v.writeControl(Byte(0x80|n));}
static constexpr std::uint32_t BLACK=0xff000000u,WHITE=0xffffffffu, RED=0xffff0000u, GREEN=0xff00aa00u;
int main(){
    Vdp v;
    // Legacy Graphics I: name, pattern, 8-tile color groups, fixed palette,
    // independent of palette RAM writes.
    v.reset();reg(v,1,0x40);reg(v,2,0x01);reg(v,3,0x20);reg(v,4,0);
    v.vram[0x0400]=3;v.vram[3*8]=0x80;v.vram[0x800]=0xf2;
    v.cram.fill(0x3f);v.renderScanline(0);
    assert(v.framebuffer[0]==WHITE);
    assert(v.framebuffer[1]==GREEN);
    // Legacy Graphics II: separate pattern/color data per 64-line screen third.
    v.reset();reg(v,0,0x02);reg(v,1,0x40);reg(v,2,0x01);reg(v,3,0x80);reg(v,4,0);
    v.vram[0x400]=1;v.vram[0x500]=2; // names for y=0 and y=64
    v.vram[8]=0x80;v.vram[0x800+16]=0x80;
    v.vram[0x2000+8]=0xf2; // y=0, white and green
    v.vram[0x2000+0x800+16]=0x92; // y=64, red and green
    v.renderScanline(0);v.renderScanline(64);
    assert(v.framebuffer[0]==WHITE);
    assert(v.framebuffer[64*256]==RED);
    assert(v.framebuffer[64*256+1]==GREEN);
    // Legacy text: 40 columns * 6 pixels, 8-pixel borders, no sprites.
    v.reset();reg(v,1,0x50);reg(v,2,0x01);reg(v,7,0xf2);
    v.vram[0x400]=5;v.vram[5*8]=0xfc;v.renderScanline(0);
    assert(v.framebuffer[0]==GREEN);assert(v.framebuffer[8]==WHITE);
    // Legacy multicolor: half-characters from color nibbles.
    v.reset();reg(v,1,0x48);reg(v,2,0x01);reg(v,4,0);
    v.vram[0x400]=1;v.vram[8]=0xf2;v.renderScanline(0);
    assert(v.framebuffer[1]==WHITE&&v.framebuffer[5]==GREEN);
    // Legacy four-sprite limit, collision, and status read clearing.
    v.reset();reg(v,1,0x40);reg(v,5,0x20);reg(v,6,0);
    v.vram[0x1000+20]=0xd0; // terminate after five sprites
    v.vram[0]=0x80; // sprite 0 pattern first pixel
    for(int n=0;n<5;n++){
        v.vram[0x1000+n*4]=0;
        v.vram[0x1000+n*4+1]=16;
        v.vram[0x1000+n*4+2]=0;
        v.vram[0x1000+n*4+3]=9;
    }
    v.renderScanline(1);
    assert(v.framebuffer[16] == BLACK); // first line untouched
    assert(v.framebuffer[256+16] == RED); // legacy sprite color 9
    assert((v.status&0x60)==0x60);
    assert((v.readStatus()&0x60)==0x60 && v.status==0);
    // Default 192, then extended 224/240. Irq timing moves with active height.
    v.reset();assert(v.activeHeight()==192);
    reg(v,0,0x06);reg(v,1,0x70);
    assert(v.activeHeight()==224);
    v.clock(228*225,262);
    assert(v.status&0x80);
    assert(v.scanline==225);
    assert(v.framebuffer.size()==256*240);
    v.reset();reg(v,0,0x06);reg(v,1,0x68);
    assert(v.activeHeight()==240);
    v.clock(228*241,313);
    assert(v.scanline==241&&(v.status&0x80));
    v.scanline=267;assert(v.verticalCounter(313)==0xd2);
    v.reset();assert(v.activeHeight()==192);
    std::cout<<"CP05 legacy four video modes, sprites and extended 224/240 geometry PASS\n";
}
