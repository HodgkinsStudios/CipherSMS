// CP12 independent 16-bit Z80 arithmetic and CB opcode semantics oracle.
// Operands include deterministic boundary pairs and >300k pseudorandom cases.
#include "ciphersms/Core.hpp"
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace ciphersms;
namespace {
constexpr int S=128,Z=64,Y=32,H=16,X=8,PV=4,N=2,C=1;
static void check(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
static int parity8(unsigned v){int p=0;for(int i=0;i<8;++i)p^=(v>>i)&1;return p?0:PV;}
struct Expected {Word value;Byte f;};
Expected ref16(unsigned mode,unsigned lhs,unsigned rhs,unsigned initial){
    // mode 0=ADD HL,BC, 1=ADC HL,BC, 2=SBC HL,BC
    const int carry=mode==0?0:(initial&C);
    const std::int32_t sum=mode==2?std::int32_t(lhs)-std::int32_t(rhs)-carry:
                                            std::int32_t(lhs)+std::int32_t(rhs)+carry;
    const unsigned out=unsigned(sum)&0xffff;
    unsigned f=(out>>8)&(X|Y);
    if(mode==0){
        f|=initial&(S|Z|PV);
        if((lhs&0xfff)+(rhs&0xfff)>0xfff)f|=H;
        if(sum>65535)f|=C;
    }else{
        if(out&0x8000)f|=S;
        if(out==0)f|=Z;
        const int lower=mode==2?int(lhs&0xfff)-int(rhs&0xfff)-carry:
                                  int(lhs&0xfff)+int(rhs&0xfff)+carry;
        if(mode==2?lower<0:lower>0xfff)f|=H;
        const int signedResult=int(std::int16_t(lhs))+(mode==2?-int(std::int16_t(rhs)):int(std::int16_t(rhs)))+
                                 (mode==2?-carry:carry);
        if(signedResult>32767||signedResult< -32768)f|=PV;
        if(mode==2)f|=N;
        if(sum>65535||sum<0)f|=C;
    }
    return {Word(out),Byte(f)};
}
struct CbResult {Byte value,f;};
CbResult refCB(int kind,int value,int cy){
    int out=value,c=0;
    switch(kind){
        case 0:c=(value>>7)&1;out=((value<<1)|c)&255;break;
        case 1:c=value&1;out=(value>>1)|(c<<7);break;
        case 2:c=(value>>7)&1;out=((value<<1)|cy)&255;break;
        case 3:c=value&1;out=(value>>1)|(cy<<7);break;
        case 4:c=(value>>7)&1;out=(value<<1)&255;break;
        case 5:c=value&1;out=(value>>1)|(value&0x80);break;
        case 6:c=(value>>7)&1;out=((value<<1)|1)&255;break;
        default:c=value&1;out=value>>1;break;
    }
    return {Byte(out),Byte((out&(S|X|Y))|(out==0?Z:0)|parity8(out)|c)};
}
}
int main(){
    const auto file=std::filesystem::temp_directory_path()/"ciphersms_cp12_z80_reference.sms";
    const std::vector<Byte> rom(0x8000);
    {std::ofstream f(file,std::ios::binary);f.write((const char*)rom.data(),rom.size());}
    Machine machine;std::string error;check(machine.loadRom(file,error),"ROM fixture");
    std::filesystem::remove(file);
    auto& r=const_cast<Z80&>(machine.cpu());
    std::uint64_t total=0;
    std::uint32_t seed=0xf318cf43u;
    auto next=[&](){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;};
    const std::array<int,20> boundaries{{0,1,2,0xf,0x10,0x7f,0x80,0xff,0x100,0x7ff,
        0x800,0xfff,0x1000,0x3fff,0x7fff,0x8000,0x8001,0xff00,0xfffe,0xffff}};
    for(int mode=0;mode<3;++mode)for(int indexed=0;indexed<(mode==0?2:1);++indexed){
        const Byte op=mode==0?0x09:mode==1?0x4a:0x42;
        machine.writeMemory(0xc000,indexed?0xdd:mode?0xed:op);
        machine.writeMemory(0xc001,indexed||mode?op:0);
        for(int iter=0;iter<90000;++iter){
            const unsigned lhs=iter<int(boundaries.size())*int(boundaries.size())?
                boundaries[iter/boundaries.size()]:next()&0xffff;
            const unsigned rhs=iter<int(boundaries.size())*int(boundaries.size())?
                boundaries[iter%boundaries.size()]:next()&0xffff;
            const unsigned initial=(iter&1)?0xff:0x00;
            r.pc=0xc000;r.ix=Word(lhs);r.h=Byte(lhs>>8);r.l=Byte(lhs);
            r.b=Byte(rhs>>8);r.c=Byte(rhs);r.f=Byte(initial);
            const auto expected=ref16(mode,lhs,rhs,initial);
            const int elapsed=machine.stepCpu();
            const Word got=indexed?r.ix:Word((Word(r.h)<<8)|r.l);
            if(got!=expected.value||r.f!=expected.f||elapsed!=(indexed?15:mode?15:11)){
                std::cerr<<"Z80 16-bit mode="<<mode<<" indexed="<<indexed<<" lhs="<<lhs
                         <<" rhs="<<rhs<<" expected="<<expected.value<<","<<int(expected.f)
                         <<" got="<<got<<","<<int(r.f)<<"\n";
                throw std::runtime_error("16-bit arithmetic/flag reference mismatch");
            }
            ++total;
        }
    }
    // Exhaustively check CB accumulator-independent rotate/shift and RES/SET.
    for(int kind=0;kind<8;++kind)for(int value=0;value<256;++value)for(int cy=0;cy<2;++cy){
        machine.writeMemory(0xc000,0xcb);
        machine.writeMemory(0xc001,Byte(kind<<3)); // CB operation on B
        r.pc=0xc000;r.b=Byte(value);r.f=Byte(cy);
        const CbResult expected=refCB(kind,value,cy);
        if(machine.stepCpu()!=8||r.b!=expected.value||r.f!=expected.f)
            throw std::runtime_error("CB shift/rotate flags or result mismatch");
        ++total;
    }
    for(int set=0;set<2;++set)for(int bit=0;bit<8;++bit)for(int value=0;value<256;++value){
        machine.writeMemory(0xc001,Byte((set?0xc0:0x80)|(bit<<3)));
        r.pc=0xc000;r.b=Byte(value);r.f=0xa5;
        const Byte expected=Byte(set?(value|(1<<bit)):(value&~(1<<bit)));
        if(machine.stepCpu()!=8||r.b!=expected||r.f!=0xa5)
            throw std::runtime_error("CB SET/RES register or flag mutation");
        ++total;
    }
    std::cout<<"CP12 independent 16-bit arithmetic / CB reference PASS: "<<total<<" cases\n";
}
