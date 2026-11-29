#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
constexpr uint32_t red=0xffff0000,green=0xff00ff00,blue=0xff0000ff,white=0xffffffff;
static void init(Vdp& v){v.reset();v.regs[0]=4;v.regs[1]=0x40;v.regs[2]=14;v.regs[5]=0x7e;v.regs[7]=3;v.cram[0]=3;v.cram[16]=12;v.cram[19]=48;v.cram[17]=63;v.vram[0x3f00]=0xd0;v.vram[0x3803]=0x18;}
int main(){
 for(int path=0;path<2;++path){
  Vdp v;init(v);v.vram[0x3f00]=255;v.vram[0x3f01]=0xd0;v.vram[0x3f80]=9;v.vram[0x3f81]=1;v.vram[32]=0x80;
  if(path)v.clock(228,262);else v.renderScanline(0);
  assert(v.framebuffer[0]==red);assert(v.framebuffer[8]==green);assert(v.framebuffer[9]==white);assert(v.framebuffer[10]==green);
  init(v);v.regs[0]|=0x20;if(path)v.clock(228,262);else v.renderScanline(0);assert(v.framebuffer[0]==blue);assert(v.framebuffer[8]==green);
  init(v);v.latchedHScroll=3;if(path)v.clock(228,262);else v.renderScanline(0);assert(v.framebuffer[0]==red);assert(v.framebuffer[2]==red);assert(v.framebuffer[11]==green);
  init(v);v.regs[1]=0;if(path)v.clock(228,262);else v.renderScanline(0);assert(v.framebuffer[0]==blue);
 }
 Vdp v;v.reset();v.regs[1]=0x42;v.regs[5]=0x20;v.vram[0x1000]=255;v.vram[0x1001]=32;v.vram[0x1002]=0;v.vram[0x1003]=15;v.vram[0x1004]=0xd0;
 v.vram[8]=0x80;v.vram[16]=0x40;v.renderScanline(0);v.renderScanline(8);
 assert(v.framebuffer[41]==white);assert(v.framebuffer[32]!=white);assert(v.framebuffer[8*256+32]==white);assert(v.framebuffer[8*256+41]!=white);
 std::cout<<"CP018 palette zero, masking, sprite priority and legacy quadrants PASS\n";
}
