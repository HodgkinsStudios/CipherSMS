import ctypes as C, pathlib as P, sys
import numpy as np
from PIL import Image
lib=sys.argv[1]; rom=sys.argv[2]; out=P.Path(sys.argv[3]);out.mkdir(parents=True,exist_ok=True)
bios=sys.argv[4] if len(sys.argv)>4 else None
l=C.CDLL(lib);p=C.c_void_p;z=C.c_size_t;i=C.c_int;u=C.c_uint32
for n,args,r in [('create',[],p),('destroy',[p],None),('load_rom',[p,C.c_char_p,p,z],i),('load_bios',[p,C.c_char_p,p,z],i),('run_frame',[p],i),('framebuffer',[p,C.POINTER(u),C.POINTER(u)],C.POINTER(u)),('set_button',[p,i,i],None),('read_audio',[p,C.POINTER(C.c_int16),z],z),('state_size',[p],z),('save_state',[p,p,z],z),('load_state',[p,p,z,p,z],i),('set_vdp_model',[p,i],i),('set_video_standard',[p,i],i),('set_region',[p,i],i)]:
 f=getattr(l,'ciphersms_'+n);f.argtypes=args;f.restype=r
class Harness:
 def __init__(self,model=1,pal=0,region=0):
  self.h=l.ciphersms_create();self.err=C.create_string_buffer(512);self.af=(C.c_int16*4096)();assert l.ciphersms_load_rom(self.h,rom.encode(),self.err,512),self.err.value
  if bios:assert l.ciphersms_load_bios(self.h,bios.encode(),self.err,512),self.err.value
  l.ciphersms_set_vdp_model(self.h,model);l.ciphersms_set_video_standard(self.h,pal);l.ciphersms_set_region(self.h,region);self.run(600 if bios else 180)
 def run(self,n):
  for _ in range(n):assert l.ciphersms_run_frame(self.h);l.ciphersms_read_audio(self.h,self.af,4096)
 def press(self,b):
  l.ciphersms_set_button(self.h,b,1);self.run(5);l.ciphersms_set_button(self.h,b,0);self.run(15)
 def capture(self,name):
  w=u();ht=u();ptr=l.ciphersms_framebuffer(self.h,C.byref(w),C.byref(ht));px=np.ctypeslib.as_array(ptr,shape=(w.value*ht.value,));rgb=np.stack([(px>>16)&255,(px>>8)&255,px&255],axis=1).astype(np.uint8).reshape(ht.value,w.value,3);Image.fromarray(rgb).resize((w.value*2,ht.value*2),Image.Resampling.NEAREST).save(out/(name+'.png'))
 def save(self):
  n=l.ciphersms_state_size(self.h);b=C.create_string_buffer(n);assert l.ciphersms_save_state(self.h,b,n)==n;return b
 def load(self,b):assert l.ciphersms_load_state(self.h,b,len(b),self.err,512),self.err.value
 def close(self):l.ciphersms_destroy(self.h)
if __name__=='__main__':
 import csv, wave
 rows=[]
 # Test all eight combinations of VDP revision, TV timing and I/O region.
 for model in (0,1):
  for pal in (0,1):
   for region in (0,1):
    h=Harness(model,pal,region);prefix=f'm{model}_pal{pal}_jp{region}'
    h.capture(prefix+'_main')
    for _ in range(3):h.press(1)
    h.press(4);h.run(45);h.capture(prefix+'_system');h.close()
 # Navigate each video pattern separately from the same menu save.
 h=Harness();main=h.save();h.press(4);h.run(45);video=h.save();h.capture('video_menu')
 for n,name in enumerate(['pluge','color_bars','color_bleed','grid','stripes_checks','full_colors','linearity','drop_shadow','striped_sprite']):
  h.load(video)
  for _ in range(n):h.press(1)
  h.press(4);h.run(45);h.capture('video_'+name)
  rows.append({'section':'video','test':name,'result':'screen captured; visual/manual verification'})
 # Audio: controller directions trigger channels, B1 volume clip.
 h.load(main);h.press(1);h.press(4);h.run(45);audio=h.save();h.capture('audio_menu')
 for button,name in [(0,'tone0'),(3,'tone1'),(1,'tone2'),(2,'noise'),(4,'volume_clip')]:
  h.load(audio);l.ciphersms_set_button(h.h,button,1);pcm=[]
  for _ in range(60):
   assert l.ciphersms_run_frame(h.h);n=l.ciphersms_read_audio(h.h,h.af,4096);pcm.extend(h.af[:n])
  l.ciphersms_set_button(h.h,button,0);h.capture('audio_'+name)
  with wave.open(str(out/('audio_'+name+'.wav')),'wb') as f:f.setparams((1,2,44100,0,'NONE','not compressed'));f.writeframes(np.array(pcm,dtype='<i2').tobytes())
  rows.append({'section':'audio','test':name,'result':f'{len(pcm)} samples, {sum(v!=0 for v in pcm)} nonzero; listening/reference pending'})
 # Pad display for each direction/button plus reset and pause.
 h.load(main);h.press(1);h.press(1);h.press(4);h.run(45);pad=h.save();h.capture('pad_idle')
 for button,name in [(0,'up'),(1,'down'),(2,'left'),(3,'right'),(4,'button1'),(5,'button2'),(6,'pause'),(13,'reset')]:
  h.load(pad);l.ciphersms_set_button(h.h,button,1);h.run(10);h.capture('pad_'+name);l.ciphersms_set_button(h.h,button,0)
  rows.append({'section':'pad','test':name,'result':'screen captured; visual/manual verification'})
 h.close()
 with (out/'results.csv').open('w',newline='') as f:w=csv.DictWriter(f,fieldnames=rows[0].keys());w.writeheader();w.writerows(rows)
 print(f'8 system profiles; {len(rows)} subtests reached and captured')
