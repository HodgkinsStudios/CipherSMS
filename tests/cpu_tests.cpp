#include "ciphersms/Core.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
using namespace ciphersms;
static std::filesystem::path fixture(const std::vector<Byte>& ops){
    auto p=std::filesystem::temp_directory_path()/"cipher_cpu_tests.sms";
    std::vector<Byte> rom(0xc000,0);std::copy(ops.begin(),ops.end(),rom.begin());
    std::ofstream f(p,std::ios::binary|std::ios::trunc);f.write(reinterpret_cast<const char*>(rom.data()),rom.size());return p;
}
static Machine setup(std::vector<Byte> code){Machine m;std::string e;auto p=fixture(code);assert(m.loadRom(p,e));std::filesystem::remove(p);return m;}
int main(){
    // LD 8-bit, ADD, flags and HALT; exact T-state checks.
    {
        auto m=setup({0x3e,0x7f,0xc6,0x01,0x76});
        assert(m.stepCpu()==7);assert(m.cpu().a==0x7f);
        assert(m.stepCpu()==7);assert(m.cpu().a==0x80);
        assert((m.cpu().f&0x94)==0x94); // S + overflow, no Z
        assert(m.stepCpu()==4&&m.cpu().halted);
        assert(m.stepCpu()==4&&m.cpu().pc==5);
    }
    // Loop, JR NZ, memory write and read, low-word wrap.
    {
        auto m=setup({0x06,0x03,0x10,0xfe,0x21,0x00,0xc0,0x36,0xab,0x7e,0x76});
        assert(m.stepCpu()==7);assert(m.stepCpu()==13);assert(m.cpu().b==2);
        assert(m.stepCpu()==13);assert(m.stepCpu()==8);assert(m.cpu().b==0);
        assert(m.stepCpu()==10);assert(m.stepCpu()==10);assert(m.readMemory(0xc000)==0xab);
        assert(m.stepCpu()==7);assert(m.cpu().a==0xab);
    }
    // CALL, PUSH, RET and conditional return flow.
    {
        auto m=setup({0x31,0x00,0xd0,0xcd,0x08,0x00,0x76,0,0x3e,0x55,0xc9});
        assert(m.stepCpu()==10);assert(m.stepCpu()==17);assert(m.cpu().pc==8);
        assert(m.stepCpu()==7);assert(m.stepCpu()==10);assert(m.cpu().pc==6);
        assert(m.cpu().sp==0xd000);assert(m.cpu().a==0x55);
    }
    // CB: rotate, bit, set, res.
    {
        auto m=setup({0x06,0x80,0xcb,0x00,0xcb,0x40,0xcb,0xc0,0xcb,0x80});
        assert(m.stepCpu()==7);assert(m.stepCpu()==8);assert(m.cpu().b==1&&(m.cpu().f&1));
        assert(m.stepCpu()==8);assert(!(m.cpu().f&0x40));
        assert(m.stepCpu()==8);assert(m.cpu().b==1);
        assert(m.stepCpu()==8);assert(m.cpu().b==0);
    }
    // DD indexed displacement, FD indexed register and DD-CB indexed manipulation.
    {
        auto m=setup({0xdd,0x21,0x00,0xc0,0xdd,0x36,0x02,0x12,0xdd,0x7e,0x02,
                     0xfd,0x21,0x30,0x12,0xfd,0x7c,0xdd,0xcb,0x02,0xc6,0xdd,0x7e,0x02});
        assert(m.stepCpu()==14);assert(m.cpu().ix==0xc000);
        assert(m.stepCpu()==19);assert(m.readMemory(0xc002)==0x12);
        assert(m.stepCpu()==19);assert(m.cpu().a==0x12);
        assert(m.stepCpu()==14);assert(m.cpu().iy==0x1230);
        assert(m.stepCpu()==8);assert(m.cpu().a==0x12);
        assert(m.stepCpu()==23);assert(m.readMemory(0xc002)==0x13);
        assert(m.stepCpu()==19);assert(m.cpu().a==0x13);
    }
    // ED ADC HL,BC; LDIR copies 3 bytes.
    {
        auto m=setup({0x21,0x00,0xc0,0x01,0x03,0x00,0x11,0x00,0xd0,
                      0x36,0x5a,0xed,0xb0,0x76});
        assert(m.stepCpu()==10);assert(m.stepCpu()==10);assert(m.stepCpu()==10);
        assert(m.stepCpu()==10);assert(m.stepCpu()==21);assert(m.stepCpu()==21);assert(m.stepCpu()==16);
        assert(m.readMemory(0xd000)==0x5a);assert(m.cpu().b==0&&m.cpu().c==0);
    }
    // BIOS, memory control, SRAM bank select, VDP read buffer, PSG latch, inputs.
    {
        auto m=setup(std::vector<Byte>(0x200,0x42));
        m.writePort(0x3e,0x40);assert(m.readMemory(0)==0xff);
        m.writePort(0x3e,0x08);assert(m.readMemory(0)==0x42);
        m.writeMemory(0xfffc,0x08);m.writeMemory(0x8000,0xad);assert(m.readMemory(0x8000)==0xad);
        m.writeMemory(0xfffc,0x0c);assert(m.readMemory(0x8000)==0);m.writeMemory(0x8000,0x33);
        m.writeMemory(0xfffc,0x08);assert(m.readMemory(0x8000)==0xad);
        m.writePort(0xbf,0x02);m.writePort(0xbf,0x40);m.writePort(0xbe,0x99);
        m.writePort(0xbf,0x02);m.writePort(0xbf,0x00);
        assert(m.readPort(0xbe)==0x99);
        m.writePort(0x7f,0x85);m.writePort(0x7f,0x20);assert(m.psg().tonePeriods[0]==0x205);
        m.input().player1.up=true;m.input().player1.button2=true;
        assert(m.readPort(0xdc)==0xde);
        m.writePort(0x3e,0x0c);assert(m.readPort(0xdc)==0xff);
    }
    // Interrupt vectoring, EI delay; IM 1 with ISR RETI.
    {
        auto m=setup({0xfb,0x00,0x00});m.requestIrq();
        assert(m.stepCpu()==4&&m.cpu().pc==1);
        assert(m.stepCpu()==4&&m.cpu().pc==2);
        assert(m.stepCpu()==13&&m.cpu().pc==0x38);
        assert(m.cpu().sp==0xdfee);
        m.requestNmi();assert(m.stepCpu()==11&&m.cpu().pc==0x66);
    }
    std::cout<<"CipherSMS CP02 CPU/memory/IO suite PASS\n";
}
