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
    w.put(c.tstates,8);
    const auto& v=vdp_;
    w.array(v.vram);w.array(v.cram);w.array(v.regs);
    for(std::uint32_t pixel:v.framebuffer)w.put(pixel,4);
    w.put(v.address,2);
    for(Byte field:{v.status,v.readBuffer,v.firstControl,v.code})w.put(field);
    w.put(v.pendingControl);w.put(std::uint32_t(v.scanline),4);
    w.put(std::uint32_t(v.scanlineCycles),4);
    for(Byte field:{v.lineCounter,v.latchedVScroll,v.latchedHScroll,v.latchedHCounter})w.put(field);
    w.put(v.lineIrqPending);w.put(v.frames,8);
    const auto& p=psg_;
    for(Word t:p.tonePeriods)w.put(t,2);
    w.array(p.volume);w.put(p.noiseLfsr,4);w.put(p.latchedChannel);w.put(p.latchedVolume);
    for(int cnt:p.counters)w.put(std::uint32_t(cnt),4);
    for(bool wave:p.wave)w.put(wave);
    w.put(std::uint32_t(p.divider),4);
    w.put(flags(input_.player1));w.put(flags(input_.player2));
    for(bool b:{input_.pausePressed,input_.startPressed,input_.resetPressed})w.put(b);
    w.put(audioPhase_,8);
    // Store only unread samples. The offset is an implementation detail.
    const std::size_t count=audioAvailable();
    w.put(count,4);
    for(std::size_t i=audioOffset_;i<audioQueue_.size();++i)w.put(std::uint16_t(audioQueue_[i]),2);
    Writer result;
    for(Byte b:magic)result.put(b);
    result.put(1,4);result.put(w.bytes.size(),4);
    result.put(hash32(w.bytes.data(),w.bytes.size()),4);
    result.bytes.insert(result.bytes.end(),w.bytes.begin(),w.bytes.end());
    return result.bytes;
}
bool Machine::loadState(const Byte* data,std::size_t size,std::string& error){
    if(!data || size<20 || size>1024*1024){error="Invalid machine state length";return false;}
    try {
        Reader header{data,size};
        for(Byte byte:magic)if(header.get()!=byte)throw std::runtime_error("Invalid state magic");
        if(header.get(4)!=1)throw std::runtime_error("Unsupported state version");
        const auto expected=header.get(4);
        const auto checksum=header.get(4);
        if(expected!=size-20 || hash32(data+20,size-20)!=checksum)
            throw std::runtime_error("State length/checksum mismatch");
        Reader r{data+20,size-20};
        if(r.get(8)!=hash64(cartridge_.rom)||r.get(8)!=hash64(bios_))
            throw std::runtime_error("ROM or BIOS identity mismatch");
        const Byte mapper=Byte(r.get()),standard=Byte(r.get());
        if(mapper>4 || mapper!=static_cast<Byte>(cartridge_.mapper) || standard>1)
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
        c.tstates=r.get(8);
        auto& v=pending.vdp_;
        r.array(v.vram);r.array(v.cram);r.array(v.regs);
        for(auto& pixel:v.framebuffer)pixel=std::uint32_t(r.get(4));
        v.address=Word(r.get(2));
        for(Byte* field:{&v.status,&v.readBuffer,&v.firstControl,&v.code})*field=Byte(r.get());
        v.pendingControl=r.boolean();v.scanline=int(r.get(4));v.scanlineCycles=int(r.get(4));
        for(Byte* field:{&v.lineCounter,&v.latchedVScroll,&v.latchedHScroll,&v.latchedHCounter})*field=Byte(r.get());
        v.lineIrqPending=r.boolean();v.frames=r.get(8);
        // v1 carries the scanline/VRAM but no SAT line cache. Reconstruct at
        // the next clock call; existing state bytes remain unchanged.
        v.spriteCandidateCount=0;v.spriteCandidatesValid=false;
        v.backgroundFetch={};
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
        const std::size_t count=r.get(4);
        if(count>88200)throw std::runtime_error("Invalid buffered audio size");
        pending.audioQueue_.clear();pending.audioQueue_.reserve(count);
        for(std::size_t i=0;i<count;++i)pending.audioQueue_.push_back(std::int16_t(r.get(2)));
        pending.audioOffset_=0;
        r.end();
        const int totalLines=standard==static_cast<Byte>(VideoStandard::PAL)?313:262;
        const std::uint64_t freq=standard==static_cast<Byte>(VideoStandard::PAL)?3546893u:3579545u;
        if(v.scanline<0 || v.scanline>=totalLines || v.scanlineCycles<0 || v.scanlineCycles>=228 ||
           p.divider<0 || p.divider>=16 || pending.audioPhase_>=freq ||
           c.interruptMode>2 || c.eiDelay>2 || v.code>3 || v.address>=0x4000 ||
           p.latchedChannel>3 || p.noiseLfsr>0xffffu || p.tonePeriods[3]>7 ||
           std::any_of(p.tonePeriods.begin(),p.tonePeriods.end(),[](Word tone){return tone>1023;}) ||
           std::any_of(p.counters.begin(),p.counters.end(),[](int counter){return counter<0 || counter>1024;}))
            throw std::runtime_error("Invalid machine state registers");
        *this=std::move(pending);error.clear();return true;
    }catch(const std::exception& ex){error=ex.what();return false;}
}
} // namespace ciphersms
