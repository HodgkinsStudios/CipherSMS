#include "ciphersms/Core.hpp"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace ciphersms;
namespace {
struct Fixture {
    std::filesystem::path dir=std::filesystem::temp_directory_path()/ ("ciphersms-cp35-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    Fixture(){assert(std::filesystem::create_directory(dir));}
    ~Fixture(){std::error_code e;std::filesystem::remove_all(dir,e);}
    std::filesystem::path rom(const char* n,std::size_t size,Byte tag){auto p=dir/n;std::vector<Byte> data(size);for(std::size_t i=0;i<size;++i)data[i]=Byte(tag+(i>>14));std::ofstream f(p,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());f.close();assert(f);return p;}
};
}
int main(){
    Fixture f;auto bios128=f.rom("bios128.sms",0x20000,0x40),bios256=f.rom("bios256.sms",0x40000,0x60),bios8=f.rom("bios8.sms",0x2000,0x80),cart=f.rom("cart.sms",0x40000,0xa0);std::string e;unsigned cases=0;
    for(auto model:{VdpModel::SMS1,VdpModel::SMS2})for(auto standard:{VideoStandard::NTSC,VideoStandard::PAL})for(bool large:{false,true}){
        Machine m;m.setVdpModel(model);m.videoStandard=standard;assert(m.loadRom(cart,e));m.setMapper(Mapper::Sega);assert(m.loadBios(large?bios256:bios128,e));const Byte tag=large?0x60:0x40,mask=large?15:7;
        assert(m.readMemory(0)==tag && m.readMemory(0x4000)==tag+1 && m.readMemory(0x8000)==tag+2);
        for(unsigned value=0;value<256;++value){
            m.writeMemory(0xfffd,Byte(value));m.writeMemory(0xfffe,Byte(value));m.writeMemory(0xffff,Byte(value));
            assert(m.readMemory(0)==tag && m.readMemory(0x3fff)==tag);
            assert(m.readMemory(0x4000)==tag+(large?(value&15):1));
            assert(m.readMemory(0x7fff)==tag+(large?(value&15):1));
            assert(m.readMemory(0x8000)==tag+(value&mask) && m.readMemory(0xbfff)==tag+(value&mask));
            assert(m.readMemory(0xffff)==value);++cases;
        }
        m.writeMemory(0xfffe,4);m.writeMemory(0xffff,5);
        m.writePort(0x3e,0x08);assert(m.readMemory(0x8000)==0xa5);
        m.writeMemory(0xfffe,7);m.writeMemory(0xffff,6);assert(m.readMemory(0x8000)==0xa6);
        m.writePort(0x3e,0);assert(m.readMemory(0x8000)==tag+5 && m.readMemory(0x4000)==tag+(large?4:1));
        const auto state=m.saveState();assert(state[8]==15);Machine n;assert(n.loadRom(cart,e));n.setMapper(Mapper::Sega);assert(n.loadBios(large?bios256:bios128,e));assert(n.loadState(state.data(),state.size(),e));assert(n.saveState()==state && n.readMemory(0x8000)==tag+5);
        m.reset();assert(m.readMemory(0x4000)==tag+1&&m.readMemory(0x8000)==tag+2);
        assert(m.loadBios(bios8,e));m.writeMemory(0xfffd,3);m.writeMemory(0xfffe,4);m.writeMemory(0xffff,5);assert(m.readMemory(0)==0x80&&m.readMemory(0x1fff)==0x80);assert(m.readMemory(0x4000)==0xa4&&m.readMemory(0x8000)==0xa5);
    }
    std::cout<<cases<<" BIOS bank select cases, state replay, enable/disable, cartridge mapping, small BIOS overlay PASS\n";
}
