#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
int main(){
 unsigned cases=0; std::string error;
 for(auto model:{VdpModel::SMS1,VdpModel::SMS2})for(auto standard:{VideoStandard::NTSC,VideoStandard::PAL}){
  for(bool frame:{false,true})for(int start=224;start<=227;++start){
   Machine m;m.setVdpModel(model);m.videoStandard=standard;auto&v=m.vdp();auto&c=const_cast<Z80&>(m.cpu());v.regs[0]=frame?4:0x14;v.regs[1]=frame?0x20:0;v.regs[10]=0;v.lineCounter=0;v.scanline=frame?192:100;v.scanlineCycles=start;
   c.halted=true;c.iff1=c.iff2=true;c.pc=0xc000;c.sp=0xdff0;c.interruptMode=1;
   const int edge=frame?226:227;
   if(start>=edge){if(frame)v.frameIrqPending=true;else v.lineIrqPending=true;}
   assert(m.stepCpu()==4);assert(c.irqPending==(start+2>=edge));
   auto state=m.saveState();Machine replay;assert(replay.loadState(state.data(),state.size(),error));assert(replay.saveState()==state);
   if(!c.irqPending){assert(m.stepCpu()==4);assert(replay.stepCpu()==4);assert(c.irqPending);}
   assert(m.stepCpu()==13);assert(replay.stepCpu()==13);assert(m.saveState()==replay.saveState());++cases;
  }
  Machine m;m.setVdpModel(model);m.videoStandard=standard;auto&v=m.vdp();v.regs[0]=4;v.regs[1]=0x20;v.scanline=192;v.scanlineCycles=224;
  m.clockDevices(1);assert(!v.frameIrqPending&&!v.irqAsserted());m.clockDevices(1);assert(v.frameIrqPending&&v.irqAsserted()&&!(v.status&0x80));
  auto state=m.saveState();assert(state[8]==15);Machine replay;assert(replay.loadState(state.data(),state.size(),error));assert(replay.saveState()==state);assert(replay.vdp().frameIrqPending);
  v.regs[1]=0;assert(!v.irqAsserted()&&v.frameIrqPending);v.regs[1]=0x20;assert(v.irqAsserted());assert(!(v.readStatus()&0x80));assert(!v.irqAsserted());m.clockDevices(2);assert((v.status&0x80)&&!v.frameIrqPending&&!v.irqAsserted());assert(v.readStatus()&0x80);++cases;
 }
 std::cout<<cases<<" HALT phase, latched VINT, mask/ack and save replay cases PASS\n";
}
