#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace ciphersms {
using Byte=std::uint8_t;
using Word=std::uint16_t;

enum class Mapper : Byte { Sega=0, Codemasters=1, Korean=2, MSX=3, Nemesis=4 };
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
    Byte read(Word) const;
    void write(Word,Byte);
    void writeMapper(Word,Byte);
    void setMapper(Mapper value){mapper=value;reset();}
    bool present() const {return !rom.empty();}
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
    void reset(){*this=Z80{};}
};
struct Vdp {
    static constexpr int Width=256,Height=192,MaxHeight=240;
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
    std::uint64_t frames=0;
    // Standard 256x192 Mode 4 is implemented; legacy and extended modes are pending.
    // Active dimensions are computed from mode-control registers; standard 192
    // remains the default. Extended 224/240 modes model SMS2-class hardware.
    int activeHeight() const;
    bool irqAsserted() const;
    void clock(int cpuCycles,int totalLines);
    void renderScanline(int line);
    // Internal scanline raster path; hardware status is normally clocked
    // separately from pixel rendering to permit mid-line status polling.
    void renderMode4Pixels(int line,bool latchStatus);
    // Per-tile background shifter. This is *transient*, not part of the v1
    // portable machine-state layout; a legacy save reconstructs on next use.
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
    // These are intentionally outside the portable v1 save-state schema.
    struct SpriteCandidate {Byte index=0; Byte row=0;};
    std::array<SpriteCandidate,8> spriteCandidates{};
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
    std::array<Byte,4> volume{};
    std::uint32_t noiseLfsr=0x8000;
    Byte latchedChannel=0;
    bool latchedVolume=false;
    std::array<int,4> counters{{1,1,1,1}};
    std::array<bool,4> wave{{true,true,true,true}};
    int divider=0;
    void clock(int cpuCycles);
    std::int16_t sample() const;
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
class Machine {
public:
    bool loadRom(const std::filesystem::path&,std::string&);
    bool loadBios(const std::filesystem::path&,std::string&);
    void reset();
    // CP07: portable, checked machine-state serialization. Not an ABI break.
    std::vector<Byte> saveState() const;
    bool loadState(const Byte* data,std::size_t size,std::string& error);
    void setPaused(bool value){paused_=value;}
    bool paused() const {return paused_;}
    bool hasRom() const {return cartridge_.present();}
    bool hasBios() const {return !bios_.empty();}
    void setMapper(Mapper mapper){cartridge_.setMapper(mapper);reset();}
    Mapper mapper()const{return cartridge_.mapper;}
    std::size_t sramSize()const{return cartridge_.cartridgeRam.size();}
    const std::array<Byte,0x8000>& sram()const{return cartridge_.cartridgeRam;}
    void loadSram(const Byte* data,std::size_t size);
    // Preliminary execution path. This is not a guarantee of game compatibility.
    bool supportsExecution() const {return hasRom() || hasBios();}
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
    void setBiosMapped(bool value){biosMapped_=value && hasBios();}
    void setPauseButton(bool pressed);
    void clearInputs(){setPauseButton(false);input_.reset();}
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
    Cartridge cartridge_;
    std::vector<Byte> bios_;
    std::array<Byte,0x2000> ram_{};
    Z80 cpu_;
    Vdp vdp_;
    Psg psg_;
    InputPorts input_;
    bool paused_=false,biosMapped_=false;
    Byte memoryControl_=0;
    Byte ioControl_=0xFF;
    bool pauseLatch_=false;
    bool manualIrq_=false;
    PortBusObserver portBusObserver_=nullptr;
    void* portBusContext_=nullptr;
    // Device time is advanced by each executed Z80 instruction.
    std::uint64_t audioPhase_=0;
    std::vector<std::int16_t> audioQueue_;
    std::size_t audioOffset_=0;
};
} // namespace ciphersms
