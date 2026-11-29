// Non-invasive development trace of VDP requests which replace a pending
// access in the experimental bus model. Does not assert hardware conformance.
#include "ciphersms/Core.hpp"
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
using namespace ciphersms;
struct Event {
    bool valid=false,write=false,active=false;
    Word port=0,pc=0,address=0,pendingAddress=0;
    unsigned code=0,pendingKind=0;
    std::uint64_t frame=0,tstate=0,gap=0;
    int line=0,cycle=0;
};
struct Trace {
    Machine& machine;std::ostream& csv;Event previous{};
    std::uint64_t seenOverruns=0,reported=0,active=0,passive=0,lastVdp=0,ports=0;bool haveVdp=false;
    void flush(){
        const auto now=machine.vdp().busOverruns;
        if(now<seenOverruns)throw std::runtime_error("overrun counter unexpectedly reset");
        if(now==seenOverruns)return;
        if(!previous.valid)throw std::runtime_error("unattributed VDP overrun");
        auto n=now-seenOverruns;seenOverruns=now;reported+=n;
        (previous.active?active:passive)+=n;
        const auto& e=previous;
        csv<<e.frame<<','<<e.line<<','<<e.cycle<<','<<e.tstate<<','<<e.gap<<','<<e.port<<','<<e.write<<','<<e.pc<<','<<e.active<<','<<e.code<<','<<e.address<<','<<e.pendingKind<<','<<e.pendingAddress<<','<<n<<'\n';
    }
    static void observe(void* context,Word port,bool write,std::uint64_t t,int cycle){
        auto& s=*static_cast<Trace*>(context);s.flush();
        const auto& v=s.machine.vdp();s.previous={};
        if((port&0xc0)!=0x80)return;
        auto& e=s.previous;e.valid=true;e.port=port;e.write=write;e.pc=s.machine.cpu().pc;
        e.frame=v.frames;e.line=v.scanline;e.cycle=cycle;e.tstate=t;e.gap=s.haveVdp?t-s.lastVdp:0;
        e.active=v.scanline<v.activeHeight()&&(v.regs[0]&4)&&(v.regs[1]&0x40);
        e.code=v.code;e.address=v.address;e.pendingKind=unsigned(v.pendingAccess.kind);e.pendingAddress=v.pendingAccess.address;
        s.lastVdp=t;s.haveVdp=true;++s.ports;
    }
};
int main(int argc,char** argv){
    if(argc!=8){std::cerr<<"Usage: ciphersms_vdp_bus_probe ROM frames model(0=SMS1,1=SMS2) pal(0/1) bus(0/1) press(0/1) events.csv\n";return 2;}
    try {
        const int frames=std::stoi(argv[2]),model=std::stoi(argv[3]),pal=std::stoi(argv[4]),mode=std::stoi(argv[5]),press=std::stoi(argv[6]);
        if(frames<1||frames>10000||model<0||model>1||pal<0||pal>1||mode<0||mode>1||press<0||press>1)return 2;
        Machine m;std::string error;if(!m.loadRom(argv[1],error)){std::cerr<<error<<'\n';return 1;}
        m.setVdpModel(model?VdpModel::SMS2:VdpModel::SMS1);m.videoStandard=pal?VideoStandard::PAL:VideoStandard::NTSC;
        m.setVdpBusMode(mode?VdpBusMode::Experimental:VdpBusMode::Immediate);
        std::ofstream csv(argv[7]);if(!csv){std::cerr<<"cannot open CSV\n";return 1;}
        csv<<"frame,line,cycle,tstate,gap_from_previous_vdp_port,port,write,pc,active_display,code,address,pending_kind,pending_address,replaced_count\n";
        Trace trace{m,csv};m.setPortBusObserver(Trace::observe,&trace);std::array<std::int16_t,4096> audio{};int done=0;
        for(int f=1;f<=frames;++f){
            if(press){m.input().player1.button1=f>=180&&(f-180)%360<6;m.input().player1.button2=f>=360&&(f-360)%360<6;}
            if(!m.runFrame())break;
            ++done;trace.flush();m.readAudio(audio.data(),audio.size());
        }
        trace.flush();m.setPortBusObserver(nullptr,nullptr);
        std::cout<<"frames="<<done<<" fault="<<m.cpu().faulted<<" vdp_ports="<<trace.ports<<" overruns="<<m.vdp().busOverruns<<" reported="<<trace.reported<<" active="<<trace.active<<" passive="<<trace.passive<<'\n';
        return done==frames&&trace.reported==m.vdp().busOverruns&&!m.cpu().faulted&&csv?0:1;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
