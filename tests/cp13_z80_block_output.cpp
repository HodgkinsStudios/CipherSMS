// CP13: independent Z80 block-output sequencing, flags and instruction timing.
// Zilog UM0080 documents B decrement BEFORE the OUTI/OUTD/OTIR/OTDR I/O bus phase.
// SMS port decode ignores A8..A15; full port address must be validated later
// on a CPU bus-trace fixture, not claimed by these externally visible tests.
#include "ciphersms/Core.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace ciphersms;
static void check(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
static Machine machine(){
    auto file=std::filesystem::temp_directory_path()/"ciphersms_cp13_block.sms";
    std::vector<Byte> data(0x8000);
    {std::ofstream out(file,std::ios::binary);out.write((const char*)data.data(),data.size());}
    Machine m;std::string error;
    if(!m.loadRom(file,error))throw std::runtime_error(error);
    std::filesystem::remove(file);return m;
}
static Z80& cpu(Machine& m){return const_cast<Z80&>(m.cpu());}
static Byte parity(Byte v){Byte p=0;for(int i=0;i<8;++i)p^=Byte((v>>i)&1);return p?0:4;}
int main(){
    unsigned count=0;
    for(const Byte op:{Byte(0xa3),Byte(0xab),Byte(0xb3),Byte(0xbb)})
    for(const Byte initialB:{Byte(0),Byte(1),Byte(2),Byte(0x80),Byte(0xff)})
    for(const Byte data:{Byte(0),Byte(0x7f),Byte(0x80),Byte(0xff)}){
        Machine m=machine();auto& c=cpu(m);c.pc=0xc000;c.h=0xc1;c.l=0x55;
        c.b=initialB;c.c=0x7f;
        m.writeMemory(0xc000,0xed);m.writeMemory(0xc001,op);
        m.writeMemory(0xc155,data);
        const bool decrement=bool(op&0x08);
        const bool repeat=bool(op&0x10);
        const Byte b=Byte(initialB-1);
        const Word next=Word(0xc155+(decrement?-1:1));
        const unsigned sum=unsigned(data)+Byte(next);
        Byte expectedFlags=Byte((b&0xa8)|(b==0?0x40:0)|
            (data&0x80?2:0)|(sum>255?0x11:0)|parity(Byte((sum&7)^b)));
        // The additional five repeat T-states update the flags visible to an ISR.
        // NMOS measurements: PC.13/11, adjusted H and P/V.
        if(repeat&&b){
            expectedFlags &= ~0x28; // instruction starts at C000h
            int parityInput=b;
            if(sum>255){
                bool sign=data&0x80;
                expectedFlags=Byte((expectedFlags&~0x10)|((sign?(b%16==0):(b%16==15))?0x10:0));
                parityInput+=sign?-1:1;
            }
            if(!parity(Byte(parityInput&7)))expectedFlags ^= 4;
        }
        const int expectedCycles=(repeat&&b)?21:16;
        check(m.stepCpu()==expectedCycles,"block output T-states wrong");
        check(c.b==b && Word(c.h*256+c.l)==next,"block OUT register changes wrong");
        check(c.pc==Word((repeat&&b)?0xc000:0xc002),"block OUT repeat PC wrong");
        check(c.f==expectedFlags,"block OUT undocumented flags wrong");
        check(m.psg().tonePeriods[3]==(data&0x80?0:0),"unexpected PSG corruption");
        check(m.vdp().scanlineCycles==expectedCycles,"block OUT device cycles wrong");
        ++count;
    }
    std::cout<<"CP13 Z80 block OUT independent flags/PC/timing PASS: "<<count<<" cases\n";
}
