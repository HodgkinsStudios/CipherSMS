/* This must compile using a C compiler and load the shared C++ emulator library. */
#include "ciphersms/ciphersms.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    ciphersms_handle* h=ciphersms_create();
    assert(h && ciphersms_abi_version()==CIPHERSMS_ABI_VERSION);
    assert(ciphersms_read_memory(h,0)==255);
    ciphersms_write_memory(h,0xc110,0x35);
    assert(ciphersms_read_memory(h,0xe110)==0x35);
    ciphersms_cpu_state state={0};
    ciphersms_get_cpu_state(h,&state);
    assert(state.pc==0);
    ciphersms_destroy(h);
    puts("CipherSMS pure C linked ABI PASS");
    return 0;
}
