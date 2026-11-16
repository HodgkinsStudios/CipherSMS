// CP11: arithmetic flag oracle defined independently from Cpu.cpp, using
// instruction execution out of ordinary SMS work RAM. No game-specific tests.
#include "ciphersms/Core.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace ciphersms;
namespace {
constexpr int SF=128,ZF=64,YF=32,HF=16,XF=8,PF=4,NF=2,CF=1;
int parity(unsigned v){int n=0;for(int bit=0;bit<8;++bit)n+=(v>>bit)&1;return (n%2)==0?PF:0;}
int flagsSZ(unsigned v){return (v&0xa8)|(v==0?ZF:0);}
struct Result{Byte a,f;};
Result reference(int op,unsigned a,unsigned b,int cy){
    unsigned value=a;
    int flags=0;
    if(op<=1){
        const int carry=op==1?cy:0;
        const unsigned sum=a+b+carry;value=sum&255;
        flags=flagsSZ(value)|((a%16+b%16+carry)>=16?HF:0)
            |((static_cast<int8_t>(a)+static_cast<int8_t>(b)+carry>127 ||
               static_cast<int8_t>(a)+static_cast<int8_t>(b)+carry< -128)?PF:0)
            |(sum>255?CF:0);
    }else if(op==2||op==3||op==7){
        const int carry=op==3?cy:0;
        const int difference=int(a)-int(b)-carry;value=unsigned(difference)&255;
        flags=flagsSZ(value)|NF|((int(a%16)-int(b%16)-carry)<0?HF:0)
            |((int(static_cast<int8_t>(a))-int(static_cast<int8_t>(b))-carry)>127 ||
               (int(static_cast<int8_t>(a))-int(static_cast<int8_t>(b))-carry)< -128?PF:0)
            |(difference<0?CF:0);
        if(op==7)flags=(flags&~(XF|YF))|(b&(XF|YF));
    }else if(op==4){value=a&b;flags=flagsSZ(value)|parity(value)|HF;}
    else if(op==5){value=a^b;flags=flagsSZ(value)|parity(value);}
    else {value=a|b;flags=flagsSZ(value)|parity(value);}
    return {Byte(op==7?a:value),Byte(flags)};
}
void fail(const char* name,int opcode,int a,int b,int cy,Result expected,const Z80& cpu){
    std::cerr<<name<<" opcode="<<std::hex<<opcode<<" A="<<a<<" B="<<b
             <<" carry="<<cy<<" got="<<int(cpu.a)<<","<<int(cpu.f)
             <<" wanted="<<int(expected.a)<<","<<int(expected.f)<<std::dec<<'\n';
    throw std::runtime_error("Independent Z80 reference mismatch");
}
}
int main(){
    const auto path=std::filesystem::temp_directory_path()/"ciphersms_cp11_exhaustive.sms";
    std::vector<Byte> rom(32768,0);
    {std::ofstream o(path,std::ios::binary);o.write(reinterpret_cast<const char*>(rom.data()),rom.size());}
    Machine m;std::string err;if(!m.loadRom(path,err))throw std::runtime_error(err);
    std::filesystem::remove(path);
    auto& c=const_cast<Z80&>(m.cpu()); // Test-only white-box register fixture.
    std::uint64_t cases=0;
    for(int op=0;op<8;++op){
        const Byte opcode=Byte(0x80|(op<<3));
        m.writeMemory(0xc000,opcode); // ALU A,B
        for(int a=0;a<256;++a)for(int b=0;b<256;++b)for(int carry=0;carry<=1;++carry){
            c.pc=0xc000;c.a=Byte(a);c.b=Byte(b);c.f=Byte(carry);
            const auto expected=reference(op,a,b,carry);
            if(m.stepCpu()!=4)throw std::runtime_error("ALU T-state mismatch");
            if(c.a!=expected.a||c.f!=expected.f)fail("ALU",opcode,a,b,carry,expected,c);
            ++cases;
        }
    }
    // INC and DEC preserve carry, including all 256 boundary values.
    for(int dec=0;dec<2;++dec){
        m.writeMemory(0xc000,Byte(dec?0x05:0x04));
        for(int b=0;b<256;++b)for(int cy=0;cy<2;++cy){
            c.pc=0xc000;c.b=Byte(b);c.f=Byte(cy);
            const int result=(b+(dec?-1:1))&255;
            const int half=dec?(b&15)==0:(b&15)==15;
            const int overflow=dec?b==128:b==127;
            const int flags=flagsSZ(result)|(dec?NF:0)|(half?HF:0)|(overflow?PF:0)|cy;
            if(m.stepCpu()!=4 || c.b!=result || c.f!=flags)
                fail(dec?"DEC":"INC",dec?0x05:0x04,b,0,cy,{Byte(result),Byte(flags)},c);
            ++cases;
        }
    }
    // CB BIT r,b flag and fixed timing: H=1, N=0, carry preserved;
    // F3/F5 read from the original operand, not result.
    for(int bit=0;bit<8;++bit){
        m.writeMemory(0xc000,0xcb);m.writeMemory(0xc001,Byte(0x40|(bit<<3))); // BIT bit,B
        for(int b=0;b<256;++b)for(int cy=0;cy<2;++cy){
            c.pc=0xc000;c.b=Byte(b);c.f=Byte(cy);
            const int empty=(b&(1<<bit))==0;
            const int flags=(b&(XF|YF))|HF|(empty?(ZF|PF):0)|(bit==7&&!empty?SF:0)|cy;
            if(m.stepCpu()!=8 || c.f!=flags || c.b!=b)
                fail("BIT",0x40|(bit<<3),b,0,cy,{Byte(b),Byte(flags)},c);
            ++cases;
        }
    }
    // Indexed CB opcode byte is NOT an M1 refresh read; prefix and CB are.
    m.writeMemory(0xc000,0xdd);m.writeMemory(0xc001,0xcb);
    m.writeMemory(0xc002,0x05);m.writeMemory(0xc003,0x46); // BIT 0,(IX+5)
    m.writeMemory(0xc105,0x01);
    c.pc=0xc000;c.ix=0xc100;c.r=0;c.f=0;
    if(m.stepCpu()!=20 || c.r!=2 || c.pc!=0xc004 || c.f!=(HF|YF*0))
        throw std::runtime_error("DDCB indexed read timing/refresh regression");
    // Consecutive DD/FD prefix chains >16 are valid Z80 instruction streams.
    // Last prefix wins; every M1 increments R; the instruction is not faulted.
    for(int n: {17,64,127,200}){
        for(int i=0;i<n;++i)m.writeMemory(Word(0xc000+i),Byte((i&1)?0xfd:0xdd));
        m.writeMemory(Word(0xc000+n),0x21); // LD IX/IY,nn
        m.writeMemory(Word(0xc001+n),0x34);
        m.writeMemory(Word(0xc002+n),0x12);
        c.pc=0xc000;c.r=0;c.ix=0;c.iy=0;c.faulted=false;
        const int elapsed=m.stepCpu();
        if(elapsed!=n*4+10 || c.pc!=0xc000+n+3 || (c.r&127)!=((n+1)&127)
           || c.faulted || ((n&1)?c.ix:c.iy)!=0x1234)
            throw std::runtime_error("Z80 repeated DD/FD prefix timing/state mismatch");
    }
    std::cout<<"CP11 independent Z80 ALU/INC/DEC/BIT oracle PASS: "<<cases
             <<" flag/state cases plus indexed CB refresh\n";
}
