#!/usr/bin/env python3
"""Capture reproducible title/menu/attract evidence. Human review required.
Uses CP033 API binding; filename tags configure harness only. No core hacks.
"""
import argparse, csv, pathlib as P, hashlib, os, ctypes as C, concurrent.futures as F
import numpy as np
from PIL import Image
from title_sweep import api,CPU

def run(arg):
    lib,root,out,row,frames,interval,press=arg
    l=api(lib); h=l.ciphersms_create(); err=C.create_string_buffer(512); c=CPU(); af=(C.c_int16*4096)(); p=root/(row['rom']+'.sms')
    ident=int(row['initial_id']); mode='bios' if '(BIOS ' in p.name else 'cartridge'; pal=int('(Europe)' in p.name); region=int('(Japan)' in p.name); shots=[]; done=0; status='complete'; digest=hashlib.sha256(p.read_bytes()).hexdigest()
    try:
        assert digest==row['sha256'], 'ROM hash mismatch'
        for n,v in [('vdp_model',1),('video_standard',pal),('region',region)]:
            assert getattr(l,'ciphersms_set_'+n)(h,v),n
        assert getattr(l,'ciphersms_load_'+('bios' if mode=='bios' else 'rom'))(h,os.fsencode(p),err,512),err.value.decode()
        for n,v in [('vdp_model',1),('video_standard',pal),('region',region),('mapper',-1)]:
            assert getattr(l,'ciphersms_set_'+n)(h,v),n
        for f in range(1,frames+1):
            if press:
                for b,off in ((4,0),(5,180)):
                    l.ciphersms_set_button(h,b,int(f>=180+off and (f-180-off)%360<6))
            if not l.ciphersms_run_frame(h):status='early_stop';break
            done=f;l.ciphersms_read_audio(h,af,4096)
            if f%interval==0 or f==frames:
                w=C.c_uint32();ht=C.c_uint32();ptr=l.ciphersms_framebuffer(h,C.byref(w),C.byref(ht));a=np.ctypeslib.as_array(ptr,shape=(w.value*ht.value,));
                rgb=np.stack([(a>>16)&255,(a>>8)&255,a&255],axis=1).astype(np.uint8).reshape(ht.value,w.value,3);name=f'{ident:03}_{f:04}.png';Image.fromarray(rgb).save(out/name);shots.append(name)
        l.ciphersms_get_cpu_state(h,C.byref(c))
    except Exception as e:status='error:'+str(e)
    finally:l.ciphersms_destroy(h)
    return dict(id=ident,rom=row['rom'],sha256=digest,media=mode,model=1,pal=pal,region=region,input=int(press),frames=done,status=status,faulted=c.faulted,pc=f'{c.pc:04X}',captures=';'.join(shots))

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('lib');p.add_argument('roms',type=P.Path);p.add_argument('tracker',type=P.Path);p.add_argument('out',type=P.Path);p.add_argument('--frames',type=int,default=1200);p.add_argument('--interval',type=int,default=240);p.add_argument('--press',action='store_true');p.add_argument('--ids',default='');p.add_argument('--workers',type=int,default=4);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
    ids={int(x) for x in a.ids.split(',') if x};rows=[r for r in csv.DictReader(a.tracker.open()) if not ids or int(r['initial_id']) in ids]
    with F.ProcessPoolExecutor(max_workers=a.workers) as pool,(a.out/'results.csv').open('w',newline='') as f:
        w=None
        for r in pool.map(run,[(a.lib,a.roms,a.out,r,a.frames,a.interval,a.press) for r in rows]):
            if w is None:w=csv.DictWriter(f,fieldnames=r);w.writeheader()
            w.writerow(r);f.flush();print(r['id'],r['rom'],r['status'],r['faulted'],flush=True)
if __name__=='__main__':main()
