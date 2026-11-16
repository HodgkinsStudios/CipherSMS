#!/usr/bin/env python3
"""Replay user-provided SMS diagnostics with deterministic controller presses.

No copyrighted diagnostic ROM/BIOS is bundled. Example:
  python3 scripts/interactive_diagnostic.py /path/SMSmemtest.sms \
     --frames 16000 --press-frames 120,2700,8600 --capture-prefix /tmp/memtest

Output: CSV stdout and separate lossless PPM snapshots for selected frames.
Frame diversity uses ALL pixels (fixes CP09's false blank-screen reports).
"""
import argparse
import ctypes
from pathlib import Path

ROOT=Path(__file__).resolve().parent.parent
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('rom',type=Path)
p.add_argument('--bios',type=Path)
p.add_argument('--frames',type=int,default=16000)
p.add_argument('--press-frames',type=str,default='120,2700,8600')
p.add_argument('--snapshots',type=str,default='120,2500,8500,16000')
p.add_argument('--press-duration',type=int,default=5)
p.add_argument('--capture-prefix',type=Path,default=Path('/tmp/ciphersms_diag'))
p.add_argument('--core',type=Path,default=ROOT/'build/libCipherSMS.so')
a=p.parse_args()
if a.frames<1 or a.frames>50000: p.error('frames must be 1..50000')
press=[int(x) for x in a.press_frames.split(',') if x.strip()]
snapshots={int(x) for x in a.snapshots.split(',') if x.strip()}
lib=ctypes.CDLL(str(a.core))
lib.ciphersms_create.restype=ctypes.c_void_p
h=lib.ciphersms_create()
if not h: raise RuntimeError('core create failed')
lib.ciphersms_destroy.argtypes=[ctypes.c_void_p]
lib.ciphersms_load_rom.argtypes=[ctypes.c_void_p,ctypes.c_char_p,ctypes.c_char_p,ctypes.c_size_t]
lib.ciphersms_load_rom.restype=ctypes.c_int
lib.ciphersms_load_bios.argtypes=lib.ciphersms_load_rom.argtypes
lib.ciphersms_load_bios.restype=ctypes.c_int
lib.ciphersms_run_frame.argtypes=[ctypes.c_void_p]
lib.ciphersms_run_frame.restype=ctypes.c_int
lib.ciphersms_set_button.argtypes=[ctypes.c_void_p,ctypes.c_int,ctypes.c_int]
lib.ciphersms_framebuffer.argtypes=[ctypes.c_void_p,ctypes.POINTER(ctypes.c_uint32),ctypes.POINTER(ctypes.c_uint32)]
lib.ciphersms_framebuffer.restype=ctypes.POINTER(ctypes.c_uint32)
err=ctypes.create_string_buffer(512)
try:
    for path,fn in [(a.bios,lib.ciphersms_load_bios),(a.rom,lib.ciphersms_load_rom)]:
        if path and not fn(h,str(path).encode(),err,512): raise RuntimeError(err.value.decode())
    print('frame,frame_colors,nonblack_pixels,screenshot')
    for f in range(a.frames):
        lib.ciphersms_set_button(h,4,any(t<=f<t+a.press_duration for t in press)) # CIPHERSMS_BUTTON1
        if not lib.ciphersms_run_frame(h): raise RuntimeError(f'frame {f+1} failed')
        if f+1 not in snapshots:continue
        width=ctypes.c_uint32();height=ctypes.c_uint32()
        buf=lib.ciphersms_framebuffer(h,ctypes.byref(width),ctypes.byref(height))
        pixels=buf[:width.value*height.value]
        colors=len(set(pixels))
        nonblack=sum((pix&0xffffff)!=0 for pix in pixels)
        path=a.capture_prefix.parent/f'{a.capture_prefix.name}_frame{f+1}.ppm'
        path.parent.mkdir(parents=True,exist_ok=True)
        with path.open('wb') as out:
            out.write(f'P6\n{width.value} {height.value}\n255\n'.encode())
            for px in pixels:out.write(bytes(((px>>16)&255,(px>>8)&255,px&255)))
        print(f'{f+1},{colors},{nonblack},{path}')
finally:
    lib.ciphersms_destroy(h)
