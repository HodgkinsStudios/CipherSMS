#include "ciphersms/ciphersms.h"
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <set>
namespace fs=std::filesystem;
static std::string quote(const std::string& text){
    std::string result="\"";for(char c:text){if(c=='\"')result+="\"\"";else result+=c;}return result+"\"";
}
static std::string run(const fs::path& rom,int frames,const fs::path& bios){
    ciphersms_handle* h=ciphersms_create();if(!h)return quote(rom.filename().string())+",0,create_failure,0,0,0,0,0,0\n";
    std::array<char,512> err{};
    if(!bios.empty()&&!ciphersms_load_bios(h,bios.u8string().c_str(),err.data(),err.size())){
        std::cerr<<rom<<": BIOS error "<<err.data()<<"\n";ciphersms_destroy(h);return quote(rom.filename().string())+",0,bios_load_failure,0,0,0,0,0,0\n";
    }
    if(!ciphersms_load_rom(h,rom.u8string().c_str(),err.data(),err.size())){
        std::cerr<<rom<<": ROM error "<<err.data()<<"\n";ciphersms_destroy(h);return quote(rom.filename().string())+",0,rom_load_failure,0,0,0,0,0,0\n";
    }
    int completed=0,nonuniform=0,nonblack=0,maxColors=0;std::uint64_t samples=0,nonzeroSamples=0;
    std::uint64_t fingerprint=1469598103934665603ull;
    for(int f=0;f<frames;++f){
        if(!ciphersms_run_frame(h))break;
        ++completed;
        uint32_t width=0,height=0;
        const uint32_t* px=ciphersms_framebuffer(h,&width,&height);
        if(!px)break;
        std::set<uint32_t> colors;
        for(std::size_t i=0;i<std::size_t(width)*height;++i){
            const auto value=px[i];colors.insert(value);
            // Stable FNV fingerprint across compilers/platforms.
            fingerprint^=value;fingerprint*=1099511628211ull;
        }
        nonuniform+=(colors.size()>1);
        nonblack+=(std::any_of(colors.begin(),colors.end(),[](uint32_t v){return v!=0xff000000u;}));
        maxColors=std::max(maxColors,int(colors.size()));
        std::array<int16_t,4096> audio{};
        while(ciphersms_audio_available(h)){
            const auto n=ciphersms_read_audio(h,audio.data(),audio.size());if(n==0)break;
            samples+=n;
            for(std::size_t j=0;j<n;++j)nonzeroSamples+=(audio[j]!=0);
        }
    }
    ciphersms_cpu_state cpu{};ciphersms_get_cpu_state(h,&cpu);
    std::string status=completed==frames?"frame_stable":"early_stop";
    std::string result=quote(rom.filename().string())+","+std::to_string(completed)+","+status+","+
       std::to_string(nonuniform)+","+std::to_string(nonblack)+","+std::to_string(maxColors)+","+
       std::to_string(samples)+","+std::to_string(nonzeroSamples)+","+std::to_string(cpu.pc)+","+
       std::to_string(fingerprint)+"\n";
    ciphersms_destroy(h);return result;
}
int main(int argc,char**argv){
    if(argc<3){std::cerr<<"Usage: ciphersms_compat_scan <ROM-directory-or-ROM.sms> <frames> [results.csv] [BIOS.sms]\n"
     <<"Whole-frame pixel metrics + frame stability/audio; NEVER interpreted as test ROM pass/fail or game compatibility.\n";return 2;}
    const fs::path input(argv[1]);int frames=0;try{frames=std::stoi(argv[2]);}catch(...){return 2;}
    if(frames<1||frames>10000){std::cerr<<"frames must be 1..10000\n";return 2;}
    const fs::path bios=argc>4?fs::path(argv[4]):fs::path{};
    std::vector<fs::path> roms;
    if(fs::is_regular_file(input))roms.push_back(input);
    else if(fs::is_directory(input))for(auto& entry:fs::directory_iterator(input)){
        if(!entry.is_regular_file())continue;
        auto ext=entry.path().extension().string();
        std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char c){return char(std::tolower(c));});
        if(ext==".sms")roms.push_back(entry.path());
    }
    else {std::cerr<<"Input not found\n";return 2;}
    std::sort(roms.begin(),roms.end());
    if(roms.empty()){std::cerr<<"No .sms ROM files found\n";return 2;}
    std::ofstream output;if(argc>3){output.open(argv[3]);if(!output){std::cerr<<"Unable to create CSV\n";return 1;}}
    const std::string header="rom,frames_completed,status,nonuniform_frames,nonblack_frames,max_frame_colors,audio_samples,nonzero_audio_samples,final_cpu_pc,frame_fingerprint\n";
    std::cout<<header;if(output)output<<header;
    for(auto& rom:roms){auto line=run(rom,frames,bios);std::cout<<line;if(output)output<<line;}
    return 0;
}
