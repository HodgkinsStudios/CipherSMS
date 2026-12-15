#include "../src/frontend/AcCoupling.hpp"
#include <cassert>
#include <iostream>
#include <vector>
#include <cmath>
int main(){
    AcCoupling f; assert(f.process(0)==0);assert(f.process(12000)>11900);
    for(int i=0;i<44100;++i)f.process(12000);
    assert(f.process(12000)==0);assert(f.process(0)<-11900);
    f.reset();assert(f.process(0)==0);
    std::vector<int16_t> a(100000),b;
    uint32_t rng=19;for(auto& x:a){rng=rng*1664525u+1013904223u;x=int16_t(rng>>16);}b=a;
    AcCoupling g;f.process(a.data(),a.size());for(size_t i=0;i<b.size();i+=137)g.process(b.data()+i,std::min<size_t>(137,b.size()-i));assert(a==b);
    for(double freq:{1.,20.,1000.}){
        f.reset();double in=0,out=0;
        for(int i=0;i<44100*3;++i){auto x=int16_t(std::lround(10000*std::sin(2*3.141592653589793*freq*i/44100)));auto y=f.process(x);if(i>=44100){in+=double(x)*x;out+=double(y)*y;}}
        double gain=std::sqrt(out/in),expected=freq/std::hypot(freq,20.);
        assert(std::abs(gain-expected)<0.003);std::cout<<freq<<" Hz gain="<<gain<<" expected="<<expected<<'\n';
    }
    std::cout<<"AC coupling DC decay, frequency response, deterministic chunks and reset PASS\n";
}
