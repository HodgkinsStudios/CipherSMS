#include "ciphersms/Core.hpp"
#include <cassert>
#include <iostream>
using namespace ciphersms;
int main(){
    {
        Psg p;p.reset();
        p.write(0xe5);assert(p.tonePeriods[3]==5&&p.noiseLfsr==0x8000);
        p.noiseLfsr=0x1234;
        p.write(0x00); // Data following a noise latch changes noise control.
        assert(p.tonePeriods[3]==0&&p.noiseLfsr==0x8000);
        p.noiseLfsr=0x4321;p.write(0x04);
        assert(p.tonePeriods[3]==4&&p.noiseLfsr==0x8000);
        p.write(0xf0);assert(p.volume[3]==0);
        p.write(0x0d);assert(p.volume[3]==13);
    }
    {
        Psg p;p.reset();p.write(0xe0); // periodic noise, 16 PSG ticks per half-wave
        p.clock(16); // first noise-counter underflow, falling clock edge
        assert(p.noiseLfsr==0x8000);
        p.clock(16*16); // next underflow, rising edge: exactly one LFSR shift
        assert(p.noiseLfsr==0x4000);
        p.clock(16*16); // falling edge: no shift
        assert(p.noiseLfsr==0x4000);
        p.clock(16*16);assert(p.noiseLfsr==0x2000);
    }
    {
        Psg p;p.reset();p.write(0xe4);p.write(0xf0);
        p.noiseLfsr=0x0001;p.wave[3]=false;
        const auto high=p.sample();
        p.noiseLfsr=0x0002;p.wave[3]=true;
        const auto low=p.sample();
        assert(high>0 && low<0 && high==-low);
    }
    // Large and granular clock calls must yield the same noise state and waveform.
    {
        Psg one,split;one.reset();split.reset();
        one.write(0xe7);split.write(0xe7);
        one.tonePeriods[2]=split.tonePeriods[2]=13;
        one.clock(123456);
        for(int i=0;i<123456;++i)split.clock(1);
        assert(one.noiseLfsr==split.noiseLfsr);
        assert(one.wave==split.wave&&one.counters==split.counters);
        assert(one.divider==split.divider&&one.sample()==split.sample());
    }
    std::cout<<"CP09 noise data writes, two-edge divider, LFSR output and determinism PASS\n";
}
