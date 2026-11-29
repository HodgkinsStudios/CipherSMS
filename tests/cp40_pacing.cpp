#include "FramePacer.hpp"
#include <cassert>
#include <iostream>
int main(){
    using P=FramePacer;using Ns=P::Ns;using Time=P::Time;
    for(bool pal:{false,true}){
        P p(Time{},pal);Time current{};
        constexpr std::uint64_t count=100000;
        // Exact elapsed hardware period: multiplication fits uint64 at 100k.
        for(std::uint64_t i=1;i<=count;++i){
            const auto deadline=p.advance(current,pal);
            assert(deadline.time_since_epoch().count()==std::int64_t(i*P::numerator(pal)/P::denominator(pal)));
            current=deadline;
        }
        assert(p.rebases()==0&&p.iterations()==count&&p.late()==0);
        P jitter(Time{},pal);auto a=jitter.advance(Time{},pal);
        auto b=jitter.advance(a+Ns(2000000),pal);
        assert(b.time_since_epoch().count()==std::int64_t(2*P::numerator(pal)/P::denominator(pal)));
        assert(jitter.rebases()==0);
        const auto stall=b+Ns(500000000);assert(jitter.advance(stall,pal)==stall);assert(jitter.rebases()==1&&jitter.late()==1&&jitter.maxLag().count()>0);
        auto switched=jitter.advance(stall,!pal);assert(switched==stall+Ns(P::numerator(!pal)/P::denominator(!pal)));
    }
    std::cout<<"CP040 exact rational frame deadlines, jitter, long-stall recovery and PAL/NTSC switch PASS\n";
}
