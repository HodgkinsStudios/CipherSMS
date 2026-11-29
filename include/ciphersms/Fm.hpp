#pragma once
#include <cstdint>
#include <cstddef>
#include <memory>
#include <vector>
struct __OPLL;
namespace ciphersms {
enum class FmMode : std::uint8_t { Off=0, Japanese=1, MarkIII=2 };
class FmChip {
public:
    FmChip()=default; FmChip(const FmChip&); FmChip& operator=(const FmChip&);
    FmChip(FmChip&&) noexcept; FmChip& operator=(FmChip&&) noexcept;
    FmMode mode() const noexcept {return mode_;}
    bool present() const noexcept {return bool(chip_);}
    void configure(FmMode);
    void reset() noexcept;
    void write(std::uint8_t port,std::uint8_t value) noexcept;
    std::uint8_t control() const noexcept {return control_;}
    bool psgAudible() const noexcept {return mode_==FmMode::Off || control_==0 || (mode_==FmMode::Japanese && control_==3);}
    bool fmAudible() const noexcept {return present() && (control_&1);}
    int clocksToEdge() const noexcept {return 72-divider_;}
    void clock(int cycles) noexcept;
    std::int16_t sample() const noexcept {return sample_;}
    std::uint8_t reg(unsigned i) const noexcept;
    std::vector<std::uint8_t> save() const;
    bool load(const std::uint8_t* bytes,std::size_t size);
private:
    struct Delete {void operator()(__OPLL*) const noexcept;}; using Ptr=std::unique_ptr<__OPLL,Delete>;
    static Ptr makeChip(); Ptr chip_; FmMode mode_=FmMode::Off; std::uint8_t control_=0; int divider_=0; std::int16_t sample_=0;
};
}
