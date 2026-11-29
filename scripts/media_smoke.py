#!/usr/bin/env python3
"""Compare explicitly mounted card/expansion ROMs with the same cartridge.
Usage: media_smoke.py LIB BIOS ROM_DIRECTORY OUTPUT_DIRECTORY
No ROM data is stored in the report. Titles named here are test inputs only.
"""
import ctypes as C, pathlib as P, sys, csv, hashlib
import numpy as np
from PIL import Image,ImageDraw
lib,bios,romdir,output=sys.argv[1:];romdir=P.Path(romdir);out=P.Path(output);out.mkdir(parents=True,exist_ok=True)
l=C.CDLL(lib);p=C.c_void_p;z=C.c_size_t;i=C.c_int;u=C.c_uint32
for n,args,r in [('create',[],p),('destroy',[p],None),('load_rom',[p,C.c_char_p,p,z],i),('load_bios',[p,C.c_char_p,p,z],i),('load_media',[p,i,C.c_char_p,p,z],i),('run_frame',[p],i),('framebuffer',[p,C.POINTER(u),C.POINTER(u)],C.POINTER(u)),('set_mapper',[p,i],i),('set_vdp_model',[p,i],i),('read_audio',[p,C.POINTER(C.c_int16),z],z),('read_memory',[p,C.c_uint16],C.c_uint8)]:
 f=getattr(l,'ciphersms_'+n);f.argtypes=args;f.restype=r
rows=[];images=[]
for title in ('Ghost House','My Hero','Spy vs. Spy','TransBot'):
 file=romdir/(title+'.sms');data=file.read_bytes();assert len(data)==32768
 for mode in ('cart','card','expansion','card+cart'):
  h=l.ciphersms_create();err=C.create_string_buffer(512);l.ciphersms_set_vdp_model(h,0);l.ciphersms_set_mapper(h,7)
  assert l.ciphersms_load_bios(h,bios.encode(),err,512),err.value
  if mode=='cart':assert l.ciphersms_load_rom(h,str(file).encode(),err,512),err.value
  else:
   if mode=='card+cart':assert l.ciphersms_load_rom(h,str(romdir/'Action Fighter.sms').encode(),err,512),err.value
   assert l.ciphersms_load_media(h,int(mode=='expansion'),str(file).encode(),err,512),err.value
  af=(C.c_int16*4096)();varied=0
  for _ in range(600):
   assert l.ciphersms_run_frame(h),f'{title} {mode}';l.ciphersms_read_audio(h,af,4096)
  w=u();ht=u();ptr=l.ciphersms_framebuffer(h,C.byref(w),C.byref(ht));px=np.ctypeslib.as_array(ptr,shape=(w.value*ht.value,)).copy();rgb=np.stack([(px>>16)&255,(px>>8)&255,px&255],axis=1).astype(np.uint8).reshape(ht.value,w.value,3);image=Image.fromarray(rgb)
  match=sum(l.ciphersms_read_memory(h,a)==data[a] for a in range(0,0x8000,257));n=len(range(0,0x8000,257));rows.append(dict(title=title,mode=mode,frames=600,rom_probe_matches=match,rom_probe_count=n,colors=len(np.unique(px)),screen_sha256=hashlib.sha256(rgb.tobytes()).hexdigest()));images.append((title,mode,image));l.ciphersms_destroy(h)
with (out/'results.csv').open('w',newline='') as f:w=csv.DictWriter(f,fieldnames=rows[0].keys());w.writeheader();w.writerows(rows)
canvas=Image.new('RGB',(4*256,4*(192+20)),'#111111');d=ImageDraw.Draw(canvas)
for idx,(title,mode,img) in enumerate(images):x=idx%4*256;y=idx//4*(192+20);d.text((x+3,y+3),f'{title} / {mode}',fill='white');canvas.paste(img,(x,y+20))
canvas.save(out/'media_contact.png');print('\n'.join(str(r) for r in rows))
