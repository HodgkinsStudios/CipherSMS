#include "ciphersms/Core.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <vector>
#include <iostream>
using namespace ciphersms;
int main(){
    // Distinct synthetic 16 KiB ROM banks, never a copyrighted game.
    const auto romFile=std::filesystem::temp_directory_path()/"ciphersms_cp04_banks.sms";
    std::vector<Byte> bytes(0x4000*4);
    for(int bank=0;bank<4;++bank)std::fill(bytes.begin()+bank*0x4000,bytes.begin()+(bank+1)*0x4000,Byte(0x10+bank));
    {std::ofstream out(romFile,std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());}
    Machine m;std::string err;assert(m.loadRom(romFile,err));std::filesystem::remove(romFile);
    assert(m.readMemory(0)==0x10&&m.readMemory(0x4000)==0x11&&m.readMemory(0x8000)==0x12);
    // Sega: first KB fixed even when slot-0's bank changes.
    m.writeMemory(0xfffd,3);
    assert(m.readMemory(0)==0x10&&m.readMemory(0x0400)==0x13);
    // Sega bank shift offsets are applied on a bank register write.
    m.writeMemory(0xfffc,3); // +8 banks; synthetic 4-bank ROM mirrors page 0.
    m.writeMemory(0xffff,3);
    assert(m.readMemory(0x8000)==0x13);
    m.writeMemory(0xfffc,0);m.writeMemory(0xffff,2);
    assert(m.readMemory(0x8000)==0x12);
    // Codemasters: no fixed 1 KB, third slot initially mirrors bank 0.
    m.setMapper(Mapper::Codemasters);
    assert(m.readMemory(0x8000)==0x10);
    m.writeMemory(0x0000,3);
    assert(m.readMemory(0)==0x13);
    m.writeMemory(0x8000,1);
    assert(m.readMemory(0x8000)==0x11);
    m.writeMemory(0x4000,0x82); // select bank 2, enable upper 8 KB cartridge RAM.
    assert(m.readMemory(0x4000)==0x12);
    m.writeMemory(0xa000,0xbe);m.writeMemory(0xbfff,0xef);
    assert(m.readMemory(0xa000)==0xbe&&m.readMemory(0xbfff)==0xef);
    assert(m.readMemory(0x8000)==0x11);
    m.reset();assert(m.readMemory(0xa000)==0x10); // ROM again, SRAM still retained.
    m.writeMemory(0x4000,0x82);assert(m.readMemory(0xa000)==0xbe);
    // Korean: write A000 selects the third bank; first two slots remain fixed.
    m.setMapper(Mapper::Korean);
    m.writeMemory(0xa000,3);
    assert(m.readMemory(0x8000)==0x13&&m.readMemory(0x4000)==0x11);
    m.writeMemory(0x0000,2);assert(m.readMemory(0)==0x10);
    // Export-region port 3F direction and output levels, plus reset input.
    m.writePort(0x3f,0xff);assert((m.readPort(0xdd)&0xc0)==0xc0);
    m.writePort(0x3f,0xdd); // A TH output low, B TH input.
    assert((m.readPort(0xdd)&0xc0)==0x80);
    m.writePort(0x3f,0x77); // B TH output low; A TH input.
    assert((m.readPort(0xdd)&0xc0)==0x40);
    m.writePort(0x3f,0xee); // A TR output low, P1 button 2 reads active low.
    assert(!(m.readPort(0xdc)&0x20));
    m.writePort(0x3f,0xff);
    m.input().resetPressed=true;assert(!(m.readPort(0xdd)&0x10));
    m.input().resetPressed=false;assert(m.readPort(0xdd)&0x10);
    // VDP H counter has two jumps per 228-t-state scanline.
    Vdp v;v.reset();assert(v.horizontalCounter()==0xf4);
    v.clock(16,262);assert(v.horizontalCounter()==0x00);
    v.clock(198,262);assert(v.horizontalCounter()==0xe9);
    v.clock(14,262);assert(v.horizontalCounter()==0xf4&&v.scanline==1);
    v.reset();v.regs[9]=16;v.clock(228*262,262);
    assert(v.latchedVScroll==16);
    v.regs[9]=31;v.clock(228*100,262);assert(v.latchedVScroll==16);
    v.clock(228*162,262);assert(v.latchedVScroll==31);
    std::cout<<"CP04 mapper/IO/H-V latch completeness PASS\n";
}
