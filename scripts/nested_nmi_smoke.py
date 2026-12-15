#!/usr/bin/env python3
"""Run a synthetic SMS ROM through the public C ABI with nested Pause NMIs."""
import ctypes as C, pathlib as P, sys, tempfile, csv
from title_sweep import api, CPU
old,new,out=sys.argv[1:];p=C.c_void_p;i=C.c_int;z=C.c_size_t
rows=[]
with tempfile.TemporaryDirectory() as d:
 rom=bytearray(32768);rom[:7]=bytes([0x31,0,0xd0,0xfb,0,0x76,0]);rom[0x66:0x6a]=bytes([0xed,0x57,0xed,0x45]);path=P.Path(d)/'pause.sms';path.write_bytes(rom)
 for label,lib in [('CP005',old),('CP006',new)]:
  l=api(lib)
  for n,args,r in [('step_cpu',[p],i),('state_size',[p],z),('save_state',[p,p,z],z),('load_state',[p,p,z,p,z],i)]:
   f=getattr(l,'ciphersms_'+n);f.argtypes=args;f.restype=r
  for model in (0,1):
   for pal in (0,1):
    h=l.ciphersms_create();err=C.create_string_buffer(512);cpu=CPU()
    try:
     assert l.ciphersms_load_rom(h,str(path).encode(),err,512),err.value;assert l.ciphersms_set_vdp_model(h,model);assert l.ciphersms_set_video_standard(h,pal)
     def step(n):assert l.ciphersms_step_cpu(h)==n
     def snap():l.ciphersms_get_cpu_state(h,C.byref(cpu));return (cpu.pc,cpu.sp,cpu.iff1,cpu.iff2,cpu.f,cpu.halted,cpu.tstates)
     def press():l.ciphersms_set_button(h,6,0);l.ciphersms_set_button(h,6,1)
     for cycles in (10,4,4,4):step(cycles)
     assert snap()[:4]==(6,0xd000,1,1) and cpu.halted
     press();step(11);assert snap()[:4]==(0x66,0xcffe,0,1)
     press();step(11);nested=snap();assert nested[:3]==(0x66,0xcffc,0)
     n=l.ciphersms_state_size(h);state=C.create_string_buffer(n);assert l.ciphersms_save_state(h,state,n)==n
     def finish():
      step(9);flag=snap()[4]&4;step(14);step(9);step(14);return flag,snap()
     flag,result=finish();assert l.ciphersms_load_state(h,state,n,err,512),err.value;assert (flag,result)==finish()
     passed=nested[3]==1 and flag==4 and result[:4]==(6,0xd000,1,1)
     assert passed==(label=='CP006'),(label,model,pal,nested,flag,result)
     rows.append([label,model,pal,nested[3],flag,result[2],result[3],result[0],result[1],passed,'PASS'])
    finally:l.ciphersms_destroy(h)
with open(out,'w',newline='') as f:
 w=csv.writer(f);w.writerow(['build','model','pal','nested_iff2','ld_a_i_pv','return_iff1','return_iff2','pc','sp','hardware_behavior_pass','state_replay']);w.writerows(rows)
print('Four CP005 profiles reproduce failure; four CP006 profiles pass; eight save-state replays match.')
