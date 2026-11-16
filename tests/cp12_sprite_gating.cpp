// CP12: VDP sprite overflow is independent from video display gating while
// opaque collision is gated by video enable. Synthetic SAT/pixel oracle.
#include "ciphersms/Core.hpp"
#include <algorithm>
#include <stdexcept>
#include <iostream>
using namespace ciphersms;
static void require(bool yes,const char* why){if(!yes)throw std::runtime_error(why);}
static void reg(Vdp& v,int n,Byte data){v.writeControl(data);v.writeControl(Byte(0x80|n));}
static void configure(Vdp& v,int count,bool pixels){
    v.reset();reg(v,0,4);reg(v,1,0x40);reg(v,5,0x7e); // $3F00 SAT
    v.cram[17]=0x3f;v.cram[16]=0;v.vram[32]=pixels?0xff:0;
    for(int n=0;n<count;++n){
        v.vram[0x3f00+n]=255; // line 0
        v.vram[0x3f80+n*2]=Byte(20+(n>=2?n*16:0));
        v.vram[0x3f81+n*2]=1;
    }
    v.vram[0x3f00+count]=0xd0; // terminator
}
int main(){
    unsigned cases=0;
    for(int n=0;n<=12;++n)for(int opaque=0;opaque<2;++opaque){
        Vdp enabled,disabled;configure(enabled,n,opaque);configure(disabled,n,opaque);
        reg(disabled,1,0); // Turn display off, retain same attributes
        enabled.renderScanline(0);disabled.renderScanline(0);
        const bool overflow=n>8;
        require(bool(enabled.status&0x40)==overflow,"enabled sprite overflow");
        require(bool(disabled.status&0x40)==overflow,"blank display sprite overflow");
        require(!(disabled.status&0x20),"blank display cannot collide");
        require(bool(enabled.status&0x20)==(opaque && n>=2),"enabled sprite collision");
        const auto backdrop=disabled.framebuffer[0];
        require(std::all_of(disabled.framebuffer.begin(),disabled.framebuffer.begin()+256,
            [backdrop](std::uint32_t p){return p==backdrop;}),"blank display leaked sprite pixels");
        require(!(disabled.readStatus()&0x20),"blanked collision read");
        require(!(disabled.status&0xe0),"sprite status ack");
        ++cases;
    }
    // First eight sprites count even with completely transparent patterns;
    // collisions never count sprite #9, and clipped sprites still occupy slots.
    {
        Vdp v;configure(v,9,true);
        v.vram[0x3f80+2*8]=20; // #9 overlaps #1, but must not be rendered
        v.vram[0x3f80+2*1]=60; // #2 moved off #1 to avoid collision
        v.renderScanline(0);
        require((v.status&0x40)!=0 && !(v.status&0x20),"ninth sprite collision escaped limit");
        ++cases;
    }
    {
        Vdp v;configure(v,9,false);
        for(int n=0;n<9;++n)v.vram[0x3f80+2*n]=250; // off right edge
        v.renderScanline(0);
        require((v.status&0x40)!=0 && !(v.status&0x20),"offscreen sprites still count toward overflow");
        ++cases;
    }
    std::cout<<"CP12 blanked-display sprite gating and SAT limits PASS: "<<cases<<" cases\n";
}
