// CP019: two independent VDP hardware differences established by 315-5124
// reference documentation. Run with and without clocked raster composition.
#include "ciphersms/Core.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
using namespace ciphersms;
static void testNameTable(bool clocked){
    for(int firstModel=0;firstModel<2;++firstModel)for(int bit0=0;bit0<2;++bit0){
        Vdp v;v.reset();v.model=firstModel?VdpModel::SMS2:VdpModel::SMS1;
        v.regs[0]=4;v.regs[1]=0x40;v.regs[2]=Byte(0x0e|bit0);
        v.regs[3]=0xff;v.regs[4]=7;v.regs[6]=3;v.regs[5]=0x7f;v.vram[0x3f00]=0xd0;
        v.cram[1]=3;v.cram[2]=12;
        // Tile 1 is blue, tile 2 is green. Their row patterns differ;
        // name table line 16 should mirror line 0 ONLY on SMS1 with R2.0=0.
        v.vram[0x3800]=1;
        v.vram[0x3c00]=2;
        for(int i=0;i<8;++i){v.vram[32+i*4]=0xff;v.vram[64+i*4+1]=0xff;}
        if(clocked)v.clock(228*129,262);else v.renderScanline(128);
        const bool mirror=firstModel==0 && bit0==0;
        assert(v.framebuffer[128*256]==(mirror?0xffff0000u:0xff00ff00u));
    }
}
static void sprite(Vdp& v,int n,int x){
    v.vram[0x3f00+n]=0;
    v.vram[0x3f80+n*2]=Byte(x);
    v.vram[0x3f81+n*2]=1;
}
static void testSpriteZoom(bool clocked){
    for(int model=0;model<2;++model)for(int count=1;count<=8;++count){
        Vdp v;v.reset();v.model=model?VdpModel::SMS2:VdpModel::SMS1;
        v.regs[0]=4;v.regs[1]=0x41;v.regs[3]=0xff;v.regs[4]=7;v.regs[6]=3;v.regs[5]=0x7f;
        for(int row=0;row<8;++row)v.vram[32+row*4]=0x80;
        v.cram[17]=3;
        for(int n=0;n<count;++n)sprite(v,n,8+30*n);
        v.vram[0x3f00+count]=0xd0;
        if(clocked)v.clock(2*228,262);else v.renderScanline(1);
        constexpr std::uint32_t red=0xffff0000u;
        for(int n=0;n<count;++n){const int x=8+30*n;
            assert(v.framebuffer[256+x]==red);
            assert((v.framebuffer[256+x+1]==red)==(model==1||n<count-4));
        }
        // Vertical enlargement applies to every selected sprite.
        if(clocked)v.clock(228,262);else v.renderScanline(2);
        for(int n=0;n<count;++n)assert(v.framebuffer[256*2+8+30*n]==red);
    }
    // Independent real diagnostic uses two filled sprites horizontally
    // offset by 15px: SMS2 overlaps by one pixel; SMS1 doesn't.
    for(auto model:{VdpModel::SMS1,VdpModel::SMS2}){
        Vdp v;v.reset();v.model=model;v.regs[0]=4;v.regs[1]=0x41;
        v.regs[3]=0xff;v.regs[4]=7;v.regs[6]=3;v.regs[5]=0x7f;
        for(int row=0;row<8;++row)v.vram[32+row*4]=0xff;
        sprite(v,0,20);sprite(v,1,35);v.vram[0x3f02]=0xd0;
        if(clocked)v.clock(2*228,262);else v.renderScanline(1);
        assert(bool(v.status&0x20)==(model==VdpModel::SMS2));
    }
}
int main(){
    // Extended height registers are effective only on 315-5246 hardware.
    for(int height: {224,240}){
        Vdp early,late;early.reset();late.reset();
        early.model=VdpModel::SMS1;late.model=VdpModel::SMS2;
        early.regs[0]=late.regs[0]=0x06;
        early.regs[1]=late.regs[1]=Byte(height==224?0x10:0x08);
        assert(early.activeHeight()==192);
        assert(late.activeHeight()==height);
    }
    testNameTable(false);testNameTable(true);
    testSpriteZoom(false);testSpriteZoom(true);
    std::cout<<"CP019 SMS1/SMS2 hardware profile name-table A10 and sprite zoom PASS\n";
}
