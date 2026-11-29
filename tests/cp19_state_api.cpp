#include "ciphersms/Core.hpp"
#include "ciphersms/ciphersms.h"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>
using namespace ciphersms;
int main(){
    ciphersms_handle* h=ciphersms_create();assert(h);
    assert(ciphersms_get_vdp_model(h)==CIPHERSMS_VDP_SMS2);
    assert(ciphersms_set_vdp_model(h,CIPHERSMS_VDP_SMS1));
    assert(ciphersms_get_vdp_model(h)==CIPHERSMS_VDP_SMS1);
    assert(!ciphersms_set_vdp_model(h,2) && ciphersms_get_vdp_model(h)==0);
    assert(ciphersms_set_vdp_model(h,1) && ciphersms_get_vdp_model(h)==1);
    ciphersms_destroy(h);
    Machine m;auto& v=m.vdp();v.regs[0]=4;v.regs[1]=0x40;
    v.regs[5]=0x7e;v.vram[0x3f00]=0;v.vram[0x3f01]=0xd0;
    v.vram[0x3f80]=40;v.vram[0x3f81]=1;
    v.vram[32]=0xff;v.cram[17]=3;
    m.setVdpModel(VdpModel::SMS1);
    auto& vv=m.vdp();vv.regs[0]=4;vv.regs[1]=0x40;
    vv.regs[5]=0x7f;vv.regs[6]=3;vv.vram[0x3f00]=0;vv.vram[0x3f01]=0xd0;
    vv.vram[0x3f80]=40;vv.vram[0x3f81]=1;vv.vram[32]=0xff;vv.cram[17]=3;
    m.clockDevices(228+70);
    assert(vv.spriteLineValid && vv.spriteLineFetched[0]);
    auto data=m.saveState();assert(data[8]==15);
    Machine restored;std::string error;
    assert(restored.loadState(data.data(),data.size(),error));
    assert(restored.vdpModel()==VdpModel::SMS1);
    assert(restored.saveState()==data);
    m.clockDevices(2300);restored.clockDevices(2300);
    assert(restored.saveState()==m.saveState());
    // Crossing multiple raster boundaries must leave no stale fetched flags.
    for(int tick=0;tick<1500;tick+=17){
        m.clockDevices(17);
        auto snapshot=m.saveState();
        assert(restored.loadState(snapshot.data(),snapshot.size(),error));
        assert(restored.saveState()==snapshot);
    }
    // Malformed serialized hardware model must be rejected atomically, even
    // when the file checksum has been recomputed to be otherwise valid.
    auto original=restored.saveState();
    Machine flipped=restored;
    flipped.vdp().model=VdpModel::SMS2;
    const auto other=flipped.saveState();
    std::size_t modelByte=0;int different=0;
    for(std::size_t i=20;i<original.size();++i){
        if(original[i]!=other[i]){modelByte=i;++different;}
    }
    assert(different==1 && modelByte>20);
    auto corrupt=original;corrupt[modelByte]=0xff;
    std::uint32_t check=2166136261u;
    for(std::size_t i=20;i<corrupt.size();++i){check^=corrupt[i];check*=16777619u;}
    for(int i=0;i<4;++i)corrupt[16+i]=Byte(check>>(8*i));
    assert(!restored.loadState(corrupt.data(),corrupt.size(),error));
    assert(error=="Invalid VDP model");
    assert(restored.saveState()==original);
    std::cout<<"CP019 VDP model C ABI / current deterministic state / rejection PASS\n";
}
