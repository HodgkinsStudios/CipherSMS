import argparse, csv, hashlib, os, pathlib as P, re, resource, subprocess, time
parser=argparse.ArgumentParser(description="Paired paced X11 frontend benchmark on an existing X display; use Xvfb for reproducibility. SDL dummy audio; no physical playback guarantee.")
parser.add_argument("old_exe");parser.add_argument("new_exe");parser.add_argument("roms",type=P.Path);parser.add_argument("output",type=P.Path);parser.add_argument("--display",default=os.environ.get("DISPLAY",":97"));parser.add_argument("--cpu",default="");args=parser.parse_args()
root=args.output;root.mkdir(parents=True,exist_ok=True);roms=args.roms;cases=[('NTSC','Sonic the Hedgehog (USA).sms',360),('PAL','California Games II (Europe).sms',300)]; rows=[]
for profile,rom,frames in cases:
 for tag,exe in [('baseline',args.old_exe),('candidate',args.new_exe)]:
  wav=root/f'{tag}_{profile}.wav'; ppm=root/f'{tag}_{profile}.ppm';env={**os.environ,'DISPLAY':args.display,'SDL_AUDIODRIVER':'dummy'}
  cmd=(['taskset','-c',args.cpu] if args.cpu else [])+[exe,'--no-sram','--frames',str(frames),'--audio','--'+profile.lower(),'--wav',str(wav),'--screenshot',str(ppm),str(roms/rom)]
  usage=resource.getrusage(resource.RUSAGE_CHILDREN);start=time.perf_counter_ns();p=subprocess.run(cmd,capture_output=True,text=True,env=env,check=True,timeout=60);wall=(time.perf_counter_ns()-start)/1e9;after=resource.getrusage(resource.RUSAGE_CHILDREN);cpu=(after.ru_utime+after.ru_stime)-(usage.ru_utime+usage.ru_stime);print(tag,profile,wall,cpu,p.stdout,p.stderr,flush=True)
  fields=dict(re.findall(r'(\w+)=(-?\d+)',p.stdout));assert int(fields['frames'])==frames and fields['fault']=='0';target=frames*228*(313 if profile=='PAL' else 262)/(3546893 if profile=='PAL' else 3579545);actual=float(fields['paced_elapsed_ns'])/1e9 if 'paced_elapsed_ns' in fields else None
  row=dict(build=tag,profile=profile,rom=rom,frames=frames,target_seconds=target,wall_seconds=wall,paced_seconds=actual if actual is not None else '',achieved_fps=frames/actual if actual is not None else '',cpu_seconds=cpu,cpu_load_pct=100*cpu/wall,late_work=fields.get('paced_late_work',''),rebases=fields.get('paced_rebases',''),max_late_ns=fields.get('paced_max_late_ns',''),audio_samples=fields['live_samples'],discarded_bytes=fields['live_discarded_bytes'],fault=fields['fault'],wav_sha256=hashlib.sha256(wav.read_bytes()).hexdigest(),ppm_sha256=hashlib.sha256(ppm.read_bytes()).hexdigest());rows.append(row)
  with (root/'PACED_X11.csv').open('w',newline='') as f:w=csv.DictWriter(f,fieldnames=row);w.writeheader();w.writerows(rows)

for profile,_,_ in cases:
 a,b=[x for x in rows if x["profile"]==profile];assert a["wav_sha256"]==b["wav_sha256"] and a["ppm_sha256"]==b["ppm_sha256"],profile
