#include "ciphersms/ciphersms.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
static void reg(ciphersms_handle*h,uint8_t r,uint8_t value){
    ciphersms_write_port(h,0xbf,value);ciphersms_write_port(h,0xbf,0x80|r);
}
int main(void){
    ciphersms_handle* h=ciphersms_create();assert(h);
    assert(ciphersms_abi_version()==1);
    uint32_t width=0,height=0;
    const uint32_t* px=ciphersms_framebuffer(h,&width,&height);
    assert(px && width==256 && height==192 && CIPHERSMS_MAX_HEIGHT==240);
    reg(h,0,0x06);reg(h,1,0x70);
    px=ciphersms_framebuffer(h,&width,&height);
    assert(px && width==256 && height==224);
    reg(h,1,0x68);
    px=ciphersms_framebuffer(h,&width,&height);assert(px && height==240);
    reg(h,1,0x60);assert(ciphersms_framebuffer(h,&width,&height) && height==192);
    // VDP buffered read/write round-trip through standalone C ABI.
    ciphersms_write_port(h,0xbf,0);ciphersms_write_port(h,0xbf,0x40); // $0000 write
    ciphersms_write_port(h,0xbe,0x3d);ciphersms_write_port(h,0xbe,0xa4);
    ciphersms_write_port(h,0xbf,0);ciphersms_write_port(h,0xbf,0x00); // $0000 read, prefetched
    assert(ciphersms_read_port(h,0xbe)==0x3d);
    assert(ciphersms_read_port(h,0xbe)==0xa4);
    // H counter latches on software TH low-to-high (not live-updating).
    assert(ciphersms_read_port(h,0x7f)==0);
    ciphersms_write_port(h,0x3f,0xdd);
    assert(ciphersms_read_port(h,0x7f)==0);
    ciphersms_write_port(h,0x3f,0xff);
    uint8_t first=ciphersms_read_port(h,0x7f);
    assert(first==0xf4); // first count at time zero
    assert(ciphersms_read_port(h,0x7f)==first);
    ciphersms_write_port(h,0x3f,0x77); // another TH falls, no latch
    assert(ciphersms_read_port(h,0x7f)==first);
    ciphersms_reset(h);
    assert(ciphersms_read_port(h,0x7f)==0);
    ciphersms_destroy(h);
    puts("CP05 pure-C geometry, VRAM and H-latch API PASS");
    return 0;
}
