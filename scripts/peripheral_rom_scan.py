#!/usr/bin/env python3
"""Targeted gun/shutter smoke scan. No game-specific hardware behavior. Usage: LIB ROM_DIR OUT_DIR."""
import ctypes as C, csv, pathlib as P, sys, concurrent.futures as F, hashlib
from PIL import Image
import numpy as np
lib,romdir,out=sys.argv[1:];romdir=P.Path(romdir);out=P.Path(out);out.mkdir(parents=True,exist_ok=True)
guns=['Gangster Town','Rescue Mission','Safari Hunt','Shooting Gallery','Space Gun','Wanted','Rambo III','Missile Defense 3-D']
stereo=['Blade Eagle 3-D','Maze Hunter 3-D','Missile Defense 3-D','OutRun 3-D','Poseidon Wars 3-D','Space Harrier 3-D','Zaxxon 3-D']
def run(task):
 name,gun=task;l=C.CDLL(lib);p=C.c_void_p;z=C.c_size_t;i=C.c_int;u=C.c_uint32
 for n,args,r in [('create',[],p),('destroy',[p],None),('load_rom',[p,C.c_char_p,p,z],i),('run_frame',[p],i),('framebuffer',[p,C.POINTER(u),C.POINTER(u)],C.POINTER(u)),('set_light_phaser',[p,u,i],i),('set_light_phaser_aim',[p,u,i,i,i],i),('get_segascope_eye',[p],i),('read_port',[p,C.c_uint16],C.c_uint8),('read_audio',[p,C.POINTER(C.c_int16),z],z),('set_button',[p,i,i],None)]:
  f=getattr(l,'ciphersms_'+n);f.argtypes=args;f.restype=r
 path=romdir/(name+'.sms');h=l.ciphersms_create();error=C.create_string_buffer(512);frames=0;eye=set();hchanges=0;colors=0;last=None;af=(C.c_int16*4096)();status='complete'
 try:
  assert l.ciphersms_load_rom(h,str(path).encode(),error,512),error.value
  if gun:assert l.ciphersms_set_light_phaser(h,0,1)
  for f in range(1,241):
   press=any(start<=f<start+5 for start in (90,150,210))
   if gun:assert l.ciphersms_set_light_phaser_aim(h,0,128,96,int(press))
   else:l.ciphersms_set_button(h,4,int(press))
   if not l.ciphersms_run_frame(h):status='early_stop';break
   frames=f;eye.add(l.ciphersms_get_segascope_eye(h));hc=l.ciphersms_read_port(h,0x7f)
   if last is not None and hc!=last:hchanges+=1
   last=hc;l.ciphersms_read_audio(h,af,4096)
   if f in (60,120,180,240):
    w=u();ht=u();ptr=l.ciphersms_framebuffer(h,C.byref(w),C.byref(ht));px=np.ctypeslib.as_array(ptr,shape=(w.value*ht.value,));colors=max(colors,len(np.unique(px)))
    rgb=np.stack([(px>>16)&255,(px>>8)&255,px&255],axis=1).astype(np.uint8).reshape(ht.value,w.value,3)
    Image.fromarray(rgb).save(out/(name+('_gun' if gun else '_pad')+f'_{f}.png'))
 except Exception as e:status=str(e)
 finally:l.ciphersms_destroy(h)
 return dict(rom=name,profile='light_phaser' if gun else 'standard_pad',frames=frames,status=status,observed_shutter_states=';'.join(map(str,sorted(eye))),sampled_H_latch_changes=hchanges,max_sampled_colors=colors)
if __name__=='__main__':
 tasks=[(n,True) for n in guns if (romdir/(n+'.sms')).exists()]+[(n,False) for n in stereo if (romdir/(n+'.sms')).exists()]
 with F.ProcessPoolExecutor(max_workers=4) as pool:rows=list(pool.map(run,tasks))
 with (out/'results.csv').open('w',newline='') as f:w=csv.DictWriter(f,fieldnames=rows[0].keys());w.writeheader();w.writerows(rows)
 print(*rows,sep='\n')
