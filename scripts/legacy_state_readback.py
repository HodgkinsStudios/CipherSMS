#!/usr/bin/env python3
"""Test that a current library loads a real older-library save.
Usage: python3 scripts/legacy_state_readback.py OLD_LIB NEW_LIB ROM [EXPECTED_VERSION=1]
"""
import ctypes as C
import sys
from pathlib import Path
old,new,rom=sys.argv[1:4]
version=int(sys.argv[4]) if len(sys.argv)>4 else 1
libs=[C.CDLL(str(Path(p).resolve())) for p in (old,new)]
p=C.c_void_p; z=C.c_size_t
for l in libs:
    for n,args,r in [('create',[],p),('destroy',[p],None),('load_rom',[p,C.c_char_p,p,z],C.c_int),('run_frame',[p],C.c_int),('state_size',[p],z),('save_state',[p,p,z],z),('load_state',[p,p,z,p,z],C.c_int),('frame_count',[p],C.c_uint64)]:
        f=getattr(l,'ciphersms_'+n);f.argtypes=args;f.restype=r
hs=[l.ciphersms_create() for l in libs];err=C.create_string_buffer(512)
try:
    for l,h in zip(libs,hs):assert l.ciphersms_load_rom(h,str(Path(rom).resolve()).encode(),err,512),err.value
    for _ in range(5):assert libs[0].ciphersms_run_frame(hs[0])
    n=libs[0].ciphersms_state_size(hs[0]);b=C.create_string_buffer(n)
    assert libs[0].ciphersms_save_state(hs[0],b,n)==n
    assert int.from_bytes(b.raw[8:12],'little')==version
    assert libs[1].ciphersms_load_state(hs[1],b,n,err,512),err.value
    assert libs[1].ciphersms_frame_count(hs[1])==5
    print(f'Legacy v{version} state loaded by current library; frame_count=5, bytes={n}')
finally:
    for l,h in zip(libs,hs):l.ciphersms_destroy(h)
