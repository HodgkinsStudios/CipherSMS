#include "ciphersms/Core.hpp"
#include "ciphersms/ciphersms.h"
#include <cassert>
#include <iostream>
#include <fstream>
#include <chrono>
using namespace ciphersms;
int main(){
 Machine m;m.reset();assert(m.segaScopeEye()==-1);
 // Mirrors and write-only latch; RAM reads remain independent even with RAM disabled.
 for(int a=0xfff8;a<=0xfffb;++a)for(int value=0;value<256;++value){m.writeMemory(a,value);assert(m.segaScopeEye()==(value&1));assert(m.readMemory(a)==value);}
 m.writeMemory(0xdff8,0);assert(m.segaScopeEye()==1);assert(m.readMemory(0xfff8)==0);
 m.writePort(0x3e,0x18);m.writeMemory(0xfffb,0);assert(m.segaScopeEye()==0&&m.readMemory(0xfffb)==0xff);
 m.reset();assert(m.segaScopeEye()==-1);
 // Complementary cartridge SRAM banks, with work RAM disabled.
 const auto path=std::filesystem::temp_directory_path()/("ciphersms_cp21_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".sms");
 {std::ofstream f(path,std::ios::binary);std::array<Byte,0x4000> rom{};f.write(reinterpret_cast<const char*>(rom.data()),rom.size());}
 Machine cart;std::string cartError;assert(cart.loadRom(path,cartError));std::filesystem::remove(path);
 for(int bank=0;bank<2;++bank){cart.writeMemory(0xfffc,Byte(0x18|(bank<<2)));cart.writePort(0x3e,0x18);cart.writeMemory(0x8000,0x20+bank);cart.writeMemory(0xc000,0x40+bank);assert(cart.readMemory(0x8000)==0x20+bank);assert(cart.readMemory(0xc000)==0x40+bank);assert(cart.sram()[bank*0x4000]==0x20+bank);assert(cart.sram()[(1-bank)*0x4000]==0x40+bank);}
 // A shutter write is observed independently of RAM mapping.
 m.reset();m.writeMemory(0xfff8,1);
 // White mode 4 backdrop. A gun centered on (90,0) sees the raster only
 // as it passes the aperture; the TH latch must follow the falling edge.
 m.vdp().regs[0]=4;m.vdp().cram[16]=0x3f;
 assert(m.setLightPhaser(0,true));assert(m.setLightPhaserAim(0,90,0,true));
 m.input().player1.up=true;m.input().player1.button2=true;
 assert((m.readPort(0xdc)&0x3f)==0x2f);
 m.clockDevices(24+82*2/3-1);assert(m.readPort(0xdd)&0x40);
 m.clockDevices(1);assert(!(m.readPort(0xdd)&0x40));assert(m.readPort(0x7f)==m.vdp().horizontalCounter());
 auto state=m.saveState();Machine n;std::string err;assert(n.loadState(state.data(),state.size(),err));assert(n.saveState()==state);assert(n.segaScopeEye()==1);
 m.clockDevices(15);for(int i=0;i<15;++i)n.clockDevices(1);assert(m.saveState()==n.saveState());assert(m.readPort(0xdd)&0x40);
 // A dark raster must not generate a pulse, including while trigger is held.
 m.reset();m.vdp().regs[0]=4;assert(m.setLightPhaserAim(0,90,0,true));m.clockDevices(90);assert(m.readPort(0xdd)&0x40);
 // Port 2 trigger and sensor; direction output takes precedence.
 m.reset();m.vdp().regs[0]=4;m.vdp().cram[16]=0x3f;assert(m.setLightPhaser(1,true));assert(m.setLightPhaserAim(1,90,0,true));
 m.writePort(0x3f,0xf7);m.clockDevices(24+82*2/3);assert(m.readPort(0xdd)&0x80);assert(!(m.readPort(0xdd)&4));
 m.writePort(0x3f,0xff);assert(!(m.readPort(0xdd)&0x80));assert(m.readPort(0x7f)==m.vdp().horizontalCounter());
 m.clearInputs();assert((m.readPort(0xdd)&0x84)==0x84);assert(!m.setLightPhaserAim(1,256,0,false));assert(!m.setLightPhaser(2,true));
 auto h=ciphersms_create();assert(h);assert(ciphersms_get_segascope_eye(h)==-1);ciphersms_write_memory(h,0xfff9,1);assert(ciphersms_get_segascope_eye(h)==1);assert(ciphersms_set_light_phaser(h,0,1));assert(ciphersms_set_light_phaser_aim(h,0,128,96,1));assert(!ciphersms_set_light_phaser_aim(h,0,-1,2,0));assert(!ciphersms_set_light_phaser(h,0,2));ciphersms_destroy(h);
 std::cout<<"CP021 SegaScope, complementary SRAM mapping, two-port optical raster/TH, save/API PASS\n";
}
