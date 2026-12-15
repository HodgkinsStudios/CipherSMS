#include "ciphersms/ciphersms.h"
#include <array>
#include <vector>
#include <cassert>
#include <cstdio>
#include <algorithm>
#include <fstream>
#include <iostream>
static void reg(ciphersms_handle* h,int r,int value){ciphersms_write_port(h,0xbf,value);ciphersms_write_port(h,0xbf,0x80|r);}
static void cram(ciphersms_handle* h,int a,int value){ciphersms_write_port(h,0xbf,a);ciphersms_write_port(h,0xbf,0xc0);ciphersms_write_port(h,0xbe,value);}
static std::vector<uint8_t> state(ciphersms_handle* h){std::vector<uint8_t> b(ciphersms_state_size(h));assert(ciphersms_save_state(h,b.data(),b.size())==b.size());return b;}
static uint32_t expected(unsigned code,bool measured,int model){
    // Independently express the measured table as a per-channel DAC level.
    const int r=code%4,g=(code/4)%4,b=code/16;
    const unsigned linear[]={0,85,170,255},early[]={0,78,160,238},earlyBlue[]={0,98,160,238},late[]={0,89,174,255};
    auto rg=measured?(model?late:early):linear;auto bl=measured?(model?late:earlyBlue):linear;
    return 0xff000000u+rg[r]*65536u+rg[g]*256u+bl[b];
}
int main(){
    assert(!ciphersms_set_rgb_output(nullptr,0)&&ciphersms_get_rgb_output(nullptr)==-1);
    const char* rom="local_cp004_rgb_synthetic.sms";
    {std::ofstream f(rom,std::ios::binary);std::array<char,16384> data{};data[0]=0x76;f.write(data.data(),data.size());assert(f.good());}
    auto* h=ciphersms_create();assert(h);assert(ciphersms_get_rgb_output(h)==0);
    char err[256]{};assert(ciphersms_load_rom(h,rom,err,sizeof err));
    unsigned cases=0;size_t pixels=0;
    for(int model=0;model<2;++model){assert(ciphersms_set_vdp_model(h,model));
        for(int pal=0;pal<2;++pal){assert(ciphersms_set_video_standard(h,pal));
            for(int height: {192,224,240}){if(!model&&height!=192)continue;
                reg(h,0,height==192?4:6);reg(h,1,height==192?0:height==224?0x10:8);reg(h,7,0);
                for(unsigned code=0;code<64;++code){cram(h,16,code);assert(ciphersms_run_frame(h));assert(ciphersms_run_frame(h));
                    const auto before=state(h);uint32_t w=0,ht=0;
                    assert(ciphersms_set_rgb_output(h,0));const auto* raw=ciphersms_framebuffer(h,&w,&ht);assert(raw&&w==256&&ht==unsigned(height));
                    assert(std::all_of(raw,raw+w*ht,[&](uint32_t v){return v==expected(code,false,model);}));
                    assert(ciphersms_set_rgb_output(h,1));const auto* output=ciphersms_framebuffer(h,&w,&ht);assert(output!=raw);
                    assert(std::all_of(output,output+w*ht,[&](uint32_t v){return v==expected(code,true,model);}));
                    assert(std::all_of(raw,raw+w*ht,[&](uint32_t v){return v==expected(code,false,model);}));
                    assert(!ciphersms_set_rgb_output(h,-1)&&!ciphersms_set_rgb_output(h,2)&&ciphersms_get_rgb_output(h)==1);
                    assert(state(h)==before);assert(ciphersms_set_rgb_output(h,0));assert(ciphersms_framebuffer(h,nullptr,nullptr)==raw);assert(state(h)==before);
                    ++cases;pixels+=w*ht;
                }
            }
        }
    }
    // Presentation mode remains host-owned across resets and old-format state loads.
    auto before=state(h);assert(ciphersms_set_rgb_output(h,1));assert(ciphersms_load_state(h,before.data(),before.size(),err,sizeof err));assert(ciphersms_get_rgb_output(h)==1);ciphersms_reset(h);assert(ciphersms_get_rgb_output(h)==1);
    ciphersms_destroy(h);std::remove(rom);std::cout<<"CP004: "<<cases<<" palette/profile/geometry cases; "<<pixels<<" pixels per mode; state and reset isolation PASS\n";
}
