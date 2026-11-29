#!/usr/bin/env python3
"""Compare two completed boot_scan.py directories by ROM SHA-256.
Usage: compare_boot_scans.py OLD_DIR NEW_DIR OUTPUT.csv [frame=1200]
A changed image is a review candidate, not a regression verdict.
"""
import csv, pathlib, sys
from PIL import Image, ImageChops
old,new=map(pathlib.Path,sys.argv[1:3]); output=sys.argv[3]; frame=int(sys.argv[4]) if len(sys.argv)>4 else 1200

def load(root):
    with (root/'results.csv').open(newline='') as fp:
        rows=list(csv.DictReader(fp)); by_hash={r['sha256']:r for r in rows}
    if len(rows)!=len(by_hash): raise ValueError('duplicate ROM hashes in scan')
    return by_hash

a,b=load(old),load(new)
if a.keys()!=b.keys(): raise ValueError('ROM sets differ')
fields=('rom','sha256','old_status','new_status','old_faulted','new_faulted','old_frames','new_frames','old_varied','new_varied','same_cpu_endpoint','same_audio_count','same_final_frame','changed_pixels')
with open(output,'w',newline='') as fp:
    w=csv.DictWriter(fp,fieldnames=fields);w.writeheader()
    for key,r in sorted(b.items(),key=lambda kv:kv[1]['rom']):
        s=a[key]
        if any(s[k]!=r[k] for k in ('mapper','pal','bios')): raise ValueError('scan configuration differs for '+r['rom'])
        row=dict(rom=r['rom'],sha256=key,old_status=s['status'],new_status=r['status'],old_faulted=s['faulted'],new_faulted=r['faulted'],old_frames=s['frames'],new_frames=r['frames'],old_varied=s['nonuniform_frames'],new_varied=r['nonuniform_frames'],same_cpu_endpoint=all(s[k]==r[k] for k in ('pc','halted','faulted','tstates')),same_audio_count=s['nonzero_audio_samples']==r['nonzero_audio_samples'],same_final_frame='unavailable',changed_pixels='')
        p=old/f"{int(s['id']):03}_{frame:04}.png"; q=new/f"{int(r['id']):03}_{frame:04}.png"
        if p.exists() and q.exists():
            with Image.open(p) as x, Image.open(q) as y:
                if x.size!=y.size: row['same_final_frame']=False
                else:
                    diff=ImageChops.difference(x.convert('RGB'),y.convert('RGB')); count=sum(px!=(0,0,0) for px in diff.getdata());row.update(same_final_frame=count==0,changed_pixels=count)
        w.writerow(row)
