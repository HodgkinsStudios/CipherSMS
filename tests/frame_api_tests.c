#include "ciphersms/ciphersms.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void){
    ciphersms_handle* e=ciphersms_create();
    assert(e);
    assert(ciphersms_run_frame(e)==0);
    // Only generated NOPs are used, not copyrighted ROM data.
    const char* rom="ciphersms_cp03_synthetic.sms";
    FILE* f=fopen(rom,"wb");assert(f);
    uint8_t page[1024]={0};
    for(int i=0;i<16;++i)assert(fwrite(page,1,sizeof(page),f)==sizeof(page));
    assert(fclose(f)==0);
    char err[512]={0};
    assert(ciphersms_load_rom(e,rom,err,sizeof(err)));
    assert(ciphersms_supports_playback(e));
    assert(ciphersms_run_frame(e));
    assert(ciphersms_frame_count(e)==1);
    assert(ciphersms_audio_available(e)>700);
    int16_t out[1000];
    assert(ciphersms_read_audio(e,out,1000)>700);
    uint32_t w=0,h=0;
    const uint32_t* pixels=ciphersms_framebuffer(e,&w,&h);
    assert(pixels && w==256 && h==192);
    ciphersms_set_paused(e,1);assert(ciphersms_run_frame(e)==0);
    ciphersms_set_paused(e,0);assert(ciphersms_run_frame(e));
    assert(ciphersms_frame_count(e)==2);
    ciphersms_reset(e);assert(ciphersms_frame_count(e)==0);
    ciphersms_destroy(e);remove(rom);
    puts("CP03 plain C frame execution/audio API PASS");
    return 0;
}
