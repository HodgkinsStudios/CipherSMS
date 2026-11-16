#include "ciphersms/Core.hpp"
#include <cassert>
#include <fstream>
#include <filesystem>
#include <iostream>
using namespace ciphersms;
int main(){
    // Each 8 KiB bank has its own byte signature. Synthetic data only.
    std::vector<Byte> rom(0x2000*8);
    for(unsigned page=0;page<8;++page)
        std::fill(rom.begin()+page*0x2000,rom.begin()+(page+1)*0x2000,Byte(0x90+page));
    const auto path=std::filesystem::temp_directory_path()/"ciphersms_cp05_msx_synth.sms";
    {std::ofstream out(path,std::ios::binary);out.write(reinterpret_cast<const char*>(rom.data()),rom.size());}
    std::string error;Machine m;assert(m.loadRom(path,error));std::filesystem::remove(path);
    m.setMapper(Mapper::MSX);
    assert(m.readMemory(0)==0x90&&m.readMemory(0x2000)==0x91);
    assert(m.readMemory(0x4000)==0x92&&m.readMemory(0x6000)==0x93);
    assert(m.readMemory(0x8000)==0x94&&m.readMemory(0xa000)==0x95);
    m.writeMemory(0x0000,7);m.writeMemory(0x0001,6);
    m.writeMemory(0x0002,5);m.writeMemory(0x0003,4);
    assert(m.readMemory(0x8000)==0x97&&m.readMemory(0xa000)==0x96);
    assert(m.readMemory(0x4000)==0x95&&m.readMemory(0x6000)==0x94);
    assert(m.readMemory(0)==0x90&&m.readMemory(0x2000)==0x91);
    m.setMapper(Mapper::Nemesis);
    assert(m.readMemory(0)==0x97&&m.readMemory(0x2000)==0x91);
    m.writeMemory(0x0000,2);assert(m.readMemory(0x8000)==0x92);
    assert(m.readMemory(0)==0x97);
    m.reset();assert(m.readMemory(0x8000)==0x94);
    std::cout<<"CP05 MSX and Nemesis 8KB bank switching PASS\n";
}
