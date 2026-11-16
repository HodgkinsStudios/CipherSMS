#!/usr/bin/env python3
"""Diagnostic CPU stepping only. Not a gameplay/graphics compatibility test.
Usage: python3 scripts/headless_trace.py /path/to/rom.sms [--bios /path/to/bios.sms] [--steps 20000]
"""
import argparse, ctypes, pathlib, sys
root=pathlib.Path(__file__).resolve().parent.parent
class CPU(ctypes.Structure):
    _fields_=[('pc',ctypes.c_uint16),('sp',ctypes.c_uint16),('ix',ctypes.c_uint16),('iy',ctypes.c_uint16)]+[(x,ctypes.c_uint8) for x in ('a','f','b','c','d','e','h','l','iff1','iff2','halted','interrupt_mode','faulted')]+[('tstates',ctypes.c_uint64)]
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('rom',type=pathlib.Path)
    parser.add_argument('--bios',type=pathlib.Path)
    parser.add_argument('--steps',type=int,default=20000)
    args=parser.parse_args()
    lib=ctypes.CDLL(str(root/'build'/'libCipherSMS.so'))
    lib.ciphersms_create.restype=ctypes.c_void_p
    lib.ciphersms_destroy.argtypes=[ctypes.c_void_p]
    lib.ciphersms_load_rom.argtypes=[ctypes.c_void_p,ctypes.c_char_p,ctypes.c_char_p,ctypes.c_size_t]
    lib.ciphersms_load_bios.argtypes=lib.ciphersms_load_rom.argtypes
    lib.ciphersms_step_cpu.argtypes=[ctypes.c_void_p]
    lib.ciphersms_step_cpu.restype=ctypes.c_int
    lib.ciphersms_get_cpu_state.argtypes=[ctypes.c_void_p,ctypes.POINTER(CPU)]
    handle=lib.ciphersms_create();error=ctypes.create_string_buffer(512)
    if not handle:sys.exit('Unable to allocate core')
    try:
        for label,path,fn in [('BIOS',args.bios,lib.ciphersms_load_bios),('ROM',args.rom,lib.ciphersms_load_rom)]:
            if path and not fn(handle,str(path).encode('utf-8'),error,len(error)):
                sys.exit(f'{label} load failed: {error.value.decode(errors="replace")}')
        c=CPU();last=0
        for i in range(args.steps):
            last=lib.ciphersms_step_cpu(handle)
            if last<0:break
        lib.ciphersms_get_cpu_state(handle,ctypes.byref(c))
        print(f'Executed {i+1} steps: PC={c.pc:04X} SP={c.sp:04X} '
              f'cycles={c.tstates} halted={c.halted} faulted={c.faulted} '
              f'return={last}; VDP/PSG experimental, gameplay not certified')
        if last<0:sys.exit(1)
    finally:lib.ciphersms_destroy(handle)
if __name__=='__main__':main()
