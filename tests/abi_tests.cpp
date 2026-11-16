#include "ciphersms/ciphersms.h"
#include <cassert>
#include <cstdio>
int main(){
    assert(ciphersms_abi_version()==CIPHERSMS_ABI_VERSION);
    auto* h=ciphersms_create();assert(h);
    assert(!ciphersms_has_rom(h)&&!ciphersms_supports_playback(h));
    uint32_t w=0,ht=0;assert(ciphersms_framebuffer(h,&w,&ht));assert(w==256&&ht==192);
    ciphersms_cpu_state c{};ciphersms_get_cpu_state(h,&c);assert(c.pc==0);
    ciphersms_set_button(h,CIPHERSMS_BUTTON1,1);assert((ciphersms_read_port(h,0xdc)&0x10)==0);
    ciphersms_clear_inputs(h);assert(ciphersms_read_port(h,0xdc)==0xff);
    ciphersms_set_paused(h,1);assert(ciphersms_get_paused(h));assert(ciphersms_step_cpu(h)==-1);
    ciphersms_set_paused(h,0);
    char error[128]{};assert(!ciphersms_load_rom(h,"/fake/notthere.sms",error,sizeof(error)));assert(error[0]);
    ciphersms_destroy(h);std::puts("CipherSMS CP02 C ABI suite PASS");
}
