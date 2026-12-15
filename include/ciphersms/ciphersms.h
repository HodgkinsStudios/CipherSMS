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
/* Host audio audition: bits 0..2 PSG tones, bit 3 PSG noise, bit 4 FM.
   All enabled by default; does not stop chip clocks or change registers.
   Mask is host configuration, not part of the portable save-state format. */
CIPHERSMS_API int ciphersms_set_audio_mask(ciphersms_handle*,unsigned mask);
CIPHERSMS_API unsigned ciphersms_get_audio_mask(const ciphersms_handle*);
typedef struct ciphersms_rom_patch { uint16_t address; uint8_t value; int16_t compare; } ciphersms_rom_patch;
/* Optional host cheat overlays: cartridge ROM reads only, compare=-1 or 0..255.
   Replaced atomically, cleared on successful ROM load, not serialized. */
CIPHERSMS_API int ciphersms_set_rom_patches(ciphersms_handle*, const ciphersms_rom_patch*, size_t count);
CIPHERSMS_API uint32_t ciphersms_abi_version(void);
CIPHERSMS_API ciphersms_handle* ciphersms_create(void);
CIPHERSMS_API void ciphersms_destroy(ciphersms_handle*);
CIPHERSMS_API int ciphersms_load_rom(ciphersms_handle*,const char* utf8_path,char* error,size_t error_len);
CIPHERSMS_API int ciphersms_load_bios(ciphersms_handle*,const char* utf8_path,char* error,size_t error_len);
/* Optional external linear media; attaching/ejecting resets the machine.
   Card supports 8/16/32 KiB; expansion also supports 48 KiB. */
enum ciphersms_media_slot { CIPHERSMS_MEDIA_CARD=0, CIPHERSMS_MEDIA_EXPANSION=1 };
CIPHERSMS_API int ciphersms_load_media(ciphersms_handle*,int slot,const char* utf8_path,char* error,size_t error_len);
CIPHERSMS_API int ciphersms_has_media(const ciphersms_handle*,int slot);
CIPHERSMS_API int ciphersms_eject_media(ciphersms_handle*,int slot);
CIPHERSMS_API void ciphersms_reset(ciphersms_handle*);
/* Runtime video-standard choice; 0=NTSC (262 lines), 1=PAL (313 lines).
   Changing standard resets CPU, VDP and PSG to avoid mixing timing domains.
   ROM, BIOS, mapper choice and cartridge SRAM are retained. */
enum ciphersms_video_standard { CIPHERSMS_NTSC=0, CIPHERSMS_PAL=1 };
CIPHERSMS_API int ciphersms_set_video_standard(ciphersms_handle*,int standard);
CIPHERSMS_API int ciphersms_get_video_standard(const ciphersms_handle*);
/* VDP revision selection. SMS2 remains the default for old clients.
   SMS1 models the original 315-5124 name table address gate and its
   last-four-selected-sprites horizontal zoom limitation. Selection resets the machine. */
enum ciphersms_vdp_model { CIPHERSMS_VDP_SMS1=0,CIPHERSMS_VDP_SMS2=1 };
CIPHERSMS_API int ciphersms_set_vdp_model(ciphersms_handle*,int model);
CIPHERSMS_API int ciphersms_get_vdp_model(const ciphersms_handle*);
/* 0 = immediate compatibility default, 1 = experimental one-entry VRAM
   access slot model. Changing mode resets the machine. Not hardware-certified. */
CIPHERSMS_API int ciphersms_set_vdp_bus_mode(ciphersms_handle*,int mode);
CIPHERSMS_API int ciphersms_get_vdp_bus_mode(const ciphersms_handle*);
CIPHERSMS_API uint64_t ciphersms_get_vdp_bus_overruns(const ciphersms_handle*);
/* Regional I/O wiring, independent of PAL/NTSC and VDP revision. */
enum ciphersms_region { CIPHERSMS_REGION_EXPORT=0,CIPHERSMS_REGION_JAPAN=1 };
CIPHERSMS_API int ciphersms_set_region(ciphersms_handle*,int region);
CIPHERSMS_API int ciphersms_get_region(const ciphersms_handle*);
/* Japanese SMS internal rapid-fire selector, bit 0/1=P1 buttons 1/2,
   bit 2/3=P2 buttons 1/2. Reset clears it; zero also valid on Export.
   Approximate composite-sync timing. Does not alter peripheral protocols. */
CIPHERSMS_API int ciphersms_set_rapid_fire(ciphersms_handle*,unsigned mask);
CIPHERSMS_API int ciphersms_get_rapid_fire(const ciphersms_handle*);
CIPHERSMS_API int ciphersms_get_rapid_fire_led(const ciphersms_handle*);
/* Optional YM2413 hardware. Changing the configuration resets the machine. */
enum ciphersms_fm_mode { CIPHERSMS_FM_OFF=0,CIPHERSMS_FM_JAPANESE=1,CIPHERSMS_FM_MARKIII=2 };
CIPHERSMS_API int ciphersms_set_fm_mode(ciphersms_handle*,int mode);
CIPHERSMS_API int ciphersms_get_fm_mode(const ciphersms_handle*);
/* Raw external TH signal for a peripheral on controller port 0 or 1.
   This is a digital pin interface, not optical Light Phaser emulation. */
CIPHERSMS_API int ciphersms_set_controller_th(ciphersms_handle*,unsigned port,int high);
/* Light Phaser Mode 4 optical approximation, port 0/1. Aim coordinates
   are native pixels, (-1,-1) offscreen. Independent TL trigger, TH sensor. */
CIPHERSMS_API int ciphersms_set_light_phaser(ciphersms_handle*,unsigned port,int enabled);
CIPHERSMS_API int ciphersms_set_light_phaser_aim(ciphersms_handle*,unsigned port,int x,int y,int trigger);
/* SegaScope external adapter latch: -1 unknown, 0 right, 1 left shutter open.
   Does not alter the normal framebuffer; frontend may use it for 3D output. */
CIPHERSMS_API int ciphersms_get_segascope_eye(const ciphersms_handle*);
/* Analog controller device on port 0/1; timing provisional. */
enum ciphersms_analog_device { CIPHERSMS_ANALOG_NONE=0,CIPHERSMS_PADDLE=1,CIPHERSMS_SPORTS_RELATIVE=2,CIPHERSMS_SPORTS_ABSOLUTE=3 };
CIPHERSMS_API int ciphersms_set_analog_device(ciphersms_handle*,unsigned port,int device);
CIPHERSMS_API int ciphersms_set_paddle_position(ciphersms_handle*,unsigned port,unsigned position);
CIPHERSMS_API int ciphersms_move_sports_pad(ciphersms_handle*,unsigned port,int dx,int dy);
/* State format v15 (reads legacy v1-v14). ROM/BIOS/card/expansion bytes are not embedded; mounted media must already
   be loaded. Returns zero on allocation failure / insufficient capacity.
   ciphersms_state_size() is the number of bytes required at the time of query.
   Reloading a state validates checksum, mapper, and mounted-media fingerprints.
   Invalid input does not change the machine. */
CIPHERSMS_API size_t ciphersms_state_size(const ciphersms_handle*);
CIPHERSMS_API size_t ciphersms_save_state(const ciphersms_handle*,uint8_t* output,size_t capacity);
CIPHERSMS_API int ciphersms_load_state(ciphersms_handle*,const uint8_t* input,size_t size,char* error,size_t error_capacity);
/* AUTO=-1 (default policy): verify Codemasters header/checksum, else Sega.
   Explicit overrides persist across ROM loads until AUTO is selected again.
   get_mapper returns the active hardware, never AUTO. Selecting resets the machine. */
enum ciphersms_mapper {CIPHERSMS_MAPPER_AUTO=-1,CIPHERSMS_MAPPER_SEGA=0,CIPHERSMS_MAPPER_CODEMASTERS=1,CIPHERSMS_MAPPER_KOREAN=2,CIPHERSMS_MAPPER_MSX=3,CIPHERSMS_MAPPER_NEMESIS=4,CIPHERSMS_MAPPER_FOURPAK=5,CIPHERSMS_MAPPER_JANGGUN=6,CIPHERSMS_MAPPER_LINEAR=7};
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
/* Presentation RGB transfer function. LINEAR (default) preserves exact RGB222
   expansion; MEASURED approximates revision-specific VDP output voltages.
   Host-only: no reset, no state serialization, no optical/input timing changes.
   Both modes return library-owned ARGB pixels valid until another framebuffer
   call or machine change. Select before capturing/recording. */
enum ciphersms_rgb_output { CIPHERSMS_RGB_LINEAR=0, CIPHERSMS_RGB_MEASURED=1 };
CIPHERSMS_API int ciphersms_set_rgb_output(ciphersms_handle*,int mode);
CIPHERSMS_API int ciphersms_get_rgb_output(const ciphersms_handle*);
CIPHERSMS_API const uint32_t* ciphersms_framebuffer(const ciphersms_handle*,uint32_t* width,uint32_t* height);
#ifdef __cplusplus
}
#endif
#endif
