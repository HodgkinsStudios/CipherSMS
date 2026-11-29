#include "ciphersms/Core.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace ciphersms;
int main(){Machine m;for(unsigned p=0;p<64;p+=2){m.writePort(Word(0x1200+p),0x0c);assert(m.memoryControl()==0x0c);assert(m.readPort(0xdc)==255);m.writePort(Word(p),8);assert(m.memoryControl()==8);m.writePort(Word(p+1),0xdd);assert(!(m.readPort(0xdd)&0x40));m.writePort(Word(p+1),0xff);assert(m.readPort(0xdd)&0x40);}
Cartridge c;c.rom.resize(64*0x4000);c.reset();c.writeMapper(0xfffc,3);c.writeMapper(0xffff,4);assert(c.banks[0]==8&&c.banks[1]==9&&c.banks[2]==12);c.writeMapper(0xfffc,2);assert(c.banks[0]==8&&c.banks[2]==12);c.writeMapper(0xfffe,6);assert(c.banks[0]==16&&c.banks[2]==20&&c.banks[1]==22);
    m.input().player1.button2=true;m.input().player2.button2=true;m.writePort(0x3f,0xfa);assert(m.readPort(0xdc)&0x20);assert(m.readPort(0xdd)&0x08);m.writePort(0x3f,0xaa);assert(!(m.readPort(0xdc)&0x20));assert(!(m.readPort(0xdd)&0x08));m.writePort(0x3f,0xff);assert(!(m.readPort(0xdc)&0x20));assert(!(m.readPort(0xdd)&0x08));
std::vector<Byte> bytes(0x8000);auto h=bytes.data()+0x7fe0;h[0]=2;h[1]=0x12;h[2]=0x11;h[3]=0x93;h[4]=0x10;h[5]=0x59;unsigned sum=0;for(unsigned i=0;i<bytes.size();i+=2)sum=(sum+bytes[i]+256*bytes[i+1])&65535;h[6]=Byte(sum);h[7]=Byte(sum>>8);auto complement=0x10000-sum;h[8]=Byte(complement);h[9]=Byte(complement>>8);c.rom=bytes;assert(c.detectedMapper()==Mapper::Codemasters);c.rom[0]^=1;assert(c.detectedMapper()==Mapper::Sega);
auto path=std::filesystem::temp_directory_path()/"cp17_mapper_test.sms";{std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<char*>(bytes.data()),bytes.size());}std::string e;assert(m.loadRom(path,e));assert(m.mapper()==Mapper::Codemasters);m.setMapper(Mapper::Sega);assert(m.loadRom(path,e));assert(m.mapper()==Mapper::Sega);m.setMapperAutomatic();assert(m.mapper()==Mapper::Codemasters);std::filesystem::remove(path);std::cout<<"CP17 32 mirrored port pairs, bank shift semantics and TR output, verified header and override PASS\n";}
