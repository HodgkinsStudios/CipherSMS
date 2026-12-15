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
    if(bytes.size()>512 && bytes.size()%0x2000==512)bytes.erase(bytes.begin(),bytes.begin()+512);
    rom=std::move(bytes);romPatches.clear();cartridgeRam.fill(0);reset();return true;
}
// Codemasters' documented 16-byte header and complete word checksum.
// Require strong evidence; unknown/modified images retain the Sega default.
Mapper Cartridge::detectedMapper() const {
    if(rom.size()<0x8000 || rom.size()%0x4000)return Mapper::Sega;
    const auto h=rom.data()+0x7fe0;
    const auto word=[](const Byte* p){return unsigned(p[0])|(unsigned(p[1])<<8);};
    const auto banks=std::size_t(h[0]);
    if(banks<2 || banks!=rom.size()/0x4000 || !word(h+6) ||
       ((word(h+6)+word(h+8))&0xffffu) ||
       std::any_of(h+10,h+16,[](Byte b){return b!=0;}))return Mapper::Sega;
    const auto bcd=[](Byte b){return (b>>4)<=9 && (b&15)<=9;};
    if(!std::all_of(h+1,h+6,bcd) || h[1]<1 || h[1]>0x31 ||
       h[2]<1 || h[2]>0x12 || h[4]>0x23 || h[5]>0x59)return Mapper::Sega;
    unsigned sum=0;
    for(std::size_t i=0;i<rom.size();i+=2){
        if(i>=0x7ff0 && i<0x8000)continue;
        sum=(sum+word(rom.data()+i))&0xffffu;
    }
    return sum==word(h+6)?Mapper::Codemasters:Mapper::Sega;
}
void Cartridge::reset(){banks=mapper==Mapper::Codemasters?std::array<Byte,3>{{0,1,0}}:std::array<Byte,3>{{0,1,2}};unshiftedBanks=banks;banks8={{2,3,4,5}};control=0;codemastersRamEnabled=false;}
std::size_t Cartridge::bankCount() const{return (rom.size()+0x3fff)/0x4000;}
Byte Cartridge::read(Word address) const {
    if(address>=0xC000 || rom.empty())return 0xFF;
    if(mapper==Mapper::Linear){
        // Unbanked ROM, including mirrors of power-of-two chips.
        if((rom.size()&(rom.size()-1))==0)return patchRom(address,rom[address&(rom.size()-1)]);
        return address<rom.size()?patchRom(address,rom[address]):0xff;
    }
    if(mapper==Mapper::MSX || mapper==Mapper::Nemesis || mapper==Mapper::Janggun){
        const std::size_t count=(rom.size()+0x1fff)/0x2000;
        const std::size_t page=(address<0x4000)?
            (mapper==Mapper::Nemesis && address<0x2000 ? count-1 : address/0x2000) :
            banks8[(address-0x4000)/0x2000];
        const std::size_t offset=(page%std::max<std::size_t>(1,count))*0x2000+(address&0x1fff);
        Byte value=offset<rom.size()?rom[offset]:0xff;
        if(mapper==Mapper::Janggun && address>=0x4000 && (control&(1u<<((address-0x4000)/0x4000)))){
            value=Byte(((value&0x55)<<1)|((value>>1)&0x55));
            value=Byte(((value&0x33)<<2)|((value>>2)&0x33));
            value=Byte((value<<4)|(value>>4));
        }
        return offset<rom.size()?patchRom(address,value):value;
    }
    if(mapper==Mapper::Codemasters && codemastersRamEnabled && address>=0xA000){
        return cartridgeRam[address-0xA000];
    }
    if(mapper==Mapper::Sega && address>=0x8000 && (control&0x08)){
        const std::size_t offset=(control&0x04?0x4000:0)+(address-0x8000);
        return cartridgeRam[offset];
    }
    const std::size_t slot=address/0x4000;
    std::size_t bank=mapper==Mapper::Sega && address<0x0400?0:banks[slot];
    const std::size_t count=bankCount(); // nonempty ROM guaranteed above
    // Most reads already select a valid bank. Avoid a runtime divide in
    // that common case; retain the exact modulo for irregular ROM sizes.
    if(bank>=count)bank%=count;
    const std::size_t idx=bank*0x4000+(address&0x3FFF);
    return idx<rom.size()?patchRom(address,rom[idx]):0xFF;
}
void Cartridge::write(Word address,Byte value){
    if(mapper==Mapper::Linear)return;
    if(mapper==Mapper::FourPak){
        // Three exact decoded addresses; upper group bits from the first latch
        // are combined with the third register when that register is written.
        if(address==0x3ffe)banks[0]=value;
        else if(address==0x7fff)banks[1]=value;
        else if(address==0xbfff)banks[2]=Byte((banks[0]&0x30)+value);
        return;
    }
    if(mapper==Mapper::Janggun){
        if(address>=0x4000 && address<=0xa000 && (address&0x1fff)==0)
            banks8[(address-0x4000)/0x2000]=value&0x3f;
        return;
    }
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
    if(mapper==Mapper::Janggun){
        if(address>=0xfffe){
            const unsigned group=address-0xfffe;
            const Byte page=Byte((value&0x1f)*2);
            banks8[group*2]=page;banks8[group*2+1]=page+1;
            const Byte bit=Byte(1u<<group);
            control=Byte((control&~bit)|((value&0x40)?bit:0));
        }
        return;
    }
    if(mapper!=Mapper::Sega)return;
    if(address==0xFFFC)control=value;
    else if(address>=0xFFFD){
        unshiftedBanks[address-0xFFFD]=value;
        // Sega 315-5235 mapper: page shift comes from control bits 1-0.
        // A bank-register write applies the shift to all three banks (315-5235).
        // A control-register write alone does not apply the shift.
        constexpr unsigned offsets[4]={0,24,16,8};
        const Byte shift=Byte(offsets[control&3]);
        for(int slot=0;slot<3;++slot)banks[slot]=Byte(unshiftedBanks[slot]+shift);
    }
}
void Vdp::reset(){
    vram.fill(0);cram.fill(0);regs.fill(0);
    framebuffer.fill(0xFF000000u);
    address=0;status=0;readBuffer=0;firstControl=0;code=0;pendingControl=false;
    scanline=0;scanlineCycles=0;lineCounter=0;lineIrqPending=false;frameIrqPending=false;latchedVScroll=0;latchedHScroll=0;latchedHCounter=0;frames=0;
    spriteCandidateCount=0;spriteCandidatesValid=false;spriteCandidates.fill({});
    spriteLineValid=false;spriteLineCount=0;spriteLineCache.fill({});
    spriteLineFetched.fill(false);
    backgroundFetch={};pendingAccess={};busOverruns=0;
}
void Vdp::commitAccess(){
    switch(pendingAccess.kind){
    case AccessKind::Read:readBuffer=vram[pendingAccess.address&0x3fff];break;
    case AccessKind::VramWrite:vram[pendingAccess.address&0x3fff]=pendingAccess.value;break;
    case AccessKind::CramWrite:cram[pendingAccess.address&0x1f]=pendingAccess.value;break;
    case AccessKind::None:break;
    }
    pendingAccess={};
}
void Vdp::requestAccess(AccessKind kind,Word addr,Byte value){
    // Approximate one-deep request buffer. An arriving request replaces
    // an unserviced request, rather than inserting an unmeasured CPU WAIT.
    if(pendingAccess.kind!=AccessKind::None && busOverruns!=UINT64_MAX)++busOverruns;
    pendingAccess={kind,Word(addr&0x3fff),value};
    if(busMode==VdpBusMode::Immediate)commitAccess();
}
int Vdp::nextAccessCycle() const {
    // 10 external access opportunities per active Mode 4 line, about
    // one every 32-35 dots. Blank/disabled display has much more bandwidth.
    // Evenly distribute them as a provisional phase model, not a claim
    // of exact chip fetch slots. Legacy mode uses the faster schedule.
    const int slots=(scanline<activeHeight()&&(regs[0]&4)&&(regs[1]&0x40))?10:86;
    const int index=scanlineCycles*slots/228+1;
    return (index*228+slots-1)/slots;
}
Byte Vdp::readData(){pendingControl=false;Byte value=readBuffer;requestAccess(AccessKind::Read,address);address=(address+1)&0x3fff;return value;}
Byte Vdp::readStatus(){pendingControl=false;const Byte value=status;status=0;lineIrqPending=false;frameIrqPending=false;return value;}
void Vdp::writeData(Byte value){pendingControl=false;
    requestAccess(code==3?AccessKind::CramWrite:AccessKind::VramWrite,address,value);
    readBuffer=value;
    address=(address+1)&0x3fff;
}
void Vdp::writeControl(Byte value){
    if(!pendingControl){
        firstControl=value;
        // First command byte immediately changes the low address bits.
        address=Word((address&0x3f00)|value);
        pendingControl=true;return;
    }
    pendingControl=false;
    code=value>>6;
    address=static_cast<Word>(((value&0x3f)<<8)|firstControl);
    if(code==2){if((value&0x0f)<=10)regs[value&0x0f]=firstControl;}
    else if(code==0){requestAccess(AccessKind::Read,address);address=(address+1)&0x3fff;}
}
void Psg::reset(){tonePeriods.fill(0);volume.fill(15);noiseLfsr=0x8000;
    // Sega integrated PSG powers up with register 3 (tone channel 1 volume) latched.
    // Hardware tests by Nemesis, documented in MAME 0.166.
    latchedChannel=1;latchedVolume=true;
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
bool Machine::loadRom(const std::filesystem::path& file,std::string& error){if(!cartridge_.load(file,error))return false;if(mapperAuto_)cartridge_.setMapper(cartridge_.detectedMapper());reset();return true;}
bool Machine::loadBios(const std::filesystem::path& file,std::string& error){
    std::vector<Byte> bytes;
    if(!readBytes(file,bytes,error,1024*1024))return false;
    bios_=std::move(bytes);reset();return true;
}
bool Machine::loadMedia(MediaSlot slot,const std::filesystem::path& file,std::string& error){
    if(slot!=MediaSlot::Card && slot!=MediaSlot::Expansion){error="Invalid media slot";return false;}
    const std::size_t maxSize=slot==MediaSlot::Card?0x8000:0xc000;
    std::vector<Byte> bytes;
    auto ext=file.extension().string();std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char c){return char(std::tolower(c));});
    if(ext==".zip"){if(!loadRomFromZip(file,bytes,error))return false;}
    else if(!readBytes(file,bytes,error,maxSize+512))return false;
    if(bytes.size()>512 && bytes.size()%0x2000==512)bytes.erase(bytes.begin(),bytes.begin()+512);
    if(bytes.size()!=0x2000 && bytes.size()!=0x4000 && bytes.size()!=0x8000 && !(slot==MediaSlot::Expansion&&bytes.size()==0xc000)){
        error="Unsupported linear media size (8, 16 or 32 KiB; expansion also 48 KiB)";return false;
    }
    (slot==MediaSlot::Card?card_:expansion_)=std::move(bytes);reset();error.clear();return true;
}
bool Machine::hasMedia(MediaSlot slot) const {
    return slot==MediaSlot::Card?!card_.empty():slot==MediaSlot::Expansion?!expansion_.empty():false;
}
void Machine::ejectMedia(MediaSlot slot){
    if(slot!=MediaSlot::Card && slot!=MediaSlot::Expansion)return;
    auto& data=slot==MediaSlot::Card?card_:expansion_;
    if(!data.empty()){data.clear();reset();}
}
void Machine::loadSram(const Byte* data,std::size_t size){
    if(!data || size!=cartridge_.cartridgeRam.size())return;
    std::copy_n(data,size,cartridge_.cartridgeRam.begin());
}
void Machine::reset(){
    ram_.fill(0);cartridge_.reset();cpu_.reset();vdp_.reset();psg_.reset();fm_.reset();input_.reset();
    biosBanks_={{1,2}};biosMapped_=hasBios();memoryControl_=hasBios()?0x00:0x08;paused_=false;
    // Direct boot skips the real BIOS, which normally programs R10 to FF.
    // Reproduce that inherited line-counter state for loaded media only.
    // Keep physical BIOS power-on and bare VDP reset distinct; software can
    // still program R10=0 for per-line IRQs and status reads clear the latch.
    if(!hasBios() && (hasRom() || extraMediaPresent())){
        vdp_.regs[10]=0xff;vdp_.lineCounter=0xff;
    }
    // Direct boot with additional media attached: select one device, avoiding
    // simultaneous bus drivers. When present the actual BIOS probes port 3E.
    if(!hasBios() && extraMediaPresent())memoryControl_=hasMedia(MediaSlot::Card)?0xc8:hasRom()?0xa8:0x68;
    ioControl_=0xff;externalTh_.fill(true);segaScopeEye_=-1;rapidFireMask_=0;
    for(auto& gun:lightPhasers_){gun.x=gun.y=-1;gun.trigger=false;gun.sensorHigh=true;}
    for(auto& port:analog_){const auto device=port.device;port={};port.device=device;}
    pauseLatch_=false;manualIrq_=false;audioPhase_=0;audioIntegral_=0;audioQueue_.clear();audioOffset_=0;
}
Byte Machine::readMemory(Word a) const {
#ifdef CIPHERSMS_TEST_FLAT_BUS
    if(flatTestBus_)return flatTestBus_->ram[a];
#endif
    if(a>=0xC000){
        if(memoryControl_&0x10){
            if((!extraMediaPresent() || cartSelected()) && cartridge_.mapper==Mapper::Sega && cartridge_.control&0x10)return cartridge_.cartridgeRam[((cartridge_.control&4)?0:0x4000)+(a&0x3fff)];
            return 0xff;
        }
        return ram_[a&0x1fff];
    }
    if(biosMapped() && a<bios_.size()){
        // Real 128 KiB internal ROMs (e.g. Hang-On and Alex Kidd) page
        // $8000-$BFFF. The 256 KiB built-in Sonic ROM also pages slot 1.
        // Preserve the linear overlay for small/otherwise unknown BIOS sizes.
        const bool bank128=bios_.size()==0x20000,bank256=bios_.size()==0x40000;
        if(a>=0x8000 && (bank128||bank256))
            return bios_[(std::size_t(biosBanks_[1])&((bios_.size()>>14)-1))*0x4000+(a&0x3fff)];
        if(a>=0x4000 && bank256)
            return bios_[(std::size_t(biosBanks_[0])&15)*0x4000+(a&0x3fff)];
        return bios_[a];
    }
    // Logical slot routing: BIOS first; card ahead of cart; expansion last.
    // Physical simultaneous-drive electrical contention is not simulated.
    if(cardSelected())return a<0x8000?card_[a&(card_.size()-1)]:0xff;
    if(!(memoryControl_&0x40) && hasRom())return cartridge_.read(a);
    if(expansionSelected())return (expansion_.size()&(expansion_.size()-1))==0?expansion_[a&(expansion_.size()-1)]:expansion_[a];
    return 0xff;
}
void Machine::writeMemory(Word a,Byte v){
#ifdef CIPHERSMS_TEST_FLAT_BUS
    if(flatTestBus_){flatTestBus_->ram[a]=v;return;}
#endif
    if(a>=0xC000){
        if(!(memoryControl_&0x10))ram_[a&0x1fff]=v;
        else if((!extraMediaPresent() || cartSelected()) && cartridge_.mapper==Mapper::Sega && cartridge_.control&0x10)cartridge_.cartridgeRam[((cartridge_.control&4)?0:0x4000)+(a&0x3fff)]=v;
        // SegaScope snoops the address/data bus, not the RAM contents.
        // Track the external adapter latch even with work RAM disabled.
        if(a>=0xfff8 && a<=0xfffb)segaScopeEye_=v&1;
        // Mapper register writes are latched even when RAM mirror is disabled.
        if(biosMapped()){
            if(a==0xFFFE && bios_.size()==0x40000)biosBanks_[0]=v&15;
            if(a==0xFFFF && (bios_.size()==0x20000 || bios_.size()==0x40000))
                biosBanks_[1]=Byte(v&((bios_.size()>>14)-1));
        }
        if(a>=0xFFFC && (!extraMediaPresent() || cartSelected()))cartridge_.writeMapper(a,v);
    }else if(!(memoryControl_&0x40) && !cardSelected())cartridge_.write(a,v);
}
Byte Machine::readPort(Word p){
#ifdef CIPHERSMS_TEST_FLAT_BUS
    if(flatTestBus_)return flatTestBus_->readPort?flatTestBus_->readPort(flatTestBus_->context,p):0xff;
#endif
    const Byte a=static_cast<Byte>(p);
    if((a&0xC0)==0x40)return (a&1)?vdp_.latchedHCounter:
        vdp_.verticalCounter(videoStandard==VideoStandard::PAL?313:262);
    if((a&0xC0)==0x80){
        const Byte result=(a&1)?vdp_.readStatus():vdp_.readData();
        refreshIrq();return result;
    }
    // The integrated 315-5297 FM decoder and Mark III FM unit select F2
    // explicitly, independently of the controller-port enable bit. Export
    // controller mirrors and external mod electrical conflicts remain separate.
    if(a==0xf2 && fm_.present()){
        if(fm_.mode()==FmMode::MarkIII)return Byte(0xf8|fm_.control());
        const auto lines=syncCounter();
        return Byte(fm_.control()|((lines>>4)&0x80)|((lines>>1)&0x40)|((lines<<2)&0x20));
    }
    if((a&0xC0)==0xC0){
        // 315-5297 integrated Japanese I/O ASIC fully decodes the joypad
        // port except for the documented C0/C1 mirrors of DC/DD.
        if(region_==Region::Japan && a!=0xc0 && a!=0xc1 && a!=0xdc && a!=0xdd)return 0xff;
        if(memoryControl_&0x04)return 0xff;
        if(!(a&1)){
            Byte value=Byte(controllerPins(0)|((controllerPins(1)&3)<<6));
            if(!(ioControl_&0x01)){if(ioControl_&0x10)value|=0x20;else value&=Byte(~0x20);}
            return value;
        }
        Byte value=Byte(0xe0 | (input_.resetPressed?0:0x10) | ((controllerPins(1)>>2)&15));
        if(!(ioControl_&0x04)){if(ioControl_&0x40)value|=0x08;else value&=Byte(~0x08);}
        // Japanese hardware reports zero on TH outputs irrespective of the
        // driven pin level; inputs still read the external peripheral line.
        for(unsigned port=0;port<2;++port){
            const bool output=!(ioControl_&(2u<<(port*2)));
            if(!thLevel(ioControl_,port) || (output && region_==Region::Japan))
                value&=Byte(~(0x40u<<port));
        }
        return value;
    }
    return 0xff;
}
void Machine::writePort(Word p,Byte v){
#ifdef CIPHERSMS_TEST_FLAT_BUS
    if(flatTestBus_){if(flatTestBus_->writePort)flatTestBus_->writePort(flatTestBus_->context,p,v);return;}
#endif
    const Byte a=static_cast<Byte>(p);
    if(fm_.present() && a>=0xf0 && a<=0xf2){fm_.write(a,v);return;}
    // The Japanese I/O ASIC has no low-address control-port mirrors.
    if((region_==Region::Japan ? a==0x3e : (a&0xc1)==0x00)){memoryControl_=v;refreshIrq();return;}
    if((region_==Region::Japan ? a==0x3f : (a&0xc1)==0x01)){
        const bool old1=thLevel(ioControl_,0),old2=thLevel(ioControl_,1);
        const Byte oldControl=ioControl_;
        ioControl_=v;
        // Software TH latch: SMS VDP Tester toggles driven-low to input/high.
        // Falling transitions on software-driven outputs do not latch. Preserve
        // the active-low optical/external sensor path when exposing an input.
        for(unsigned port=0;port<2;++port){
            const bool old=port?old2:old1,now=thLevel(v,port);
            const unsigned direction=2u<<(2*port);
            if((!old&&now)||(old&&!now&&(v&direction)&&!(oldControl&direction)))
                vdp_.latchedHCounter=vdp_.horizontalCounter();
        }
        if(old1!=thLevel(v,0))analogThTransition(0,thLevel(v,0));
        if(old2!=thLevel(v,1))analogThTransition(1,thLevel(v,1));
        return;
    }
    if((a&0xC0)==0x40){psg_.write(v);return;}
    if((a&0xC0)==0x80){if(a&1)vdp_.writeControl(v);else vdp_.writeData(v);refreshIrq();}
}
// Input pin level is independent of the output latch. External transitions
// only reach the VDP when that pin is actually configured as an input.
bool Machine::thLevel(Byte control,unsigned port)const{
    const unsigned shift=2*port;
    return control&(2u<<shift)?(externalTh_[port] && lightPhasers_[port].sensorHigh):bool(control&(0x20u<<shift));
}
void Machine::latchThEdges(bool oldA,bool oldB){
    if((oldA&&!thLevel(ioControl_,0))||(oldB&&!thLevel(ioControl_,1)))
        vdp_.latchedHCounter=vdp_.horizontalCounter();
}
bool Machine::setControllerTh(unsigned port,bool high){
    if(port>=externalTh_.size())return false;
    const bool oldA=thLevel(ioControl_,0),oldB=thLevel(ioControl_,1);
    externalTh_[port]=high;latchThEdges(oldA,oldB);return true;
}
unsigned Machine::syncCounter()const {
    // Real 315-5297 uses a 12-bit composite-sync pulse counter. The
    // existing line-clock approximation does not model the missing pulses
    // during vertical sync. Keep its phase free-running, derived from the
    // saved VDP counters, rather than reset at frame or input boundaries.
    const unsigned lines=videoStandard==VideoStandard::PAL?313u:262u;
    return unsigned((vdp_.frames*lines+vdp_.scanline)&0xfffu);
}
bool Machine::rapidFireGate(unsigned port,unsigned button)const {
    // Physical tests observe alternating states roughly once per frame,
    // corresponding to the 256-line half-period of counter bit 8.
    return region_!=Region::Japan || !(rapidFireMask_&(1u<<(port*2+button))) || !(syncCounter()&0x100u);
}
Byte Machine::controllerPins(unsigned port) const {
    const auto& gun=lightPhasers_[port];
    if(gun.enabled)return Byte(gun.trigger?0x2f:0x3f); // Only TL is connected.
    const auto& p=port?input_.player2:input_.player1;
    const auto& a=analog_[port];
    const Byte buttons=Byte((p.button1?0:0x10)|(p.button2?0:0x20));
    if(a.device==AnalogDevice::Paddle)return Byte((a.phase?a.position>>4:a.position&15)|(p.button1?0:0x10)|(a.phase?0x20:0));
    if(a.device==AnalogDevice::SportsRelative)return Byte(a.nibble|buttons);
    if(a.device==AnalogDevice::SportsAbsolute){
        switch(a.phase){
            case 0:return Byte(0x34|(p.button1?0:1)|(p.button2?0:2));
            case 1:return a.latchedX>>4;
            case 2:return Byte(0x10|(a.latchedX&15));
            case 3:return a.latchedY>>4;
            default:return Byte(0x10|(a.latchedY&15));
        }
    }
    // The internal rapid-fire circuit operates on held pad buttons, not
    // direction lines. Analog peripheral handshakes and optical triggers
    // are kept untouched until measured with the actual Japanese board.
    return Byte(0x3f & ~(unsigned(p.up)|(unsigned(p.down)<<1)|(unsigned(p.left)<<2)|
        (unsigned(p.right)<<3)|(unsigned(p.button1 && rapidFireGate(port,0))<<4)|
        (unsigned(p.button2 && rapidFireGate(port,1))<<5)));
}
bool Machine::setLightPhaser(unsigned port,bool enabled){
    if(port>=lightPhasers_.size())return false;
    const bool oldA=thLevel(ioControl_,0),oldB=thLevel(ioControl_,1);
    if(enabled)analog_[port]={};
    lightPhasers_[port]={enabled,-1,-1,false,true};latchThEdges(oldA,oldB);return true;
}
bool Machine::setLightPhaserAim(unsigned port,int x,int y,bool trigger){
    if(port>=lightPhasers_.size() || !lightPhasers_[port].enabled ||
       !((x==-1&&y==-1)||(x>=0&&x<Vdp::Width&&y>=0&&y<Vdp::MaxHeight)))return false;
    auto& gun=lightPhasers_[port];gun.x=x;gun.y=y;gun.trigger=trigger;
    if(x<0)gun.sensorHigh=true;
    return true;
}
bool Machine::setAnalogDevice(unsigned port,AnalogDevice device){
    if(port>=analog_.size()||static_cast<unsigned>(device)>3)return false;
    if(device!=AnalogDevice::None)setLightPhaser(port,false);
    analog_[port]={};analog_[port].device=device;return true;
}
bool Machine::setPaddlePosition(unsigned port,unsigned position){
    if(port>=analog_.size()||position>255||analog_[port].device!=AnalogDevice::Paddle)return false;
    analog_[port].position=Byte(position);return true;
}
bool Machine::moveSportsPad(unsigned port,int dx,int dy){
    if(port>=analog_.size())return false;
    auto& a=analog_[port];
    if(a.device!=AnalogDevice::SportsRelative&&a.device!=AnalogDevice::SportsAbsolute)return false;
    a.x=Byte(unsigned(a.x)+(a.device==AnalogDevice::SportsRelative?0u-unsigned(dx):unsigned(dx)));
    a.y=Byte(unsigned(a.y)+(a.device==AnalogDevice::SportsRelative?0u-unsigned(dy):unsigned(dy)));
    return true;
}
void Machine::analogThTransition(unsigned port,bool high){
    auto& a=analog_[port];if(a.device!=AnalogDevice::SportsRelative)return;
    if(high!=(a.phase%2==1))return;
    const auto freq=videoStandard==VideoStandard::PAL?3546893u:3579545u;
    if(a.phase==0){a.latchedX=a.x;a.latchedY=a.y;a.x=a.y=0;}
    const Byte axis=a.phase<2?a.latchedX:a.latchedY;
    a.pendingNibble=Byte(a.phase&1?axis&15:axis>>4);
    // Nominal response delay below documented software wait (80/40 us).
    a.delay=(freq*(a.phase==0?60ull:30ull)+999999)/1000000;
    a.phase=(a.phase+1)&3;a.idle=0;
}
void Machine::clockAnalog(int cycles){
    const unsigned freq=videoStandard==VideoStandard::PAL?3546893u:3579545u;
    for(auto& a:analog_){
        if(a.device==AnalogDevice::Paddle){
            // Paddle: 62.5 us per nibble (unchanged).
            const auto sum=std::uint64_t(a.clockPhase)+std::uint64_t(cycles)*16000;
            a.clockPhase=sum%freq;a.phase=Byte((a.phase+sum/freq)%2);
        }else if(a.device==AnalogDevice::SportsAbsolute){
            // Japanese Sports Pad logic-analyzer measurements: TL/TR button
            // marker ~50 us, X-high ~38, X-low ~50, Y-high ~38, Y-low ~50.
            // https://www.smspower.org/forums/17435-JPSportsPad
            // Export absolute-mode capture ~238 us per group (variance):
            // https://www.smspower.org/forums/20657-SportsPadInvestigation
            // Explicit host-selected absolute mode retains the common JP-like
            // timing profile; do not infer controller model from console region.
            // clockPhase is the same normalized within-symbol fraction (<freq)
            // as v15 saves. Convert the residual fractional T-state when rates
            // change, ensuring identical results for any device-clock slicing.
            constexpr unsigned rate[5]={20000,26316,20000,26316,20000};
            unsigned remaining=unsigned(cycles);
            while(remaining){
                const unsigned oldRate=rate[a.phase];
                const unsigned until=(freq-a.clockPhase+oldRate-1)/oldRate;
                const unsigned step=std::min(remaining,until);
                a.clockPhase+=step*oldRate;remaining-=step;
                if(a.clockPhase>=freq){
                    const unsigned residual=a.clockPhase-freq;
                    a.phase=Byte((a.phase+1)%5);
                    a.clockPhase=unsigned(std::uint64_t(residual)*rate[a.phase]/oldRate);
                    // Freeze a coherent X/Y pair for the complete four-nibble
                    // coordinate report, beginning just after the marker.
                    if(a.phase==1){a.latchedX=a.x;a.latchedY=a.y;}
                }
            }
        }else if(a.device==AnalogDevice::SportsRelative){
            if(a.delay){if(unsigned(cycles)>=a.delay){a.delay=0;a.nibble=a.pendingNibble;}else a.delay-=cycles;}
            const unsigned timeout=(freq+499)/500; // provisional 2 ms rearm
            a.idle=std::min<std::uint64_t>(timeout,std::uint64_t(a.idle)+cycles);
            if(a.idle==timeout)a.phase=0;
        }
    }
}
void Machine::clearInputs(){
    setPauseButton(false);input_.reset();setControllerTh(0,true);setControllerTh(1,true);
    for(auto& gun:lightPhasers_){gun.x=gun.y=-1;gun.trigger=false;gun.sensorHigh=true;}
    for(auto& a:analog_)if(a.device==AnalogDevice::SportsRelative)a.x=a.y=0;
}
void Machine::clockVideoAndPhasers(int cycles,int totalLines){
    // Avoid per-T-state overhead entirely when ordinary controllers are used.
    if(!lightPhasers_[0].enabled&&!lightPhasers_[1].enabled){vdp_.clock(cycles,totalLines);return;}
    // Provisional optical model: a circular aperture, luma threshold, and
    // same pixel event times as the existing Mode 4 raster. No trigger gate:
    // real photodiodes respond to light independently of the trigger.
    constexpr int radius=8;
    for(int tick=0;tick<cycles;++tick){
        const int line=vdp_.scanline;
        const int cycle=vdp_.scanlineCycles+1;
        const bool visible=line<vdp_.activeHeight()&&(vdp_.regs[0]&4)&&cycle>=Vdp::RasterFirstCycle&&cycle<=Vdp::RasterLastCycle;
        const bool oldA=thLevel(ioControl_,0),oldB=thLevel(ioControl_,1);
        vdp_.clock(1,totalLines);
        for(auto& gun:lightPhasers_){
            if(!gun.enabled)continue;
            gun.sensorHigh=true;
            if(!visible||gun.x<0||gun.y<0)continue;
            const int dy=line-gun.y;
            if(dy*dy>radius*radius)continue;
            // For floor(2*x/3) = n, x is in [ceil(3*n/2), ceil(3*(n+1)/2)).
            const int n=cycle-Vdp::RasterFirstCycle,first=(3*n+1)/2,last=std::min(Vdp::Width,(3*(n+1)+1)/2);
            for(int x=first;x<last;++x){
                const int dx=x-gun.x;
                if(dx*dx+dy*dy>radius*radius)continue;
                const auto rgb=vdp_.framebuffer[line*Vdp::Width+x];
                const unsigned r=(rgb>>16)&255,g=(rgb>>8)&255,b=rgb&255;
                if(77*r+150*g+29*b>=128*256u){gun.sensorHigh=false;break;}
            }
        }
        latchThEdges(oldA,oldB);
    }
}
void Machine::refreshIrq(){cpu_.irqPending=manualIrq_||vdp_.irqAsserted();}
void Machine::setPauseButton(bool pressed){
    if(pressed && !pauseLatch_)requestNmi();
    pauseLatch_=pressed;
    input_.pausePressed=pressed;
}
void Machine::clockDevices(int cycles){
    if(cycles<=0)return;
    if(analog_[0].device!=AnalogDevice::None||analog_[1].device!=AnalogDevice::None)clockAnalog(cycles);
    clockVideoAndPhasers(cycles,videoStandard==VideoStandard::PAL?313:262);
    refreshIrq();
    const std::uint64_t freq=videoStandard==VideoStandard::PAL?3546893u:3579545u;
    // Integrate the piecewise-constant PSG waveform between divider ticks.
    // One CPU T-state is 44100 fractional units; a PCM window is freq units.
    // Split the contribution exactly at the fractional sample boundary, even
    // when it occurs within a T-state. A PSG edge changes the *next* interval.
    // Offset-binary accumulation avoids signed overflow / implementation-defined
    // state serialization. At 3.58 MHz the sum is below 2^38.
    int left=cycles;
    while(left>0){
        const int slice=fm_.present()?std::min({left,16-psg_.divider,fm_.clocksToEdge()}):std::min(left,16-psg_.divider);
        const int mixed=(fm_.psgAudible()?int((audioMask_&15)==15?psg_.sample():psg_.sampleMasked(audioMask_)):0)+(fm_.fmAudible()&&(audioMask_&16)?int(fm_.sample()):0);
        const auto amplitude=std::uint64_t(std::clamp(mixed,-32768,32767)+32768);
        const auto units=std::uint64_t(slice)*44100u;
        const auto remaining=freq-audioPhase_;
        if(units>=remaining){
            audioIntegral_+=amplitude*remaining;
            const auto pcm=int((audioIntegral_+freq/2)/freq)-32768;
            // The clock continues even with a full two-second host queue.
            if(audioAvailable()<88200u)audioQueue_.push_back(static_cast<std::int16_t>(pcm));
            audioPhase_=units-remaining;
            audioIntegral_=amplitude*audioPhase_;
        }else{
            audioPhase_+=units;
            audioIntegral_+=amplitude*units;
        }
        psg_.clock(slice);if(fm_.present())fm_.clock(slice);
        left-=slice;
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
