#include "ciphersms/Core.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>
using namespace ciphersms;
static std::uint32_t fnv32(const std::vector<Byte>& b){
    std::uint32_t h=2166136261u;
    for(std::size_t i=20;i<b.size();++i){h^=b[i];h*=16777619u;}
    return h;
}
static void reseal(std::vector<Byte>& bytes){
    auto sum=fnv32(bytes);
    for(int i=0;i<4;++i)bytes[16+i]=Byte(sum>>(8*i));
}
static std::vector<std::int16_t> audio(Machine& m){
    std::vector<std::int16_t> samples(m.audioAvailable());
    if(!samples.empty())assert(m.readAudio(samples.data(),samples.size())==samples.size());
    return samples;
}
int main(){
    for(auto standard:{VideoStandard::NTSC,VideoStandard::PAL}){
        Machine one,split;
        one.videoStandard=split.videoStandard=standard;
        one.psg().write(0x80|0x06);one.psg().write(0x10);one.psg().write(0x90);
        split.psg().write(0x80|0x06);split.psg().write(0x10);split.psg().write(0x90);
        one.psg().write(0xE4);split.psg().write(0xE4);
        one.psg().write(0xF3);split.psg().write(0xF3);
        const int total=171*228;
        one.clockDevices(total);
        int progressed=0;
        while(progressed<total){
            const int n=std::min((progressed%37)+1,total-progressed);
            split.clockDevices(n);progressed+=n;
        }
        assert(one.vdp().frames==split.vdp().frames);
        assert(one.vdp().scanline==split.vdp().scanline);
        assert(one.psg().noiseLfsr==split.psg().noiseLfsr);
        assert(one.psg().divider==split.psg().divider);
        // PAL and NTSC have different audio clock constants and frame lengths.
        const auto freq=standard==VideoStandard::PAL?3546893u:3579545u;
        const auto expected=(std::uint64_t(total)*44100u)/freq;
        assert(split.audioAvailable()==expected);
        assert(audio(one)==audio(split));
        // Save-state replay must preserve PSG fractional clock and pending PCM.
        const auto original=one.saveState();std::string err;
        one.clockDevices(7777);
        assert(one.loadState(original.data(),original.size(),err));
        assert(one.saveState()==original);
        one.clockDevices(7777);
        auto exact=audio(one);
        assert(one.loadState(original.data(),original.size(),err));
        one.clockDevices(7777);
        assert(audio(one)==exact);
        // Authentic checksum but illegal boolean must be rejected atomically.
        auto bad=original;bad[38]=2;reseal(bad);
        const auto before=one.saveState();
        assert(!one.loadState(bad.data(),bad.size(),err));
        assert(!err.empty() && one.saveState()==before);
        // Malformed active video standard must be rejected.
        bad=original;bad[37]=7;reseal(bad);
        assert(!one.loadState(bad.data(),bad.size(),err));
        assert(one.saveState()==before);
    }
    std::cout<<"CP08 segmented sample timing, PAL/NTSC, state replay and validation PASS\n";
}
