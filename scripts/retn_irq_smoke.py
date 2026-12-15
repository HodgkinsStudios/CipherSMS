#!/usr/bin/env python3
"""Synthetic ROM exercises CP007 return IRQ inhibit and portable state via C API."""
import ctypes as C, pathlib as P, sys, tempfile, csv
from title_sweep import api, CPU
lib,out=sys.argv[1:]; l=api(lib);p=C.c_void_p;i=C.c_int;z=C.c_size_t
for n,args,r in [('step_cpu',[p],i),('state_size',[p],z),('save_state',[p,p,z],z),('load_state',[p,p,z,p,z],i),('request_irq',[p],None),('clear_irq',[p],None)]:
 f=getattr(l,'ciphersms_'+n);f.argtypes=args;f.restype=r
rows=[]
with tempfile.TemporaryDirectory() as d:
 for op in (0x45,0x4d,0x55,0x5d,0x65,0x6d,0x75,0x7d):
  rom=bytearray(32768);rom[:8]=bytes([0x31,0,0xd0,0xed,0x56,0xfb,0,0]);rom[0x66:0x68]=bytes([0xed,op]);path=P.Path(d)/'retn.sms';path.write_bytes(rom)
  for model in (0,1):
   for pal in (0,1):
    h=l.ciphersms_create();err=C.create_string_buffer(512);cpu=CPU()
    try:
     assert l.ciphersms_load_rom(h,str(path).encode(),err,512),err.value;assert l.ciphersms_set_vdp_model(h,model);assert l.ciphersms_set_video_standard(h,pal)
     def step(n):assert l.ciphersms_step_cpu(h)==n
     def snap():l.ciphersms_get_cpu_state(h,C.byref(cpu));return (cpu.pc,cpu.sp,cpu.iff1,cpu.iff2,cpu.tstates)
     for cycles in (10,8,4,4):step(cycles)
     assert snap()[:4]==(7,0xd000,1,1)
     l.ciphersms_set_button(h,6,1);step(11);assert snap()[:4]==(0x66,0xcffe,0,1)
     l.ciphersms_request_irq(h);step(14);assert snap()[:4]==(7,0xd000,1,1)
     n=l.ciphersms_state_size(h);state=C.create_string_buffer(n);assert l.ciphersms_save_state(h,state,n)==n
     def finish():
      step(4);assert snap()[:4]==(8,0xd000,1,1);step(13);assert snap()[:4]==(0x38,0xcffe,0,0)
      n=l.ciphersms_state_size(h);end=C.create_string_buffer(n);assert l.ciphersms_save_state(h,end,n)==n;return snap(),end.raw
     result=finish();assert l.ciphersms_load_state(h,state,n,err,512),err.value;assert result==finish()
     rows.append([hex(op),model,pal,'PASS','PASS'])
    finally:l.ciphersms_destroy(h)
with open(out,'w',newline='') as f:
 w=csv.writer(f);w.writerow(['opcode','model','pal','irq_boundary','state_replay']);w.writerows(rows)
print(len(rows),'public API RETN/RETI IRQ boundary and exact state replay cases PASS')
