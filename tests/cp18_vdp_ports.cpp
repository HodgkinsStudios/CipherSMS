#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
int main(){Vdp v;v.reset();
 v.writeControl(0x12);v.writeControl(0x43);assert(v.address==0x312);
 v.writeControl(0x98);assert(v.pendingControl&&v.address==0x398);v.writeData(0x5a);assert(!v.pendingControl&&v.vram[0x398]==0x5a&&v.address==0x399);
 v.writeControl(0x55);v.readStatus();assert(!v.pendingControl&&v.address==0x355);v.writeData(0xab);assert(v.vram[0x355]==0xab);
 v.vram[0x3aa]=0xde;v.writeControl(0xaa);assert(v.readData()==0xab);assert(v.readBuffer==0xde&&v.address==0x3ab&&!v.pendingControl);
 v.writeControl(0xff);v.writeControl(0x3f);assert(v.address==0);v.writeData(0x35);assert(v.vram[0]==0x35);
 std::cout<<"CP018 partial control address, aborts and wrap PASS\n";
}
