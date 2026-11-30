#include "../src/frontend/HostFeatures.hpp"
#include <cassert>
#include <iostream>
#include <memory>
using namespace smsui;
int main(){
    for(unsigned a: {0u,1u,0x3ffu,0x4000u,0x7fffu,0x8000u,0xbfffu})for(unsigned v=0;v<256;++v)for(int r: {-1,0,1,0x35,0x80,0xff}){
        Cheat c{false,uint16_t(a),uint8_t(v),r},d;assert(decodeGG(encodeGG(c),d));assert(c.address==d.address&&c.value==d.value&&c.compare==d.compare);
    }
    for(int r=0;r<256;++r){Cheat c{false,0x1234,0x56,r},d;assert(decodeGG(encodeGG(c),d)&&d.compare==r);}
    Cheat c;assert(decodeGG("123-45E-090",c));assert(c.value==0x12&&c.address==0x1345&&c.compare==0xba);
    assert(!decodeGG("xyz-000",c));assert(!decodeGG("000-000",c));assert(decodePAR("00C08F03",c)&&c.ram&&c.address==0xc08f&&c.value==3);assert(!decodePAR("00FFFF02",c));assert(!decodePAR("00000000",c));
    auto dir=fs::temp_directory_path()/ ("ciphersms-ui-test-"+std::to_string(getpid()));fs::create_directories(dir);
    Bytes rom(0x8000,0);rom[0]=0xc3;rom[1]=0;rom[2]=0;assert(atomicWrite(dir/"test.sms",rom));assert(read(dir/"test.sms")==rom);assert(!identity(dir/"test.sms").empty());
    std::unique_ptr<ciphersms_handle,decltype(&ciphersms_destroy)> h(ciphersms_create(),ciphersms_destroy);char err[256]{};assert(ciphersms_load_rom(h.get(),(dir/"test.sms").c_str(),err,sizeof err));
    auto initial=snapshot(h.get());assert(!initial.empty());Movie movie{initial,{0,16,32,48,64,0}};Movie decoded;auto encoded=encodeMovie(movie);assert(decodeMovie(encoded,decoded)&&decoded.start==initial&&decoded.frames==movie.frames);encoded[17]^=1;assert(!decodeMovie(encoded,decoded));encoded=encodeMovie(movie);encoded.pop_back();assert(!decodeMovie(encoded,decoded));
    History history;std::vector<Bytes> states;std::vector<int16_t> pcm(2048);for(int f=0;f<8;++f){assert(ciphersms_run_frame(h.get()));auto n=ciphersms_read_audio(h.get(),pcm.data(),pcm.size());std::vector<int16_t> samples(pcm.begin(),pcm.begin()+n);history.push(h.get(),samples,f+1);states.push_back(snapshot(h.get()));}
    size_t cursor=0;std::vector<int16_t> reverse;for(int f=6;f>=0;--f){assert(history.pop(h.get(),cursor,reverse));assert(cursor==size_t(f+1));assert(snapshot(h.get())==states[f]);}assert(!history.pop(h.get(),cursor,reverse));
    std::string e;assert(restore(h.get(),movie.start,e));auto inputReplay=[&](){for(auto mask:movie.frames){for(int i=0;i<13;++i)ciphersms_set_button(h.get(),i,(mask>>i)&1);assert(ciphersms_run_frame(h.get()));ciphersms_read_audio(h.get(),pcm.data(),pcm.size());}return snapshot(h.get());};auto result=inputReplay();assert(restore(h.get(),movie.start,e));assert(inputReplay()==result);
    assert(!restore(h.get(),{},e));fs::remove_all(dir);std::cout<<"SMS Game Genie/PAR, atomic save, bounded rewind state replay, TAS format CRC and deterministic input replay PASS\n";
}
