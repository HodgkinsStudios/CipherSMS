#include "ciphersms/Core.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>
using namespace ciphersms;
static void reseal(std::vector<Byte>& b){
    std::uint32_t h=2166136261u;
    for(std::size_t i=20;i<b.size();++i){h^=b[i];h*=16777619u;}
    for(int i=0;i<4;++i)b[16+i]=Byte(h>>(8*i));
}
int main(){
    Machine m;const auto baseline=m.saveState();
    assert(baseline.size()>100000);
    std::string error;
    // The version-1 format ends with PSG state, 2 packed input bytes,
    // 3 booleans, 64-bit audio phase and buffered-sample count.
    // Invalid higher input bits must not be silently normalized on restore.
    auto bad=baseline;
    bad[bad.size()-17]=0xc0;reseal(bad);
    assert(!m.loadState(bad.data(),bad.size(),error));
    assert(m.saveState()==baseline);
    bad=baseline;
    bad[bad.size()-16]=0x80;reseal(bad);
    assert(!m.loadState(bad.data(),bad.size(),error));
    assert(m.saveState()==baseline);
    // Noise register accepts only 3 hardware bits. Reject a valid-checksum
    // snapshot that attempts to inject a nonsensical noise control value.
    bad=baseline;
    bad[bad.size()-53]=8;bad[bad.size()-52]=0;reseal(bad);
    assert(!m.loadState(bad.data(),bad.size(),error));
    assert(m.saveState()==baseline);
    // A normal roundtrip remains byte-for-byte identical.
    assert(m.loadState(baseline.data(),baseline.size(),error));
    assert(m.saveState()==baseline);
    std::cout<<"CP09 invalid packed inputs/noise register rejected atomically PASS\n";
}
