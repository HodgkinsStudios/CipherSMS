#include "ciphersms/Core.hpp"
#include "../third_party/emu2413/emu2413.h"
#include <array>
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
using namespace ciphersms;
static void rehash(std::vector<Byte>& b){
    uint32_t x=2166136261u;for(size_t i=20;i<b.size();++i){x^=b[i];x*=16777619u;}
    for(unsigned i=0;i<4;++i)b[16+i]=Byte(x>>(8*i));
}
int main(){
    // Hardware-measured power-on latch is register 3, channel 1 attenuation.
    for(unsigned data=0;data<128;++data){Psg p;p.reset();assert(p.latchedChannel==1&&p.latchedVolume);
        p.write(Byte(data));assert(p.volume[1]==(data&15));
        assert((p.tonePeriods==std::array<Word,4>{}));
        assert(p.volume[0]==15&&p.volume[2]==15&&p.volume[3]==15);
        p.reset();assert(p.rawDac()==0&&p.sample()==0);
    }
    // Single-ended DAC: a low output contributes zero even when attenuation changes.
    // Compare all four channels, levels, output flags, and every mixer mask.
    unsigned dacCases=0;Psg p;p.reset();
    for(unsigned levels=0;levels<65536;++levels){
        for(unsigned c=0;c<4;++c)p.volume[c]=Byte((levels>>(4*c))&15);
        for(unsigned flags=0;flags<16;++flags){
            for(unsigned c=0;c<3;++c)p.wave[c]=bool(flags&(1u<<c));
            p.noiseLfsr=(flags&8)?1:2;
            // 2 dB nominal attenuation within one integer rounding unit.
            int expected[4];for(unsigned c=0;c<4;++c)expected[c]=p.volume[c]==15?0:int(std::lround(8192*std::pow(10.,-p.volume[c]/10.)));
            unsigned mask=15; // combined path for every volume/output combination
            int exact=0;for(unsigned c=0;c<4;++c)if(flags&(1u<<c))exact+=expected[c];
            assert(std::abs(int(p.rawDac(mask))-exact)<=4);++dacCases;
            if((levels&255)==0)for(mask=0;mask<16;++mask){exact=0;for(unsigned c=0;c<4;++c)if(flags&mask&(1u<<c))exact+=expected[c];assert(std::abs(int(p.rawDac(mask))-exact)<=4);++dacCases;}
        }
    }
    p.volume.fill(0);p.wave.fill(true);p.noiseLfsr=1;assert(p.rawDac()==32768);assert(p.sample()==16384);
    p.wave.fill(false);p.noiseLfsr=2;assert(p.rawDac()==0&&p.sample()==-16384);
    // Complete LFSR periods, based on published Sega PSG noise bit sequences.
    for(bool white:{false,true}){p.reset();p.write(Byte(white?0xe7:0xe3));p.tonePeriods[2]=1;unsigned shifts=0;auto prior=p.noiseLfsr;
        do {p.clock(16);if(p.noiseLfsr!=prior){++shifts;prior=p.noiseLfsr;}assert(shifts<=57337);}while(p.noiseLfsr!=0x8000||!shifts);
        assert(shifts==(white?57337u:16u));
    }
    // Valid and corrupt machine states, with no buffered PCM (v15 layout).
    Machine m;auto initial=m.saveState();const size_t base=initial.size()-28-42;
    assert(initial[8]==15&&initial[base+8]==15&&initial[base+15]==0);
    assert(initial[base+14]==0x00&&initial[base+13]==0x80); // LFSR LE 00 80 00 00
    std::string err;unsigned badCases=0;
    for(unsigned ch=0;ch<4;++ch)for(unsigned value=16;value<256;++value){auto bad=initial;bad[base+8+ch]=Byte(value);rehash(bad);assert(!m.loadState(bad.data(),bad.size(),err));assert(m.saveState()==initial);++badCases;}
    auto bad=initial;for(unsigned i=0;i<4;++i)bad[base+12+i]=0;rehash(bad);assert(!m.loadState(bad.data(),bad.size(),err)&&m.saveState()==initial);++badCases;
    // Exhaustive direct register writes and mirrors. Invalid physical addresses
    // are rejected by the library; machine F0 retains its established 6-bit latch.
    OPLL* fm=OPLL_new(3579545,49716);assert(fm);
    for(unsigned a=0;a<256;++a){std::array<uint8_t,64> prev{};for(unsigned i=0;i<64;++i)prev[i]=fm->reg[i];OPLL_writeReg(fm,a,0xa5);if(a>=64){for(unsigned i=0;i<64;++i)assert(fm->reg[i]==prev[i]);}else {unsigned effective=(a>=0x10&&(a&15)>=9)?a-9:a;assert(fm->reg[effective]==0xa5);}}
    OPLL_writeReg(fm,std::numeric_limits<uint32_t>::max(),0x5a);OPLL_delete(fm);
    std::cout<<"CP003: 128 reset writes; "<<dacCases<<" DAC cases; 57337/16 noise shifts; "<<badCases<<" corrupt states; 257 FM addresses PASS\n";
}
