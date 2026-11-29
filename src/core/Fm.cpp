#include "ciphersms/Fm.hpp"
#include "../../third_party/emu2413/emu2413.h"
#include <stdexcept>
#include <mutex>
#include <utility>
#include <type_traits>
extern "C" {
int16_t ciphersms_opll_native_tick(OPLL*);
int ciphersms_opll_wave_index(const OPLL_SLOT*);
void ciphersms_opll_set_wave(OPLL_SLOT*,unsigned);
}
namespace ciphersms {
namespace {
struct Writer {
    std::vector<uint8_t> b;
    template<class T> void put(T v){using U=std::make_unsigned_t<T>;auto u=static_cast<U>(v);for(unsigned i=0;i<sizeof(T);++i)b.push_back(uint8_t(u>>(i*8)));}
};
struct Reader {
    const uint8_t* p;size_t n,pos=0;
    template<class T> T get(){if(pos>n||sizeof(T)>n-pos)throw std::runtime_error("truncated FM state");uint64_t v=0;for(unsigned i=0;i<sizeof(T);++i)v|=uint64_t(p[pos++])<<(8*i);return static_cast<T>(v);}
    template<class T> void read(T& v){v=get<T>();}
};
void require(bool ok){if(!ok)throw std::runtime_error("invalid FM state");}
void rebind(OPLL& o){for(unsigned i=0;i<18;++i)o.slot[i].patch=&o.patch[o.patch_number[i/2]*2+(i&1)];}
}
void FmChip::Delete::operator()(__OPLL* p)const noexcept {if(p)OPLL_delete(p);}
FmChip::Ptr FmChip::makeChip(){static std::mutex mutex;std::lock_guard<std::mutex> lock(mutex);Ptr p(OPLL_new(3579545,49716));if(!p)throw std::bad_alloc();if(p->conv)throw std::runtime_error("unexpected FM resampler");return p;}
FmChip::FmChip(const FmChip& other):mode_(other.mode_),control_(other.control_),divider_(other.divider_),sample_(other.sample_){if(other.chip_){chip_=makeChip();*chip_=*other.chip_;rebind(*chip_);}}
FmChip& FmChip::operator=(const FmChip& other){if(this!=&other){FmChip copy(other);*this=std::move(copy);}return *this;}
FmChip::FmChip(FmChip&& other) noexcept {*this=std::move(other);}
FmChip& FmChip::operator=(FmChip&& other) noexcept {if(this!=&other){chip_=std::move(other.chip_);mode_=other.mode_;control_=other.control_;divider_=other.divider_;sample_=other.sample_;other.mode_=FmMode::Off;other.control_=0;other.divider_=0;other.sample_=0;}return *this;}
void FmChip::configure(FmMode mode){if(mode==mode_)return;if(unsigned(mode)>2)throw std::invalid_argument("invalid FM mode");Ptr p;if(mode!=FmMode::Off)p=makeChip();chip_=std::move(p);mode_=mode;reset();}
void FmChip::reset() noexcept {control_=0;divider_=0;sample_=0;if(chip_){OPLL_reset(chip_.get());OPLL_resetPatch(chip_.get(),0);}}
void FmChip::write(uint8_t port,uint8_t v) noexcept {if(!chip_)return;if(port==0xf0)OPLL_writeIO(chip_.get(),0,v&63);else if(port==0xf1)OPLL_writeIO(chip_.get(),1,v);else if(port==0xf2)control_=v&(mode_==FmMode::Japanese?3:1);}
void FmChip::clock(int cycles) noexcept {if(!chip_||cycles<=0)return;while(cycles>=72-divider_){cycles-=72-divider_;divider_=0;sample_=ciphersms_opll_native_tick(chip_.get());}divider_+=cycles;}
uint8_t FmChip::reg(unsigned i)const noexcept{return chip_&&i<64?chip_->reg[i]:0;}
std::vector<uint8_t> FmChip::save()const {
    Writer w;w.put(uint8_t(mode_));if(!chip_)return w.b;
    const auto& o=*chip_;w.put(control_);w.put(uint8_t(divider_));w.put(sample_);w.put(o.adr);
    for(auto x:o.reg)w.put(x);w.put(o.test_flag);w.put(o.slot_key_status);w.put(o.rhythm_mode);w.put(o.eg_counter);w.put(o.pm_phase);w.put(o.am_phase);w.put(o.lfo_am);w.put(o.noise);w.put(o.short_noise);
    for(auto x:o.patch_number)w.put(x);
    for(const auto& s:o.slot){w.put(s.type);for(auto x:s.output)w.put(x);w.put(uint8_t(ciphersms_opll_wave_index(&s)));w.put(s.pg_phase);w.put(s.pg_out);w.put(s.pg_keep);w.put(s.blk_fnum);w.put(s.fnum);w.put(s.blk);w.put(s.eg_state);w.put(s.volume);w.put(s.key_flag);w.put(s.sus_flag);w.put(s.tll);w.put(s.rks);w.put(s.eg_rate_h);w.put(s.eg_rate_l);w.put(s.eg_shift);w.put(s.eg_out);w.put(s.update_requests);}
    for(auto x:o.ch_out)w.put(x);for(auto x:o.mix_out)w.put(x);return w.b;
}
bool FmChip::load(const uint8_t* bytes,size_t size){
    try {require(bytes&&size);Reader r{bytes,size};const auto mode=r.get<uint8_t>();require(mode<=2);FmChip f;f.configure(static_cast<FmMode>(mode));if(!mode){require(r.pos==size);*this=std::move(f);return true;}
        auto& o=*f.chip_;r.read(f.control_);f.divider_=r.get<uint8_t>();r.read(f.sample_);r.read(o.adr);
        require(f.control_<=(mode==1?3:1)&&f.divider_<72&&o.adr<64);
        for(auto& x:o.reg)r.read(x);
        // Custom instrument values are derived from register bytes, never pointers.
        for(unsigned i=0;i<8;++i)OPLL_writeReg(&o,i,o.reg[i]);
        r.read(o.test_flag);r.read(o.slot_key_status);r.read(o.rhythm_mode);r.read(o.eg_counter);r.read(o.pm_phase);r.read(o.am_phase);r.read(o.lfo_am);r.read(o.noise);r.read(o.short_noise);
        require(o.test_flag==o.reg[15]&&o.slot_key_status<0x40000&&o.rhythm_mode==((o.reg[14]>>5)&1)&&o.am_phase>=0&&o.am_phase<14000&&o.lfo_am<=13&&o.noise>0&&o.noise<0x800000&&o.short_noise<=1);
        for(unsigned i=0;i<9;++i){r.read(o.patch_number[i]);require(o.patch_number[i]==(o.rhythm_mode&&i>=6?int(i+10):o.reg[0x30+i]>>4));}
        for(unsigned i=0;i<18;++i){auto& s=o.slot[i];r.read(s.type);for(auto& x:s.output)r.read(x);auto wave=r.get<uint8_t>();require(wave<2);ciphersms_opll_set_wave(&s,wave);r.read(s.pg_phase);r.read(s.pg_out);r.read(s.pg_keep);r.read(s.blk_fnum);r.read(s.fnum);r.read(s.blk);r.read(s.eg_state);r.read(s.volume);r.read(s.key_flag);r.read(s.sus_flag);r.read(s.tll);r.read(s.rks);r.read(s.eg_rate_h);r.read(s.eg_rate_l);r.read(s.eg_shift);r.read(s.eg_out);r.read(s.update_requests);
            require(s.type==(o.rhythm_mode&&i>=14?3:i%2)&&s.output[0]>=-4096&&s.output[0]<=4095&&s.output[1]>=-4096&&s.output[1]<=4095&&s.pg_phase<0x80000&&s.pg_out<1024&&s.pg_keep==unsigned(o.rhythm_mode&&(i==14||i==17))&&s.fnum<512&&s.blk<8&&s.blk_fnum==(s.blk*512+s.fnum)&&s.eg_state<=4&&s.volume>=0&&s.volume<=63&&s.key_flag<=1&&s.sus_flag<=1&&s.tll<=255&&s.rks<16&&s.eg_rate_h<16&&s.eg_rate_l<4&&s.eg_shift<=13&&s.eg_out<=127&&(s.update_requests<=15||s.update_requests==255));
        }
        rebind(o);for(auto& x:o.ch_out)r.read(x);for(auto& x:o.mix_out)r.read(x);require(r.pos==size&&f.sample_==o.mix_out[0]&&o.mix_out[1]==0);*this=std::move(f);return true;
    }catch(...){return false;}
}
}
