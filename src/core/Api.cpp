#include "ciphersms/ciphersms.h"
#include "ciphersms/Core.hpp"
#include <cstdio>
#include <algorithm>
#include <exception>
#include <new>
#include <string>
#include <filesystem>
struct ciphersms_handle { ciphersms::Machine machine; };
namespace {
void copyError(char* output,size_t n,const std::string& err){if(output&&n)std::snprintf(output,n,"%s",err.c_str());}
}
extern "C" {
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
    if(!h || mapper<0 || mapper>4)return 0;
    h->machine.setMapper(static_cast<ciphersms::Mapper>(mapper));return 1;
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
const uint32_t* ciphersms_framebuffer(const ciphersms_handle* h,uint32_t* w,uint32_t* hgt){
    if(w)*w=CIPHERSMS_WIDTH;
    if(hgt)*hgt=h?static_cast<uint32_t>(h->machine.vdp().activeHeight()):CIPHERSMS_HEIGHT;
    return h?h->machine.vdp().framebuffer.data():nullptr;
}
}
