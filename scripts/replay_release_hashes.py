#!/usr/bin/env python3
"""Replay the reviewed v0.4 entries using the shipped RGB hashes (no screenshots)."""
import argparse, csv, ctypes as C, hashlib, io, pathlib as P, zipfile, tempfile, os, concurrent.futures as F
from title_sweep import api, CPU
import numpy as np

def extract(archive, images):
    with zipfile.ZipFile(archive) as z:
        for name in z.namelist():
            if name.lower().endswith('.zip'): extract(io.BytesIO(z.read(name)), images)
            elif name.lower().endswith('.sms'):
                data=z.read(name); images[hashlib.sha256(data).hexdigest()]=data

def run(task):
    lib,path,row=task;l=api(lib);h=l.ciphersms_create();err=C.create_string_buffer(512);pcm=(C.c_int16*4096)();cpu=CPU();done=0
    try:
        for n,v in [('vdp_model',1),('video_standard',int(row['pal'])),('region',int(row['region']))]:assert getattr(l,'ciphersms_set_'+n)(h,v)
        assert getattr(l,'ciphersms_load_'+('bios' if row['media']=='bios' else 'rom'))(h,os.fsencode(path),err,512),err.value
        for n,v in [('vdp_model',1),('video_standard',int(row['pal'])),('region',int(row['region'])),('mapper',-1)]:assert getattr(l,'ciphersms_set_'+n)(h,v)
        for f in range(1,int(row['frame'])+1):
            if int(row['input']):
                for b,off in ((4,0),(5,180)):l.ciphersms_set_button(h,b,int(f>=180+off and (f-180-off)%360<6))
            if not l.ciphersms_run_frame(h):break
            done=f;l.ciphersms_read_audio(h,pcm,4096)
        w=C.c_uint32();ht=C.c_uint32();ptr=l.ciphersms_framebuffer(h,C.byref(w),C.byref(ht));a=np.ctypeslib.as_array(ptr,shape=(w.value*ht.value,));rgb=np.stack([(a>>16)&255,(a>>8)&255,a&255],axis=1).astype(np.uint8);digest=hashlib.sha256(rgb.tobytes()).hexdigest();l.ciphersms_get_cpu_state(h,C.byref(cpu));match=digest==row['v04_rgb_sha256'];return {'rom_filename':row['rom_filename'],'sha256':row['sha256'],'frames':done,'rgb_sha256':digest,'pixel_match':match,'cpu_fault':int(cpu.faulted),'status':'PASS' if match and not cpu.faulted and done==int(row['frame']) else 'FAIL'}
    finally:l.ciphersms_destroy(h)

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('lib');p.add_argument('archive');p.add_argument('output');p.add_argument('--workers',type=int,default=4);a=p.parse_args();rows=list(csv.DictReader((P.Path(__file__).resolve().parents[1]/'docs/COMPATIBILITY.csv').open()));images={};extract(a.archive,images)
    with tempfile.TemporaryDirectory() as temp:
        tasks=[]
        for row in rows:
            key=row['sha256'];path=P.Path(temp)/(key+'.sms');path.write_bytes(images[key]);tasks.append((str(P.Path(a.lib).resolve()),path,row))
        with F.ProcessPoolExecutor(max_workers=a.workers) as pool,open(a.output,'w',newline='') as f:
            writer=None
            for r in pool.map(run,tasks):
                if writer is None:writer=csv.DictWriter(f,fieldnames=r);writer.writeheader()
                writer.writerow(r);f.flush();print(r['status'],r['rom_filename'],flush=True)
if __name__=='__main__':main()
