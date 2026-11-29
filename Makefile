CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
CPPFLAGS += -Iinclude
CORE_SRC := src/core/Core.cpp src/core/Cpu.cpp src/core/Video.cpp src/core/Audio.cpp src/core/Fm.cpp src/core/Api.cpp src/core/State.cpp src/core/RomZip.cpp
LIB := build/libCipherSMS.so
UI_SRC := src/frontend/main.cpp
OUT := build
UI_CFLAGS := $(shell pkg-config --cflags gtk+-3.0 sdl2 2>/dev/null)
UI_LIBS := $(shell pkg-config --libs gtk+-3.0 sdl2 2>/dev/null)
LDLIBS += -lz -lm
CORE_OBJS := $(patsubst src/core/%.cpp,$(OUT)/%.o,$(CORE_SRC)) $(OUT)/FmNative.o
.PHONY: all core frontend test clean check-deps compat
all: core frontend
compat: $(OUT)/ciphersms_compat_scan
$(OUT):
	mkdir -p $(OUT)
$(OUT)/%.o: src/core/%.cpp include/ciphersms/Core.hpp include/ciphersms/Fm.hpp include/ciphersms/ciphersms.h src/core/RomZip.hpp | $(OUT)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -fPIC -fvisibility=hidden -DCIPHERSMS_BUILD -c $< -o $@
$(OUT)/FmNative.o: src/core/FmNative.c third_party/emu2413/emu2413.c third_party/emu2413/emu2413.h | $(OUT)
	$(CC) -std=c99 -O2 -fPIC -fvisibility=hidden -c $< -o $@
$(LIB): $(CORE_OBJS)
	$(CXX) -shared -Wl,-soname,libCipherSMS.so -o $@ $(CORE_OBJS) $(LDLIBS)
core: $(LIB)
check-deps:
	@pkg-config --exists gtk+-3.0 sdl2 || (echo 'GTK3/SDL2 headers missing. sudo apt install libgtk-3-dev libsdl2-dev pkg-config' && exit 1)
frontend: check-deps $(OUT)/CipherSMS
$(OUT)/CipherSMS: $(UI_SRC) include/ciphersms/ciphersms.h $(LIB) | $(OUT)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(UI_CFLAGS) $(UI_SRC) -o $@ -L$(OUT) -lCipherSMS -Wl,-rpath,'$$ORIGIN' $(UI_LIBS)
$(OUT)/cp11_%: tests/cp11_%.cpp $(CORE_OBJS)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< $(CORE_OBJS) -o $@ $(LDLIBS)
# CP12 source-level conformance tests reuse core objects; no duplicate builds.
$(OUT)/cp12_%: tests/cp12_%.cpp $(CORE_OBJS)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< $(CORE_OBJS) -o $@ $(LDLIBS)
# CP14 independent Z80 trace and sprite Y-search tests.
# CP15 Mode 4 shifter and sprite regression suites reuse built core objects.
$(OUT)/cp15_%: tests/cp15_%.cpp $(CORE_OBJS)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< $(CORE_OBJS) -o $@ $(LDLIBS)
$(OUT)/cp14_%: tests/cp14_%.cpp $(CORE_OBJS)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< $(CORE_OBJS) -o $@ $(LDLIBS)
# CP13 dot/raster and block-output conformance suites.
$(OUT)/cp13_%: tests/cp13_%.cpp $(CORE_OBJS)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< $(CORE_OBJS) -o $@ $(LDLIBS)
$(OUT)/core_smoke: tests/core_smoke.cpp $(LIB)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) tests/core_smoke.cpp $(CORE_OBJS) -o $@ $(LDLIBS)
$(OUT)/cpu_tests: tests/cpu_tests.cpp $(LIB)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) tests/cpu_tests.cpp $(CORE_OBJS) -o $@ $(LDLIBS)
$(OUT)/abi_tests: tests/abi_tests.cpp $(LIB)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) tests/abi_tests.cpp -L$(OUT) -lCipherSMS -Wl,-rpath,'$$ORIGIN' -o $@
$(OUT)/abi_pure_c: tests/abi_pure_c.c $(LIB)
	$(CC) -std=c11 -Iinclude tests/abi_pure_c.c -L$(OUT) -lCipherSMS -Wl,-rpath,'$$ORIGIN' -o $@
$(OUT)/video_audio_tests: tests/video_audio_tests.cpp $(LIB)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) tests/video_audio_tests.cpp $(CORE_OBJS) -o $@ $(LDLIBS)
$(OUT)/frame_api_tests: tests/frame_api_tests.c $(LIB)
	$(CC) -std=c11 $(CPPFLAGS) tests/frame_api_tests.c -L$(OUT) -lCipherSMS -Wl,-rpath,'$$ORIGIN' -o $@
$(OUT)/ciphersms_compat_scan: tools/compat_scan.cpp $(LIB)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) tools/compat_scan.cpp -L$(OUT) -lCipherSMS -Wl,-rpath,'$$ORIGIN' -o $@
$(OUT)/cp04_completeness: tests/cp04_completeness.cpp $(LIB)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) tests/cp04_completeness.cpp $(CORE_OBJS) -o $@ $(LDLIBS)
$(OUT)/cp04_public_api: tests/cp04_public_api.c $(LIB)
	$(CC) -std=c11 $(CPPFLAGS) tests/cp04_public_api.c -L$(OUT) -lCipherSMS -Wl,-rpath,'$$ORIGIN' -o $@
$(OUT)/cp05_legacy_extended: tests/cp05_legacy_extended.cpp $(LIB)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) tests/cp05_legacy_extended.cpp $(CORE_OBJS) -o $@ $(LDLIBS)
$(OUT)/cp05_vdp_io_c_api: tests/cp05_vdp_io_c_api.c $(LIB)
	$(CC) -std=c11 $(CPPFLAGS) tests/cp05_vdp_io_c_api.c -L$(OUT) -lCipherSMS -Wl,-rpath,'$$ORIGIN' -o $@
$(OUT)/cp05_video_registers: tests/cp05_video_registers.cpp $(LIB)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) tests/cp05_video_registers.cpp $(CORE_OBJS) -o $@ $(LDLIBS)
$(OUT)/cp05_msx_mapper: tests/cp05_msx_mapper.cpp $(LIB)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) tests/cp05_msx_mapper.cpp $(CORE_OBJS) -o $@ $(LDLIBS)
$(OUT)/cp07_savestate: tests/cp07_savestate.c $(LIB)
	$(CC) -std=c11 $(CPPFLAGS) tests/cp07_savestate.c -L$(OUT) -lCipherSMS -Wl,-rpath,'$$ORIGIN' -o $@
$(OUT)/cp06_hardware: tests/cp06_hardware.cpp $(LIB)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) tests/cp06_hardware.cpp $(CORE_OBJS) -o $@ $(LDLIBS)
$(OUT)/rom_zip: tests/rom_zip.cpp $(CORE_OBJS) $(LIB)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< $(CORE_OBJS) -L$(OUT) -lCipherSMS -Wl,-rpath,'$$ORIGIN' -o $@ $(LDLIBS)

test: $(OUT)/rom_zip $(foreach suite,tile_fetch sprite_priority,$(OUT)/cp15_$(suite)) $(foreach suite,z80_bus_trace sprite_prefetch,$(OUT)/cp14_$(suite)) $(foreach suite,sprite_raster z80_block_output midline_raster,$(OUT)/cp13_$(suite)) $(foreach suite,sprite_gating port_bus_phase cpu_reference,$(OUT)/cp12_$(suite)) $(foreach suite,z80_exhaustive raster_irq psg_reference,$(OUT)/cp11_$(suite)) $(foreach suite,cpu_edges vdp_edges mapper_edges sprite_edges io_counter,$(OUT)/cp10_$(suite)) $(OUT)/cp09_z80_conformance $(OUT)/cp09_psg $(OUT)/cp09_vcounter $(OUT)/cp09_state_validation $(OUT)/cp08_timing $(OUT)/cp08_public_c $(OUT)/cp07_savestate $(OUT)/cp06_hardware $(OUT)/cp05_msx_mapper $(OUT)/cp05_vdp_io_c_api $(OUT)/cp05_video_registers $(OUT)/cp05_legacy_extended $(OUT)/cp04_completeness $(OUT)/cp04_public_api $(OUT)/core_smoke $(OUT)/cpu_tests $(OUT)/abi_tests $(OUT)/abi_pure_c $(OUT)/video_audio_tests $(OUT)/frame_api_tests
	$(OUT)/rom_zip
	@for s in tile_fetch sprite_priority; do $(OUT)/cp15_$$s || exit 1; done
	@for s in z80_bus_trace sprite_prefetch; do $(OUT)/cp14_$$s || exit 1; done
	@for s in sprite_raster z80_block_output midline_raster; do $(OUT)/cp13_$$s || exit 1; done
	@for s in sprite_gating port_bus_phase cpu_reference; do $(OUT)/cp12_$$s || exit 1; done
	@for s in z80_exhaustive raster_irq psg_reference; do $(OUT)/cp11_$$s || exit 1; done
	$(OUT)/core_smoke
	$(OUT)/cpu_tests
	$(OUT)/abi_tests
	$(OUT)/abi_pure_c
	$(OUT)/video_audio_tests
	$(OUT)/frame_api_tests
	$(OUT)/cp04_completeness
	$(OUT)/cp04_public_api
	$(OUT)/cp05_legacy_extended
	$(OUT)/cp05_vdp_io_c_api
	$(OUT)/cp05_video_registers
	$(OUT)/cp05_msx_mapper
	$(OUT)/cp06_hardware
	$(OUT)/cp07_savestate
	$(OUT)/cp08_timing
	$(OUT)/cp08_public_c
	$(OUT)/cp09_z80_conformance
	$(OUT)/cp09_psg
	$(OUT)/cp09_vcounter
	$(OUT)/cp09_state_validation
	@for s in cpu_edges vdp_edges mapper_edges sprite_edges io_counter; do $(OUT)/cp10_$$s || exit 1; done
clean:
	rm -rf $(OUT)

$(OUT)/cp08_timing: tests/cp08_timing.cpp $(LIB)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) tests/cp08_timing.cpp $(CORE_OBJS) -o $@ $(LDLIBS)
$(OUT)/cp08_public_c: tests/cp08_video_standard.c $(LIB)
	$(CC) -std=c11 $(CPPFLAGS) tests/cp08_video_standard.c -L$(OUT) -lCipherSMS -Wl,-rpath,'$$ORIGIN' -o $@

# CP09 synthetic hardware conformance and state guards.
CP09_BASE := $(CORE_OBJS)
$(OUT)/cp09_z80_conformance: tests/cp09_z80_conformance.cpp $(LIB)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< $(CP09_BASE) -o $@ $(LDLIBS)
$(OUT)/cp09_psg: tests/cp09_psg.cpp $(LIB)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< $(CP09_BASE) -o $@ $(LDLIBS)
$(OUT)/cp09_vcounter: tests/cp09_vcounter.cpp $(LIB)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< $(CP09_BASE) -o $@ $(LDLIBS)
$(OUT)/cp09_state_validation: tests/cp09_state_validation.cpp $(LIB)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< $(CP09_BASE) -o $@ $(LDLIBS)

# CP10 white-box tests reuse previously compiled core objects instead of
# recompiling the entire emulator for each executable.
$(OUT)/cp10_%: tests/cp10_%.cpp $(CORE_OBJS)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $< $(CORE_OBJS) -o $@ $(LDLIBS)
