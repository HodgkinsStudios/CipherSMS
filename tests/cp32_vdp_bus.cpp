// Opt-in bandwidth model tests: these specify the model, not real silicon.
#include "ciphersms/Core.hpp"
#include "ciphersms/ciphersms.h"
#include <cassert>
#include <cstdio>
using namespace ciphersms;
static void addr(Vdp& v,Word a,Byte code){v.writeControl(Byte(a));v.writeControl(Byte((a>>8)|(code<<6)));}
static void active(Vdp& v){v.reset();v.regs[0]=4;v.regs[1]=0x40;}
int main(){
 Vdp v;active(v);addr(v,0x12,1);v.writeData(0xa5);assert(v.vram[0x12]==0xa5&&v.address==0x13&&v.readBuffer==0xa5);assert(v.busOverruns==0);
 v.busMode=VdpBusMode::Experimental;active(v);assert(v.busMode==VdpBusMode::Experimental);
 for(int c=0;c<228;++c){v.scanlineCycles=c;auto n=v.nextAccessCycle();assert(n>c&&n<=228&&n-c<=23);}v.scanlineCycles=0;
 addr(v,0x3fff,1);v.writeData(0xab);assert(v.address==0&&v.vram[0x3fff]==0);v.clock(22,262);assert(v.vram[0x3fff]==0);v.clock(1,262);assert(v.vram[0x3fff]==0xab);
 v.writeData(0x31);v.clock(7,262);v.writeData(0x32);assert(v.busOverruns==1&&v.address==2);v.clock(16,262);assert(v.vram[0]==0&&v.vram[1]==0x32);
 addr(v,0x3fff,0);assert(v.address==0&&v.readBuffer==0x32);v.clock(23,262);assert(v.readBuffer==0xab);assert(v.readData()==0xab);assert(v.address==1&&v.readBuffer==0xab);v.clock(23,262);assert(v.readBuffer==0);assert(v.readData()==0);v.clock(23,262);assert(v.readBuffer==0x32);
 addr(v,0x3fff,3);v.writeData(0x2f);assert(v.cram[31]==0&&v.address==0);v.clock(23,262);assert(v.cram[31]==0x2f);
 // Disabled/blank display permits far more access opportunities.
 v.regs[1]=0;for(int c=0;c<228;++c){v.scanlineCycles=c;auto n=v.nextAccessCycle();assert(n>c&&n<=228&&n-c<=3);}active(v);v.scanline=193;for(int c=0;c<228;++c){v.scanlineCycles=c;auto n=v.nextAccessCycle();assert(n>c&&n-c<=3);}v.scanlineCycles=227;addr(v,0x1f00,1);v.writeData(0xd0);v.clock(1,262);assert(v.scanlineCycles==0&&v.scanline==194&&v.vram[0x1f00]==0xd0);
 for(int lines:{262,313})for(auto model:{VdpModel::SMS1,VdpModel::SMS2}){Vdp a,b;a.model=b.model=model;a.busMode=b.busMode=VdpBusMode::Experimental;active(a);active(b);addr(a,0x2000,1);addr(b,0x2000,1);for(int i=0;i<1000;++i){a.writeData(Byte(i));b.writeData(Byte(i));int n=(i%41)+1;a.clock(n,lines);for(int j=0;j<n;++j)b.clock(1,lines);assert(a.vram==b.vram&&a.cram==b.cram&&a.framebuffer==b.framebuffer&&a.busOverruns==b.busOverruns&&a.scanline==b.scanline&&a.scanlineCycles==b.scanlineCycles&&a.readBuffer==b.readBuffer&&a.pendingAccess.kind==b.pendingAccess.kind&&a.pendingAccess.address==b.pendingAccess.address);}}
 Machine m;m.setVdpBusMode(VdpBusMode::Experimental);active(m.vdp());m.clockDevices(5);addr(m.vdp(),0x2300,1);m.vdp().writeData(0xd0);m.vdp().writeData(0xb5);auto state=m.saveState();assert(state[8]==15);Machine r;std::string err;assert(r.loadState(state.data(),state.size(),err));assert(r.saveState()==state);assert(r.vdp().busOverruns==1&&r.vdp().pendingAccess.address==0x2301);m.clockDevices(12347);r.clockDevices(12347);assert(m.saveState()==r.saveState()&&r.vdp().vram[0x2301]==0xb5);m.reset();assert(m.vdpBusMode()==VdpBusMode::Experimental&&m.vdp().busOverruns==0&&m.vdp().pendingAccess.kind==Vdp::AccessKind::None);
 auto h=ciphersms_create();assert(h&&ciphersms_get_vdp_bus_mode(h)==0&&!ciphersms_get_vdp_bus_overruns(h));assert(ciphersms_set_vdp_bus_mode(h,1)&&ciphersms_get_vdp_bus_mode(h)==1);assert(!ciphersms_set_vdp_bus_mode(h,2));assert(ciphersms_set_vdp_bus_mode(h,0));ciphersms_destroy(h);
 std::puts("CP032 experimental bandwidth model: active/blank slots, overwrite, read-ahead, wrapping, CRAM, 4000 split-clock cases, and pending-state replay passed");
}
