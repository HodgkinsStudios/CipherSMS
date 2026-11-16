#include "ciphersms/Core.hpp"
#include <cassert>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <vector>
#include <string>
#include <iostream>
using namespace ciphersms;
static Machine make(const std::vector<Byte>& code){
    auto path=std::filesystem::temp_directory_path()/"cp10_z80_flags.sms";
    std::vector<Byte> rom(32768);std::copy(code.begin(),code.end(),rom.begin());
    {std::ofstream o(path,std::ios::binary);o.write(reinterpret_cast<const char*>(rom.data()),rom.size());}
    Machine m;std::string e;assert(m.loadRom(path,e));std::filesystem::remove(path);return m;
}
int main(){
    // CPI: undocumented XY must be entirely sourced from adjusted subtraction;
    // bit 5 of the unadjusted difference MUST NOT leak into Y.
    {
        auto m=make({0x3e,0x20,0x21,0x00,0xc0,0x01,0x01,0x00,0x36,0x00,0xed,0xa1});
        for(int t:{7,10,10,10,16})assert(m.stepCpu()==t);
        assert(m.cpu().f==0x02); // N only. Old CP09 incorrectly set Y (0x20).
        assert(m.cpu().b==0 && m.cpu().c==0 && m.cpu().l==1);
    }
    // CPI uses adjusted diff (subtract half-borrow) for X/Y but actual diff
    // for S/Z; check carry preservation, PV when BC remains nonzero.
    {
        auto m=make({0x3e,0x29,0x21,0x00,0xc0,0x01,0x02,0x00,0x36,0x0a,0x37,0xed,0xa1});
        for(int t:{7,10,10,10,4,16})assert(m.stepCpu()==t);
        // 0x29-0x0a=0x1f, half-borrow -> adjusted 0x1e (X=1,Y=1),
        // carry preserved; BC nonzero; N/H set.
        assert(m.cpu().f==(0x20|0x08|0x10|0x04|0x02|0x01));
    }
    // CPIR must repeat after a nonmatch and stop on equality; 21/16 cycles.
    {
        auto m=make({0x3e,0x22,0x21,0x00,0xc0,0x01,0x02,0x00,0x36,0x11,
                     0x23,0x36,0x22,0x2b,0xed,0xb1});
        for(int t:{7,10,10,10,6,10,6,21,16})assert(m.stepCpu()==t);
        assert(m.cpu().f&0x40);assert(m.cpu().b==0&&m.cpu().c==0);
    }
    std::cout<<"CP10 CPI/CPIR XY flag, borrow, compare repeat regression PASS\n";
}
