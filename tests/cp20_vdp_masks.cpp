#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
static constexpr unsigned black=0xff000000,red=0xffff0000,green=0xff00ff00,blue=0xff0000ff,white=0xffffffff;
static Vdp make(bool sms1){Vdp v;v.reset();v.model=sms1?VdpModel::SMS1:VdpModel::SMS2;v.regs[0]=4;v.regs[1]=0x40;v.regs[2]=15;v.regs[3]=255;v.regs[4]=7;v.regs[5]=127;v.regs[6]=3;v.vram[0x3f00]=0xd0;v.cram[1]=3;v.cram[2]=12;v.cram[4]=48;v.cram[8]=63;v.cram[5]=51;v.cram[17]=3;v.cram[18]=12;return v;}
static void draw(Vdp&v,bool clocked){if(clocked)v.clock(228,262);else v.renderScanline(0);}
int main(){
 // Independently exercise each background address bit. For R3, bits 6..13
 // affect planes 0/1; R4 bits 11..13 affect planes 2/3 only.
 for(bool clocked:{false,true})for(bool sms1:{false,true}){
  for(int bit=0;bit<8;++bit){auto v=make(sms1);unsigned addr=1u<<(bit+6);unsigned tile=addr/32;v.vram[0x3800]=Byte(tile);v.vram[0x3801]=Byte(tile>>8);v.vram[addr]=0x80;v.vram[1]=0x80;v.regs[3]=Byte(255^(1<<bit));draw(v,clocked);assert(v.framebuffer[0]==(sms1?green:red));}
  for(int bit=0;bit<3;++bit){auto v=make(sms1);unsigned addr=1u<<(bit+11);unsigned tile=addr/32;v.vram[0x3800]=Byte(tile);v.vram[0x3801]=Byte(tile>>8);v.vram[addr+2]=0x80;v.vram[3]=0x80;v.regs[4]=Byte(7^(1<<bit));draw(v,clocked);assert(v.framebuffer[0]==(sms1?white:blue));}
  {auto v=make(sms1);v.regs[5]=126;v.vram[0x3f00]=0xff;v.vram[0x3f01]=0xd0; // aliased x=255 and tile=D0
   v.vram[0x3f80]=16;v.vram[0x3f81]=1;v.vram[32]=0x80;v.vram[0xd0*32]=0x80;draw(v,clocked);assert(v.framebuffer[16]==(sms1?black:red));assert(v.framebuffer[255]==(sms1?red:black));}
  for(int bit=0;bit<2;++bit){auto v=make(sms1);v.vram[0x3f00]=0xff;v.vram[0x3f01]=0xd0;v.vram[0x3f80]=16;unsigned addr=1u<<(bit+11);v.vram[0x3f81]=Byte(addr/32);v.vram[addr]=0x80;v.vram[1]=0x80;v.regs[6]=Byte(3^(1<<bit));draw(v,clocked);assert(v.framebuffer[16]==(sms1?green:red));}
 }
 std::cout<<"CP020 SMS1 background and sprite address-mask matrix PASS (56 cases)\n";
}
