#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>
#include "ciphersms/Fm.hpp"

namespace ciphersms {
using Byte=std::uint8_t;
using Word=std::uint16_t;

enum class MediaSlot : Byte { Card=0, Expansion=1 };
enum class Mapper : Byte { Sega=0, Codemasters=1, Korean=2, MSX=3, Nemesis=4, FourPak=5, Janggun=6, Linear=7 };
struct Cartridge {
    std::vector<Byte> rom;
    std::array<Byte,3> banks{{0,1,2}};
    std::array<Byte,3> unshiftedBanks{{0,1,2}};
    std::array<Byte,4> banks8{{2,3,4,5}};
    std::array<Byte,0x8000> cartridgeRam{};
    Byte control=0;
    Mapper mapper=Mapper::Sega;
    bool codemastersRamEnabled=false;
    bool load(const std::filesystem::path&,std::string&);
    void reset();
    Mapper detectedMapper() const;
    Byte read(Word) const;
    void write(Word,Byte);
    void writeMapper(Word,Byte);
    void setMapper(Mapper value){mapper=value;reset();}
    bool present() const {return !rom.empty();}
    struct RomPatch { Word address; Byte value; int compare; };
    std::vector<RomPatch> romPatches; // host-controlled; not serialized
    Byte patchRom(Word address, Byte original) const {
        for(const auto& p:romPatches) if(p.address==address && (p.compare<0 || p.compare==original)) return p.value;
        return original;
    }
    std::size_t bankCount() const;
};
struct Z80 {
    Word pc=0,sp=0xDFF0,ix=0,iy=0;
    Byte a=0,f=0,b=0,c=0,d=0,e=0,h=0,l=0;
    Byte aAlt=0,fAlt=0,bAlt=0,cAlt=0,dAlt=0,eAlt=0,hAlt=0,lAlt=0;
    Byte i=0,r=0;
    bool iff1=false,iff2=false,halted=false,irqPending=false,nmiPending=false,faulted=false;
    Byte interruptMode=0,eiDelay=0,lastOpcode=0;
    std::uint64_t tstates=0;
    Word wz=0; // undocumented MEMPTR latch
    bool q=false; // previous instruction updated flags through ALU
    bool pvIrqWindow=false; // NMOS LD A,I/R parity race (P latch)
    void reset(){*this=Z80{};}
};
enum class VdpModel : Byte { SMS1=0, SMS2=1 };
// The slot count is informed by measured SMS VRAM access bandwidth; the
// exact slot phase/arbitration is not verified. Opt-in until hardware-tested.
enum class VdpBusMode : Byte { Immediate=0, Experimental=1 };
struct Vdp {
    static constexpr int Width=256,Height=192,MaxHeight=240;
    // V-counter change is scanline cycle zero. Measured SMS sprite-collision
    // phase is 36 VDP dots later: 24 CPU T-states, then 2/3 T-state per dot.
    static constexpr int RasterFirstCycle=24, RasterLastCycle=RasterFirstCycle+(Width-1)*2/3;
    static constexpr int pixelCycle(int x){return RasterFirstCycle+x*2/3;}
    VdpModel model=VdpModel::SMS2;
    VdpBusMode busMode=VdpBusMode::Immediate;
    enum class AccessKind : Byte { None=0, Read=1, VramWrite=2, CramWrite=3 };
    struct PendingAccess {AccessKind kind=AccessKind::None; Word address=0; Byte value=0;};
    PendingAccess pendingAccess{};
    std::uint64_t busOverruns=0;
    void requestAccess(AccessKind kind,Word addr,Byte value=0);
    void commitAccess();
    int nextAccessCycle() const;

    std::array<Byte,0x4000> vram{};
    std::array<Byte,32> cram{};
    std::array<Byte,16> regs{};
    std::array<std::uint32_t,Width*MaxHeight> framebuffer{};
    Word address=0;
    Byte status=0,readBuffer=0,firstControl=0,code=0;
    bool pendingControl=false;
    int scanline=0,scanlineCycles=0;
    Byte lineCounter=0;
    Byte latchedVScroll=0,latchedHScroll=0,latchedHCounter=0;
    bool lineIrqPending=false;
    bool frameIrqPending=false;
    std::uint64_t frames=0;
    // 315-5124 and 315-5246 revisions differ in name-table addressing,
    // sprite zoom and available display heights. Legacy modes remain partial.
    int activeHeight() const;
    bool isSms1() const {return model==VdpModel::SMS1;}
    bool irqAsserted() const;
    void clock(int cpuCycles,int totalLines);
    void renderScanline(int line);
    // Internal scanline raster path; hardware status is normally clocked
    // separately from pixel rendering to permit mid-line status polling.
    void renderMode4Pixels(int line,bool latchStatus);
    // Per-tile background shifter, serialized in state v2; legacy v1
    // snapshots reconstruct on next use.
    // A fetch freezes the name-table entry and four bitplanes for the
    // corresponding eight-pixel tile. Palette RAM is still live at output.
    struct BackgroundFetch {
        bool valid=false;
        int line=-1, tileColumn=-1;
        std::array<Byte,8> pixels{};
        Byte palette=0;
        bool priority=false;
    };
    BackgroundFetch backgroundFetch{};
    void fetchBackgroundTile(int line,int x);
    struct SpriteLineEntry {int xStart=0,tile=0,dy=0; std::array<Byte,8> pixels{};};
    void renderMode4Pixel(int line,int x,
        const std::array<SpriteLineEntry,8>& selected,int selectedCount);
    bool spriteOverflowAt(int line) const;
    // Transient SAT Y-search results for the currently displayed scanline.
    // State v2 stores these; legacy v1 snapshots reconstruct them.
    struct SpriteCandidate {Byte index=0; Byte row=0;};
    std::array<SpriteCandidate,8> spriteCandidates{};
    // Coarse X/tile/bitplane fetch latch for each displayed sprite row.
    // Captured at modeled sprite output start, not repeatedly every CPU
    // clock slice. Exact hardware VRAM bus fetch timing remains unresolved.
    std::array<SpriteLineEntry,8> spriteLineCache{};
    std::array<bool,8> spriteLineFetched{};
    void fetchSpriteAt(int i);
    int spriteLineCount=0;
    bool spriteLineValid=false;
    void fetchSpriteLine();
    int spriteCandidateCount=0;
    bool spriteCandidatesValid=false;
    void prepareSpriteLine(int line);
    void renderLegacyScanline(int line);
    Byte verticalCounter(int totalLines) const;
    Byte horizontalCounter() const;
    void reset();
    Byte readData();
    Byte readStatus();
    void writeData(Byte);
    void writeControl(Byte);
};
struct Psg {
    std::array<Word,4> tonePeriods{};
    std::array<Byte,4> volume{{15,15,15,15}};
    std::uint32_t noiseLfsr=0x8000;
    Byte latchedChannel=1;
    bool latchedVolume=true;
    std::array<int,4> counters{{1,1,1,1}};
    std::array<bool,4> wave{{true,true,true,true}};
    int divider=0;
    void clock(int cpuCycles);
    std::int16_t sample() const;
    std::int16_t sampleMasked(unsigned mask) const;
    // Single-ended, normalized PSG DAC code before analog output coupling.
    // 0..32768; independent of host PCM gain/polarity and board response.
    std::uint16_t rawDac(unsigned mask=15) const;
    void reset();
    void write(Byte);
};
struct PlayerInput {bool up=false,down=false,left=false,right=false,button1=false,button2=false;};
struct InputPorts {
    PlayerInput player1,player2;
    bool pausePressed=false,startPressed=false,resetPressed=false;
    void reset(){*this=InputPorts{};}
    Byte readPortA() const;
    Byte readPortB() const;
};
enum class VideoStandard {NTSC,PAL};
enum class Region : Byte { Export=0, Japan=1 };
enum class AnalogDevice : Byte { None=0, Paddle=1, SportsRelative=2, SportsAbsolute=3 };
class Machine {
public:
    void setAudioMask(unsigned mask) { audioMask_=mask; }
    unsigned audioMask() const { return audioMask_; }
    void setRomPatches(std::vector<Cartridge::RomPatch> patches) { cartridge_.romPatches=std::move(patches); }
#ifdef CIPHERSMS_TEST_FLAT_BUS
    // Test-only, unbanked 64 KiB CPU bus. The production shared library
    // and all public C ABI functions are built without this override.
    struct FlatBus {
        std::array<Byte,65536> ram{};
        void* context=nullptr;
        Byte (*readPort)(void*,Word)=nullptr;
        void (*writePort)(void*,Word,Byte)=nullptr;
    };
    void setFlatTestBus(FlatBus* bus){flatTestBus_=bus;}
#endif
    bool loadRom(const std::filesystem::path&,std::string&);
    bool loadBios(const std::filesystem::path&,std::string&);
    bool loadMedia(MediaSlot,const std::filesystem::path&,std::string&);
    bool hasMedia(MediaSlot) const;
    void ejectMedia(MediaSlot);
    void reset();
    void setVdpModel(VdpModel m){vdp_.model=m;reset();}
    VdpModel vdpModel()const{return vdp_.model;}
    void setVdpBusMode(VdpBusMode mode){if(vdp_.busMode!=mode){vdp_.busMode=mode;reset();}}
    VdpBusMode vdpBusMode()const{return vdp_.busMode;}
    void setRegion(Region r){if(region_!=r){region_=r;reset();}}
    Region region()const{return region_;}
    void setFmMode(FmMode m){if(fm_.mode()!=m){fm_.configure(m);reset();}}
    FmMode fmMode()const{return fm_.mode();}
    const FmChip& fm()const{return fm_;}
    // Built-in Japanese SMS rapid-fire selector, two bits per player (TL/TR).
    // Counter remains free-running regardless of enabled buttons.
    bool setRapidFireMask(unsigned mask){if(mask>15 || (mask && region_!=Region::Japan))return false;rapidFireMask_=Byte(mask);return true;}
    unsigned rapidFireMask()const{return rapidFireMask_;}
    bool rapidFireLed()const{return !rapidFireMask_ || !(syncCounter()&0x800);}
    bool setControllerTh(unsigned port,bool high);
    bool setLightPhaser(unsigned port,bool enabled);
    bool setAnalogDevice(unsigned port,AnalogDevice device);
    bool setPaddlePosition(unsigned port,unsigned position);
    bool moveSportsPad(unsigned port,int dx,int dy);
    bool setLightPhaserAim(unsigned port,int x,int y,bool trigger);
    // -1 = no observed write since reset; 0 = right open, 1 = left open.
    int segaScopeEye() const {return segaScopeEye_;}
    // CP07: portable, checked machine-state serialization. Not an ABI break.
    std::vector<Byte> saveState() const;
    bool loadState(const Byte* data,std::size_t size,std::string& error);
    void setPaused(bool value){paused_=value;}
    bool paused() const {return paused_;}
    bool hasRom() const {return cartridge_.present();}
    bool hasBios() const {return !bios_.empty();}
    void setMapper(Mapper mapper){mapperAuto_=false;cartridge_.setMapper(mapper);reset();}
    void setMapperAutomatic(){mapperAuto_=true;cartridge_.setMapper(cartridge_.detectedMapper());reset();}
    Mapper mapper()const{return cartridge_.mapper;}
    std::size_t sramSize()const{return cartridge_.cartridgeRam.size();}
    const std::array<Byte,0x8000>& sram()const{return cartridge_.cartridgeRam;}
    void loadSram(const Byte* data,std::size_t size);
    // Preliminary execution path. This is not a guarantee of game compatibility.
    bool supportsExecution() const {return hasRom() || hasBios() || hasMedia(MediaSlot::Card) || hasMedia(MediaSlot::Expansion);}
    bool runFrame();
    // Interleaved CPU/VDP/PSG clock; generates 44100 Hz mono signed PCM.
    void clockDevices(int cpuCycles);
    std::size_t readAudio(std::int16_t* dst,std::size_t capacity);
    std::size_t audioAvailable() const {return audioQueue_.size()-audioOffset_;}
    std::uint64_t frameCount() const {return vdp_.frames;}
    // Execute a single CPU instruction, useful for development and conformance tests.
    // Returns elapsed T-states; negative if paused/faulted.
    int stepCpu();
    void requestIrq(){manualIrq_=true;refreshIrq();}
    void clearIrq(){manualIrq_=false;refreshIrq();}
    void requestNmi(){cpu_.nmiPending=true;}
    Byte readMemory(Word) const;
    void writeMemory(Word,Byte);
    Byte readPort(Word);
    void writePort(Word,Byte);
    // CP14: optional, C++-internal, non-serialized trace of CPU I/O bus events.
    // This does NOT change the versioned public C ABI. Observers are intended
    // for conformance tests; they must outlive their registration.
    using PortBusObserver=void(*)(void*,Word,bool,std::uint64_t,int);
    void setPortBusObserver(PortBusObserver observer,void* context){
        portBusObserver_=observer;portBusContext_=context;
    }
    void tracePortBus(Word address,bool isWrite,std::uint64_t tstate){
        if(portBusObserver_)portBusObserver_(portBusContext_,address,isWrite,tstate,vdp_.scanlineCycles);
    }
    // CPU memory transactions at modeled machine-cycle boundaries. M1 includes
    // refresh in its four T-states; this trace is not a pin-level waveform.
    enum class MemoryBusKind : Byte { Opcode, Read, Write };
    using MemoryBusObserver=void(*)(void*,Word,Byte,MemoryBusKind,std::uint64_t,int);
    void setMemoryBusObserver(MemoryBusObserver observer,void* context){memoryBusObserver_=observer;memoryBusContext_=context;}
    void traceMemoryBus(Word address,Byte value,MemoryBusKind kind,std::uint64_t tstate){
        if(memoryBusObserver_)memoryBusObserver_(memoryBusContext_,address,value,kind,tstate,vdp_.scanlineCycles);
    }
    // Separate trace for M1 refresh at modeled cycle end, not pin-level timing.
    enum class RefreshKind : Byte { Opcode, Halt, Nmi, Irq };
    using RefreshObserver=void(*)(void*,Word,RefreshKind,std::uint64_t,int);
    void setRefreshObserver(RefreshObserver observer,void* context){refreshObserver_=observer;refreshContext_=context;}
    void traceRefresh(Word address,RefreshKind kind,std::uint64_t tstate){
        if(refreshObserver_)refreshObserver_(refreshContext_,address,kind,tstate,vdp_.scanlineCycles);
    }
    void setBiosMapped(bool value){biosMapped_=value && hasBios();}
    void setPauseButton(bool pressed);
    void clearInputs();
    void refreshIrq();
    bool biosMapped() const {return biosMapped_ && !(memoryControl_&0x08);}
    VideoStandard videoStandard=VideoStandard::NTSC;
    const Cartridge& cartridge() const{return cartridge_;}
    const Z80& cpu() const{return cpu_;}
    Vdp& vdp(){return vdp_;}
    const Vdp& vdp() const{return vdp_;}
    Psg& psg(){return psg_;}
    InputPorts& input(){return input_;}
    Byte memoryControl() const {return memoryControl_;}
private:
#ifdef CIPHERSMS_TEST_FLAT_BUS
    FlatBus* flatTestBus_=nullptr;
#endif
    unsigned audioMask_=31; // host-only audition; oscillators always advance
    Cartridge cartridge_;
    std::vector<Byte> bios_,card_,expansion_;
    // Documented built-in ROM layouts: 128 KiB slot 2; 256 KiB slots 1/2.
    // Separate latches from the cartridge mapper, selected by BIOS enable.
    std::array<Byte,2> biosBanks_{{1,2}};
    bool cardSelected() const {return !(memoryControl_&0x20) && !card_.empty();}
    bool cartSelected() const {return !(memoryControl_&0x40) && !cardSelected() && hasRom();}
    bool expansionSelected() const {return !(memoryControl_&0x80) && !cardSelected() && !cartSelected() && !expansion_.empty();}
    bool extraMediaPresent() const {return !card_.empty() || !expansion_.empty();}
    std::array<Byte,0x2000> ram_{};
    Z80 cpu_;
    Vdp vdp_;
    Psg psg_;
    FmChip fm_;
    InputPorts input_;
    bool paused_=false,biosMapped_=false;
    bool mapperAuto_=true;
    Byte memoryControl_=0;
    Byte ioControl_=0xFF;
    Region region_=Region::Export;
    Byte rapidFireMask_=0;
    unsigned syncCounter()const;
    bool rapidFireGate(unsigned port,unsigned button)const;
    std::array<bool,2> externalTh_{{true,true}};
    struct LightPhaser {bool enabled=false;int x=-1,y=-1;bool trigger=false;bool sensorHigh=true;};
    std::array<LightPhaser,2> lightPhasers_{};
    struct AnalogPort {
        AnalogDevice device=AnalogDevice::None;
        Byte position=128,x=0,y=0,latchedX=0,latchedY=0;
        Byte phase=0,nibble=15,pendingNibble=15;
        std::uint32_t clockPhase=0,delay=0,idle=0;
    };
    std::array<AnalogPort,2> analog_{};
    void clockAnalog(int cycles);
    void analogThTransition(unsigned port,bool high);
    int segaScopeEye_=-1;
    void clockVideoAndPhasers(int cycles,int totalLines);
    Byte controllerPins(unsigned port) const;
    bool thLevel(Byte control,unsigned port)const;
    void latchThEdges(bool oldA,bool oldB);
    bool pauseLatch_=false;
    bool manualIrq_=false;
    PortBusObserver portBusObserver_=nullptr;
    void* portBusContext_=nullptr;
    MemoryBusObserver memoryBusObserver_=nullptr;
    void* memoryBusContext_=nullptr;
    RefreshObserver refreshObserver_=nullptr;
    void* refreshContext_=nullptr;
    // Device time is advanced by each executed Z80 instruction.
    std::uint64_t audioPhase_=0;
    // Weighted sum of offset-binary PCM over the unfinished sample window.
    std::uint64_t audioIntegral_=0;
    std::vector<std::int16_t> audioQueue_;
    std::size_t audioOffset_=0;
};
} // namespace ciphersms
