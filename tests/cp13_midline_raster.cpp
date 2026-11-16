// CP13 incremental Mode 4 scanline rendering: writes at specific CPU times
// must not retroactively recolour pixels the beam has already passed.
// The CPU-to-pixel phase is a provisional approximation until hardware traced.
#include "ciphersms/Core.hpp"
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace ciphersms;
static void ck(bool yes,const char* msg){if(!yes)throw std::runtime_error(msg);}
static void reg(Vdp& v,int r,Byte b){v.writeControl(b);v.writeControl(Byte(0x80|r));}
static void configure(Vdp& v){
    v.reset();reg(v,0,0x04);reg(v,1,0x40);reg(v,2,0x0e); // name table at $3800, separate from pattern bytes
    // A background tile with colour index 1 in every pixel of all eight rows.
    for(int y=0;y<8;++y)v.vram[y*4]=0xff;
    v.cram[1]=0x03; // bright red, BG colour index 1
    v.cram[16]=0;
    reg(v,5,0x7e);v.vram[0x3f00]=0xd0;
}
static std::uint32_t color(Byte r){return 0xff000000u | (std::uint32_t((r&3)*85)<<16) |
    (std::uint32_t(((r>>2)&3)*85)<<8) | std::uint32_t(((r>>4)&3)*85);}
static Machine machine(){
    const auto file=std::filesystem::temp_directory_path()/"ciphersms_cp13_save.sms";
    std::vector<Byte> rom(0x8000);
    {std::ofstream out(file,std::ios::binary);out.write((const char*)rom.data(),rom.size());}
    Machine m;std::string error;ck(m.loadRom(file,error),"unable to load synthetic ROM");
    std::filesystem::remove(file);return m;
}
int main(){
    unsigned cases=0;
    {
        Vdp a,b;configure(a);configure(b);
        // Advance 100 CPU cycles (past roughly x=100); then write CRAM 17.
        a.clock(100,262);b.clock(100,262);
        // Exercise actual VDP port writes rather than directly editing CRAM.
        a.writeControl(1);a.writeControl(0xc0);a.writeData(0x30);
        b.writeControl(1);b.writeControl(0xc0);b.writeData(0x30);
        a.clock(128,262);
        for(int i=0;i<128;++i)b.clock(1,262);
        ck(a.framebuffer==b.framebuffer,"CRAM midline output depends on clock chunking");
        ck(a.framebuffer[24]==color(0x03),"prior pixel retroactively recoloured");
        ck(a.framebuffer[220]==color(0x30),"later pixel missed CRAM update");
        ++cases;
    }
    {
        Vdp v;configure(v);
        v.clock(100,262);
        // Tile0 row0 pattern changed after part of raster has already passed.
        v.writeControl(0);v.writeControl(0x40);v.writeData(0);
        v.clock(128,262);
        ck(v.framebuffer[24]==color(0x03),"retroactive pattern mutation");
        ck(v.framebuffer[220]==color(0),"later pixel ignored VRAM write");
        ++cases;
    }
    {
        // A saved half-complete line must resume pixel-identically in a
        // fresh machine using the EXISTING v1 binary save-state schema.
        Machine before=machine();configure(before.vdp());
        before.clockDevices(100);
        const auto state=before.saveState();
        Machine after=machine();std::string error;
        ck(after.loadState(state.data(),state.size(),error),"v1 midline state load failed");
        before.vdp().cram[1]=0x30;
        after.vdp().cram[1]=0x30;
        before.clockDevices(128);after.clockDevices(128);
        ck(before.vdp().framebuffer==after.vdp().framebuffer,
           "resumed v1 state did not reproduce partial scanline pixels");
        ck(before.vdp().framebuffer[24]==color(0x03) &&
           before.vdp().framebuffer[220]==color(0x30),
           "saved partial-frame CRAM transition wrong");
        ++cases;
    }
    std::cout<<"CP13 incremental raster CRAM/VRAM writes, clock split, v1 state PASS: "<<cases<<" cases\n";
}
