#include "ciphersms/ciphersms.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static void make_rom(const char* path,int marker){
    FILE *f=fopen(path,"wb");assert(f);
    for(int i=0;i<0x8000;++i){const unsigned char b=(i==0x100)?(unsigned char)marker:0x00;
        assert(fwrite(&b,1,1,f)==1);}
    fclose(f);
}
int main(void){
    const char *a="/tmp/cipher_cp07_state_a.sms",*b="/tmp/cipher_cp07_state_b.sms";
    make_rom(a,0xa5);make_rom(b,0x5a);
    ciphersms_handle *h=ciphersms_create(),*different=ciphersms_create();assert(h&&different);
    char err[256]={0};
    assert(ciphersms_load_rom(h,a,err,sizeof(err)));
    assert(ciphersms_load_rom(different,b,err,sizeof(err)));
    ciphersms_write_memory(h,0xc201,0x7a);
    ciphersms_write_memory(h,0xfffc,0x08);
    ciphersms_write_memory(h,0x8000,0x6e);
    ciphersms_set_button(h,CIPHERSMS_UP,1);
    ciphersms_write_port(h,0xbf,0x12);ciphersms_write_port(h,0xbf,0x40);
    ciphersms_write_port(h,0xbe,0x21);
    ciphersms_write_port(h,0x7f,0x91);
    for(int i=0;i<125;++i)assert(ciphersms_step_cpu(h)>0);
    const uint64_t before=ciphersms_frame_count(h);
    const size_t audio=ciphersms_audio_available(h);
    const size_t size=ciphersms_state_size(h);
    assert(size>300000 && size<450000);
    unsigned char *state=malloc(size),*copy=malloc(size);assert(state&&copy);
    assert(ciphersms_save_state(h,state,size)==size);
    assert(ciphersms_save_state(h,copy,size-1)==0);
    assert(ciphersms_load_state(different,state,size,err,sizeof(err))==0);
    assert(strstr(err,"ROM")!=NULL);
    assert(ciphersms_read_memory(h,0xc201)==0x7a);
    // A checksum-invalid restore must be atomic.
    copy[0]=0;assert(ciphersms_load_state(h,copy,size,err,sizeof(err))==0);
    memcpy(copy,state,size);copy[40]^=1;
    assert(ciphersms_load_state(h,copy,size,err,sizeof(err))==0);
    assert(ciphersms_read_memory(h,0xc201)==0x7a);
    ciphersms_reset(h);assert(ciphersms_read_memory(h,0xc201)!=0x7a);
    assert(ciphersms_load_state(h,state,size,err,sizeof(err))==1);
    assert(ciphersms_read_memory(h,0xc201)==0x7a);
    assert(ciphersms_read_memory(h,0x8000)==0x6e);
    assert((ciphersms_read_port(h,0xdc)&1)==0);
    assert(ciphersms_frame_count(h)==before && ciphersms_audio_available(h)==audio);
    assert(ciphersms_state_size(h)==size);
    assert(ciphersms_save_state(h,copy,size)==size);
    assert(memcmp(copy,state,size)==0); // deterministic exact state equality
    assert(ciphersms_step_cpu(h)>0);
    assert(ciphersms_read_memory(h,0xc201)==0x7a);
    free(state);free(copy);ciphersms_destroy(h);ciphersms_destroy(different);
    unlink(a);unlink(b);
    puts("CP07 versioned portable C ABI savestate roundtrip / checksum / ROM guard PASS");
    return 0;
}
