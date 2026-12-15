#!/usr/bin/env python3
"""Measure the actual desktop filter on mono 16-bit/44.1kHz diagnostic WAVs.
Builds a temporary C++17 driver of AcCoupling.hpp, not a separate filter model.
Comparisons are software measurements; do not interpret as physical calibration.
"""
import argparse, csv, hashlib, os, pathlib, subprocess, tempfile, wave
import numpy as np
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('capture_dir',type=pathlib.Path);p.add_argument('output',type=pathlib.Path)
a=p.parse_args();files=sorted(a.capture_dir.glob('audio_*.wav'));assert files
header=pathlib.Path(__file__).resolve().parents[1]/'src/frontend'
with tempfile.TemporaryDirectory() as td:
    source=pathlib.Path(td)/'filter.cpp';exe=pathlib.Path(td)/'filter'
    source.write_text('''#include "AcCoupling.hpp"
#include <iostream>
int main(){AcCoupling f;char b[2];while(std::cin.read(b,2)){unsigned u=(unsigned char)b[0]|(unsigned((unsigned char)b[1])<<8);int i=u<32768?int(u):int(u)-65536;unsigned y=static_cast<uint16_t>(f.process(static_cast<int16_t>(i)));char q[2]={char(y&255),char(y>>8)};std::cout.write(q,2);}return std::cin.eof()&&!std::cin.gcount()?0:1;}
''')
    subprocess.run([os.environ.get('CXX','c++'),'-std=c++17','-O2','-I'+str(header),str(source),'-o',str(exe)],check=True)
    rows=[]
    for f in files:
        with wave.open(str(f),'rb') as wav:
            assert (wav.getnchannels(),wav.getsampwidth(),wav.getframerate())==(1,2,44100)
            raw=wav.readframes(wav.getnframes())
        filtered=subprocess.run([str(exe)],input=raw,stdout=subprocess.PIPE,check=True).stdout;assert len(raw)==len(filtered)
        x=np.frombuffer(raw,dtype='<i2').astype(float);y=np.frombuffer(filtered,dtype='<i2').astype(float)
        # Exclude the first 100ms for steady-state estimates.
        x=x[4410:];y=y[4410:];assert len(x)>0
        rows.append(dict(file=f.name,raw_sha256=hashlib.sha256(raw).hexdigest(),filtered_sha256=hashlib.sha256(filtered).hexdigest(),samples=len(raw)//2,raw_mean=float(x.mean()),filtered_mean=float(y.mean()),raw_rms=float(np.sqrt(np.mean(x*x))),filtered_rms=float(np.sqrt(np.mean(y*y))),filtered_clipped=int(np.count_nonzero((y==32767)|(y==-32768)))))
    with a.output.open('w',newline='') as out:
        w=csv.DictWriter(out,fieldnames=rows[0].keys());w.writeheader();w.writerows(rows)
    for r in rows:print(r['file'],f"DC {r['raw_mean']:.2f} -> {r['filtered_mean']:.2f}, RMS {r['raw_rms']:.2f} -> {r['filtered_rms']:.2f}")
