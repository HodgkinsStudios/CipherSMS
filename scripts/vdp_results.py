#!/usr/bin/env python3
"""Compare the exact result glyph tiles from SMS-mode VDPTEST screenshots.
Input folders base_m0p0 etc. Labels are fixed by the diagnostic ROM; no OCR.
"""
import csv,sys
from pathlib import Path
from PIL import Image
import numpy as np
root=Path(sys.argv[1]);out=sys.argv[2]
rows=[]
data=['Normal read/write','Read after code1 write','Read after code2 write','Read after code3 write','Write after code0 write','Write after code2 write','Write after code3 write','Mixed read/write','VRAM write sets VDP buffer','CRAM write sets VDP buffer','1-byte write sets read address','1-byte write sets write address','1-byte write keeps write mode','Address wraps at 3FFF','VRAM and CRAM share address','Read control resets latch','Read data resets latch','Write data resets latch','Unused registers no effect']
misc=['V-counter values','H-counter keeps value','HC changes on TH 0->1','H-counter correct','V-counter change time','VDP register mirrors','VDP data mirrors','VDP control mirrors','V-counter mirrors','H-counter mirrors','Frame IRQ VCount','Frame IRQ HCount','Line IRQ VCount','Line IRQ HCount','VINT flag HCount','VINT flag retained']
sprite=['No sprite collision','Display off no collision','9th sprite no collision','Transparent pixel no collision','Offscreen X no collision','Offscreen Y collision','Sprite collision','Collision flag retained in vblank','Collision behind tile','Collision correct line','Collision many lines','Collision correct HCount','No sprite overflow','Display off sprite overflow','Offscreen Y no overflow','Sprite overflow','Overflow flag retained in vblank','Overflow correct line','Overflow many lines','Overflow correct HCount']
def arr(path):return np.array(Image.open(path).convert('RGB'))
# Fixed 8x8 tile at 3x nearest-neighbor scale. Read 'O' and 'E' from the
# independently observed baseline misc screen, not from expected results.
a=arr(root/'base_m0p0/page3.png')
ok=a[72:96,552:576].copy();err=arr(root/'base_m0p0/page4.png')[168:192,552:576].copy()
assert not np.array_equal(ok,err)
# Match binary glyph shapes to avoid differences in color/palette.
def glyph(a):return np.any(a!=a[0,0],axis=2)
ok=glyph(ok);err=glyph(err)
for model in (0,1):
 for pal in (0,1):
  for suite,names,x,page in [('data',data,600,2-pal),('misc',misc,552,3-pal),('sprite',sprite,552,4-pal)]:
   images=[arr(root/f'{version}_m{model}p{pal}'/f'page{page}.png') for version in ('base','final')]
   for i,name in enumerate(names):
    results=[]
    for img in images:
     g=glyph(img[48+24*i:72+24*i,x:x+24]);results.append('PASS' if np.array_equal(g,ok) else 'FAIL' if np.array_equal(g,err) else 'UNCLASSIFIED')
    rows.append(dict(model=f'SMS{model+1}',standard='PAL' if pal else 'NTSC',suite=suite,test=name,baseline=results[0],candidate=results[1]))
with open(out,'w',newline='') as f:
 w=csv.DictWriter(f,fieldnames=rows[0]);w.writeheader();w.writerows(rows)
for model in (0,1):
 for pal in (0,1):
  a=[r for r in rows if r['model']==f'SMS{model+1}' and r['standard']==('PAL' if pal else 'NTSC')];print(a[0]['model'],a[0]['standard'],[(c,sum(r[c]=='PASS' for r in a),sum(r[c]=='FAIL' for r in a),sum(r[c]=='UNCLASSIFIED' for r in a)) for c in ('baseline','candidate')]);print('remaining:',[r['test'] for r in a if r['candidate']!='PASS'])
