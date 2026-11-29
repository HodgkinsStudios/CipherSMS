#include "ciphersms/Core.hpp"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace ciphersms;
namespace {
struct Fixture {
    std::filesystem::path dir=std::filesystem::temp_directory_path()/ ("ciphersms-cp34-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    Fixture(){assert(std::filesystem::create_directory(dir));}
    ~Fixture(){std::error_code e;std::filesystem::remove_all(dir,e);}
    std::filesystem::path rom(const char* n,std::size_t size){auto p=dir/n;std::vector<Byte> data(size,0);std::ofstream f(p,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());f.close();assert(f);return p;}
};
void reg(Machine& m,int r,Byte value){m.writePort(0xbf,value);m.writePort(0xbf,Byte(0x80|r));}
}
int main(){
    Fixture f;const auto cart=f.rom("cart.sms",0x8000),bios=f.rom("bios.sms",0x2000),card=f.rom("card.sms",0x2000),exp=f.rom("exp.sms",0x4000);std::string err;
    Vdp bare;bare.reset();assert(bare.regs[10]==0&&bare.lineCounter==0);
    unsigned cases=0;
    for(auto model:{VdpModel::SMS1,VdpModel::SMS2})for(auto standard:{VideoStandard::NTSC,VideoStandard::PAL}){
        Machine m;m.setVdpModel(model);m.videoStandard=standard;assert(m.loadRom(cart,err));auto& v=m.vdp();assert(v.regs[10]==0xff&&v.lineCounter==0xff&&!v.lineIrqPending);
        // Start during an active line after a blank interval. Software enables
        // HINT before completing its register setup. With R10=0, status reads
        // from the intervening HINT service would discard the command latch.
        const int lines=standard==VideoStandard::PAL?313:262;
        m.clockDevices(lines*228+100*228);m.readPort(0xbf);reg(m,0,0x14);
        m.writePort(0xbf,0xff);m.clockDevices(3*228);assert(!v.irqAsserted()&&v.pendingControl);m.writePort(0xbf,0x82);assert(v.regs[2]==0xff);
        reg(m,10,0);m.clockDevices((lines-103)*228);m.readPort(0xbf);m.clockDevices(228);assert(v.lineIrqPending&&v.irqAsserted());
        m.readPort(0xbf);assert(!v.lineIrqPending);m.reset();assert(v.regs[10]==0xff&&v.lineCounter==0xff&&!v.lineIrqPending);
        const auto state=m.saveState();Machine n;n.setVdpModel(model);n.videoStandard=standard;assert(n.loadRom(cart,err));assert(n.loadState(state.data(),state.size(),err));assert(n.saveState()==state);
        m.clockDevices(98765);n.clockDevices(98765);assert(m.saveState()==n.saveState());
        assert(m.loadBios(bios,err));assert(v.regs[10]==0&&v.lineCounter==0);reg(m,10,0xff);assert(v.regs[10]==0xff);m.reset();assert(v.regs[10]==0&&v.lineCounter==0);
        ++cases;
    }
    Machine empty;assert(empty.vdp().regs[10]==0);assert(empty.loadMedia(MediaSlot::Card,card,err));assert(empty.vdp().regs[10]==0xff);empty.ejectMedia(MediaSlot::Card);assert(empty.vdp().regs[10]==0);assert(empty.loadMedia(MediaSlot::Expansion,exp,err));assert(empty.vdp().regs[10]==0xff);
    std::cout<<"CP034 direct boot initialization, real BIOS isolation, programmable HINT, reset/state replay and media profiles PASS ("<<cases<<" model/region combinations)\n";
}
