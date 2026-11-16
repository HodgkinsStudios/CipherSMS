#!/usr/bin/env python3
"""Headless CP03 smoke test: frame loop, PCM and pixel diversity. Not proof of gameplay compatibility.
Usage: python3 scripts/frame_smoke.py rom.sms [--bios bios.sms] [--frames 120]
Requires local compiled build/libCipherSMS.so. No ROM/BIOS content is packaged.
"""
import argparse
import collections
import ctypes
from pathlib import Path
ROOT=Path(__file__).resolve().parent.parent
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('rom', type=Path)
p.add_argument('--bios',type=Path)
p.add_argument('--frames',type=int,default=120)
a=p.parse_args()
lib=ctypes.CDLL(str(ROOT/'build/libCipherSMS.so'))
lib.ciphersms_create.restype=ctypes.c_void_p
lib.ciphersms_destroy.argtypes=[ctypes.c_void_p]
for name in ('ciphersms_load_bios','ciphersms_load_rom'):
    f=getattr(lib,name)
    f.argtypes=[ctypes.c_void_p,ctypes.c_char_p,ctypes.c_char_p,ctypes.c_size_t]
    f.restype=ctypes.c_int
for name in ('ciphersms_run_frame','ciphersms_audio_available','ciphersms_frame_count'):
    f=getattr(lib,name);f.argtypes=[ctypes.c_void_p]
lib.ciphersms_run_frame.restype=ctypes.c_int
lib.ciphersms_frame_count.restype=ctypes.c_uint64
lib.ciphersms_audio_available.restype=ctypes.c_size_t
lib.ciphersms_framebuffer.argtypes=[ctypes.c_void_p,ctypes.POINTER(ctypes.c_uint32),ctypes.POINTER(ctypes.c_uint32)]
lib.ciphersms_framebuffer.restype=ctypes.POINTER(ctypes.c_uint32)
lib.ciphersms_read_audio.argtypes=[ctypes.c_void_p,ctypes.POINTER(ctypes.c_int16),ctypes.c_size_t]
lib.ciphersms_read_audio.restype=ctypes.c_size_t
h=lib.ciphersms_create();err=ctypes.create_string_buffer(512)
try:
    for file,fn in ((a.bios,lib.ciphersms_load_bios),(a.rom,lib.ciphersms_load_rom)):
        if file and not fn(h,str(file).encode(),err,512):raise RuntimeError(err.value.decode())
    completed=0; nonuniform=0;nonblack=0; samples=0;max_unique=0;min_val=0;max_val=0
    for frame in range(a.frames):
        if not lib.ciphersms_run_frame(h):break
        completed+=1
        w=ctypes.c_uint32();ht=ctypes.c_uint32()
        pixels=lib.ciphersms_framebuffer(h,ctypes.byref(w),ctypes.byref(ht))
        # Scan the entire framebuffer; sparse sampling caused false black-frame results in CP09.
        unique={pixels[i] for i in range(w.value*ht.value)}
        max_unique=max(max_unique,len(unique))
        nonblack+=any(c!=0xff000000 for c in unique)
        nonuniform+=len(unique)>1
        count=lib.ciphersms_audio_available(h)
        if count:
            buf=(ctypes.c_int16*count)()
            samples+=lib.ciphersms_read_audio(h,buf,count)
    print(f'{a.rom.name}: frames={completed}/{a.frames}, frame_count={lib.ciphersms_frame_count(h)}, '
          f'nonblack_frames={nonblack}, nonuniform_frames={nonuniform}, '
          f'max_unique_frame_colors={max_unique}, audio_samples={samples}')
finally:
    lib.ciphersms_destroy(h)
