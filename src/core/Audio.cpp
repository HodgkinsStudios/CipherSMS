#include "ciphersms/Core.hpp"
#include <algorithm>
#include <cmath>
namespace ciphersms {
namespace {
// Keep the established legacy PCM amplitude scale. The raw DAC uses these
// same nominal 2 dB codes, independently of board polarity and analog filtering.
constexpr int table[16]={8192,6507,5168,4105,3261,2591,2058,1635,1299,1032,819,651,517,411,326,0};
}

void Psg::clock(int cpuCycles){
    divider+=cpuCycles;
    while(divider>=16){
        divider-=16;
        for(int ch=0;ch<3;++ch){
            if(--counters[ch]<=0){
                const int period=tonePeriods[ch]&0x3ff;
                counters[ch]=std::max(1,period);
                wave[ch]=period<=1?true:!wave[ch];
            }
        }
        const int freqSelect=tonePeriods[3]&3;
        const int noisePeriod=freqSelect==3?std::max<int>(1,tonePeriods[2]):(16<<freqSelect);
        if(--counters[3]<=0){
            counters[3]=noisePeriod;
            // The noise counter generates a square-wave clock; the Sega 16-bit
            // LFSR advances on only one of its two edges (not on every reload).
            // Reuse saved wave[3] as the clock phase to retain v1 state layout.
            wave[3]=!wave[3];
            if(wave[3]){
                const unsigned feedback=(tonePeriods[3]&4)
                    ? ((noiseLfsr^(noiseLfsr>>3))&1u) : (noiseLfsr&1u);
                noiseLfsr=(noiseLfsr>>1)|(feedback<<15);
            }
        }
    }
}
std::int16_t Psg::sample() const {
    // Volume steps are approximately 2 dB. DC bias removal/high-pass pending.
    int mixed=0;
    for(int i=0;i<4;++i)mixed+=((i==3 ? (noiseLfsr&1u)!=0 : wave[i])?1:-1)*table[volume[i]&15];
    return static_cast<std::int16_t>(std::clamp(mixed/2,-32768,32767));
}
std::int16_t Psg::sampleMasked(unsigned mask) const {
    int mixed=0;
    for(int i=0;i<4;++i)if(mask&(1u<<i))mixed+=((i==3 ? (noiseLfsr&1u)!=0 : wave[i])?1:-1)*table[volume[i]&15];
    return static_cast<std::int16_t>(std::clamp(mixed/2,-32768,32767));
}
std::uint16_t Psg::rawDac(unsigned mask) const {
    unsigned code=0;
    for(unsigned i=0;i<4;++i)
        if((mask&(1u<<i))&&(i==3?(noiseLfsr&1u)!=0:wave[i]))code+=table[volume[i]&15];
    return static_cast<std::uint16_t>(code);
}

}
