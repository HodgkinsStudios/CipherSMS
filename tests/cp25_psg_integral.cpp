#include "ciphersms/Core.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>
using namespace ciphersms;
static std::vector<std::int16_t> drain(Machine& m){
    std::vector<std::int16_t> data(m.audioAvailable());
    assert(m.readAudio(data.data(),data.size())==data.size());return data;
}
// Independent, deliberately slow signed per-T-state box integration oracle.
// No use of the machine's fractional clock or divider slicing algorithm.
struct Oracle {
    Psg p;std::int64_t phase=0,sum=0,freq;std::vector<std::int16_t> data;
    explicit Oracle(int f):freq(f){p.reset();}
    void advance(int n){while(n--){
        auto x=std::int64_t(p.sample());std::int64_t duration=44100;
        while(duration){const auto d=std::min(duration,freq-phase);
            sum+=x*d;phase+=d;duration-=d;
            if(phase==freq){auto v=sum+freq/2;auto q=v/freq;if(v<0&&v%freq) --q;
                data.push_back(static_cast<std::int16_t>(q));phase=0;sum=0;}
        }
        p.clock(1);
    }}
};
int main(){
    for(auto stdv:{VideoStandard::NTSC,VideoStandard::PAL}){
        Machine m,split; m.videoStandard=split.videoStandard=stdv;
        const int freq=stdv==VideoStandard::PAL?3546893:3579545;
        Oracle oracle(freq);
        auto write=[&](Byte b){m.psg().write(b);split.psg().write(b);oracle.p.write(b);};
        auto run=[&](int n){m.clockDevices(n);for(int i=0;i<n;){int k=std::min(n-i,1+(i%17));split.clockDevices(k);i+=k;}oracle.advance(n);};
        // All three voices, noise, abrupt volume writes and phase changes.
        for(Byte b:{0x82,0x00,0x90,0xa7,0x01,0xb4,0xc3,0x02,0xd7,0xe4,0xf2})write(b);
        unsigned random=23;
        for(int i=0;i<2048;++i){random=random*1664525u+1013904223u;
            if(i%5==0)write(Byte(random>>24));run(1+int((random>>16)&127));}
        assert(m.saveState()==split.saveState());
        assert(drain(m)==oracle.data);assert(drain(split)==oracle.data);
        assert(m.psg().wave==oracle.p.wave&&m.psg().counters==oracle.p.counters&&m.psg().divider==oracle.p.divider);
        // Snapshot an unfinished window; preserve weighted history across load.
        run(13);auto state=m.saveState();std::string e;Machine restored;
        assert(restored.loadState(state.data(),state.size(),e));
        assert(restored.saveState()==state);m.clockDevices(3007);restored.clockDevices(3007);
        assert(m.saveState()==restored.saveState());
        // A constant waveform has no DC drift; exact zero for muted PSG.
        Machine dc;dc.videoStandard=stdv;dc.psg().write(0x90);dc.clockDevices(20000);
        auto constant=drain(dc);assert(!constant.empty());for(auto sample:constant)assert(sample==4096);
        dc.reset();dc.clockDevices(20000);for(auto sample:drain(dc))assert(sample==0);
        // A 2-tick oscillator must produce fractional sample averages, not
        // just the two square-wave endpoints from point sampling.
        Machine fast;fast.videoStandard=stdv;fast.psg().write(0x82);fast.psg().write(0x00);fast.psg().write(0x90);
        fast.clockDevices(20000);auto pcm=drain(fast);
        assert(std::any_of(pcm.begin(),pcm.end(),[](auto s){return s!=4096&&s!=-4096;}));
        // Corrupt the unfinished sample integral but keep the file checksum valid.
        // With an empty queue, final 4 bytes are sample count, preceding 8 integral.
        auto bad=fast.saveState();for(unsigned i=0;i<8;++i)bad[bad.size()-12+i]=0xff;
        std::uint32_t checksum=2166136261u;for(std::size_t i=20;i<bad.size();++i){checksum^=bad[i];checksum*=16777619u;}
        for(unsigned i=0;i<4;++i)bad[16+i]=Byte(checksum>>(8*i));
        auto before=fast.saveState();assert(!fast.loadState(bad.data(),bad.size(),e));assert(fast.saveState()==before);
    }
    std::cout<<"CP025 exact fractional PSG sample integration, split clocks, state, DC and validation PASS\n";
}
