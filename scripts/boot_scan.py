#!/usr/bin/env python3
import ctypes as C, pathlib as P, sys, csv, time, os, concurrent.futures as F, hashlib
from PIL import Image
import numpy as np
ROOT=P.Path(sys.argv[1]); LIB=sys.argv[2]; OUT=P.Path(sys.argv[3]); FRAMES=int(sys.argv[4]); MAPPER=int(sys.argv[5]) if len(sys.argv)>5 else 0; PAL=int(sys.argv[6]) if len(sys.argv)>6 else 0; BIOS=sys.argv[7] if len(sys.argv)>7 else None
OUT.mkdir(parents=True,exist_ok=True)
BUTTON=int(os.environ.get('SMS_BUTTON','4'))
PRESS=[int(x) for x in os.environ.get('SMS_PRESS','').split(',') if x]
CAPTURE={int(x) for x in os.environ.get('SMS_CAPTURE','').split(',') if x}
class CPU(C.Structure):
 _fields_=[(x,C.c_uint16) for x in ('pc','sp','ix','iy')]+[(x,C.c_uint8) for x in ('a','f','b','c','d','e','h','l','iff1','iff2','halted','interrupt_mode','faulted')]+[('tstates',C.c_uint64)]
def setup():
 l=C.CDLL(LIB); p=C.c_void_p; u=C.c_uint32; z=C.c_size_t
 for n,args,r in [('create',[],p),('destroy',[p],None),('load_rom',[p,C.c_char_p,C.c_char_p,z],C.c_int),('load_bios',[p,C.c_char_p,C.c_char_p,z],C.c_int),('set_mapper',[p,C.c_int],C.c_int),('get_mapper',[p],C.c_int),('set_video_standard',[p,C.c_int],C.c_int),('set_vdp_model',[p,C.c_int],C.c_int),('set_button',[p,C.c_int,C.c_int],None),('run_frame',[p],C.c_int),('framebuffer',[p,C.POINTER(u),C.POINTER(u)],C.POINTER(u)),('get_cpu_state',[p,C.POINTER(CPU)],None),('read_audio',[p,C.POINTER(C.c_int16),z],z)]:
  f=getattr(l,'ciphersms_'+n); f.argtypes=args; f.restype=r
 return l
def run(pair):
 i,path=pair; l=setup(); h=l.ciphersms_create(); err=C.create_string_buffer(512); start=time.monotonic(); done=0; nonuniform=0; maxcolors=0; audio=0; distinct=set(); shots=[]; status='complete'; cpu=CPU(); last=None; af=(C.c_int16*4096)()
 try:
  if BIOS and not l.ciphersms_load_bios(h,os.fsencode(BIOS),err,512): raise RuntimeError(err.value.decode())
  if os.environ.get('SMS_BIOS_ONLY')=='1':
   if not l.ciphersms_load_bios(h,os.fsencode(path),err,512): raise RuntimeError(err.value.decode())
  elif not l.ciphersms_load_rom(h,os.fsencode(path),err,512): raise RuntimeError(err.value.decode())
  if MAPPER>=0: l.ciphersms_set_mapper(h,MAPPER)
  model=int(os.environ.get('SMS_MODEL','1'))
  if model not in (0,1):raise RuntimeError('SMS_MODEL must be 0 (SMS1) or 1 (SMS2)')
  l.ciphersms_set_vdp_model(h,model)
  active_mapper=l.ciphersms_get_mapper(h)
  if PAL: l.ciphersms_set_video_standard(h,PAL)
  for f in range(1,FRAMES+1):
   if PRESS: l.ciphersms_set_button(h,BUTTON,int(any(t<=f<t+5 for t in PRESS)))
   if not l.ciphersms_run_frame(h): status='early_stop'; break
   done=f; n=l.ciphersms_read_audio(h,af,4096); audio+=int(np.count_nonzero(np.ctypeslib.as_array(af)[:n]))
   w=C.c_uint32(); ht=C.c_uint32(); buf=l.ciphersms_framebuffer(h,C.byref(w),C.byref(ht)); px=np.ctypeslib.as_array(buf,shape=(w.value*ht.value,)); varied=bool(np.any(px!=px[0])); nonuniform+=varied
   if f%60==0 or f==FRAMES:
    colors=len(np.unique(px)); maxcolors=max(maxcolors,colors); distinct.add(hashlib.sha256(px.tobytes()).hexdigest());
    if f in (60,120,240,360,600,900,1200,1800,FRAMES) or f in CAPTURE:
     rgb=np.stack([(px>>16)&255,(px>>8)&255,px&255],axis=1).astype(np.uint8).reshape(ht.value,w.value,3); name=f'{i:03d}_{f:04d}.png'; Image.fromarray(rgb).save(OUT/name); shots.append(name)
  l.ciphersms_get_cpu_state(h,C.byref(cpu))
 except Exception as e: status='error:'+str(e)
 finally: l.ciphersms_destroy(h)
 return dict(id=i,rom=path.stem,sha256=hashlib.sha256(path.read_bytes()).hexdigest(),mapper=locals().get("active_mapper",-99),model=locals().get("model",1),pal=PAL,bios=bool(BIOS),frames=done,status=status,nonuniform_frames=nonuniform,max_sampled_colors=maxcolors,distinct_sampled_frames=len(distinct),nonzero_audio_samples=audio,pc=f'{cpu.pc:04X}',halted=cpu.halted,faulted=cpu.faulted,tstates=cpu.tstates,seconds=round(time.monotonic()-start,2),captures=';'.join(shots))
if __name__=='__main__':
 paths=sorted(ROOT.glob('*.sms')) if ROOT.is_dir() else [ROOT]; pairs=list(enumerate(paths,1));
 with F.ProcessPoolExecutor(max_workers=5) as pool, (OUT/'results.csv').open('w',newline='') as fp:
  futures=[pool.submit(run,x) for x in pairs]; writer=None
  for fut in F.as_completed(futures):
   row=fut.result();
   if writer is None: writer=csv.DictWriter(fp,fieldnames=row.keys());writer.writeheader()
   writer.writerow(row);fp.flush();print(row['id'],row['rom'],row['frames'],row['nonuniform_frames'],row['seconds'],flush=True)
