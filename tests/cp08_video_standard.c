#include "ciphersms/ciphersms.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
int main(void){
    ciphersms_handle *h=ciphersms_create(); assert(h);
    assert(ciphersms_abi_version()==1u);
    assert(ciphersms_get_video_standard(h)==CIPHERSMS_NTSC);
    assert(!ciphersms_set_video_standard(NULL,CIPHERSMS_PAL));
    assert(!ciphersms_set_video_standard(h,-1));
    assert(!ciphersms_set_video_standard(h,3));
    assert(ciphersms_set_video_standard(h,CIPHERSMS_PAL));
    assert(ciphersms_get_video_standard(h)==CIPHERSMS_PAL);
    assert(ciphersms_set_video_standard(h,CIPHERSMS_PAL));
    assert(ciphersms_get_video_standard(h)==CIPHERSMS_PAL);
    size_t size=ciphersms_state_size(h); assert(size>300000);
    uint8_t *state=(uint8_t*)malloc(size);assert(state);
    assert(ciphersms_save_state(h,state,size)==size);
    char error[200]={0};
    assert(ciphersms_set_video_standard(h,CIPHERSMS_NTSC));
    assert(ciphersms_get_video_standard(h)==CIPHERSMS_NTSC);
    assert(ciphersms_load_state(h,state,size,error,sizeof(error)));
    assert(ciphersms_get_video_standard(h)==CIPHERSMS_PAL);
    free(state);
    // Clearing all buttons must release the Pause edge latch as well.
    // Otherwise a subsequent Pause press does not generate its required NMI.
    const char *rom="/tmp/ciphersms_cp08_pause.sms";
    FILE *f=fopen(rom,"wb");assert(f);
    for(int j=0;j<0x8000;++j)assert(fputc(0,f)!=EOF);
    assert(fclose(f)==0);
    assert(ciphersms_load_rom(h,rom,error,sizeof(error)));
    unlink(rom);
    ciphersms_set_button(h,CIPHERSMS_PAUSE,1);
    assert(ciphersms_step_cpu(h)==11);
    ciphersms_clear_inputs(h);
    ciphersms_set_button(h,CIPHERSMS_PAUSE,1);
    assert(ciphersms_step_cpu(h)==11);
    ciphersms_destroy(h);
    puts("CP08 pure C video standard and PAL state restore PASS");
    return 0;
}
