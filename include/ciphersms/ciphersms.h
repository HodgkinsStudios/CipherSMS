#ifndef CIPHERSMS_C_API_H
#define CIPHERSMS_C_API_H
#include <stddef.h>
#include <stdint.h>
#if defined(_WIN32) && defined(CIPHERSMS_BUILD)
#define CIPHERSMS_API __declspec(dllexport)
#elif defined(_WIN32)
#define CIPHERSMS_API __declspec(dllimport)
#elif defined(__GNUC__)
#define CIPHERSMS_API __attribute__((visibility("default")))
#else
#define CIPHERSMS_API
#endif
#ifdef __cplusplus
extern "C" {
#endif
/* Public ABI v1: use opaque handles and fixed-width types, no C++ types across boundary. */
#define CIPHERSMS_ABI_VERSION 1u
#define CIPHERSMS_WIDTH 256u
#define CIPHERSMS_HEIGHT 192u
#define CIPHERSMS_MAX_HEIGHT 240u
typedef struct ciphersms_handle ciphersms_handle;
enum ciphersms_button {
    CIPHERSMS_UP=0,CIPHERSMS_DOWN,CIPHERSMS_LEFT,CIPHERSMS_RIGHT,
    CIPHERSMS_BUTTON1,CIPHERSMS_BUTTON2,CIPHERSMS_PAUSE,
    CIPHERSMS_P2_UP,CIPHERSMS_P2_DOWN,CIPHERSMS_P2_LEFT,CIPHERSMS_P2_RIGHT,
    CIPHERSMS_P2_BUTTON1,CIPHERSMS_P2_BUTTON2,CIPHERSMS_RESET
};
typedef struct ciphersms_cpu_state {
    uint16_t pc,sp,ix,iy;
    uint8_t a,f,b,c,d,e,h,l,iff1,iff2,halted,interrupt_mode,faulted;
    uint64_t tstates;
} ciphersms_cpu_state;
CIPHERSMS_API uint32_t ciphersms_abi_version(void);
CIPHERSMS_API ciphersms_handle* ciphersms_create(void);
CIPHERSMS_API void ciphersms_destroy(ciphersms_handle*);
CIPHERSMS_API int ciphersms_load_rom(ciphersms_handle*,const char* utf8_path,char* error,size_t error_len);
CIPHERSMS_API int ciphersms_load_bios(ciphersms_handle*,const char* utf8_path,char* error,size_t error_len);
CIPHERSMS_API void ciphersms_reset(ciphersms_handle*);
/* Runtime video-standard choice; 0=NTSC (262 lines), 1=PAL (313 lines).
   Changing standard resets CPU, VDP and PSG to avoid mixing timing domains.
   ROM, BIOS, mapper choice and cartridge SRAM are retained. */
enum ciphersms_video_standard { CIPHERSMS_NTSC=0, CIPHERSMS_PAL=1 };
CIPHERSMS_API int ciphersms_set_video_standard(ciphersms_handle*,int standard);
CIPHERSMS_API int ciphersms_get_video_standard(const ciphersms_handle*);
/* CP07 state format v1. ROM/BIOS bytes are not embedded; both must already
   be loaded. Returns zero on allocation failure / insufficient capacity.
   ciphersms_state_size() is the number of bytes required at the time of query.
   Reloading a state validates checksum, mapper, and ROM/BIOS fingerprint.
   Invalid input does not change the machine. */
CIPHERSMS_API size_t ciphersms_state_size(const ciphersms_handle*);
CIPHERSMS_API size_t ciphersms_save_state(const ciphersms_handle*,uint8_t* output,size_t capacity);
CIPHERSMS_API int ciphersms_load_state(ciphersms_handle*,const uint8_t* input,size_t size,char* error,size_t error_capacity);
/* Mapper choice is explicit to avoid misidentifying unknown ROMs.
   SEGA=0 (default), CODEMASTERS=1, KOREAN=2, MSX=3, NEMESIS=4.
   Selecting a mapper resets the machine and preserves loaded ROM/BIOS. */
enum ciphersms_mapper {CIPHERSMS_MAPPER_SEGA=0,CIPHERSMS_MAPPER_CODEMASTERS=1,CIPHERSMS_MAPPER_KOREAN=2,CIPHERSMS_MAPPER_MSX=3,CIPHERSMS_MAPPER_NEMESIS=4};
CIPHERSMS_API int ciphersms_set_mapper(ciphersms_handle*,int mapper);
CIPHERSMS_API int ciphersms_get_mapper(const ciphersms_handle*);
/* Explicit 32 KiB SRAM import/export: frontends own file persistence.
   Only call import with exactly ciphersms_sram_size() bytes. */
CIPHERSMS_API size_t ciphersms_sram_size(const ciphersms_handle*);
CIPHERSMS_API size_t ciphersms_copy_sram(const ciphersms_handle*,uint8_t* out,size_t capacity);
CIPHERSMS_API int ciphersms_import_sram(ciphersms_handle*,const uint8_t* data,size_t length);
CIPHERSMS_API void ciphersms_set_paused(ciphersms_handle*,int);
CIPHERSMS_API int ciphersms_get_paused(const ciphersms_handle*);
CIPHERSMS_API void ciphersms_set_button(ciphersms_handle*,int button,int pressed);
CIPHERSMS_API void ciphersms_clear_inputs(ciphersms_handle*);
CIPHERSMS_API int ciphersms_has_rom(const ciphersms_handle*);
CIPHERSMS_API int ciphersms_has_bios(const ciphersms_handle*);
CIPHERSMS_API int ciphersms_supports_playback(const ciphersms_handle*);
/* Preliminary frame execution / Mode 4 graphics / PSG audio. Compatibility unverified. */
CIPHERSMS_API int ciphersms_step_cpu(ciphersms_handle*);
CIPHERSMS_API int ciphersms_run_frame(ciphersms_handle*);
/* 44100 Hz mono signed 16-bit PCM. Consuming samples removes them from the queue. */
CIPHERSMS_API size_t ciphersms_audio_available(const ciphersms_handle*);
CIPHERSMS_API size_t ciphersms_read_audio(ciphersms_handle*,int16_t* output,size_t capacity);
CIPHERSMS_API uint64_t ciphersms_frame_count(const ciphersms_handle*);
CIPHERSMS_API uint8_t ciphersms_read_memory(const ciphersms_handle*,uint16_t address);
CIPHERSMS_API void ciphersms_write_memory(ciphersms_handle*,uint16_t address,uint8_t value);
CIPHERSMS_API uint8_t ciphersms_read_port(ciphersms_handle*,uint16_t port);
CIPHERSMS_API void ciphersms_write_port(ciphersms_handle*,uint16_t port,uint8_t value);
CIPHERSMS_API void ciphersms_request_irq(ciphersms_handle*);
CIPHERSMS_API void ciphersms_clear_irq(ciphersms_handle*);
CIPHERSMS_API void ciphersms_request_nmi(ciphersms_handle*);
CIPHERSMS_API void ciphersms_get_cpu_state(const ciphersms_handle*,ciphersms_cpu_state* output);
/* Returned buffer is owned by core. Do not free; valid until machine destruction.
   Width always 256; height returned via height pointer can be 192/224/240.
   Stride is width pixels; 0xAARRGGBB native uint32_t. Legacy/Mode 4 experimental. */
CIPHERSMS_API const uint32_t* ciphersms_framebuffer(const ciphersms_handle*,uint32_t* width,uint32_t* height);
#ifdef __cplusplus
}
#endif
#endif
