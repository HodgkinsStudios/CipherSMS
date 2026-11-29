#!/usr/bin/env python3
"""Paired core throughput and exact stream comparison; external ROMs only."""
import argparse, concurrent.futures as F, csv, ctypes as C, hashlib, os, pathlib as P, statistics, time
from title_sweep import api, CPU
TITLES=('Sonic the Hedgehog (USA)','Sonic the Hedgehog 2 (Europe) (Rev-A)','California Games II (Europe)','DARC (USA) (Unl)','Terminator 2 - Judgment Day (Europe)','Super Space Invaders (Europe)',"Wonder Boy III - The Dragon's Trap (USA)",'R-Type (USA)','Hang-On (USA) (BIOS 3.4)')
def run(lib,path,frames,warmup,compare,model=1,fm=0,bus=0):
    l=api(lib);p=C.c_void_p;z=C.c_size_t
    for n,types,result in [('set_fm_mode',[p,C.c_int],C.c_int),('set_vdp_bus_mode',[p,C.c_int],C.c_int),('state_size',[p],z),('save_state',[p,p,z],z)]:
        fun=getattr(l,'ciphersms_'+n);fun.argtypes=types;fun.restype=result
    h=l.ciphersms_create();assert h;err=C.create_string_buffer(512);af=(C.c_int16*4096)();cpu=CPU();w=C.c_uint32();ht=C.c_uint32();times=[];pcm=hashlib.sha256();video=hashlib.sha256();state=hashlib.sha256();n_samples=0
    pal=int('(Europe)' in path.name);region=int('(Japan)' in path.name or fm==1);bios='(BIOS ' in path.name
    try:
        for k,v in [('vdp_model',model),('video_standard',pal),('region',region),('fm_mode',fm),('vdp_bus_mode',bus)]:assert getattr(l,'ciphersms_set_'+k)(h,v),k
        assert getattr(l,'ciphersms_load_'+('bios' if bios else 'rom'))(h,os.fsencode(path),err,512),err.value
        for f in range(warmup+frames):
            for b,offset in ((4,0),(5,180)):
                l.ciphersms_set_button(h,b,int(f>=180+offset and (f-180-offset)%360<6))
            start=time.perf_counter_ns();assert l.ciphersms_run_frame(h),f'{path.name}: stopped at {f}';n=l.ciphersms_read_audio(h,af,4096);elapsed=time.perf_counter_ns()-start
            if f<warmup:continue
            times.append(elapsed);n_samples+=n
            if compare:
                pcm.update(C.string_at(af,n*2));ptr=l.ciphersms_framebuffer(h,C.byref(w),C.byref(ht));video.update(w.value.to_bytes(4,'little')+ht.value.to_bytes(4,'little'));video.update(C.string_at(ptr,w.value*ht.value*4))
                if (f+1)%60==0 or f+1==frames+warmup:
                    length=l.ciphersms_state_size(h);buf=C.create_string_buffer(length);assert l.ciphersms_save_state(h,buf,length)==length;state.update(buf.raw)
        l.ciphersms_get_cpu_state(h,C.byref(cpu));assert not cpu.faulted
    finally:l.ciphersms_destroy(h)
    budget=228*(313 if pal else 262)/(3546893 if pal else 3579545)*1e9
    return dict(rom=path.name,model=model,pal=pal,region=region,fm=fm,bus=bus,frames=frames,warmup=warmup,fps=round(frames*1e9/sum(times),3),mean_ms=round(statistics.mean(times)/1e6,5),p99_ms=round(sorted(times)[min(len(times)-1,int(.99*len(times)))]/1e6,5),max_ms=round(max(times)/1e6,5),budget_ms=round(budget/1e6,5),over_budget=sum(t>budget for t in times),samples=n_samples,fault=cpu.faulted,pcm_sha=pcm.hexdigest(),video_sha=video.hexdigest(),state_sha=state.hexdigest())
def pair(task):
    old,new,path,frames,model,fm,bus=task
    a=run(old,path,frames,0,True,model,fm,bus);b=run(new,path,frames,0,True,model,fm,bus)
    return {**{k:v for k,v in a.items() if k not in ('fps','mean_ms','p99_ms','max_ms','over_budget')},**{'same_'+k:a[k]==b[k] for k in ('pcm_sha','video_sha','state_sha','samples','fault')}}
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('mode',choices=['bench','compare']);p.add_argument('old');p.add_argument('new');p.add_argument('rom_dir',type=P.Path);p.add_argument('output',type=P.Path);p.add_argument('--frames',type=int,default=600);p.add_argument('--warmup',type=int,default=120);p.add_argument('--workers',type=int,default=4);p.add_argument('--repeats',type=int,default=2);p.add_argument('--subset',action='store_true');p.add_argument('--extended',action='store_true');a=p.parse_args()
    paths=sorted(a.rom_dir.glob('*.sms'));chosen=[x for x in paths if x.stem in TITLES];assert len(chosen)==len(TITLES)
    cases=[(x,1,0,0) for x in (chosen if a.subset or a.mode=='bench' else paths)]
    if a.extended:cases += [(x,0,0,0) for x in chosen]+[(x,1,1,0) for x in chosen if 'Wonder Boy III' in x.name]+[(x,1,0,1) for x in chosen if 'DARC' in x.name or 'Terminator 2' in x.name]
    with a.output.open('w',newline='') as f:
        w=None
        def write(r):
            nonlocal w
            if w is None:w=csv.DictWriter(f,fieldnames=r);w.writeheader()
            w.writerow(r);f.flush();print(r['rom'],r.get('build','compare'),r.get('fps',r.get('same_state_sha')),flush=True)
        if a.mode=='bench':
            for rep in range(a.repeats):
                for x,model,fm,bus in cases:
                    for tag,lib in ([('baseline',a.old),('optimized',a.new)] if rep%2==0 else [('optimized',a.new),('baseline',a.old)]):write(dict(build=tag,repeat=rep,**run(lib,x,a.frames,a.warmup,False,model,fm,bus)))
        else:
            with F.ProcessPoolExecutor(max_workers=a.workers) as pool:
                for row in pool.map(pair,[(a.old,a.new,x,a.frames,m,f,b) for x,m,f,b in cases]):write(row)
if __name__=='__main__':main()
