#!/usr/bin/env python3
"""Replay exact CP038 visually reviewed entry snapshots. A pixel mismatch is
reported for review, never auto-approved as a title. No ROM-specific core code."""
import argparse, concurrent.futures as F, csv, ctypes as C, hashlib, os, pathlib as P
from title_sweep import api, CPU
from PIL import Image
import numpy as np

def run(task):
    lib,romdir,evidence,row=task;path=romdir/(row['rom']+'.sms');src=evidence/row['screenshot'];assert hashlib.sha256(path.read_bytes()).hexdigest()==row['sha256'];assert hashlib.sha256(src.read_bytes()).hexdigest()==row['screenshot_sha256']
    l=api(lib);h=l.ciphersms_create();assert h;err=C.create_string_buffer(512);af=(C.c_int16*4096)();cpu=CPU()
    try:
        for n,v in [('vdp_model',1),('video_standard',int(row['pal'])),('region',int(row['region']))]:assert getattr(l,'ciphersms_set_'+n)(h,v)
        assert getattr(l,'ciphersms_load_'+('bios' if row['media']=='bios' else 'rom'))(h,os.fsencode(path),err,512),err.value
        for n,v in [('vdp_model',1),('video_standard',int(row['pal'])),('region',int(row['region'])),('mapper',-1)]:assert getattr(l,'ciphersms_set_'+n)(h,v)
        for f in range(1,int(row['frame'])+1):
            if int(row['input']):
                for b,off in ((4,0),(5,180)):l.ciphersms_set_button(h,b,int(f>=180+off and (f-180-off)%360<6))
            assert l.ciphersms_run_frame(h),f'{path}: stopped on frame {f}';l.ciphersms_read_audio(h,af,4096)
        w=C.c_uint32();ht=C.c_uint32();ptr=l.ciphersms_framebuffer(h,C.byref(w),C.byref(ht));a=np.ctypeslib.as_array(ptr,shape=(w.value*ht.value,));rgb=np.stack([(a>>16)&255,(a>>8)&255,a&255],axis=1).astype(np.uint8).reshape(ht.value,w.value,3);reference=np.asarray(Image.open(src).convert('RGB'));l.ciphersms_get_cpu_state(h,C.byref(cpu));return dict(**row,cp039_pixel_match=bool(np.array_equal(reference,rgb)),cp039_rgb_sha256=hashlib.sha256(rgb.tobytes()).hexdigest(),cp039_fault=int(cpu.faulted))
    finally:l.ciphersms_destroy(h)

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('lib');p.add_argument('roms',type=P.Path);p.add_argument('evidence',type=P.Path);p.add_argument('output',type=P.Path);p.add_argument('--workers',type=int,default=4);a=p.parse_args();rows=list(csv.DictReader((a.evidence/'REVIEW_SELECTION.csv').open()))
    with F.ProcessPoolExecutor(max_workers=a.workers) as pool,a.output.open('w',newline='') as f:
        w=None
        for r in pool.map(run,[(a.lib,a.roms,a.evidence,x) for x in rows]):
            if w is None:w=csv.DictWriter(f,fieldnames=r);w.writeheader()
            w.writerow(r);f.flush();print(r['id'],r['rom'],r['cp039_pixel_match'],r['cp039_fault'],flush=True)
if __name__=='__main__':main()
