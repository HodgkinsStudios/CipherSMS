import ctypes as C, sys, pathlib as P, numpy as np
from PIL import Image
lib,rom,out,model,pal,*args=sys.argv[1:]; out=P.Path(out);out.mkdir(parents=True,exist_ok=True)
l=C.CDLL(lib);p=C.c_void_p;z=C.c_size_t;i=C.c_int;u=C.c_uint32
for n,a,r in [('create',[],p),('destroy',[p],None),('load_rom',[p,C.c_char_p,p,z],i),('run_frame',[p],i),('framebuffer',[p,C.POINTER(u),C.POINTER(u)],C.POINTER(u)),('set_button',[p,i,i],None),('read_audio',[p,C.POINTER(C.c_int16),z],z),('set_vdp_model',[p,i],i),('set_video_standard',[p,i],i),('set_region',[p,i],i)]:
 f=getattr(l,'ciphersms_'+n);f.argtypes=a;f.restype=r
h=l.ciphersms_create();err=C.create_string_buffer(512);af=(C.c_int16*4096)();assert l.ciphersms_load_rom(h,rom.encode(),err,512),err.value
l.ciphersms_set_vdp_model(h,int(model));l.ciphersms_set_video_standard(h,int(pal));l.ciphersms_set_region(h,0)
if args:
 f=l.ciphersms_set_vdp_bus_mode;f.argtypes=[p,i];f.restype=i;assert f(h,int(args[0]))
frame=0
def run(n):
 global frame
 for _ in range(n):assert l.ciphersms_run_frame(h),frame;frame+=1;l.ciphersms_read_audio(h,af,4096)
def shot(name):
 w=u();ht=u();ptr=l.ciphersms_framebuffer(h,C.byref(w),C.byref(ht));a=np.ctypeslib.as_array(ptr,shape=(w.value*ht.value,));rgb=np.stack([(a>>16)&255,(a>>8)&255,a&255],axis=1).astype(np.uint8).reshape(ht.value,w.value,3);im=Image.fromarray(rgb);im.resize((im.width*3,im.height*3),Image.Resampling.NEAREST).save(out/(name+'.png'));print(frame,name,flush=True)
try:
 run(180);shot('menu');
 for n in range(5):
  l.ciphersms_set_button(h,4,1);run(6);l.ciphersms_set_button(h,4,0);run(300);shot(f'page{n+1}')
finally:l.ciphersms_destroy(h)
