#pragma once
// Optional Linux SDL2 audio sink. Load only the stable public SDL2 queued-audio
// ABI at runtime, so no SDL2 development package is required for portable builds.
#include <cstdint>
#include <cstddef>
#include <stdexcept>
#include <string>
#ifdef CIPHERSMS_LIVE_AUDIO
#include <dlfcn.h>
#endif
class LiveAudio {
#ifdef CIPHERSMS_LIVE_AUDIO
    using Device=std::uint32_t;
    using Format=std::uint16_t;
    struct Spec {
        int freq;Format format;std::uint8_t channels,silence;
        std::uint16_t samples,padding;std::uint32_t size;
        void (*callback)(void*,std::uint8_t*,int);void* userdata;
    };
    void* library=nullptr;Device device=0;bool initialized=false;
    int (*init)(std::uint32_t)=nullptr;
    void (*quit)(std::uint32_t)=nullptr;
    const char* (*error)()=nullptr;
    Device (*open)(const char*,int,const Spec*,Spec*,int)=nullptr;
    void (*close)(Device)=nullptr;
    void (*pauseDevice)(Device,int)=nullptr;
    int (*queue)(Device,const void*,std::uint32_t)=nullptr;
    std::uint32_t (*queued)(Device)=nullptr;
    void (*clear)(Device)=nullptr;
    static constexpr std::uint32_t AudioInit=0x10;
    static constexpr unsigned MaxBytes=44100*2/5; // 200ms queue ceiling
    template<class F> void resolve(F& target,const char* name){
        target=reinterpret_cast<F>(dlsym(library,name));
        if(!target)throw std::runtime_error(std::string("SDL2 audio ABI unavailable: ")+name);
    }
    void release() noexcept {
        if(device)close(device);device=0;
        if(initialized)quit(AudioInit);initialized=false;
        if(library)dlclose(library);library=nullptr;
    }
    std::string message(const char* prefix){const char* e=error?error():nullptr;return std::string(prefix)+(e?e:"");}
#endif
    std::uint64_t frames=0,droppedBytes=0;
public:
    explicit LiveAudio(bool enabled){
        if(!enabled)return;
#ifdef CIPHERSMS_LIVE_AUDIO
        try {
            library=dlopen("libSDL2-2.0.so.0",RTLD_NOW|RTLD_LOCAL);
            if(!library)throw std::runtime_error("Live audio requires the SDL2 runtime library (libsdl2-2.0-0)");
            resolve(init,"SDL_InitSubSystem");resolve(quit,"SDL_QuitSubSystem");resolve(error,"SDL_GetError");
            resolve(open,"SDL_OpenAudioDevice");resolve(close,"SDL_CloseAudioDevice");resolve(pauseDevice,"SDL_PauseAudioDevice");
            resolve(queue,"SDL_QueueAudio");resolve(queued,"SDL_GetQueuedAudioSize");resolve(clear,"SDL_ClearQueuedAudio");
            if(init(AudioInit)!=0)throw std::runtime_error(message("SDL2 audio initialization failed: "));
            initialized=true;
            const std::uint16_t endian=1;
            const Format native=*reinterpret_cast<const std::uint8_t*>(&endian)?0x8010:0x9010;
            Spec desired{},actual{};desired.freq=44100;desired.format=native;desired.channels=1;desired.samples=1024;
            device=open(nullptr,0,&desired,&actual,0);
            if(!device)throw std::runtime_error(message("SDL2 audio device failed: "));
            if(actual.freq!=desired.freq||actual.format!=desired.format||actual.channels!=desired.channels)throw std::runtime_error("SDL2 did not provide requested PCM format");
            pauseDevice(device,0);
        }catch(...){release();throw;}
#else
        throw std::runtime_error("Live audio not enabled for this portable build");
#endif
    }
    ~LiveAudio(){
#ifdef CIPHERSMS_LIVE_AUDIO
        release();
#endif
    }
    LiveAudio(const LiveAudio&)=delete;LiveAudio& operator=(const LiveAudio&)=delete;
    void append(const std::int16_t* data,std::size_t count){
#ifdef CIPHERSMS_LIVE_AUDIO
        if(!device||!count)return;
        const auto bytes=std::uint32_t(count*sizeof(*data));
        auto waiting=queued(device);
        // If host execution outpaces playback, drop stale queued audio
        // rather than accumulate unbounded latency. WAV captures remain exact.
        if(waiting+bytes>MaxBytes){droppedBytes+=waiting;clear(device);}
        if(bytes>MaxBytes){droppedBytes+=bytes-MaxBytes;data+=(bytes-MaxBytes)/sizeof(*data);count=MaxBytes/sizeof(*data);}
        if(queue(device,data,std::uint32_t(count*sizeof(*data)))!=0)throw std::runtime_error(message("SDL2 queue failed: "));
        frames+=count;
#else
        (void)data;(void)count;
#endif
    }
    void discard(){
#ifdef CIPHERSMS_LIVE_AUDIO
        if(device){droppedBytes+=queued(device);clear(device);}
#endif
    }
    std::uint64_t submittedSamples()const{return frames;}
    std::uint64_t discardedBytes()const{return droppedBytes;}
};
