// CP029: measured SMS VDP counter sequence and timing edge regressions.
#include "ciphersms/Core.hpp"
#include <array>
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace ciphersms;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static void reg(Vdp& v,int r,Byte b){v.writeControl(b);v.writeControl(Byte(0x80|r));}
int main(){
    // FluBBa VDPTest records 228 counter values starting at 00:
    // 00,01,02,02,03,04,05,05,...93,E9,EA,EA,...FD,FE,FF,FF.
    // Construct that reference independently of the division in Video.cpp.
    std::vector<Byte> observed;
    for(unsigned count=0;count<171;++count){
        const Byte b=Byte(count<148?count:0xe9+count-148);
        observed.push_back(b);if(count%3==2)observed.push_back(b);
    }
    check(observed.size()==228,"reference sequence length");
    unsigned timingCases=0;
    for(auto model:{VdpModel::SMS1,VdpModel::SMS2})for(int lines:{262,313}){
        Vdp v;v.model=model;v.reset();v.model=model;
        for(int cycle=0;cycle<228;++cycle){
            v.scanlineCycles=cycle;
            check(v.horizontalCounter()==observed[(cycle+212)%228],"measured H-count sequence");
        }
        for(int height:{192,224,240}){
            if(model==VdpModel::SMS1&&height!=192)continue;
            for(Byte reload:{Byte(0),Byte(1),Byte(2),Byte(97),Byte(255)}){
                Vdp h;h.reset();h.model=model;reg(h,0,0x16);reg(h,1,Byte(0x40|(height==224?0x10:height==240?8:0)));
                reg(h,10,reload);check(h.activeHeight()==height,"mode height");
                // Begin in the blanking region, and allow a blank-line reload.
                h.scanline=height+1;h.clock(228,lines);
                check(h.lineCounter==reload&&!h.lineIrqPending,"blank reload");
                h.clock((lines-h.scanline-1)*228,lines);
                check(h.scanline==lines-1,"last blank line");
                unsigned count=reload;
                for(int target=0;target<=height+1;++target){
                    h.clock(226,lines);check(!h.lineIrqPending,"line IRQ early");
                    reg(h,8,Byte(target+37));
                    check(h.latchedHScroll!=Byte(target+37),"scroll latched early");
                    h.clock(1,lines);
                    bool expected=false;
                    if(target<=height){if(!count){expected=true;count=reload;}else --count;}else count=reload;
                    check(h.lineIrqPending==expected,"HINT target line or phase");
                    check(h.lineCounter==count,"line counter downcount/reload");
                    check(h.latchedHScroll==Byte(target+37),"H scroll F3 latch");
                    h.readStatus();reg(h,8,Byte(target+99));h.clock(1,lines);
                    check(h.scanline==target,"vertical advance phase");
                    check(h.latchedHScroll==Byte(target+37),"late H scroll write changed latch");
                    check(!h.lineIrqPending,"IRQ relatched at VCount change");
                    ++timingCases;
                }
            }
        }
    }
    for(auto region:{Region::Export,Region::Japan})for(unsigned p:{0u,1u}){
        Machine m;m.reset();m.setRegion(region);
        const Byte direction=Byte(2u<<(p*2)),level=Byte(0x20u<<(p*2));
        const Byte low=Byte(0xff&~(direction|level));
        m.clockDevices(45);m.writePort(0x3f,low);
        check(m.readPort(0x7f)==0,"software falling latched");
        m.clockDevices(25);m.writePort(0x3f,0xff);
        auto latched=m.vdp().horizontalCounter();
        check(m.readPort(0x7f)==latched,"software rising missing");
        m.clockDevices(25);m.setControllerTh(p,false);
        check(m.readPort(0x7f)==m.vdp().horizontalCounter(),"external falling missing");
        latched=m.readPort(0x7f);m.clockDevices(25);m.setControllerTh(p,true);
        check(m.readPort(0x7f)==latched,"external rising altered latch");
    }
    // Same two opaque sprite pixels as the independent collision-time test:
    // the status flag is absent at CPU cycle 110, present at 111.
    for(int lines:{262,313}){
        Vdp v;v.reset();reg(v,0,4);reg(v,1,0x40);reg(v,5,0x7e);
        for(int i=0;i<2;++i){v.vram[0x3f00+i]=255;v.vram[0x3f80+i*2]=131;v.vram[0x3f81+i*2]=1;}
        v.vram[0x3f02]=0xd0;v.vram[32]=0x80;
        v.clock(110,lines);check(!(v.readStatus()&0x20),"collision before measured window");
        v.clock(1,lines);check(v.readStatus()&0x20,"collision missing in measured window");
    }
    std::cout<<"CP029 H counter: 912 checks; HINT and H-scroll: "<<timingCases<<" boundaries; software/external TH and collision phase PASS\n";
}
