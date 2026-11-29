#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
int main(){Machine m;auto& v=m.vdp();v.regs[0]=4;v.regs[1]=0x40;v.regs[2]=0xe;v.regs[5]=0x7e;v.vram[0x3f00]=0xff;v.vram[0x3f01]=0xd0;v.cram[1]=3;v.cram[2]=12;for(int i=0;i<8;++i)v.vram[i*4]=0xff;m.clockDevices(65);assert(v.backgroundFetch.valid);assert(v.spriteCandidatesValid);v.vram[0]=0;v.vram[1]=0xff;v.vram[0x3f00]=100;auto s=m.saveState();Machine restored;std::string e;assert(restored.loadState(s.data(),s.size(),e));assert(restored.saveState()==s);m.clockDevices(163);restored.clockDevices(163);assert(restored.saveState()==m.saveState());std::cout<<"CP17 mid-scanline save/restore preserves fetched tile and sprite candidates PASS\n";}
