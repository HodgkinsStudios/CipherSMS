#!/usr/bin/env python3
"""Paired ROM runs: final framebuffer, CPU endpoint, exact PCM and aligned RMS.
Usage: rom_audio_compare.py OLD_LIB NEW_LIB ROM_DIR OUTPUT.csv FRAMES MODEL
NATIVE_PROFILE=1 selects PAL for (Europe) and Japan I/O for (Japan) filename
tags. This is a test heuristic, not region detection or hardware truth.
CAPTURE_DIR optionally saves changed final frames. WORKERS selects concurrency.
All RMS metrics are unweighted signed PCM counts, not perceptual loudness.
"""
import ctypes as C, pathlib as P, sys, csv, os, hashlib, concurrent.futures as F
from PIL import Image
import numpy as np
old,new,root,out,frames,model=sys.argv[1:];frames=int(frames);model=int(model);region=int(os.environ.get('REGION','0'));native=os.environ.get('NATIVE_PROFILE','0')=='1'
class CPU(C.Structure):
 _fields_=[(x,C.c_uint16) for x in ('pc','sp','ix','iy')]+[(x,C.c_uint8) for x in ('a','f','b','c','d','e','h','l','iff1','iff2','halted','interrupt_mode','faulted')]+[('tstates',C.c_uint64)]
def lib(path):
 l=C.CDLL(path);p=C.c_void_p;z=C.c_size_t;u=C.c_uint32
 for n,args,r in [('create',[],p),('destroy',[p],None),('load_rom',[p,C.c_char_p,p,z],C.c_int),('set_vdp_model',[p,C.c_int],C.c_int),('set_region',[p,C.c_int],C.c_int),('set_video_standard',[p,C.c_int],C.c_int),('run_frame',[p],C.c_int),('framebuffer',[p,C.POINTER(u),C.POINTER(u)],C.POINTER(u)),('get_cpu_state',[p,C.POINTER(CPU)],None),('read_audio',[p,C.POINTER(C.c_int16),z],z)]:
  f=getattr(l,'ciphersms_'+n);f.argtypes=args;f.restype=r
 return l
libs=None
def init():
 global libs;libs=[lib(old),lib(new)]
def run(path):
 results=[];images=[];streams=[];pal=int(native and '(Europe)' in path.name);localregion=int('(Japan)' in path.name) if native else region;err=C.create_string_buffer(512)
 for l in libs:
  h=l.ciphersms_create();af=(C.c_int16*4096)();hash_pcm=hashlib.sha256();n_total=0;done=0;pcm=[]
  try:
   assert l.ciphersms_load_rom(h,os.fsencode(path),err,512),err.value;assert l.ciphersms_set_vdp_model(h,model);assert l.ciphersms_set_region(h,localregion);assert l.ciphersms_set_video_standard(h,pal)
   for _ in range(frames):
    if not l.ciphersms_run_frame(h):break
    done+=1;n=l.ciphersms_read_audio(h,af,4096);n_total+=n;hash_pcm.update(C.string_at(af,n*2));pcm.append(np.ctypeslib.as_array(af)[:n].copy())
   w=C.c_uint32();ht=C.c_uint32();fb=l.ciphersms_framebuffer(h,C.byref(w),C.byref(ht));cpu=CPU();l.ciphersms_get_cpu_state(h,C.byref(cpu));fields=tuple(getattr(cpu,k) for k,_ in CPU._fields_)
   pixels=C.string_at(fb,w.value*ht.value*4); a=np.frombuffer(pixels,dtype=np.uint32); colors=len(np.unique(a)); rgb=np.stack([(a>>16)&255,(a>>8)&255,a&255],axis=1).astype(np.uint8).reshape(ht.value,w.value,3);images.append(Image.fromarray(rgb));results.append((done,cpu.faulted,fields,hashlib.sha256(pixels).hexdigest(),hash_pcm.hexdigest(),n_total,colors))
   streams.append(np.concatenate(pcm).astype(np.float64) if pcm else np.array([],dtype=np.float64))
  finally:l.ciphersms_destroy(h)
 a,b=results
 n=min(len(streams[0]),len(streams[1]));x,y=streams[0][:n],streams[1][:n]
 rms=lambda v:float(np.sqrt(np.mean(v*v))) if len(v) else 0.0
 diff=x-y; old_rms=rms(x);new_rms=rms(y);error_rms=rms(diff);peak_error=float(np.max(np.abs(diff))) if n else 0.;changed=int(np.count_nonzero(diff));
 # Compare aligned samples, not a psychoacoustic metric; even benign timing
 # shifts can produce a large error on square-wave transitions. Do not infer
 # hardware fidelity or audible distortion from the aggregate alone.
 if a[3]!=b[3] and os.environ.get('CAPTURE_DIR'):
  d=P.Path(os.environ['CAPTURE_DIR']);d.mkdir(parents=True,exist_ok=True);im=Image.new('RGB',(images[0].width+images[1].width,max(images[0].height,images[1].height)));im.paste(images[0],(0,0));im.paste(images[1],(images[0].width,0));im.save(d/(path.stem+'.png'))
 return dict(old_colors=a[6],new_colors=b[6],rom=path.stem,sha256=hashlib.sha256(path.read_bytes()).hexdigest(),model=model,region=localregion,pal=pal,old_frames=a[0],new_frames=b[0],old_fault=a[1],new_fault=b[1],same_cpu=a[2]==b[2],same_frame=a[3]==b[3],same_full_pcm=a[4]==b[4],old_samples=a[5],new_samples=b[5],old_frame_sha=a[3],new_frame_sha=b[3],old_pcm_sha=a[4],new_pcm_sha=b[4],aligned_samples=n,changed_pcm_samples=changed,old_rms=round(old_rms,5),new_rms=round(new_rms,5),pcm_error_rms=round(error_rms,5),peak_pcm_error=round(peak_error,5))
if __name__=='__main__':
 paths=sorted(P.Path(root).glob('*.sms'));assert paths
 with F.ProcessPoolExecutor(max_workers=int(os.environ.get('WORKERS','4')),initializer=init) as pool,open(out,'w',newline='') as f:
  w=None
  for i,r in enumerate(pool.map(run,paths),1):
   if w is None:w=csv.DictWriter(f,fieldnames=r.keys());w.writeheader()
   w.writerow(r);f.flush();print(i,r['rom'],r['same_cpu'],r['same_frame'],r['same_full_pcm'],flush=True)
