#include "ciphersms/Core.hpp"
#include "RomZip.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <stdexcept>

namespace ciphersms {
namespace {
bool readBytes(const std::filesystem::path& path,std::vector<Byte>& out,std::string& error,std::uintmax_t maxSize) {
    try {
        if(!std::filesystem::is_regular_file(path)){error="Not a regular file";return false;}
        const auto size=std::filesystem::file_size(path);
        if(!size || size>maxSize){error="File is empty or exceeds the size limit";return false;}
        std::ifstream in(path,std::ios::binary);
        if(!in){error="Cannot open file";return false;}
        std::vector<Byte> bytes(static_cast<std::size_t>(size));
        in.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(size));
        if(!in || static_cast<std::uintmax_t>(in.gcount())!=size){error="Short read";return false;}
        out=std::move(bytes);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
}
bool Cartridge::load(const std::filesystem::path& path,std::string& error){
    std::vector<Byte> bytes;
    std::string ext=path.extension().string();
    std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
    if(ext==".zip") {
        if(!loadRomFromZip(path,bytes,error))return false;
    } else if(!readBytes(path,bytes,error,8*1024*1024))return false;
    if(bytes.size()>512 && bytes.size()%0x4000==512)bytes.erase(bytes.begin(),bytes.begin()+512);
    rom=std::move(bytes);cartridgeRam.fill(0);reset();return true;
}
void Cartridge::reset(){banks=mapper==Mapper::Codemasters?std::array<Byte,3>{{0,1,0}}:std::array<Byte,3>{{0,1,2}};unshiftedBanks=banks;banks8={{2,3,4,5}};control=0;codemastersRamEnabled=false;}
std::size_t Cartridge::bankCount() const{return (rom.size()+0x3fff)/0x4000;}
Byte Cartridge::read(Word address) const {
    if(address>=0xC000 || rom.empty())return 0xFF;
    if(mapper==Mapper::MSX || mapper==Mapper::Nemesis){
        const std::size_t count=(rom.size()+0x1fff)/0x2000;
        const std::size_t page=(address<0x4000)?
            (mapper==Mapper::Nemesis && address<0x2000 ? count-1 : address/0x2000) :
            banks8[(address-0x4000)/0x2000];
        const std::size_t offset=(page%std::max<std::size_t>(1,count))*0x2000+(address&0x1fff);
        return offset<rom.size()?rom[offset]:0xff;
    }
    if(mapper==Mapper::Codemasters && codemastersRamEnabled && address>=0xA000){
        return cartridgeRam[address-0xA000];
    }
    if(mapper==Mapper::Sega && address>=0x8000 && (control&0x08)){
        const std::size_t offset=(control&0x04?0x4000:0)+(address-0x8000);
        return cartridgeRam[offset];
    }
    const std::size_t slot=address/0x4000;
    const std::size_t bank=(mapper==Mapper::Sega && address<0x0400?0:banks[slot])%std::max<std::size_t>(1,bankCount());
    const std::size_t idx=bank*0x4000+(address&0x3FFF);
    return idx<rom.size()?rom[idx]:0xFF;
}
void Cartridge::write(Word address,Byte value){
    if(mapper==Mapper::MSX || mapper==Mapper::Nemesis){
        if(address<4){
            // $0000/$0001 target the 8K pages at $8000/$A000;
            // $0002/$0003 target the pages at $4000/$6000.
            constexpr unsigned order[4]={2,3,0,1};
            banks8[order[address]]=value;
        }
        return;
    }
    if(mapper==Mapper::Codemasters){
        if(codemastersRamEnabled && address>=0xA000 && address<0xC000){cartridgeRam[address-0xA000]=value;return;}
        if(address<0xC000){
            const unsigned slot=address/0x4000;
            if(slot==1){codemastersRamEnabled=(value&0x80)!=0;banks[slot]=value&0x7f;}
            else banks[slot]=value;
        }
        return;
    }
    if(mapper==Mapper::Korean){if(address==0xA000)banks[2]=value;return;}
    if(address>=0x8000 && address<0xC000 && (control&0x08)){
        cartridgeRam[(control&0x04?0x4000:0)+(address-0x8000)]=value;
    }
}
void Cartridge::writeMapper(Word address,Byte value){
    if(mapper!=Mapper::Sega)return;
    if(address==0xFFFC)control=value;
    else if(address>=0xFFFD){
        unshiftedBanks[address-0xFFFD]=value;
        // Sega 315-5235 mapper: page shift comes from control bits 1-0.
        // The shift applies when a bank register is written, not at control write.
        constexpr unsigned offsets[4]={0,24,16,8};
        const Byte shift=Byte(offsets[control&3]);
        for(int slot=0;slot<3;++slot)banks[slot]=Byte(unshiftedBanks[slot]+shift);
    }
}
void Vdp::reset(){
    vram.fill(0);cram.fill(0);regs.fill(0);
    framebuffer.fill(0xFF000000u);
    address=0;status=0;readBuffer=0;firstControl=0;code=0;pendingControl=false;
    scanline=0;scanlineCycles=0;lineCounter=0;lineIrqPending=false;latchedVScroll=0;latchedHScroll=0;latchedHCounter=0;frames=0;
    spriteCandidateCount=0;spriteCandidatesValid=false;spriteCandidates.fill({});
    backgroundFetch={};
}
Byte Vdp::readData(){pendingControl=false;Byte value=readBuffer;readBuffer=vram[address&0x3fff];address=(address+1)&0x3fff;return value;}
Byte Vdp::readStatus(){pendingControl=false;const Byte value=status;status=0;lineIrqPending=false;return value;}
void Vdp::writeData(Byte value){pendingControl=false;
    if(code==3)cram[address&0x1f]=value;
    else vram[address&0x3fff]=value;
    readBuffer=value;
    address=(address+1)&0x3fff;
}
void Vdp::writeControl(Byte value){
    if(!pendingControl){firstControl=value;pendingControl=true;return;}
    pendingControl=false;
    code=value>>6;
    address=static_cast<Word>(((value&0x3f)<<8)|firstControl);
    if(code==2){if((value&0x0f)<=10)regs[value&0x0f]=firstControl;}
    else if(code==0){readBuffer=vram[address&0x3fff];address=(address+1)&0x3fff;}
}
void Psg::reset(){tonePeriods.fill(0);volume.fill(15);noiseLfsr=0x8000;latchedChannel=0;latchedVolume=false;
    counters.fill(1);wave.fill(true);divider=0;}
void Psg::write(Byte value){
    if(value&0x80){
        latchedChannel=(value>>5)&3;latchedVolume=bool(value&0x10);
        if(latchedVolume)volume[latchedChannel]=value&15;
        else if(latchedChannel==3){tonePeriods[3]=value&7;noiseLfsr=0x8000;}
        else tonePeriods[latchedChannel]=static_cast<Word>((tonePeriods[latchedChannel]&0x3f0)|(value&15));
    }else if(latchedVolume)volume[latchedChannel]=value&15;
    else if(latchedChannel==3){
        // Data bytes also update a latched Sega noise register; any write
        // to that register resets the 16-bit LFSR to the seed.
        tonePeriods[3]=value&7;
        noiseLfsr=0x8000;
    }else tonePeriods[latchedChannel]=static_cast<Word>((tonePeriods[latchedChannel]&15)|((value&0x3f)<<4));
}
Byte InputPorts::readPortA() const {
    Byte v=0xff;
    if(player1.up)v&=~0x01;
    if(player1.down)v&=~0x02;
    if(player1.left)v&=~0x04;
    if(player1.right)v&=~0x08;
    if(player1.button1)v&=~0x10;
    if(player1.button2)v&=~0x20;
    if(player2.up)v&=~0x40;
    if(player2.down)v&=~0x80;
    return v;
}
Byte InputPorts::readPortB() const {
    Byte v=0xff;
    if(player2.left)v&=~0x01;
    if(player2.right)v&=~0x02;
    if(player2.button1)v&=~0x04;
    if(player2.button2)v&=~0x08;
    if(resetPressed)v&=~0x10;
    return v;
}
bool Machine::loadRom(const std::filesystem::path& file,std::string& error){if(!cartridge_.load(file,error))return false;reset();return true;}
bool Machine::loadBios(const std::filesystem::path& file,std::string& error){
    std::vector<Byte> bytes;
    if(!readBytes(file,bytes,error,1024*1024))return false;
    bios_=std::move(bytes);reset();return true;
}
void Machine::loadSram(const Byte* data,std::size_t size){
    if(!data || size!=cartridge_.cartridgeRam.size())return;
    std::copy_n(data,size,cartridge_.cartridgeRam.begin());
}
void Machine::reset(){
    ram_.fill(0);cartridge_.reset();cpu_.reset();vdp_.reset();psg_.reset();input_.reset();
    biosMapped_=hasBios();memoryControl_=hasBios()?0x00:0x08;paused_=false;
    ioControl_=0xff;pauseLatch_=false;manualIrq_=false;audioPhase_=0;audioQueue_.clear();audioOffset_=0;
}
Byte Machine::readMemory(Word a) const {
    if(a>=0xC000){
        if(memoryControl_&0x10){
            if(cartridge_.mapper==Mapper::Sega && cartridge_.control&0x10)return cartridge_.cartridgeRam[a&0x3fff];
            return 0xff;
        }
        return ram_[a&0x1fff];
    }
    if(biosMapped_ && !(memoryControl_&0x08) && a<bios_.size())return bios_[a];
    if(!(memoryControl_&0x40))return cartridge_.read(a);
    return 0xff;
}
void Machine::writeMemory(Word a,Byte v){
    if(a>=0xC000){
        if(!(memoryControl_&0x10))ram_[a&0x1fff]=v;
        else if(cartridge_.mapper==Mapper::Sega && cartridge_.control&0x10)cartridge_.cartridgeRam[a&0x3fff]=v;
        // Mapper register writes are latched even when RAM mirror is disabled.
        if(a>=0xFFFC)cartridge_.writeMapper(a,v);
    }else if(!(memoryControl_&0x40))cartridge_.write(a,v);
}
Byte Machine::readPort(Word p){
    const Byte a=static_cast<Byte>(p);
    if((a&0xC0)==0x40)return (a&1)?vdp_.latchedHCounter:
        vdp_.verticalCounter(videoStandard==VideoStandard::PAL?313:262);
    if((a&0xC0)==0x80){
        const Byte result=(a&1)?vdp_.readStatus():vdp_.readData();
        refreshIrq();return result;
    }
    if((a&0xC0)==0xC0){
        if(memoryControl_&0x04)return 0xff;
        if(!(a&1)){
            Byte value=input_.readPortA();
            if(!(ioControl_&0x01) && !(ioControl_&0x10))value&=Byte(~0x20);
            return value;
        }
        Byte value=input_.readPortB();
        if(!(ioControl_&0x04) && !(ioControl_&0x40))value&=Byte(~0x08);
        // $3F drives TH through directional output pins when set as outputs.
        // Export-region Master System TH inputs default high when floating.
        if(!(ioControl_&0x02) && !(ioControl_&0x20))value&=Byte(~0x40);
        if(!(ioControl_&0x08) && !(ioControl_&0x80))value&=Byte(~0x80);
        return value;
    }
    return 0xff;
}
void Machine::writePort(Word p,Byte v){
    const Byte a=static_cast<Byte>(p);
    if(a==0x3E){memoryControl_=v;refreshIrq();return;}
    if(a==0x3F){
        // Export SMS hardware latches H on a high-to-low TH transition.
        // Input direction keeps the line pulled high; output level is bit 5/7.
        const auto thLevel=[](Byte control,int direction,int level){
            return (control&(1u<<direction)) || (control&(1u<<level));
        };
        const bool old1=thLevel(ioControl_,1,5),old2=thLevel(ioControl_,3,7);
        const bool next1=thLevel(v,1,5),next2=thLevel(v,3,7);
        if((old1&&!next1)||(old2&&!next2))vdp_.latchedHCounter=vdp_.horizontalCounter();
        ioControl_=v;return;
    }
    if((a&0xC0)==0x40){psg_.write(v);return;}
    if((a&0xC0)==0x80){if(a&1)vdp_.writeControl(v);else vdp_.writeData(v);refreshIrq();}
}
void Machine::refreshIrq(){cpu_.irqPending=manualIrq_||vdp_.irqAsserted();}
void Machine::setPauseButton(bool pressed){
    if(pressed && !pauseLatch_)requestNmi();
    pauseLatch_=pressed;
    input_.pausePressed=pressed;
}
void Machine::clockDevices(int cycles){
    if(cycles<=0)return;
    vdp_.clock(cycles,videoStandard==VideoStandard::PAL?313:262);
    refreshIrq();
    const std::uint64_t freq=videoStandard==VideoStandard::PAL?3546893u:3579545u;
    // PSG state must be sampled at the audio sample boundary, not after the
    // *entire* CPU instruction. In particular, noise/channel changes can occur
    // partway through an instruction. Advance in integral CPU-cycle slices
    // ending at the next 44.1 kHz sampling instant. This also means that
    // splitting a device-clock call does not change the generated PCM stream.
    int left=cycles;
    while(left>0){
        const std::uint64_t until=freq-audioPhase_;
        const auto next=static_cast<int>((until+44099u)/44100u);
        const int slice=std::min(left,std::max(1,next));
        psg_.clock(slice);
        audioPhase_+=std::uint64_t(slice)*44100u;
        left-=slice;
        if(audioPhase_>=freq){
            audioPhase_-=freq;
            // Preserve the two-second bounded output queue contract. The
            // sample clock continues even when the host has stopped reading.
            if(audioAvailable()<88200u)audioQueue_.push_back(psg_.sample());
        }
    }
}

std::size_t Machine::readAudio(std::int16_t* dst,std::size_t capacity){
    if(!dst||!capacity)return 0;
    const std::size_t n=std::min(capacity,audioAvailable());
    if(!n)return 0;
    std::copy_n(audioQueue_.data()+audioOffset_,n,dst);
    audioOffset_+=n;
    if(audioOffset_==audioQueue_.size()){audioQueue_.clear();audioOffset_=0;}
    else if(audioOffset_>16384){audioQueue_.erase(audioQueue_.begin(),audioQueue_.begin()+audioOffset_);audioOffset_=0;}
    return n;
}
bool Machine::runFrame(){
    if(paused_||!supportsExecution()||cpu_.faulted)return false;
    const auto target=vdp_.frames+1;
    for(int instructions=0;instructions<25000 && vdp_.frames<target;++instructions){
        if(stepCpu()<0)return false;
    }
    return vdp_.frames==target;
}
} // namespace ciphersms
