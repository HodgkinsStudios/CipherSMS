#!/usr/bin/env python3
"""Replay every reviewed title checkpoint and compare first 120 frames of PCM to a baseline.
Requires original collection, two builds, and Python numpy. Writes CSV atomically after all tasks.
No ROM files included in results. Exact software regression, not physical audio verification.
"""
import argparse,csv,ctypes as C,hashlib,os,pathlib as P,tempfile,concurrent.futures as F
import numpy as np
from replay_release_hashes import extract
from title_sweep import api,CPU

def execute(lib,path,row,frames,check_rgb=False):
    l=api(lib);h=l.ciphersms_create();e=C.create_string_buffer(512);pcm=(C.c_int16*4096)();cpu=CPU();done=0
    audio=hashlib.sha256();samples=0
    try:
        for n,v in [('vdp_model',1),('video_standard',int(row['pal'])),('region',int(row['region']))]:assert getattr(l,'ciphersms_set_'+n)(h,v)
        assert getattr(l,'ciphersms_load_'+('bios' if row['media']=='bios' else 'rom'))(h,os.fsencode(path),e,512),e.value
        for n,v in [('vdp_model',1),('video_standard',int(row['pal'])),('region',int(row['region'])),('mapper',-1)]:assert getattr(l,'ciphersms_set_'+n)(h,v)
        for f in range(1,frames+1):
            if int(row['input']):
                for b,off in ((4,0),(5,180)):l.ciphersms_set_button(h,b,int(f>=180+off and (f-180-off)%360<6))
            if not l.ciphersms_run_frame(h):break
            done=f;n=l.ciphersms_read_audio(h,pcm,4096)
            if f<=120:audio.update(C.string_at(pcm,2*n));samples+=n
        w=C.c_uint32();ht=C.c_uint32();ptr=l.ciphersms_framebuffer(h,C.byref(w),C.byref(ht));a=np.ctypeslib.as_array(ptr,shape=(w.value*ht.value,));rgb=np.stack([(a>>16)&255,(a>>8)&255,a&255],axis=1).astype(np.uint8)
        measured_hash='';measured_match=None
        if check_rgb:
            l.ciphersms_set_rgb_output.argtypes=[C.c_void_p,C.c_int];l.ciphersms_set_rgb_output.restype=C.c_int
            assert l.ciphersms_set_rgb_output(h,1)
            measured=np.ctypeslib.as_array(l.ciphersms_framebuffer(h,C.byref(w),C.byref(ht)),shape=(w.value*ht.value,))
            measured_rgb=np.stack([(measured>>16)&255,(measured>>8)&255,measured&255],axis=1).astype(np.uint8)
            # All reviewed compatibility rows use SMS2, so the independent expected lookup is RGB 0/89/174/255.
            expected=np.array([0,89,174,255],dtype=np.uint8)[rgb//85]
            measured_hash=hashlib.sha256(measured_rgb.tobytes()).hexdigest();measured_match=bool(np.array_equal(expected,measured_rgb) and np.array_equal(measured>>24,a>>24))
            assert l.ciphersms_set_rgb_output(h,0)
        l.ciphersms_get_cpu_state(h,C.byref(cpu));return done,hashlib.sha256(rgb.tobytes()).hexdigest(),int(cpu.faulted),audio.hexdigest(),samples,measured_hash,measured_match
    finally:l.ciphersms_destroy(h)

def run(t):
    old,new,path,row,check_rgb=t;frames=int(row['frame']);o=execute(old,path,row,min(frames,120));n=execute(new,path,row,frames,check_rgb)
    return dict(rom_filename=row['rom_filename'],sha256=row['sha256'],frames=n[0],rgb_sha256=n[1],pixel_match=n[1]==row['v04_rgb_sha256'],cpu_fault=n[2],status='PASS' if n[0]==frames and not n[2] and n[1]==row['v04_rgb_sha256'] else 'FAIL',baseline_audio_frames=o[0],baseline_audio_fault=o[2],baseline_pcm_sha256=o[3],candidate_pcm_sha256=n[3],baseline_pcm_samples=o[4],candidate_pcm_samples=n[4],pcm_match=o[3]==n[3] and o[4]==n[4] and not o[2],measured_rgb_sha256=n[5],measured_rgb_match=n[6])

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('old');p.add_argument('new');p.add_argument('rom_archive');p.add_argument('output');p.add_argument('--workers',type=int,default=4);p.add_argument('--check-rgb',action='store_true');a=p.parse_args();rows=list(csv.DictReader((P.Path(__file__).resolve().parents[1]/'docs/COMPATIBILITY.csv').open()));images={};extract(a.rom_archive,images)
    with tempfile.TemporaryDirectory() as temp:
        tasks=[]
        for row in rows:
            path=P.Path(temp)/(row['sha256']+'.sms');path.write_bytes(images[row['sha256']]);tasks.append((str(P.Path(a.old).resolve()),str(P.Path(a.new).resolve()),path,row,a.check_rgb))
        results=[]
        with F.ProcessPoolExecutor(max_workers=a.workers) as pool:
            for i,r in enumerate(pool.map(run,tasks),1):results.append(r);print(i,r['status'],'PCM match' if r['pcm_match'] else 'PCM changed',r['rom_filename'],flush=True)
        output=P.Path(a.output);tmp=output.with_suffix('.tmp');
        with tmp.open('w',newline='') as f:
            w=csv.DictWriter(f,fieldnames=results[0].keys());w.writeheader();w.writerows(results)
        tmp.replace(output)
        print('total',len(results),'frames',sum(r['frames'] for r in results),'pass',sum(r['status']=='PASS' for r in results),'PCM match',sum(r['pcm_match'] for r in results),'measured RGB match',sum(r['measured_rgb_match'] is True for r in results),flush=True)
if __name__=='__main__':main()
