#!/usr/bin/env python3
"""Generate a synthetic Z80 polling ROM, validate Sports Pad packets via CPU I/O."""
import ctypes as C, pathlib as P, sys, tempfile, itertools, csv
lib, output=sys.argv[1:3]; l=C.CDLL(lib);p=C.c_void_p;i=C.c_int;u=C.c_uint;z=C.c_size_t
for n,args,r in [('create',[],p),('destroy',[p],None),('load_rom',[p,C.c_char_p,p,z],i),('run_frame',[p],i),('set_video_standard',[p,i],i),('set_analog_device',[p,u,i],i),('move_sports_pad',[p,u,i,i],i),('read_memory',[p,C.c_uint16],C.c_uint8),('state_size',[p],z),('save_state',[p,p,z],z),('load_state',[p,p,z,p,z],i)]:
 f=getattr(l,'ciphersms_'+n);f.argtypes=args;f.restype=r
rows=[]; expected=[0x37,0x05,0x16,0x07,0x18]
with tempfile.TemporaryDirectory() as d:
 for port in (0,1):
  code=bytearray([0x21,0,0xc0,0x06,0]);start=len(code)
  code.extend([0xdb,0xdc,0xe6,0x3f] if port==0 else [0xdb,0xdd,0xe6,15])
  code.extend([0x77,0x23,0x10,0]);code[-1]=(start-len(code))&255;code.extend([0x76,0x18,0xfd]);rom=P.Path(d)/f'poll{port}.sms';rom.write_bytes(code.ljust(32768,b'\0'))
  for pal in (0,1):
   h=l.ciphersms_create();err=C.create_string_buffer(512)
   try:
    assert l.ciphersms_load_rom(h,str(rom).encode(),err,512),err.value
    assert l.ciphersms_set_video_standard(h,pal);assert l.ciphersms_set_analog_device(h,port,3);assert l.ciphersms_move_sports_pad(h,port,0x56,0x78)
    n=l.ciphersms_state_size(h);state=C.create_string_buffer(n);assert l.ciphersms_save_state(h,state,n)==n
    def run():
     assert l.ciphersms_run_frame(h);return [l.ciphersms_read_memory(h,0xc000+j) for j in range(256)]
    samples=run();assert l.ciphersms_load_state(h,state,n,err,512),err.value;assert samples==run()
    runs=[k for k,g in itertools.groupby(samples)];print(port,pal,len(runs),[hex(x) for x in runs[:15]])
    want=expected if port==0 else [v>>2 for v in expected]
    assert len(runs)>20 and all(v==want[j%5] for j,v in enumerate(runs)),runs
    rows.append([port,pal,len(samples),len(runs)-1,'PASS',' '.join(f'{v:02x}' for v in samples)])
   finally:l.ciphersms_destroy(h)
with open(output,'w',newline='') as f:
 w=csv.writer(f);w.writerow(['port','pal','samples','observed_edges','status','raw_pin_samples']);w.writerows(rows)
