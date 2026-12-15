#include "ciphersms/ciphersms.h"
#include "ciphersms/Core.hpp"
#include <cstdio>
#include <algorithm>
#include <exception>
#include <new>
#include <string>
#include <filesystem>
struct ciphersms_handle {
    ciphersms::Machine machine;
    int rgbOutput=CIPHERSMS_RGB_LINEAR;
    // Presentation-only buffer: raw VDP pixels, Light Phaser and saved state
    // are unaffected. No allocation or exception on the framebuffer path.
    mutable std::array<uint32_t,CIPHERSMS_WIDTH*CIPHERSMS_MAX_HEIGHT> presented{};
};
namespace {
void copyError(char* output,size_t n,const std::string& err){if(output&&n)std::snprintf(output,n,"%s",err.c_str());}
}
extern "C" {
int ciphersms_set_audio_mask(ciphersms_handle* h,unsigned mask){if(!h||mask>31)return 0;h->machine.setAudioMask(mask);return 1;}
unsigned ciphersms_get_audio_mask(const ciphersms_handle* h){return h?h->machine.audioMask():0;}
int ciphersms_set_rom_patches(ciphersms_handle* h,const ciphersms_rom_patch* p,size_t n){
    if(!h || n>256 || (n&&!p))return 0;
    try{std::vector<ciphersms::Cartridge::RomPatch> v;v.reserve(n);
        for(size_t i=0;i<n;++i){if(p[i].address>=0xc000 || p[i].compare< -1 || p[i].compare>255)return 0;
            v.push_back({p[i].address,p[i].value,p[i].compare});}
        h->machine.setRomPatches(std::move(v));return 1;
    }catch(...){return 0;}
}
uint32_t ciphersms_abi_version(void){return CIPHERSMS_ABI_VERSION;}
ciphersms_handle* ciphersms_create(void){return new(std::nothrow)ciphersms_handle;}
void ciphersms_destroy(ciphersms_handle* h){delete h;}
int ciphersms_load_rom(ciphersms_handle* h,const char* path,char* err,size_t n){
    if(!h||!path){copyError(err,n,"Invalid handle or filename");return 0;}
    try{std::string e;const bool ok=h->machine.loadRom(std::filesystem::u8path(path),e);copyError(err,n,e);return ok?1:0;}
    catch(const std::exception& ex){copyError(err,n,ex.what());return 0;}
}
int ciphersms_load_bios(ciphersms_handle* h,const char* path,char* err,size_t n){
    if(!h||!path){copyError(err,n,"Invalid handle or filename");return 0;}
    try{std::string e;const bool ok=h->machine.loadBios(std::filesystem::u8path(path),e);copyError(err,n,e);return ok?1:0;}
    catch(const std::exception& ex){copyError(err,n,ex.what());return 0;}
}
int ciphersms_load_media(ciphersms_handle* h,int slot,const char* path,char* err,size_t n){
    if(!h||!path||slot<0||slot>1){copyError(err,n,"Invalid handle, media slot or filename");return 0;}
    try{std::string e;const bool ok=h->machine.loadMedia(static_cast<ciphersms::MediaSlot>(slot),std::filesystem::u8path(path),e);copyError(err,n,e);return ok?1:0;}
    catch(const std::exception& ex){copyError(err,n,ex.what());return 0;}
}
int ciphersms_has_media(const ciphersms_handle* h,int slot){return h&&slot>=0&&slot<=1&&h->machine.hasMedia(static_cast<ciphersms::MediaSlot>(slot));}
int ciphersms_eject_media(ciphersms_handle* h,int slot){if(!h||slot<0||slot>1)return 0;h->machine.ejectMedia(static_cast<ciphersms::MediaSlot>(slot));return 1;}
void ciphersms_reset(ciphersms_handle* h){if(h)h->machine.reset();}
int ciphersms_set_video_standard(ciphersms_handle* h,int value){
    if(!h || (value!=CIPHERSMS_NTSC && value!=CIPHERSMS_PAL))return 0;
    const auto standard=static_cast<ciphersms::VideoStandard>(value);
    if(h->machine.videoStandard!=standard){
        h->machine.videoStandard=standard;
        h->machine.reset();
    }
    return 1;
}
int ciphersms_get_video_standard(const ciphersms_handle* h){
    return h?static_cast<int>(h->machine.videoStandard):-1;
}
int ciphersms_set_vdp_model(ciphersms_handle* h,int value){
    if(!h || (value!=CIPHERSMS_VDP_SMS1 && value!=CIPHERSMS_VDP_SMS2))return 0;
    const auto model=static_cast<ciphersms::VdpModel>(value);
    if(h->machine.vdpModel()!=model)h->machine.setVdpModel(model);
    return 1;
}
int ciphersms_get_vdp_model(const ciphersms_handle* h){
    return h?static_cast<int>(h->machine.vdpModel()):-1;
}
int ciphersms_set_vdp_bus_mode(ciphersms_handle* h,int mode){if(!h||mode<0||mode>1)return 0;h->machine.setVdpBusMode(static_cast<ciphersms::VdpBusMode>(mode));return 1;}
int ciphersms_get_vdp_bus_mode(const ciphersms_handle* h){return h?int(h->machine.vdpBusMode()):-1;}
uint64_t ciphersms_get_vdp_bus_overruns(const ciphersms_handle* h){return h?h->machine.vdp().busOverruns:0;}
int ciphersms_set_region(ciphersms_handle* h,int region){
    if(!h || (region!=0 && region!=1))return 0;
    h->machine.setRegion(static_cast<ciphersms::Region>(region));return 1;
}
int ciphersms_get_region(const ciphersms_handle* h){return h?static_cast<int>(h->machine.region()):-1;}
int ciphersms_set_rapid_fire(ciphersms_handle* h,unsigned mask){return h&&h->machine.setRapidFireMask(mask);}
int ciphersms_get_rapid_fire(const ciphersms_handle* h){return h?int(h->machine.rapidFireMask()):-1;}
int ciphersms_get_rapid_fire_led(const ciphersms_handle* h){return h?int(h->machine.rapidFireLed()):-1;}
int ciphersms_set_fm_mode(ciphersms_handle* h,int mode){if(!h||mode<0||mode>2)return 0;try{h->machine.setFmMode(static_cast<ciphersms::FmMode>(mode));return 1;}catch(...){return 0;}}
int ciphersms_get_fm_mode(const ciphersms_handle* h){return h?static_cast<int>(h->machine.fmMode()):-1;}
int ciphersms_set_controller_th(ciphersms_handle* h,unsigned port,int high){
    return h && (high==0 || high==1) && h->machine.setControllerTh(port,high);
}
int ciphersms_set_light_phaser(ciphersms_handle* h,unsigned port,int enabled){
    return h&&(enabled==0||enabled==1)&&h->machine.setLightPhaser(port,enabled);
}
int ciphersms_set_light_phaser_aim(ciphersms_handle* h,unsigned port,int x,int y,int trigger){
    return h&&(trigger==0||trigger==1)&&h->machine.setLightPhaserAim(port,x,y,trigger);
}
int ciphersms_set_analog_device(ciphersms_handle* h,unsigned port,int device){return h&&device>=0&&device<=3&&h->machine.setAnalogDevice(port,static_cast<ciphersms::AnalogDevice>(device));}
int ciphersms_set_paddle_position(ciphersms_handle* h,unsigned port,unsigned position){return h&&h->machine.setPaddlePosition(port,position);}
int ciphersms_move_sports_pad(ciphersms_handle* h,unsigned port,int dx,int dy){return h&&h->machine.moveSportsPad(port,dx,dy);}
int ciphersms_get_segascope_eye(const ciphersms_handle* h){return h?h->machine.segaScopeEye():-1;}
size_t ciphersms_state_size(const ciphersms_handle* h){
    if(!h)return 0;
    try{return h->machine.saveState().size();}catch(...){return 0;}
}
size_t ciphersms_save_state(const ciphersms_handle* h,uint8_t* out,size_t capacity){
    if(!h||!out)return 0;
    try{const auto b=h->machine.saveState();if(b.size()>capacity)return 0;
        std::copy(b.begin(),b.end(),out);return b.size();}catch(...){return 0;}
}
int ciphersms_load_state(ciphersms_handle* h,const uint8_t* data,size_t size,char* err,size_t n){
    if(!h){copyError(err,n,"Invalid emulator handle");return 0;}
    try{std::string e;const bool ok=h->machine.loadState(data,size,e);
        copyError(err,n,e);return ok?1:0;
    }catch(const std::exception& ex){copyError(err,n,ex.what());return 0;}
}
int ciphersms_set_mapper(ciphersms_handle* h,int mapper){
    if(!h || mapper<-1 || mapper>7)return 0;
    if(mapper==-1)h->machine.setMapperAutomatic();
    else h->machine.setMapper(static_cast<ciphersms::Mapper>(mapper));return 1;
}
int ciphersms_get_mapper(const ciphersms_handle* h){return h?static_cast<int>(h->machine.mapper()):-1;}
size_t ciphersms_sram_size(const ciphersms_handle* h){return h?h->machine.sramSize():0;}
size_t ciphersms_copy_sram(const ciphersms_handle* h,uint8_t* dst,size_t capacity){
    if(!h || !dst || capacity<h->machine.sramSize())return 0;
    std::copy(h->machine.sram().begin(),h->machine.sram().end(),dst);
    return h->machine.sramSize();
}
int ciphersms_import_sram(ciphersms_handle* h,const uint8_t* src,size_t length){
    if(!h || !src || length!=h->machine.sramSize())return 0;
    h->machine.loadSram(src,length);return 1;
}
void ciphersms_set_paused(ciphersms_handle* h,int v){if(h)h->machine.setPaused(v!=0);}
int ciphersms_get_paused(const ciphersms_handle* h){return h&&h->machine.paused();}
int ciphersms_has_rom(const ciphersms_handle* h){return h&&h->machine.hasRom();}
int ciphersms_has_bios(const ciphersms_handle* h){return h&&h->machine.hasBios();}
int ciphersms_supports_playback(const ciphersms_handle* h){return h&&h->machine.supportsExecution();}
int ciphersms_step_cpu(ciphersms_handle* h){return h?h->machine.stepCpu():-1;}
int ciphersms_run_frame(ciphersms_handle* h){return h&&h->machine.runFrame();}
size_t ciphersms_audio_available(const ciphersms_handle* h){return h?h->machine.audioAvailable():0;}
size_t ciphersms_read_audio(ciphersms_handle* h,int16_t* out,size_t cap){return h?h->machine.readAudio(out,cap):0;}
uint64_t ciphersms_frame_count(const ciphersms_handle* h){return h?h->machine.frameCount():0;}
uint8_t ciphersms_read_memory(const ciphersms_handle* h,uint16_t a){return h?h->machine.readMemory(a):0xff;}
void ciphersms_write_memory(ciphersms_handle* h,uint16_t a,uint8_t v){if(h)h->machine.writeMemory(a,v);}
uint8_t ciphersms_read_port(ciphersms_handle* h,uint16_t a){return h?h->machine.readPort(a):0xff;}
void ciphersms_write_port(ciphersms_handle* h,uint16_t a,uint8_t v){if(h)h->machine.writePort(a,v);}
void ciphersms_request_irq(ciphersms_handle* h){if(h)h->machine.requestIrq();}
void ciphersms_clear_irq(ciphersms_handle* h){if(h)h->machine.clearIrq();}
void ciphersms_request_nmi(ciphersms_handle* h){if(h)h->machine.requestNmi();}
void ciphersms_clear_inputs(ciphersms_handle* h){if(h)h->machine.clearInputs();}
void ciphersms_set_button(ciphersms_handle* h,int b,int pressed){
    if(!h)return;
    auto& i=h->machine.input();const bool p=pressed!=0;
    switch(b){
        case CIPHERSMS_UP:i.player1.up=p;break;case CIPHERSMS_DOWN:i.player1.down=p;break;
        case CIPHERSMS_LEFT:i.player1.left=p;break;case CIPHERSMS_RIGHT:i.player1.right=p;break;
        case CIPHERSMS_BUTTON1:i.player1.button1=p;break;case CIPHERSMS_BUTTON2:i.player1.button2=p;break;
        case CIPHERSMS_PAUSE:h->machine.setPauseButton(p);break;
        case CIPHERSMS_P2_UP:i.player2.up=p;break;case CIPHERSMS_P2_DOWN:i.player2.down=p;break;
        case CIPHERSMS_P2_LEFT:i.player2.left=p;break;case CIPHERSMS_P2_RIGHT:i.player2.right=p;break;
        case CIPHERSMS_P2_BUTTON1:i.player2.button1=p;break;case CIPHERSMS_P2_BUTTON2:i.player2.button2=p;break;
        case CIPHERSMS_RESET:i.resetPressed=p;break;
        default:break;
    }
}
void ciphersms_get_cpu_state(const ciphersms_handle* h,ciphersms_cpu_state* o){
    if(!o)return;
    *o={};if(!h)return;
    const auto& c=h->machine.cpu();
    o->pc=c.pc;o->sp=c.sp;o->ix=c.ix;o->iy=c.iy;
    o->a=c.a;o->f=c.f;o->b=c.b;o->c=c.c;o->d=c.d;o->e=c.e;o->h=c.h;o->l=c.l;
    o->iff1=c.iff1;o->iff2=c.iff2;o->halted=c.halted;o->interrupt_mode=c.interruptMode;
    o->faulted=c.faulted;o->tstates=c.tstates;
}
int ciphersms_set_rgb_output(ciphersms_handle* h,int mode){
    if(!h || (mode!=CIPHERSMS_RGB_LINEAR && mode!=CIPHERSMS_RGB_MEASURED))return 0;
    h->rgbOutput=mode;return 1;
}
int ciphersms_get_rgb_output(const ciphersms_handle* h){return h?h->rgbOutput:-1;}
const uint32_t* ciphersms_framebuffer(const ciphersms_handle* h,uint32_t* w,uint32_t* hgt){
    if(w)*w=CIPHERSMS_WIDTH;
    if(hgt)*hgt=h?static_cast<uint32_t>(h->machine.vdp().activeHeight()):CIPHERSMS_HEIGHT;
    if(!h)return nullptr;
    const auto& v=h->machine.vdp();
    if(h->rgbOutput==CIPHERSMS_RGB_LINEAR)return v.framebuffer.data();
    // Nominal RGB output levels, based on measurements and 315-5124 die analysis.
    // Reference: https://www.smspower.org/forums/18235-NotesMeasuresNonlinearBlueOnSegaMasterSystem1OtherFindingsByBfbiii
    // Common 8-bit scaling of measured levels follows MAME 315-5124/315-5246.
    constexpr std::array<unsigned,4> sms1RG{{0,78,160,238}},sms1B{{0,98,160,238}},sms2{{0,89,174,255}};
    const bool early=h->machine.vdpModel()==ciphersms::VdpModel::SMS1;
    const auto& rg=early?sms1RG:sms2;const auto& b=early?sms1B:sms2;
    const size_t count=size_t(v.activeHeight())*CIPHERSMS_WIDTH;
    for(size_t i=0;i<count;++i){const uint32_t p=v.framebuffer[i];
        // The raw framebuffer is RGB222 expanded by 85: top two bits recover the code exactly.
        h->presented[i]=(p&0xff000000u)|(rg[(p>>22)&3u]<<16)|(rg[(p>>14)&3u]<<8)|b[(p>>6)&3u];
    }
    return h->presented.data();
}
}
