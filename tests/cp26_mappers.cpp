#include "ciphersms/Core.hpp"
#include "ciphersms/ciphersms.h"
#include <algorithm>
#include <cassert>
#include <fstream>
#include <iostream>
using namespace ciphersms;
static Byte reversed(Byte x){unsigned v=0;for(unsigned b=0;b<8;++b)v|=((x>>b)&1)<<(7-b);return Byte(v);}
int main(){
    Cartridge c;c.rom.resize(64*0x4000);for(unsigned b=0;b<64;++b)std::fill_n(c.rom.begin()+b*0x4000,0x4000,Byte(b));
    c.setMapper(Mapper::FourPak);assert(c.read(0)==0&&c.read(0x4000)==1&&c.read(0x8000)==2);
    for(unsigned group=0;group<64;group+=16){for(unsigned n=0;n<256;++n){
        c.write(0x3ffe,Byte(group));c.write(0x7fff,Byte(n));c.write(0xbfff,Byte(n));
        assert(c.read(0)==group&&c.read(0x3fff)==group&&c.read(0x4000)==(n&63)&&c.read(0x7fff)==(n&63));
        assert(c.read(0x8000)==((group+n)&63)&&c.read(0xbfff)==((group+n)&63));
        c.write(0x3ffd,1);c.write(0x4000,2);c.write(0xbffe,3);c.writeMapper(0xfffe,9);
        assert(c.read(0)==group&&c.read(0x4000)==(n&63)&&c.read(0x8000)==((group+n)&63));
    }}
    c.write(0x3ffe,0x20);c.write(0xbfff,3);c.write(0x3ffe,0x10);assert(c.read(0x8000)==35);c.write(0xbfff,3);assert(c.read(0x8000)==19);
    c.rom.resize(64*0x2000);for(unsigned b=0;b<64;++b){std::fill_n(c.rom.begin()+b*0x2000,0x2000,Byte(b));for(unsigned v=0;v<256;++v)c.rom[b*0x2000+0x100+v]=Byte(v);}
    c.setMapper(Mapper::Janggun);assert(c.read(0)==0&&c.read(0x2000)==1);
    for(unsigned page=0;page<256;++page){
        for(unsigned i=0;i<4;++i){const Word a=Word(0x4000+i*0x2000);c.write(a,Byte(page));assert(c.read(a)==(page&63));c.write(a+1,0);assert(c.read(a)==(page&63));}
    }
    for(unsigned n=0;n<256;++n){for(unsigned g=0;g<2;++g){
        const Word a=Word(0x4000+g*0x4000);c.writeMapper(Word(0xfffe + g),Byte(n));
        const Byte b=Byte((n&31)*2);const bool rev=n&64;
        assert(c.read(a)==(rev?reversed(b):b));assert(c.read(a+0x2000)==(rev?reversed(b+1):b+1));
        for(unsigned i=0;i<256;++i)assert(c.read(a+0x100+i)==(rev?reversed(Byte(i)):i));
        c.write(a,17);assert(c.read(a)==(rev?reversed(17):17));assert(c.read(0)==0&&c.read(0x2000)==1);
    }}
    c.setMapper(Mapper::Linear);for(unsigned size:{0x2000,0x4000,0x8000,0xc000}){
        c.rom.resize(size);for(unsigned i=0;i<size;++i)c.rom[i]=Byte((i>>13)+i);for(unsigned a=0;a<0xc000;++a)assert(c.read(Word(a))==c.rom[a%size]);
        c.write(0x8000,7);c.writeMapper(0xfffc,12);c.writeMapper(0xffff,7);assert(c.read(0x8000)==c.rom[0x8000%size]);assert(c.read(0xc000)==0xff);
    }
    Machine m;std::string err;for(auto mapper:{Mapper::FourPak,Mapper::Janggun,Mapper::Linear}){
        m.setMapper(mapper);m.writeMemory(0x3ffe,0x20);m.writeMemory(0x7fff,4);m.writeMemory(0xbfff,7);m.writeMemory(0xfffe,0x55);m.writeMemory(0xffff,0x1f);auto saved=m.saveState();Machine restore;restore.setMapper(mapper);assert(restore.loadState(saved.data(),saved.size(),err));assert(restore.saveState()==saved);assert(restore.cartridge().banks==m.cartridge().banks);assert(restore.cartridge().banks8==m.cartridge().banks8);assert(restore.cartridge().control==m.cartridge().control);
    }
    auto h=ciphersms_create();assert(h);for(int i=5;i<=7;++i){assert(ciphersms_set_mapper(h,i));assert(ciphersms_get_mapper(h)==i);}assert(!ciphersms_set_mapper(h,8));assert(ciphersms_get_mapper(h)==7);ciphersms_destroy(h);
    std::cout<<"CP026 three optional mappers, exact decoding, 1024 four-pak cases, 131072 bit-reversal cases, state/API PASS\n";
}
