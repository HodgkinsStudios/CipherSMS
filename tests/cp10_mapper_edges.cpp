#include "ciphersms/Core.hpp"
#include <cassert>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
using namespace ciphersms;
int main(){
    const auto p=std::filesystem::temp_directory_path()/"cp10_mapper_bank.sms";
    std::vector<Byte> rom(8*0x4000);
    for(int b=0;b<8;++b)std::fill(rom.begin()+b*0x4000,rom.begin()+(b+1)*0x4000,Byte(0x80+b));
    {std::ofstream out(p,std::ios::binary);out.write(reinterpret_cast<const char*>(rom.data()),rom.size());}
    Machine m;std::string e;assert(m.loadRom(p,e));std::filesystem::remove(p);
    assert(m.readMemory(0x4000)==0x81&&m.readMemory(0x8000)==0x82);
    m.writeMemory(0xffff,5);assert(m.readMemory(0x8000)==0x85);
    // ROM bank slot 0 keeps fixed first 1 KiB even when mapper switches.
    m.writeMemory(0xfffd,3);assert(m.readMemory(0)==0x80);
    assert(m.readMemory(0x0400)==0x83);
    // 16KB cartridge RAM bank selection must not alter the other bank.
    m.writeMemory(0xfffc,0x08);m.writeMemory(0x8000,0x11);
    m.writeMemory(0xfffc,0x0c);m.writeMemory(0x8000,0x22);
    m.writeMemory(0xfffc,0x08);assert(m.readMemory(0x8000)==0x11);
    m.writeMemory(0xfffc,0x0c);assert(m.readMemory(0x8000)==0x22);
    // Codemasters SRAM mapping is only the upper 8KB of slot 2.
    m.setMapper(Mapper::Codemasters);
    m.writeMemory(0x4000,0x83);m.writeMemory(0xa000,0x44);
    assert(m.readMemory(0xa000)==0x44);
    std::cout<<"CP10 mapper SRAM bank, vector preservation, Codemasters PASS\n";
}
