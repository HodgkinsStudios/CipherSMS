#include "ciphersms/Core.hpp"
#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <utility>
namespace ciphersms {
namespace {
struct Writer {
    std::vector<Byte> bytes;
    void put(std::uint64_t v,unsigned n=1){for(unsigned i=0;i<n;++i){bytes.push_back(Byte(v));v>>=8;}}
    template<typename A>void array(const A& a){for(const auto x:a)put(x);}
};
struct Reader {
    const Byte* data;std::size_t n,pos=0;
    std::uint64_t get(unsigned bytes=1){
        if(bytes>8 || pos>n || bytes>n-pos)throw std::runtime_error("Truncated machine state");
        std::uint64_t v=0;for(unsigned i=0;i<bytes;++i)v|=std::uint64_t(data[pos++])<<(8*i);
        return v;
    }
    template<typename A>void array(A& a){for(auto& x:a)x=static_cast<typename A::value_type>(get(sizeof(x)));}
    bool boolean(){const auto v=get();if(v>1)throw std::runtime_error("Invalid boolean in machine state");return v!=0;}
    void end()const{if(pos!=n)throw std::runtime_error("Unexpected machine state payload");}
};
std::uint32_t hash32(const Byte* bytes,std::size_t size){
    std::uint32_t x=2166136261u;
    for(std::size_t i=0;i<size;++i){x^=bytes[i];x*=16777619u;}return x;
}
std::uint64_t hash64(const std::vector<Byte>& data){
    std::uint64_t x=14695981039346656037ull;
    for(Byte b:data){x^=b;x*=1099511628211ull;}return x;
}
Byte flags(const PlayerInput& p){return Byte((p.up?1:0)|(p.down?2:0)|(p.left?4:0)|
 (p.right?8:0)|(p.button1?16:0)|(p.button2?32:0));}
void inputFromFlags(PlayerInput& p,Byte f){
    p.up=f&1;p.down=f&2;p.left=f&4;p.right=f&8;p.button1=f&16;p.button2=f&32;
}
constexpr Byte magic[8]={'C','S','M','S','S','T','0','1'};
}
std::vector<Byte> Machine::saveState() const {
    Writer w;
    // Cartridge identities prevent accidentally restoring against another game.
    w.put(hash64(cartridge_.rom),8);w.put(hash64(bios_),8);
    w.put(hash64(card_),8);w.put(hash64(expansion_),8);
    w.put(static_cast<Byte>(cartridge_.mapper));w.put(static_cast<Byte>(videoStandard));
    w.put(paused_);w.put(biosMapped_);w.put(memoryControl_);w.put(ioControl_);
    w.put(pauseLatch_);w.put(manualIrq_);
    w.array(ram_);w.array(cartridge_.cartridgeRam);
    w.array(cartridge_.banks);w.array(cartridge_.unshiftedBanks);w.array(cartridge_.banks8);
    w.put(cartridge_.control);w.put(cartridge_.codemastersRamEnabled);
    const auto& c=cpu_;
    for(Word v:{c.pc,c.sp,c.ix,c.iy})w.put(v,2);
    for(Byte v:{c.a,c.f,c.b,c.c,c.d,c.e,c.h,c.l,c.aAlt,c.fAlt,c.bAlt,c.cAlt,
                 c.dAlt,c.eAlt,c.hAlt,c.lAlt,c.i,c.r})w.put(v);
    for(bool v:{c.iff1,c.iff2,c.halted,c.irqPending,c.nmiPending,c.faulted})w.put(v);
    for(Byte v:{c.interruptMode,c.eiDelay,c.lastOpcode})w.put(v);
    w.put(c.tstates,8);w.put(c.wz,2);w.put(c.q);w.put(c.pvIrqWindow);
    const auto& v=vdp_;
    w.array(v.vram);w.array(v.cram);w.array(v.regs);
    for(std::uint32_t pixel:v.framebuffer)w.put(pixel,4);
    w.put(v.address,2);
    for(Byte field:{v.status,v.readBuffer,v.firstControl,v.code})w.put(field);
    w.put(v.pendingControl);w.put(std::uint32_t(v.scanline),4);
    w.put(std::uint32_t(v.scanlineCycles),4);
    for(Byte field:{v.lineCounter,v.latchedVScroll,v.latchedHScroll,v.latchedHCounter})w.put(field);
    w.put(v.lineIrqPending);w.put(v.frames,8);
    w.put(static_cast<Byte>(v.busMode));w.put(static_cast<Byte>(v.pendingAccess.kind));
    w.put(v.pendingAccess.address,2);w.put(v.pendingAccess.value);w.put(v.busOverruns,8);
    w.put(mapperAuto_);
    w.put(v.spriteCandidatesValid);w.put(v.spriteCandidateCount);
    for(const auto& item:v.spriteCandidates){w.put(item.index);w.put(item.row);}
    const auto& bg=v.backgroundFetch;
    w.put(bg.valid);w.put(bg.line+1,2);w.put(bg.tileColumn+1);
    w.array(bg.pixels);w.put(bg.palette);w.put(bg.priority);
    w.put(static_cast<Byte>(v.model));
    w.put(v.spriteLineValid);w.put(v.spriteLineCount);
    for(bool fetched:v.spriteLineFetched)w.put(fetched);
    for(const auto& item:v.spriteLineCache){
        w.put(std::uint32_t(item.xStart),4);w.put(item.tile,2);
        w.put(item.dy);w.array(item.pixels);
    }
    w.put(static_cast<Byte>(region_));
    for(bool high:externalTh_)w.put(high);
    w.put(rapidFireMask_);
    w.put(segaScopeEye_+1);
    for(const auto& gun:lightPhasers_){
        w.put(gun.enabled);w.put(gun.x+1,2);w.put(gun.y+1,2);
        w.put(gun.trigger);w.put(gun.sensorHigh);
    }
    for(const auto& a:analog_){
        for(Byte v:{static_cast<Byte>(a.device),a.position,a.x,a.y,a.latchedX,a.latchedY,a.phase,a.nibble,a.pendingNibble})w.put(v);
        w.put(a.clockPhase,4);w.put(a.delay,4);w.put(a.idle,4);
    }
    const auto fmState=fm_.save();w.put(fmState.size(),2);for(auto b:fmState)w.put(b);
    const auto& p=psg_;
    for(Word t:p.tonePeriods)w.put(t,2);
    w.array(p.volume);w.put(p.noiseLfsr,4);w.put(p.latchedChannel);w.put(p.latchedVolume);
    for(int cnt:p.counters)w.put(std::uint32_t(cnt),4);
    for(bool wave:p.wave)w.put(wave);
    w.put(std::uint32_t(p.divider),4);
    w.put(flags(input_.player1));w.put(flags(input_.player2));
    for(bool b:{input_.pausePressed,input_.startPressed,input_.resetPressed})w.put(b);
    w.put(audioPhase_,8);w.put(audioIntegral_,8);
    // Store only unread samples. The offset is an implementation detail.
    const std::size_t count=audioAvailable();
    w.put(count,4);
    for(std::size_t i=audioOffset_;i<audioQueue_.size();++i)w.put(std::uint16_t(audioQueue_[i]),2);
    w.array(biosBanks_);
    w.put(v.frameIrqPending);
    Writer result;
    for(Byte b:magic)result.put(b);
    result.put(15,4);result.put(w.bytes.size(),4);
    result.put(hash32(w.bytes.data(),w.bytes.size()),4);
    result.bytes.insert(result.bytes.end(),w.bytes.begin(),w.bytes.end());
    return result.bytes;
}
bool Machine::loadState(const Byte* data,std::size_t size,std::string& error){
    if(!data || size<20 || size>1024*1024){error="Invalid machine state length";return false;}
    try {
        Reader header{data,size};
        for(Byte byte:magic)if(header.get()!=byte)throw std::runtime_error("Invalid state magic");
        const auto version=header.get(4);
        if(version<1 || version>15)throw std::runtime_error("Unsupported state version");
        const auto expected=header.get(4);
        const auto checksum=header.get(4);
        if(expected!=size-20 || hash32(data+20,size-20)!=checksum)
            throw std::runtime_error("State length/checksum mismatch");
        Reader r{data+20,size-20};
        if(r.get(8)!=hash64(cartridge_.rom)||r.get(8)!=hash64(bios_))
            throw std::runtime_error("ROM or BIOS identity mismatch");
        if(version>=9){
            if(r.get(8)!=hash64(card_) || r.get(8)!=hash64(expansion_))throw std::runtime_error("Card or expansion identity mismatch");
        }else if(extraMediaPresent())throw std::runtime_error("Legacy state cannot identify card or expansion media");
        const Byte mapper=Byte(r.get()),standard=Byte(r.get());
        if(mapper>7 || mapper!=static_cast<Byte>(cartridge_.mapper) || standard>1)
            throw std::runtime_error("Incompatible cartridge mapper or video system");
        // Do not mutate the live machine until every byte is checked.
        Machine pending=*this;
        pending.videoStandard=static_cast<VideoStandard>(standard);
        pending.paused_=r.boolean();pending.biosMapped_=r.boolean();
        pending.memoryControl_=Byte(r.get());pending.ioControl_=Byte(r.get());
        pending.pauseLatch_=r.boolean();pending.manualIrq_=r.boolean();
        r.array(pending.ram_);r.array(pending.cartridge_.cartridgeRam);
        r.array(pending.cartridge_.banks);r.array(pending.cartridge_.unshiftedBanks);
        r.array(pending.cartridge_.banks8);
        pending.cartridge_.control=Byte(r.get());
        pending.cartridge_.codemastersRamEnabled=r.boolean();
        auto& c=pending.cpu_;
        for(Word* reg:{&c.pc,&c.sp,&c.ix,&c.iy})*reg=Word(r.get(2));
        for(Byte* reg:{&c.a,&c.f,&c.b,&c.c,&c.d,&c.e,&c.h,&c.l,&c.aAlt,&c.fAlt,&c.bAlt,&c.cAlt,
                       &c.dAlt,&c.eAlt,&c.hAlt,&c.lAlt,&c.i,&c.r})*reg=Byte(r.get());
        for(bool* f:{&c.iff1,&c.iff2,&c.halted,&c.irqPending,&c.nmiPending,&c.faulted})*f=r.boolean();
        c.interruptMode=Byte(r.get());c.eiDelay=Byte(r.get());c.lastOpcode=Byte(r.get());
        c.tstates=r.get(8);c.wz=version>=7?Word(r.get(2)):0;c.q=version>=7?r.boolean():false;c.pvIrqWindow=version>=11?r.boolean():false;
        auto& v=pending.vdp_;
        r.array(v.vram);r.array(v.cram);r.array(v.regs);
        for(auto& pixel:v.framebuffer)pixel=std::uint32_t(r.get(4));
        v.address=Word(r.get(2));
        for(Byte* field:{&v.status,&v.readBuffer,&v.firstControl,&v.code})*field=Byte(r.get());
        v.pendingControl=r.boolean();v.scanline=int(r.get(4));v.scanlineCycles=int(r.get(4));
        for(Byte* field:{&v.lineCounter,&v.latchedVScroll,&v.latchedHScroll,&v.latchedHCounter})*field=Byte(r.get());
        v.lineIrqPending=r.boolean();v.frames=r.get(8);
        v.busMode=VdpBusMode::Immediate;v.pendingAccess={};v.busOverruns=0;
        if(version>=13){
            const auto bus=r.get(),kind=r.get(),addr=r.get(2),value=r.get();
            v.busOverruns=r.get(8);
            if(bus>1 || kind>3 || addr>=0x4000 || (!bus && (kind||v.busOverruns)) ||
               (!kind && (addr||value)) || (kind==1 && value))throw std::runtime_error("Invalid VDP access state");
            v.busMode=static_cast<VdpBusMode>(bus);
            v.pendingAccess={static_cast<Vdp::AccessKind>(kind),Word(addr),Byte(value)};
        }
        // Legacy v1 has no SAT/background cache; v2 restores both.
        v.spriteCandidateCount=0;v.spriteCandidatesValid=false;v.spriteCandidates.fill({});
        v.backgroundFetch={};
        if(version>=2){
            pending.mapperAuto_=r.boolean();
            v.spriteCandidatesValid=r.boolean();v.spriteCandidateCount=int(r.get());
            if(v.spriteCandidateCount>8)throw std::runtime_error("Invalid sprite cache count");
            for(auto& item:v.spriteCandidates){
                item.index=Byte(r.get());item.row=Byte(r.get());
                if(item.index>=64 || item.row>=16)throw std::runtime_error("Invalid sprite cache entry");
            }
            auto& bg=v.backgroundFetch;
            bg.valid=r.boolean();bg.line=int(r.get(2))-1;bg.tileColumn=int(r.get())-1;
            r.array(bg.pixels);bg.palette=Byte(r.get());bg.priority=r.boolean();
            if(bg.line < -1 || bg.line>=Vdp::MaxHeight || bg.tileColumn < -1 || bg.tileColumn>=32 ||
               (bg.valid && (bg.line<0 || bg.tileColumn<0)) || (bg.palette!=0 && bg.palette!=16) ||
               std::any_of(bg.pixels.begin(),bg.pixels.end(),[](Byte px){return px>15;}))
                throw std::runtime_error("Invalid background fetch cache");
        }
        // v1/v2 snapshots predate selectable VDP revisions. Their rendering
        // used SMS2-class behavior, so retain that profile on old-state load.
        v.spriteLineValid=false;v.spriteLineCount=0;v.spriteLineCache.fill({});
        v.spriteLineFetched.fill(false);
        if(version>=3){
            const auto profile=r.get();
            if(profile>1)throw std::runtime_error("Invalid VDP model");
            v.model=static_cast<VdpModel>(profile);
            v.spriteLineValid=r.boolean();v.spriteLineCount=int(r.get());
            if(v.spriteLineCount>8)throw std::runtime_error("Invalid sprite line count");
            for(auto& fetched:v.spriteLineFetched)fetched=r.boolean();
            for(auto& sp:v.spriteLineCache){
                const std::uint32_t rawX=std::uint32_t(r.get(4));
                sp.xStart=static_cast<int>(static_cast<std::int32_t>(rawX));
                sp.tile=int(r.get(2));sp.dy=int(r.get());r.array(sp.pixels);
                if(sp.xStart<-8 || sp.xStart>512 || sp.tile>0x1ff || sp.dy>15 ||
                   std::any_of(sp.pixels.begin(),sp.pixels.end(),[](Byte pixel){return pixel>15;}))
                    throw std::runtime_error("Invalid sprite line cache");
            }
            if(v.spriteLineValid && !v.spriteCandidatesValid)
                throw std::runtime_error("Invalid sprite line cache state");
            for(int i=0;i<8;++i){
                if((v.spriteLineFetched[i] && (!v.spriteLineValid || i>=v.spriteLineCount)) ||
                   (v.spriteLineValid && i<v.spriteLineCount && !v.spriteLineFetched[i] &&
                    v.spriteLineCache[i].xStart!=512))
                    throw std::runtime_error("Invalid sprite fetch latch");
            }
        }else v.model=VdpModel::SMS2;
        pending.region_=Region::Export;pending.externalTh_.fill(true);
        if(version>=4){
            const auto region=r.get();
            if(region>1)throw std::runtime_error("Invalid region");
            pending.region_=static_cast<Region>(region);
            for(auto& high:pending.externalTh_)high=r.boolean();
        }
        pending.rapidFireMask_=version>=12?Byte(r.get()):0;
        if(pending.rapidFireMask_>15 || (pending.rapidFireMask_ && pending.region_!=Region::Japan))
            throw std::runtime_error("Invalid rapid-fire selector");
        pending.segaScopeEye_=-1;pending.lightPhasers_={};
        if(version>=5){
            const auto eye=r.get();if(eye>2)throw std::runtime_error("Invalid SegaScope latch");
            pending.segaScopeEye_=int(eye)-1;
            for(auto& gun:pending.lightPhasers_){
                gun.enabled=r.boolean();gun.x=int(r.get(2))-1;gun.y=int(r.get(2))-1;
                gun.trigger=r.boolean();gun.sensorHigh=r.boolean();
                if(!((gun.x==-1&&gun.y==-1)||(gun.x>=0&&gun.x<Vdp::Width&&gun.y>=0&&gun.y<Vdp::MaxHeight)) ||
                   (!gun.enabled&&(gun.x!=-1||gun.y!=-1||gun.trigger||!gun.sensorHigh)) ||
                   (gun.x==-1&&!gun.sensorHigh))throw std::runtime_error("Invalid Light Phaser state");
            }
        }
        pending.analog_={};
        if(version>=6){
            const unsigned freq=standard?3546893u:3579545u;
            for(unsigned port=0;port<2;++port){
                auto& a=pending.analog_[port];
                const auto device=r.get();if(device>3)throw std::runtime_error("Invalid analog peripheral");a.device=static_cast<AnalogDevice>(device);
                for(Byte* v:{&a.position,&a.x,&a.y,&a.latchedX,&a.latchedY,&a.phase,&a.nibble,&a.pendingNibble})*v=Byte(r.get());
                a.clockPhase=std::uint32_t(r.get(4));a.delay=std::uint32_t(r.get(4));a.idle=std::uint32_t(r.get(4));
                const unsigned phases=device==1?2:device==2?4:device==3?5:1;
                if(a.phase>=phases||a.nibble>15||a.pendingNibble>15||a.clockPhase>=freq||a.delay>216||a.idle>7160||
                   (device&&pending.lightPhasers_[port].enabled))throw std::runtime_error("Invalid analog peripheral state");
            }
        }
        if(version>=10){
            const auto length=r.get(2);
            if(!length||length>4096||length>r.n-r.pos||!pending.fm_.load(r.data+r.pos,length))throw std::runtime_error("Invalid FM chip state");
            r.pos+=length;
        }else pending.fm_.configure(FmMode::Off);
        auto& p=pending.psg_;
        for(auto& t:p.tonePeriods)t=Word(r.get(2));
        r.array(p.volume);p.noiseLfsr=std::uint32_t(r.get(4));
        p.latchedChannel=Byte(r.get());p.latchedVolume=r.boolean();
        for(auto& cnt:p.counters)cnt=int(r.get(4));
        for(auto& wave:p.wave)wave=r.boolean();
        p.divider=int(r.get(4));
        const Byte player1Flags=Byte(r.get());
        const Byte player2Flags=Byte(r.get());
        if((player1Flags|player2Flags)&0xc0)
            throw std::runtime_error("Invalid input flags in machine state");
        inputFromFlags(pending.input_.player1,player1Flags);
        inputFromFlags(pending.input_.player2,player2Flags);
        pending.input_.pausePressed=r.boolean();
        pending.input_.startPressed=r.boolean();
        pending.input_.resetPressed=r.boolean();
        pending.audioPhase_=r.get(8);
        // Prior point-sampling states have no waveform history for this window.
        pending.audioIntegral_=version>=8?r.get(8):0;
        const std::size_t count=r.get(4);
        if(count>88200)throw std::runtime_error("Invalid buffered audio size");
        pending.audioQueue_.clear();pending.audioQueue_.reserve(count);
        for(std::size_t i=0;i<count;++i)pending.audioQueue_.push_back(std::int16_t(r.get(2)));
        pending.audioOffset_=0;
        pending.biosBanks_={{1,2}}; // pre-v14 BIOS was always linear
        if(version>=14){
            r.array(pending.biosBanks_);
            const auto slot1=pending.biosBanks_[0],slot2=pending.biosBanks_[1];
            const auto length=pending.bios_.size();
            if((length==0x40000 ? slot1>15||slot2>15 : slot1!=1 || (length==0x20000 ? slot2>7 : slot2!=2)))
                throw std::runtime_error("Invalid BIOS bank state");
        }
        v.frameIrqPending=version>=15?r.boolean():bool(v.status&0x80);
        r.end();
        const int totalLines=standard==static_cast<Byte>(VideoStandard::PAL)?313:262;
        const std::uint64_t freq=standard==static_cast<Byte>(VideoStandard::PAL)?3546893u:3579545u;
        if(v.scanline<0 || v.scanline>=totalLines || v.scanlineCycles<0 || v.scanlineCycles>=228 ||
           p.divider<0 || p.divider>=16 || pending.audioPhase_>=freq ||
           (version>=8 && pending.audioIntegral_>pending.audioPhase_*65535u) ||
           c.interruptMode>2 || c.eiDelay>2 || v.code>3 || v.address>=0x4000 ||
           p.latchedChannel>3 || !p.noiseLfsr || p.noiseLfsr>0xffffu || p.tonePeriods[3]>7 ||
           std::any_of(p.volume.begin(),p.volume.end(),[](Byte volume){return volume>15;}) ||
           std::any_of(p.tonePeriods.begin(),p.tonePeriods.end(),[](Word tone){return tone>1023;}) ||
           std::any_of(p.counters.begin(),p.counters.end(),[](int counter){return counter<0 || counter>1024;}))
            throw std::runtime_error("Invalid machine state registers");
        if(version<8)pending.audioIntegral_=pending.audioPhase_*std::uint64_t(int(p.sample())+32768);
        *this=std::move(pending);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
} // namespace ciphersms
