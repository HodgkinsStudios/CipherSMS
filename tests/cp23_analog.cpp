#include "ciphersms/Core.hpp"
#include "ciphersms/ciphersms.h"
#include <cassert>
#include <iostream>
using namespace ciphersms;
static Byte pins(Machine& m,unsigned port){return port?Byte((m.readPort(0xdc)>>6)|((m.readPort(0xdd)&15)<<2)):Byte(m.readPort(0xdc)&63);}
int main(){
 for(bool pal:{false,true})for(unsigned port:{0u,1u}){
    Machine m;m.videoStandard=pal?VideoStandard::PAL:VideoStandard::NTSC;m.reset();
    unsigned freq=pal?3546893:3579545;int half=(freq+15999)/16000;
    assert(m.setAnalogDevice(port,AnalogDevice::Paddle));assert(m.setPaddlePosition(port,0xa5));assert(pins(m,port)==0x15);
    m.clockDevices(half-1);assert(pins(m,port)==0x15);m.clockDevices(1);assert(pins(m,port)==0x3a);
    (port?m.input().player2:m.input().player1).button1=true;assert(pins(m,port)==0x2a);
    auto st=m.saveState();Machine n;std::string err;assert(n.loadState(st.data(),st.size(),err));m.clockDevices(half+10);for(int i=0;i<half+10;++i)n.clockDevices(1);assert(m.saveState()==n.saveState());
    Byte dir=Byte(0xff&~(1u<<(port*2)));m.writePort(0x3f,dir);assert(pins(m,port)&32);m.writePort(0x3f,Byte(dir&~(0x10u<<(port*2))));assert(!(pins(m,port)&32));m.writePort(0x3f,0xff);
    assert(m.setAnalogDevice(port,AnalogDevice::SportsRelative));assert(m.moveSportsPad(port,-0x12,-0x34));
    Byte low=Byte(0xff&~(2u<<(2*port))&~(0x20u<<(2*port))),high=Byte(low|(0x20u<<(2*port)));
    for(int k=0;k<4;++k){m.writePort(0x3f,k&1?high:low);m.clockDevices(k?((freq*40ull+999999)/1000000):((freq*80ull+999999)/1000000));assert((pins(m,port)&15)==k+1);}
    m.writePort(0x3f,low);m.clockDevices((freq*80ull+999999)/1000000);assert((pins(m,port)&15)==0);
    assert(m.setAnalogDevice(port,AnalogDevice::SportsAbsolute));assert(m.moveSportsPad(port,0x56,0x78));
    assert((pins(m,port)&0x3c)==0x34);
    // Measured JP absolute protocol: sample inside each timed symbol.
    // Cumulative sample times (us) 69,113,157,201: Xhi/Xlo/Yhi/Ylo.
    unsigned elapsed=0;const unsigned times[]={69,113,157,201};
    for(int i=0;i<4;++i){unsigned next=(freq*std::uint64_t(times[i])+999999)/1000000;m.clockDevices(next-elapsed);elapsed=next;assert((pins(m,port)&15)==i+5);}
    assert(m.setLightPhaser(port,true));assert(!m.setPaddlePosition(port,12));assert(!m.moveSportsPad(port,1,2));
    assert(m.setAnalogDevice(port,AnalogDevice::Paddle));assert(!m.setLightPhaserAim(port,1,1,true));
    m.reset();assert(pins(m,port)==0x10);
 }
 auto h=ciphersms_create();assert(h);assert(!ciphersms_set_analog_device(h,2,1));assert(!ciphersms_set_analog_device(h,0,4));assert(ciphersms_set_analog_device(h,0,1));assert(!ciphersms_set_paddle_position(h,0,256));assert(ciphersms_set_paddle_position(h,0,0xaf));assert((ciphersms_read_port(h,0xdc)&15)==15);assert(!ciphersms_move_sports_pad(h,0,1,2));ciphersms_destroy(h);
 std::cout<<"CP023 timed paddle / relative and absolute Sports Pad / direction / state / C ABI PASS\n";
}
