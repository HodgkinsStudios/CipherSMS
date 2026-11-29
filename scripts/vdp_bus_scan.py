#!/usr/bin/env python3
"""Compare opt-in VDP bus model with same-build default, plus lost-request telemetry.
Usage: vdp_bus_scan.py LIB ROM_DIR OUT.csv [frames=360] [model=1] [targeted|all]
Only supplied ROMs are used; no ROM files are output.
"""
import ctypes as C,pathlib as P,sys,csv,os,hashlib,concurrent.futures as F
lib,root,out=sys.argv[1:4];frames=int(sys.argv[4]) if len(sys.argv)>4 else 360;model=int(sys.argv[5]) if len(sys.argv)>5 else 1
l=C.CDLL(lib);p=C.c_void_p;z=C.c_size_t;u=C.c_uint32;i=C.c_int
class CPU(C.Structure):
 _fields_=[(x,C.c_uint16) for x in ('pc','sp','ix','iy')]+[(x,C.c_uint8) for x in ('a','f','b','c','d','e','h','l','iff1','iff2','halted','interrupt_mode','faulted')]+[('tstates',C.c_uint64)]
for n,args,r in [('create',[],p),('destroy',[p],None),('load_rom',[p,C.c_char_p,p,z],i),('set_vdp_model',[p,i],i),('set_vdp_bus_mode',[p,i],i),('get_vdp_bus_overruns',[p],C.c_uint64),('run_frame',[p],i),('framebuffer',[p,C.POINTER(u),C.POINTER(u)],C.POINTER(u)),('get_cpu_state',[p,C.POINTER(CPU)],None),('read_audio',[p,C.POINTER(C.c_int16),z],z)]:
 f=getattr(l,'ciphersms_'+n);f.argtypes=args;f.restype=r

def run(path):
 results=[];err=C.create_string_buffer(512)
 for mode in (0,1):
  h=l.ciphersms_create();af=(C.c_int16*4096)();pcm=hashlib.sha256();done=0;ns=0
  try:
   assert l.ciphersms_load_rom(h,os.fsencode(path),err,512),err.value;assert l.ciphersms_set_vdp_model(h,model);assert l.ciphersms_set_vdp_bus_mode(h,mode)
   for _ in range(frames):
    if not l.ciphersms_run_frame(h):break
    done+=1;n=l.ciphersms_read_audio(h,af,4096);ns+=n;pcm.update(C.string_at(af,n*2))
   w=u();ht=u();fb=l.ciphersms_framebuffer(h,C.byref(w),C.byref(ht));cpu=CPU();l.ciphersms_get_cpu_state(h,C.byref(cpu));fields=tuple(getattr(cpu,k) for k,_ in CPU._fields_)
   raw=C.string_at(fb,w.value*ht.value*4);colors=len(set(raw[x:x+4] for x in range(0,len(raw),4)));results.append((done,cpu.faulted,fields,hashlib.sha256(raw).hexdigest(),pcm.hexdigest(),ns,colors,l.ciphersms_get_vdp_bus_overruns(h)))
  finally:l.ciphersms_destroy(h)
 a,b=results
 return dict(rom=path.stem,model=model,default_frames=a[0],experimental_frames=b[0],default_fault=a[1],experimental_fault=b[1],same_cpu=a[2]==b[2],same_frame=a[3]==b[3],same_full_pcm=a[4]==b[4],default_colors=a[6],experimental_colors=b[6],experimental_overruns=b[7],default_frame_sha=a[3],experimental_frame_sha=b[3],default_pcm_sha=a[4],experimental_pcm_sha=b[4])
if __name__=='__main__':
 paths=sorted(P.Path(root).glob('*.sms'));names=['Sonic the Hedgehog','Sonic the Hedgehog 2','Sonic Chaos','Phantasy Star','After Burner','Alien Syndrome','R-Type','Shinobi','Space Harrier','Space Harrier 3-D','Fantasy Zone','Fantasy Zone II - The Tears of Opa-Opa','Wonder Boy in Monster World','Wonder Boy III - The Dragon\'s Trap','Kenseiden','Terminator 2 - Judgment Day','DARC','Mickey\'s Ultimate Challenge','Ghost House','My Hero','Alex Kidd in Miracle World','Action Fighter','Zillion','Golden Axe','Out Run','Dynamite Dux','Double Dragon','Golvellius - Valley of Doom','Thunder Blade','Waimanu - Scary Monsters Saga']
 if len(sys.argv)<=6 or sys.argv[6]!='all':paths=[p for p in paths if p.stem in names]
 assert paths
 with F.ProcessPoolExecutor(max_workers=int(os.environ.get('WORKERS','2'))) as pool,open(out,'w',newline='') as f:
  w=None
  for r in pool.map(run,paths):
   if w is None:w=csv.DictWriter(f,fieldnames=r.keys());w.writeheader()
   w.writerow(r);f.flush();print(r['rom'],r['experimental_frames'],r['same_frame'],r['experimental_overruns'],flush=True)
