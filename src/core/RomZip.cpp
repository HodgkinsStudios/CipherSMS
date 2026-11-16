#include "RomZip.hpp"
#include <zlib.h>
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace ciphersms {
namespace {
constexpr std::uint32_t kMaxRom = 8u * 1024u * 1024u;
constexpr std::uint32_t kMaxCompressed = 16u * 1024u * 1024u;
constexpr std::uint32_t kMaxDirectory = 16u * 1024u * 1024u;

std::uint16_t le16(const std::uint8_t* p) {
    return std::uint16_t(p[0]) | (std::uint16_t(p[1]) << 8);
}
std::uint32_t le32(const std::uint8_t* p) {
    return std::uint32_t(le16(p)) | (std::uint32_t(le16(p+2)) << 16);
}
bool readRange(std::ifstream& stream, std::uint64_t pos, std::size_t bytes,
               std::vector<std::uint8_t>& data) {
    if(pos > std::uint64_t(std::numeric_limits<std::streamoff>::max()) ||
       bytes > std::size_t(std::numeric_limits<std::streamsize>::max())) return false;
    stream.clear();
    stream.seekg(static_cast<std::streamoff>(pos), std::ios::beg);
    if(!stream) return false;
    data.resize(bytes);
    if(bytes && !stream.read(reinterpret_cast<char*>(data.data()),
                             static_cast<std::streamsize>(bytes))) return false;
    return true;
}

std::string lowered(std::string name) {
    for(char& c:name)c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return name;
}
bool isRomName(const std::string& name) {
    // Archives are not extracted. Directory components are permitted, but
    // the ROM must have a recognizable extension and must not be a directory.
    if(name.empty() || name.back()=='/')return false;
    auto s=lowered(name);
    for(const auto& ext:{".sms", ".bin", ".rom"})
        if(s.size()>=std::char_traits<char>::length(ext) &&
           s.compare(s.size()-std::char_traits<char>::length(ext),
                     std::char_traits<char>::length(ext),ext)==0) return true;
    return false;
}

struct Entry {
    std::string name;
    std::uint16_t flags=0, method=0;
    std::uint32_t crc=0, packed=0, unpacked=0, offset=0;
};

bool inflateEntry(const std::vector<std::uint8_t>& packed, const Entry& entry,
                  std::vector<std::uint8_t>& unpacked, std::string& error) {
    unpacked.resize(entry.unpacked);
    if(entry.method==0) {
        if(entry.packed!=entry.unpacked) {
            error="ZIP stored ROM entry has inconsistent sizes";return false;
        }
        unpacked=packed;
    } else if(entry.method==8) {
        z_stream zs{};
        if(inflateInit2(&zs,-MAX_WBITS)!=Z_OK) {
            error="Cannot initialize ZIP Deflate decoder";return false;
        }
        zs.next_in=const_cast<Bytef*>(reinterpret_cast<const Bytef*>(packed.data()));
        zs.avail_in=static_cast<uInt>(packed.size());
        zs.next_out=reinterpret_cast<Bytef*>(unpacked.data());
        zs.avail_out=static_cast<uInt>(unpacked.size());
        const int rc=inflate(&zs,Z_FINISH);
        const bool ok=(rc==Z_STREAM_END && zs.total_in==packed.size() &&
                       zs.total_out==unpacked.size());
        inflateEnd(&zs);
        if(!ok){error="ZIP ROM Deflate stream is truncated or corrupt";return false;}
    } else {
        error="ZIP ROM compression method is unsupported (only stored/Deflate)";
        return false;
    }
    uLong crc=crc32(0L,Z_NULL,0);
    crc=crc32(crc,reinterpret_cast<const Bytef*>(unpacked.data()),
              static_cast<uInt>(unpacked.size()));
    if(static_cast<std::uint32_t>(crc)!=entry.crc){
        error="ZIP ROM CRC-32 mismatch";return false;
    }
    return true;
}
}

bool loadRomFromZip(const std::filesystem::path& file,
                    std::vector<std::uint8_t>& rom,
                    std::string& error) {
    try {
        if(!std::filesystem::is_regular_file(file)) {
            error="ZIP is not a regular file";return false;
        }
        const std::uint64_t fileSize=std::filesystem::file_size(file);
        if(fileSize<22){error="ZIP archive is too short";return false;}
        std::ifstream in(file,std::ios::binary);
        if(!in){error="Cannot open ZIP archive";return false;}
        const auto tailSize=static_cast<std::size_t>(std::min<std::uint64_t>(fileSize,65535u+22u));
        std::vector<std::uint8_t> tail;
        if(!readRange(in,fileSize-tailSize,tailSize,tail)) {
            error="Cannot read ZIP directory footer";return false;
        }
        std::size_t eocd=tail.size();
        for(std::size_t i=tail.size()-22;;--i) {
            if(le32(tail.data()+i)==0x06054b50u &&
               i+22u+le16(tail.data()+i+20)==tail.size()) {
                eocd=i; break;
            }
            if(i==0)break;
        }
        if(eocd==tail.size()){error="ZIP central-directory footer not found";return false;}
        const auto* footer=tail.data()+eocd;
        const auto disk=le16(footer+4), directoryDisk=le16(footer+6);
        const auto entriesOnDisk=le16(footer+8), totalEntries=le16(footer+10);
        const auto directorySize=le32(footer+12), directoryOffset=le32(footer+16);
        if(disk || directoryDisk || entriesOnDisk!=totalEntries ||
           totalEntries==0xffffu || directorySize==0xffffffffu ||
           directoryOffset==0xffffffffu) {
            error="Split or ZIP64 archives are not supported";return false;
        }
        const auto footerOffset=fileSize-tailSize+eocd;
        if(directorySize>kMaxDirectory ||
           std::uint64_t(directoryOffset)+directorySize>footerOffset) {
            error="ZIP central directory is too large or corrupt";return false;
        }
        std::vector<std::uint8_t> directory;
        if(!readRange(in,directoryOffset,directorySize,directory)) {
            error="Cannot read ZIP central directory";return false;
        }
        std::size_t pos=0;
        Entry romEntry{};
        unsigned matches=0;
        for(unsigned i=0;i<totalEntries;++i) {
            if(pos>directory.size() || directory.size()-pos<46u ||
               le32(directory.data()+pos)!=0x02014b50u) {
                error="Malformed ZIP central-directory entry";return false;
            }
            const auto* p=directory.data()+pos;
            const auto nlen=le16(p+28), xlen=le16(p+30), clen=le16(p+32);
            const auto itemSize=46u+std::size_t(nlen)+xlen+clen;
            if(itemSize>directory.size()-pos) {
                error="Truncated ZIP central-directory entry";return false;
            }
            std::string name(reinterpret_cast<const char*>(p+46),nlen);
            if(isRomName(name)) {
                ++matches;
                if(matches==1) {
                    romEntry.name=std::move(name);
                    romEntry.flags=le16(p+8);
                    romEntry.method=le16(p+10);
                    romEntry.crc=le32(p+16);
                    romEntry.packed=le32(p+20);
                    romEntry.unpacked=le32(p+24);
                    romEntry.offset=le32(p+42);
                    if(le16(p+34) || romEntry.offset==0xffffffffu ||
                       romEntry.unpacked==0xffffffffu || romEntry.packed==0xffffffffu) {
                        error="Multi-disk or ZIP64 ROM entries are not supported";return false;
                    }
                }
            }
            pos+=itemSize;
        }
        if(matches==0){error="ZIP archive contains no .sms, .bin or .rom file";return false;}
        if(matches!=1){error="ZIP contains multiple ROM files; use an archive with one ROM";return false;}
        if(romEntry.flags&1u) {
            error="Encrypted ZIP ROM entries are not supported";return false;
        }
        if(romEntry.flags&0x40u) {
            error="ZIP strong-encryption entries are not supported";return false;
        }
        if(romEntry.flags & ~std::uint16_t(0x080E)) {
            error="ZIP ROM entry uses unsupported feature flags";return false;
        }
        if(romEntry.unpacked==0 || romEntry.unpacked>kMaxRom ||
           romEntry.packed>kMaxCompressed) {
            error="ZIP ROM entry is empty or exceeds the ROM size limit";return false;
        }
        if(std::uint64_t(romEntry.offset)+30u>directoryOffset) {
            error="ZIP local ROM header is outside the data area";return false;
        }
        std::vector<std::uint8_t> local;
        if(!readRange(in,romEntry.offset,30u,local) || le32(local.data())!=0x04034b50u) {
            error="ZIP local ROM header is corrupt";return false;
        }
        if(le16(local.data()+6)!=romEntry.flags || le16(local.data()+8)!=romEntry.method ||
           le16(local.data()+26)!=romEntry.name.size()) {
            error="ZIP ROM entry header disagrees with central directory";return false;
        }
        const auto dataStart=std::uint64_t(romEntry.offset)+30u+
                             le16(local.data()+26)+le16(local.data()+28);
        if(dataStart>directoryOffset || romEntry.packed>directoryOffset-dataStart) {
            error="ZIP ROM entry data lies outside the archive";return false;
        }
        std::vector<std::uint8_t> localName;
        if(!readRange(in,std::uint64_t(romEntry.offset)+30u,romEntry.name.size(),localName) ||
           !std::equal(localName.begin(),localName.end(),romEntry.name.begin())) {
            error="ZIP ROM filename differs between headers";return false;
        }
        std::vector<std::uint8_t> packed;
        if(!readRange(in,dataStart,romEntry.packed,packed)) {
            error="Unable to read compressed ROM bytes";return false;
        }
        std::vector<std::uint8_t> decoded;
        if(!inflateEntry(packed,romEntry,decoded,error))return false;
        rom=std::move(decoded);
        error.clear();return true;
    } catch(const std::exception& ex) {
        error=std::string("ZIP ROM loading failed: ")+ex.what();return false;
    }
}
}
