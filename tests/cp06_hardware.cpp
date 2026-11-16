#include "ciphersms/Core.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
using namespace ciphersms;
static void reg(Vdp& v,unsigned r,Byte b){v.writeControl(b);v.writeControl(Byte(0x80|r));}
static Machine machine(const std::vector<Byte>& instructions){
    const auto f=std::filesystem::temp_directory_path()/"cipher_cp06_z80.sms";
    std::vector<Byte> rom(0x8000);std::copy(instructions.begin(),instructions.end(),rom.begin());
    {std::ofstream out(f,std::ios::binary|std::ios::trunc);out.write((const char*)rom.data(),rom.size());}
    Machine m;std::string error;assert(m.loadRom(f,error));std::filesystem::remove(f);return m;
}
int main(){
    // VDP extended mode uses x700 + ((register 2 bits 3,2) << 10),
    // not the standard 0x800 aligned table address.
    {
        Vdp v;v.reset();reg(v,0,0x06);reg(v,1,0x50);reg(v,2,0x0e);
        assert(v.activeHeight()==224);
        v.cram[1]=0x03;v.cram[16+1]=0x30;
        v.vram[0]=0x80; // tile zero, color 1 at x=0
        v.vram[0x3700]=0;v.vram[0x3701]=0;
        v.vram[0x3800]=0;v.vram[0x3801]=0x08; // wrong base would be blue
        v.renderScanline(0);
        assert(v.framebuffer[0]==0xffff0000u);
    }
    // Four-sprite limit in TMS graphics mode includes the index of the
    // fifth sprite, whereas Mode 4 leaves the low status bits undefined.
    {
        Vdp v;v.reset();reg(v,1,0x40);reg(v,5,0x20);
        for(int i=0;i<7;i++){v.vram[0x1000+i*4]=0;v.vram[0x1000+i*4+1]=i*8;v.vram[0x1000+i*4+3]=2;}
        v.vram[0x1000+7*4]=0xd0;
        v.renderScanline(1);assert((v.readStatus()&0x5f)==(0x40|4));
        assert(v.status==0);
    }
    // Refresh register counts only M1 fetches. DD-CB indexing is a
    // special case: its final opcode byte is not an M1 fetch.
    {
        auto m=machine({0xdd,0x21,0x00,0xc0,0xdd,0xcb,0,0x46,0x00});
        assert(m.stepCpu()==14&&m.cpu().r==2);
        assert(m.stepCpu()==20&&m.cpu().r==4);
        assert(m.stepCpu()==4&&m.cpu().r==5);
        m.requestNmi();assert(m.stepCpu()==11&&m.cpu().r==6);
    }
    // Interrupts increment R, wrapping bits 0..6 but retaining bit 7.
    {
        auto m=machine({0x3e,0xff,0xed,0x4f,0xfb,0x00,0x00});
        assert(m.stepCpu()==7);assert(m.stepCpu()==9);
        assert(m.cpu().r==0xff);
        assert(m.stepCpu()==4);assert(m.cpu().r==0x80);
        assert(m.stepCpu()==4);assert(m.cpu().r==0x81);
        m.requestIrq();assert(m.stepCpu()==13&&m.cpu().r==0x82);
    }
    // Undocumented ED block IO H,C,PV and N flags; INI and OUTI.
    {
        auto m=machine({0x21,0x00,0xc0,0x01,0x00,0x02,0xed,0xa2,0xed,0xa3});
        assert(m.stepCpu()==10&&m.stepCpu()==10);
        assert(m.stepCpu()==16); // input from floating port FF
        assert(m.readMemory(0xc000)==0xff);
        assert(m.cpu().b==1 && (m.cpu().f&0x12)==0x12); // H and N
        assert(m.stepCpu()==16);assert(m.cpu().b==0);
    }
    std::cout << "CP06 hardware timing, VDP status, extended tilemap, CPU refresh, block IO PASS\n";
}
