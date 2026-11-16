#!/usr/bin/env python3
"""Optional CP10<->CP11 C ABI save-state readback test.

Usage: python3 tests/cp11_cross_version_state.py /path/to/cp10/libCipherSMS.so \
       /path/to/cp11/libCipherSMS.so /path/to/SMSmemtest.sms

Test ROM is user-supplied and NOT included. This does not certify future
raster execution equivalence after the intentional VBlank timing correction.
"""
import ctypes
import sys
from pathlib import Path
if len(sys.argv)!=4:
    raise SystemExit(__doc__)
rom=Path(sys.argv[3]).resolve()
libs=[ctypes.CDLL(str(Path(name).resolve())) for name in sys.argv[1:3]]
for lib in libs:
    lib.ciphersms_create.restype=ctypes.c_void_p
    lib.ciphersms_load_rom.argtypes=[ctypes.c_void_p,ctypes.c_char_p,ctypes.c_char_p,ctypes.c_size_t]
    lib.ciphersms_run_frame.argtypes=[ctypes.c_void_p]
    lib.ciphersms_state_size.argtypes=[ctypes.c_void_p]
    lib.ciphersms_state_size.restype=ctypes.c_size_t
    lib.ciphersms_save_state.argtypes=[ctypes.c_void_p,ctypes.c_void_p,ctypes.c_size_t]
    lib.ciphersms_save_state.restype=ctypes.c_size_t
    lib.ciphersms_load_state.argtypes=[ctypes.c_void_p,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_char_p,ctypes.c_size_t]
    lib.ciphersms_frame_count.argtypes=[ctypes.c_void_p]
    lib.ciphersms_frame_count.restype=ctypes.c_uint64
    lib.ciphersms_destroy.argtypes=[ctypes.c_void_p]
    lib.ciphersms_reset.argtypes=[ctypes.c_void_p]
handles=[]
for lib in libs:
    h=lib.ciphersms_create()
    err=ctypes.create_string_buffer(512)
    if not lib.ciphersms_load_rom(h,str(rom).encode(),err,512):
        raise RuntimeError(err.value.decode())
    handles.append(h)
try:
    for i,lib in enumerate(libs):
        for ll,hh in zip(libs,handles):ll.ciphersms_reset(hh)
        h=handles[i]
        for frame in range(5):assert lib.ciphersms_run_frame(h)
        size=lib.ciphersms_state_size(h)
        buf=(ctypes.c_uint8*size)()
        assert lib.ciphersms_save_state(h,buf,size)==size
        for other,hh in zip(libs,handles):
            err=ctypes.create_string_buffer(512)
            if not other.ciphersms_load_state(hh,buf,size,err,512):
                raise RuntimeError(err.value.decode())
            assert other.ciphersms_frame_count(hh)==5
        print(('CP10' if i==0 else 'CP11')+f' state: {size} bytes, loaded by both libraries')
finally:
    for ll,hh in zip(libs,handles):ll.ciphersms_destroy(hh)
