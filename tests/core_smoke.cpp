#include "ciphersms/Core.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
using namespace ciphersms;
static std::filesystem::path writeTemp(const char* name,const std::vector<Byte>& b) {
    auto f=std::filesystem::temp_directory_path()/name;
    std::ofstream o(f,std::ios::binary|std::ios::trunc);
    o.write(reinterpret_cast<const char*>(b.data()),static_cast<std::streamsize>(b.size()));
    return f;
}
int main() {
    Machine m;std::string error;
    assert(!m.hasRom() && !m.supportsExecution());
    assert(m.readMemory(0)==0xFF);
    m.writeMemory(0xC123,0xA5);
    assert(m.readMemory(0xE123)==0xA5);
    std::vector<Byte> rom(0xC000);
    std::fill(rom.begin(),rom.begin()+0x4000,0x11);
    std::fill(rom.begin()+0x4000,rom.begin()+0x8000,0x22);
    std::fill(rom.begin()+0x8000,rom.end(),0x33);
    auto path=writeTemp("ciphersms_smoke_rom.bin",rom);
    assert(m.loadRom(path,error));
    assert(m.supportsExecution());
    assert(m.cartridge().bankCount()==3);
    assert(m.readMemory(0x0000)==0x11 && m.readMemory(0x4000)==0x22 && m.readMemory(0x8000)==0x33);
    m.writeMemory(0xFFFF,1);
    assert(m.readMemory(0x8000)==0x22);
    m.writeMemory(0xFFFD,2);
    assert(m.readMemory(0x0400)==0x33);
    assert(m.readMemory(0)==0x11);
    m.reset();
    assert(m.readMemory(0x8000)==0x33);
    assert(m.readMemory(0xC123)==0);
    auto bios=writeTemp("ciphersms_smoke_bios.bin",std::vector<Byte>(0x2000,0x77));
    assert(m.loadBios(bios,error));
    assert(m.readMemory(0)==0x77);
    assert(m.readMemory(0x3000)==0x11);
    m.setBiosMapped(false);
    assert(m.readMemory(0)==0x11);
    m.setPaused(true);
    assert(m.paused());
    m.reset();assert(!m.paused());
    // An invalid load must not replace a valid loaded ROM.
    assert(!m.loadRom("/this-file-is-not-present-xyz.sms",error));
    assert(m.hasRom());
    std::filesystem::remove(path);std::filesystem::remove(bios);
    std::cout<<"CipherSMS CP01: all 18 core scaffolding assertions passed\n";
}
