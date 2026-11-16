#include "ciphersms/Core.hpp"
#include <algorithm>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
using namespace ciphersms;
static Machine machine(const std::vector<Byte>& code){
    const auto p=std::filesystem::temp_directory_path()/"ciphersms_cp09_cpu.sms";
    std::vector<Byte> bytes(0x8000);std::copy(code.begin(),code.end(),bytes.begin());
    {std::ofstream o(p,std::ios::binary|std::ios::trunc);o.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());}
    Machine m;std::string err;assert(m.loadRom(p,err));std::filesystem::remove(p);return m;
}
static void step(Machine& m,int t){assert(m.stepCpu()==t);}
int main(){
    // The undocumented Y flag of LDI/LDD/LDIR/LDDR mirrors bit 1 of A+value,
    // *not* bit 5. SF, ZF and CF are preserved, PV reflects BC != 0.
    {
        auto m=machine({0x3e,0x10,0x21,0x00,0xc0,0x11,0x00,0xc1,
                        0x01,0x02,0x00,0x36,0x12,0x37,0xed,0xa0});
        for(int t:{7,10,10,10,10,4,16})step(m,t);
        assert(m.readMemory(0xc100)==0x12);
        assert(m.cpu().f==0x25); // Y, PV and C; no X/H/N
        assert(m.cpu().b==0&&m.cpu().c==1);
    }
    // The corresponding CPI intermediate is A-(HL)-HF and Y comes from bit 1.
    {
        auto m=machine({0x3e,0x22,0x21,0x00,0xc0,0x01,0x02,0x00,
                        0x36,0x20,0x37,0xed,0xa1});
        for(int t:{7,10,10,10,4,16})step(m,t);
        assert(m.cpu().f==0x27); // Y, PV, N, C
        assert(m.cpu().h==0xc0&&m.cpu().l==1);
    }
    // LDIR repeats with an additional 5 T states, then stops on BC=0.
    {
        auto m=machine({0x3e,0x10,0x21,0x00,0xc0,0x11,0x00,0xc1,
                        0x01,0x02,0x00,0x36,0x12,0xed,0xb0});
        for(int t:{7,10,10,10,10,21})step(m,t);
        assert(m.cpu().pc==13);
        step(m,16);assert(m.cpu().pc==15);
        assert(m.cpu().b==0&&m.cpu().c==0);
        assert(m.cpu().f==0x00); // final byte zero; PV and Y clear
    }
    // INI uses C+1 modulo 256 in its carry/half-carry calculation.
    {
        auto m=machine({0x21,0x00,0xc0,0x01,0xff,0x02,0xed,0xa2});
        step(m,10);step(m,10);step(m,16);
        assert(m.readMemory(0xc000)==0xff);
        assert(m.cpu().b==1);
        assert((m.cpu().f&0x13)==0x02); // no H/C after FF + ((FF+1)&FF)
    }
    std::cout<<"CP09 independent block Z80 flags, repeat timing and IO flags PASS\n";
}
