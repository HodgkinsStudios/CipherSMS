#include "ciphersms/Core.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <stdexcept>
using namespace ciphersms;
namespace {
void check(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
void configTone(Psg& p,int channel,int period){
    p.write(Byte(0x80|(channel<<5)|(period&15)));
    p.write(Byte((period>>4)&63));
}
}
int main(){
    // Compare independent tick-wise timer and white-noise shift model to the
    // implementation for varied batch sizes and long fixed sequences.
    // Also verify data/latch register semantics and tone period edge cases.
    Psg p;p.reset();
    for(int channel=0;channel<3;++channel)for(int period: {0,1,2,13,255,1023}){
        configTone(p,channel,period);
        check(p.tonePeriods[channel]==period,"tone latch/data write incorrect");
    }
    p.reset();
    p.write(0x90); // channel0 volume max
    configTone(p,0,2);
    p.wave[0]=true;p.counters[0]=2;
    p.clock(16);check(p.wave[0],"tone flipped before counter expiration");
    p.clock(16);check(!p.wave[0],"tone half-wave count wrong");
    p.clock(32);check(p.wave[0],"tone full-wave count wrong");
    for(int period:{0,1}){
        p.reset();p.write(0x90);configTone(p,0,period);
        p.wave[0]=false;p.clock(16*128);
        check(p.wave[0],"period 0/1 should remain at high constant output");
    }
    for(int mode=0;mode<2;++mode)for(int rate=0;rate<4;++rate){
        p.reset();p.write(Byte(0xe0|(mode<<2)|rate));
        int counter=1;bool phase=true;unsigned lfsr=0x8000;
        const int period=(rate==3?1:16<<rate); // tone2 defaults to 0
        for(int tick=0;tick<8192;++tick){
            if(--counter<=0){
                counter=period;phase=!phase;
                if(phase){
                    const unsigned feedback=mode?((lfsr^(lfsr>>3))&1u):(lfsr&1u);
                    lfsr=(lfsr>>1)|(feedback<<15);
                }
            }
            p.clock(16);
            check(p.noiseLfsr==lfsr && p.wave[3]==phase && p.counters[3]==counter,
                  "Sega PSG noise timer/LFSR deviates from reference");
        }
    }
    std::cout<<"CP11 PSG tone period boundaries/latch and 65536 noise reference ticks PASS\n";
}
