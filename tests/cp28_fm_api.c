#include "ciphersms/ciphersms.h"
#include <assert.h>
int main(void){ciphersms_handle* h=ciphersms_create();assert(h);assert(ciphersms_get_fm_mode(h)==0);assert(ciphersms_get_fm_mode(0)==-1);assert(!ciphersms_set_fm_mode(0,1));assert(!ciphersms_set_fm_mode(h,-1));assert(!ciphersms_set_fm_mode(h,3));for(int m=0;m<3;++m){assert(ciphersms_set_fm_mode(h,m));assert(ciphersms_get_fm_mode(h)==m);ciphersms_reset(h);assert(ciphersms_get_fm_mode(h)==m);}ciphersms_destroy(h);return 0;}
