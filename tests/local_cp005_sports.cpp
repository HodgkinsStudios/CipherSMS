#include "ciphersms/Core.hpp"
#include "ciphersms/ciphersms.h"
#include <array>
#include <cassert>
#include <iostream>
#include <random>
using namespace ciphersms;
static Byte pins(Machine& m,unsigned port){return port?Byte((m.readPort(0xdc)>>6)|((m.readPort(0xdd)&15)<<2)):Byte(m.readPort(0xdc)&63);}
int main(){
    unsigned waveformEdges=0,restoreCases=0,coordinateCases=0;
    for(bool pal:{false,true})for(unsigned port:{0u,1u}){
        const unsigned freq=pal?3546893:3579545;
        Machine m;m.videoStandard=pal?VideoStandard::PAL:VideoStandard::NTSC;m.reset();
        assert(m.setAnalogDevice(port,AnalogDevice::SportsAbsolute));assert(m.moveSportsPad(port,0x56,0x78));
        constexpr std::array<Byte,5> symbols{{0x37,0x05,0x16,0x07,0x18}};
        constexpr std::array<unsigned,5> durations{{50,38,50,38,50}};
        assert(pins(m,port)==symbols[0]);
        // Independent ideal microsecond waveform, observe every transition over
        // 100 packets. The integer rate/CPU edge model must be within one T.
        unsigned cycle=0,totalUs=0;
        for(unsigned i=0;i<500;++i){
            const unsigned phase=i%5;totalUs+=durations[phase];
            while(pins(m,port)==symbols[phase]){m.clockDevices(1);++cycle;assert(std::uint64_t(cycle)*1000000< std::uint64_t(totalUs)*freq+3ull*1000000);}
            const unsigned ideal=(std::uint64_t(totalUs)*freq+999999)/1000000;
            assert(cycle+1>=ideal&&cycle<=ideal+1);assert(pins(m,port)==symbols[(phase+1)%5]);++waveformEdges;
        }
        // Coherent coordinate report: updates mid-packet must not tear its Y
        // nibbles; move from 0x56/0x78 to 0xA1/0xB2 during X-low.
        m.reset();assert(m.moveSportsPad(port,0x56,0x78));
        auto advanceTo=[&](unsigned us,unsigned& elapsed){const unsigned next=(std::uint64_t(freq)*us+999999)/1000000;assert(next>=elapsed);m.clockDevices(next-elapsed);elapsed=next;};
        unsigned elapsed=0;advanceTo(110,elapsed);assert(pins(m,port)==0x16);assert(m.moveSportsPad(port,0x4b,0x3a));
        advanceTo(155,elapsed);assert(pins(m,port)==0x07);advanceTo(200,elapsed);assert(pins(m,port)==0x18);
        advanceTo(226+65,elapsed);assert(pins(m,port)==0x0a);advanceTo(226+110,elapsed);assert(pins(m,port)==0x11);advanceTo(226+155,elapsed);assert(pins(m,port)==0x0b);advanceTo(226+200,elapsed);assert(pins(m,port)==0x12);
        // Full unsigned 8-bit wrap and signed movement in both directions.
        for(unsigned c=0;c<256;++c){m.reset();assert(m.moveSportsPad(port,int(c)+256,int(c)-256));unsigned t=0;
            advanceTo(65,t);assert((pins(m,port)&15)==(c>>4));advanceTo(110,t);assert((pins(m,port)&15)==(c&15));
            advanceTo(155,t);assert((pins(m,port)&15)==(c>>4));advanceTo(200,t);assert((pins(m,port)&15)==(c&15));++coordinateCases;
        }
        // Same normalized v15 field semantics, save/load at arbitrary phase
        // and compare full state after uneven vs one-cycle device advancement.
        std::mt19937 rng(42721+port+pal*2);
        for(unsigned i=0;i<30;++i){m.reset();assert(m.moveSportsPad(port,0x56,0x78));m.clockDevices(1+rng()%2000);
            auto st=m.saveState();assert(st[8]==15);Machine n;std::string err;assert(n.loadState(st.data(),st.size(),err));assert(n.saveState()==st);
            const int steps=1+rng()%2500;m.clockDevices(steps);for(int j=0;j<steps;++j)n.clockDevices(1);
            assert(m.saveState()==n.saveState());assert(pins(m,port)==pins(n,port));++restoreCases;
        }
        m.reset();auto& pad=port?m.input().player2:m.input().player1;
        for(unsigned buttons=0;buttons<4;++buttons){pad.button1=buttons&1;pad.button2=buttons&2;assert(pins(m,port)==Byte(0x34|(buttons^3)));}
    }
    std::cout<<"CP005: "<<waveformEdges<<" Sports Pad waveform edges, "<<coordinateCases<<" coordinate pairs, "<<restoreCases<<" save-state/clock partitions, both ports and standards PASS\n";
}
