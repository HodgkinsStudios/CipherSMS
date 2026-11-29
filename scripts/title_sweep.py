#!/usr/bin/env python3
"""Deterministic ROM title/intro/attract-mode evidence; not a compatibility oracle.

Requires Python 3, numpy and Pillow. Inputs are external user-owned ROM files.
The manifest records explicit hardware profiles and controller scripts. Filename
region tags guide test configuration ONLY; no ROM-dependent core behavior.
Usage: title_sweep.py LIB ROM_DIR OUTPUT_DIR --frames 1800 --native-profile --press
       title_sweep.py LIB ROM_DIR OUTPUT_DIR --manifest tasks.csv
Manifest columns: rom (filename incl .sms), model, pal, region, mapper, bios, input.
BIOS=1 requires --bios; input=1 uses a generic alternate-button skip script.
"""
import argparse, ctypes as C, pathlib as P, os, csv, hashlib, concurrent.futures as F
import numpy as np
from PIL import Image
class CPU(C.Structure):
    _fields_=[(x,C.c_uint16) for x in ('pc','sp','ix','iy')]+[(x,C.c_uint8) for x in ('a','f','b','c','d','e','h','l','iff1','iff2','halted','interrupt_mode','faulted')]+[('tstates',C.c_uint64)]
def api(lib):
    l=C.CDLL(lib); p=C.c_void_p; i=C.c_int; u=C.c_uint32; z=C.c_size_t
    for n,args,r in [('create',[],p),('destroy',[p],None),('load_rom',[p,C.c_char_p,p,z],i),('load_bios',[p,C.c_char_p,p,z],i),('set_mapper',[p,i],i),('get_mapper',[p],i),('set_vdp_model',[p,i],i),('set_video_standard',[p,i],i),('set_region',[p,i],i),('set_button',[p,i,i],None),('run_frame',[p],i),('framebuffer',[p,C.POINTER(u),C.POINTER(u)],C.POINTER(u)),('get_cpu_state',[p,C.POINTER(CPU)],None),('read_audio',[p,C.POINTER(C.c_int16),z],z)]:
        f=getattr(l,'ciphersms_'+n);f.argtypes=args;f.restype=r
    return l

def run(args):
    lib,root,out,bios_path,frames,task=args; l=api(lib); h=l.ciphersms_create(); err=C.create_string_buffer(512); af=(C.c_int16*4096)(); c=CPU(); u=C.c_uint32
    pth=root/task['rom']; nvar=audio=done=maxcol=0; hashes=set(); captures=[]; status='complete'; audio_hash=hashlib.sha256(); mapper=-99
    if not h:raise RuntimeError('create failed')
    try:
        if task['bios']:
            if not bios_path:raise RuntimeError('BIOS required by manifest')
            if not l.ciphersms_load_bios(h,os.fsencode(bios_path),err,512):raise RuntimeError(err.value.decode())
        if not l.ciphersms_load_rom(h,os.fsencode(pth),err,512):raise RuntimeError(err.value.decode())
        for k,n in [('model','vdp_model'),('pal','video_standard'),('region','region'),('mapper','mapper')]:
            if not getattr(l,'ciphersms_set_'+n)(h,task[k]):raise RuntimeError('invalid '+k)
        mapper=l.ciphersms_get_mapper(h)
        bus_mode=task.get('bus_mode',0)
        if bus_mode:
            setter=l.ciphersms_set_vdp_bus_mode;setter.argtypes=[C.c_void_p,C.c_int];setter.restype=C.c_int
            if not setter(h,bus_mode):raise RuntimeError('invalid bus mode')
        for f in range(1,frames+1):
            if task['input']:
                for b,offset in ((4,0),(5,180)):
                    l.ciphersms_set_button(h,b,int(f>=180+offset and (f-180-offset)%360<6))
            if not l.ciphersms_run_frame(h):status='early_stop';break
            done=f;n=l.ciphersms_read_audio(h,af,4096);audio+=int(np.count_nonzero(np.ctypeslib.as_array(af)[:n]));audio_hash.update(C.string_at(af,n*2))
            w=u();ht=u();ptr=l.ciphersms_framebuffer(h,C.byref(w),C.byref(ht));a=np.ctypeslib.as_array(ptr,shape=(w.value*ht.value,));nvar+=bool(np.any(a!=a[0]))
            if f%60==0 or f==frames:
                maxcol=max(maxcol,len(np.unique(a)));hashes.add(hashlib.sha256(a.tobytes()).hexdigest())
            if f in (60,120,240,360,600,900,1200,1500,1800,2400,3000,3600,4200,4800,5400,6000,6600,7200,8400,9600) or f==frames:
                rgb=np.stack([(a>>16)&255,(a>>8)&255,a&255],axis=1).astype(np.uint8).reshape(ht.value,w.value,3);name=f"{task['id']:03}_{f:04}.png";Image.fromarray(rgb).save(out/name);captures.append(name)
        l.ciphersms_get_cpu_state(h,C.byref(c))
    except Exception as e:status='error:'+str(e)
    finally:l.ciphersms_destroy(h)
    return dict(**task,sha256=hashlib.sha256(pth.read_bytes()).hexdigest(),active_mapper=mapper,frames=done,status=status,nonuniform=nvar,maxcolors=maxcol,distinct=len(hashes),nonzero_audio_samples=audio,pcm_sha256=audio_hash.hexdigest(),pc=f'{c.pc:04X}',sp=f'{c.sp:04X}',iff1=c.iff1,halted=c.halted,faulted=c.faulted,tstates=c.tstates,captures=';'.join(captures))

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('lib');p.add_argument('rom_dir',type=P.Path);p.add_argument('out',type=P.Path);p.add_argument('--frames',type=int,default=1800);p.add_argument('--native-profile',action='store_true');p.add_argument('--press',action='store_true');p.add_argument('--bus-mode',type=int,choices=(0,1),default=0,help='0 default immediate, 1 experimental VDP access slots');p.add_argument('--manifest',type=P.Path);p.add_argument('--bios',type=P.Path);p.add_argument('--workers',type=int,default=4);a=p.parse_args()
    if not 1<=a.frames<=10000 or not 1<=a.workers<=32:p.error('invalid frames/workers')
    a.out.mkdir(parents=True,exist_ok=True); tasks=[]
    if a.manifest:
        for r in csv.DictReader(a.manifest.open()):tasks.append(dict(rom=r['rom'],**{k:int(r[k]) for k in ('model','pal','region','mapper','bios','input')}))
    else:
        for path in sorted(a.rom_dir.glob('*.sms')):
            tasks.append(dict(rom=path.name,model=1,pal=int(a.native_profile and '(Europe)' in path.name),region=int(a.native_profile and '(Japan)' in path.name),mapper=-1,bios=0,input=int(a.press)))
    for n,r in enumerate(tasks,1):r['id']=n;r['bus_mode']=a.bus_mode
    if not tasks:p.error('no ROMs')
    with (a.out/'manifest.csv').open('w',newline='') as f:w=csv.DictWriter(f,fieldnames=tasks[0]);w.writeheader();w.writerows(tasks)
    with F.ProcessPoolExecutor(max_workers=a.workers) as pool,(a.out/'results.csv').open('w',newline='') as f:
        w=None
        for future in F.as_completed([pool.submit(run,(a.lib,a.rom_dir,a.out,a.bios,a.frames,t)) for t in tasks]):
            r=future.result()
            if w is None:w=csv.DictWriter(f,fieldnames=r);w.writeheader()
            w.writerow(r);f.flush();print(r['id'],r['rom'],r['frames'],r['status'],r['nonuniform'],flush=True)
if __name__=='__main__':main()
