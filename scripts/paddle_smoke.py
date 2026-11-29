#!/usr/bin/env python3
"""Exercise Japanese Paddle Control in two user-supplied games. No ROM content bundled."""
import ctypes as C, pathlib as P, sys, hashlib, csv
import numpy as np
from PIL import Image
lib, romdir, out = sys.argv[1:4]; out=P.Path(out);out.mkdir(parents=True,exist_ok=True)
l=C.CDLL(lib);p=C.c_void_p;z=C.c_size_t;i=C.c_int;u=C.c_uint32
for n,args,r in [('create',[],p),('destroy',[p],None),('load_rom',[p,C.c_char_p,p,z],i),('run_frame',[p],i),('framebuffer',[p,C.POINTER(u),C.POINTER(u)],C.POINTER(u)),('set_button',[p,i,i],None),('read_audio',[p,C.POINTER(C.c_int16),z],z),('set_region',[p,i],i),('set_analog_device',[p,u,i],i),('set_paddle_position',[p,u,u],i),('state_size',[p],z),('save_state',[p,p,z],z),('load_state',[p,p,z,p,z],i)]:
 f=getattr(l,'ciphersms_'+n);f.argtypes=args;f.restype=r
rows=[]
for name in ['Woody Pop','Galactic Protector']:
 h=l.ciphersms_create();err=C.create_string_buffer(512);af=(C.c_int16*4096)()
 try:
  assert l.ciphersms_set_region(h,1);assert l.ciphersms_load_rom(h,str(P.Path(romdir)/(name+'.sms')).encode(),err,512),err.value
  assert l.ciphersms_set_analog_device(h,0,1);assert l.ciphersms_set_paddle_position(h,0,128)
  def run(n):
   for _ in range(n):assert l.ciphersms_run_frame(h);l.ciphersms_read_audio(h,af,4096)
  def capture(label):
   w=u();ht=u();px=np.ctypeslib.as_array(l.ciphersms_framebuffer(h,C.byref(w),C.byref(ht)),shape=(w.value*ht.value,)).copy();rgb=np.stack([(px>>16)&255,(px>>8)&255,px&255],axis=1).astype(np.uint8).reshape(ht.value,w.value,3);Image.fromarray(rgb).save(out/(name+'_'+label+'.png'));return hashlib.sha256(px.tobytes()).hexdigest()
  run(600);capture('title');l.ciphersms_set_button(h,4,1);run(5);l.ciphersms_set_button(h,4,0);run(180);capture('after_start')
  n=l.ciphersms_state_size(h);s=C.create_string_buffer(n);assert l.ciphersms_save_state(h,s,n)==n
  hashes=[]
  for pos in (0,64,128,192,255):
   assert l.ciphersms_load_state(h,s,n,err,512),err.value;assert l.ciphersms_set_paddle_position(h,0,pos);run(60);hashes.append(capture(str(pos)))
  rows.append(dict(rom=name,frames_after_start=180,positions_tested=5,unique_final_screens=len(set(hashes)),status='completed; visually inspect gameplay'))
 finally:l.ciphersms_destroy(h)
with (out/'results.csv').open('w',newline='') as f:
 w=csv.DictWriter(f,fieldnames=rows[0].keys());w.writeheader();w.writerows(rows)
print(rows)
