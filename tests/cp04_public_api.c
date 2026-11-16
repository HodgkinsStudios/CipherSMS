#include "ciphersms/ciphersms.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void){
    ciphersms_handle* h=ciphersms_create();assert(h);
    assert(ciphersms_abi_version()==1);
    assert(ciphersms_get_mapper(h)==CIPHERSMS_MAPPER_SEGA);
    assert(!ciphersms_set_mapper(h,12));
    assert(ciphersms_set_mapper(h,CIPHERSMS_MAPPER_CODEMASTERS));
    assert(ciphersms_get_mapper(h)==CIPHERSMS_MAPPER_CODEMASTERS);
    size_t n=ciphersms_sram_size(h);assert(n==32768);
    uint8_t* a=(uint8_t*)malloc(n),*b=(uint8_t*)malloc(n);assert(a&&b);
    for(size_t i=0;i<n;++i)a[i]=(uint8_t)i;
    assert(!ciphersms_import_sram(h,a,n-1));
    assert(ciphersms_import_sram(h,a,n));
    ciphersms_reset(h);
    assert(ciphersms_copy_sram(h,b,n)==n);
    assert(!memcmp(a,b,n));
    ciphersms_set_button(h,CIPHERSMS_RESET,1);
    assert(!(ciphersms_read_port(h,0xdd)&0x10));
    ciphersms_set_button(h,CIPHERSMS_RESET,0);
    assert((ciphersms_read_port(h,0xdd)&0x10));
    free(a);free(b);ciphersms_destroy(h);puts("CP04 pure C mapper/SRAM ABI PASS");return 0;
}
