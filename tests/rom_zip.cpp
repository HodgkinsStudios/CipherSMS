#include "ciphersms/Core.hpp"
#include "ciphersms/ciphersms.h"
#include <zlib.h>
#include <cassert>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace ciphersms;
namespace fs=std::filesystem;
using Bytes=std::vector<std::uint8_t>;

static void w16(Bytes& b, std::uint16_t x) {
    b.push_back(x&255);b.push_back((x>>8)&255);
}
static void w32(Bytes& b, std::uint32_t x) {w16(b,x&65535);w16(b,x>>16);}
struct Member { std::string name; Bytes content; bool deflated=false; bool corruptCrc=false;
                std::uint16_t flags=0, methodOverride=0xffff; };
static Bytes compressed(const Bytes& input) {
    z_stream z{};
    assert(deflateInit2(&z,Z_BEST_SPEED,Z_DEFLATED,-MAX_WBITS,8,Z_DEFAULT_STRATEGY)==Z_OK);
    Bytes output(compressBound(input.size()));
    z.next_in=const_cast<Bytef*>(input.data());z.avail_in=static_cast<uInt>(input.size());
    z.next_out=output.data();z.avail_out=static_cast<uInt>(output.size());
    assert(deflate(&z,Z_FINISH)==Z_STREAM_END);
    output.resize(z.total_out);
    deflateEnd(&z);return output;
}
static Bytes makeZip(std::vector<Member> members) {
    Bytes archive, central;
    for(const auto& m:members) {
        Bytes packed=m.deflated?compressed(m.content):m.content;
        const std::uint16_t method=m.methodOverride!=0xffff?m.methodOverride:(m.deflated?8:0);
        const auto off=static_cast<std::uint32_t>(archive.size());
        std::uint32_t crc=static_cast<std::uint32_t>(crc32(0L,m.content.data(),
                                      static_cast<uInt>(m.content.size())));
        if(m.corruptCrc)crc^=0x01000100;
        w32(archive,0x04034b50);w16(archive,20);w16(archive,m.flags);
        w16(archive,method);w16(archive,0);w16(archive,0);
        w32(archive,crc);w32(archive,packed.size());w32(archive,m.content.size());
        w16(archive,m.name.size());w16(archive,0);
        archive.insert(archive.end(),m.name.begin(),m.name.end());
        archive.insert(archive.end(),packed.begin(),packed.end());
        if(m.flags&8) {
            w32(archive,0x08074b50);w32(archive,crc);
            w32(archive,packed.size());w32(archive,m.content.size());
        }
        w32(central,0x02014b50);w16(central,20);w16(central,20);
        w16(central,m.flags);w16(central,method);w16(central,0);w16(central,0);
        w32(central,crc);w32(central,packed.size());w32(central,m.content.size());
        w16(central,m.name.size());w16(central,0);w16(central,0);w16(central,0);
        w16(central,0);w32(central,0);w32(central,off);
        central.insert(central.end(),m.name.begin(),m.name.end());
    }
    const auto directoryStart=static_cast<std::uint32_t>(archive.size());
    archive.insert(archive.end(),central.begin(),central.end());
    w32(archive,0x06054b50);w16(archive,0);w16(archive,0);
    w16(archive,members.size());w16(archive,members.size());
    w32(archive,central.size());w32(archive,directoryStart);w16(archive,0);
    return archive;
}
static fs::path writeFile(const fs::path& folder,const std::string& file,const Bytes& bytes) {
    const auto path=folder/file;
    std::ofstream o(path,std::ios::binary|std::ios::trunc);
    assert(o);
    o.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
    assert(o);return path;
}
int main() {
    const auto dir=fs::temp_directory_path()/"ciphersms_zip_rom_regression";
    fs::create_directories(dir);
    Bytes rom(65536);
    for(unsigned i=0;i<rom.size();++i)rom[i]=static_cast<std::uint8_t>((i*41+7)&255);
    const auto raw=writeFile(dir,"plain.sms",rom);
    Machine m;std::string err;
    assert(m.loadRom(raw,err));
    assert(m.cartridge().rom==rom);
    const auto baselineRom=rom;

    // Ordinary Deflate and stored ZIPs have exactly the same cartridge bytes as raw.
    auto compressedPath=writeFile(dir,"compressed.zip",makeZip({
        {"README.txt",{'O','K'}}, {"ROMS/Game.SMS",rom,true}
    }));
    assert(m.loadRom(compressedPath,err));
    assert(m.cartridge().rom==baselineRom);
    auto storedPath=writeFile(dir,"STORED.ZIP",makeZip({{"Game.bin",rom,false}}));
    assert(m.loadRom(storedPath,err));
    assert(m.cartridge().rom==baselineRom);

    // Deflate option bits, data descriptors, nested directory paths and 512-byte
    // copier headers; the latter must be removed just as for uncompressed ROMs.
    Bytes headered(512,0xD2);headered.insert(headered.end(),rom.begin(),rom.end());
    auto descriptor=writeFile(dir,"descriptor.zip",makeZip({
        {"folder/subfolder/title.ROM",headered,true,false,0x000e}
    }));
    assert(m.loadRom(descriptor,err));
    assert(m.cartridge().rom==baselineRom);

    // Public C ABI resolves compressed paths with no new ABI functions.
    ciphersms_handle* h=ciphersms_create();assert(h);
    char error[256]{};
    assert(ciphersms_load_rom(h,compressedPath.string().c_str(),error,sizeof(error))==1);
    assert(ciphersms_has_rom(h)==1);
    ciphersms_destroy(h);

    auto reject=[&](const char* filename,const Bytes& archive,const char* expected) {
        auto path=writeFile(dir,filename,archive);
        assert(!m.loadRom(path,err));
        assert(err.find(expected)!=std::string::npos);
        assert(m.cartridge().rom==baselineRom); // Failed load never destroys previous ROM
    };
    reject("badcrc.zip",makeZip({{"Game.sms",rom,true,true}}),"CRC-32");
    reject("norom.zip",makeZip({{"readme.txt",{'n','o'}}}),"no .sms");
    reject("multi.zip",makeZip({{"A.sms",rom,true},{"B.sms",rom,true}}),"multiple ROM");
    reject("encrypted.zip",makeZip({{"Game.sms",rom,false,false,1}}),"Encrypted");
    reject("unsupported.zip",makeZip({{"Game.sms",rom,false,false,0,12}}),"unsupported");
    auto broken=makeZip({{"Game.sms",rom,true}});
    broken.resize(broken.size()-9);
    reject("truncated.zip",broken,"footer");
    auto malformed=makeZip({{"Game.sms",rom,true}});
    malformed[0]=0;
    reject("local_header.zip",malformed,"local ROM header");
    auto huge=makeZip({{"Game.sms",rom,true}});
    // Central-directory uncompressed-size field at offset +24.
    const auto centralBegin=huge.size()-22-46-8;
    assert(huge[centralBegin]==0x50 && huge[centralBegin+1]==0x4b);
    huge[centralBegin+24]=0;huge[centralBegin+25]=0;huge[centralBegin+26]=0;
    huge[centralBegin+27]=1; // 16 MiB decompression limit check
    reject("bomb.zip",huge,"size limit");
    fs::remove_all(dir);
    std::cout<<"ZIP ROM loader: stored, Deflate, descriptor, C ABI and rejection cases passed\n";
}
