#!/usr/bin/env python3
"""Compare PCM against the previous core with original synthetic PSG test code.

Usage: python3 scripts/psg_audio_measure.py OLD_LIB NEW_LIB OUT.csv
No user ROMs required; temporary ROM bytes are generated and deleted.
Measures digital output, not a real-hardware audio comparison.
"""
import ctypes as C, csv, pathlib as P, sys, tempfile
import numpy as np

def capture(lib, path):
    l=C.CDLL(lib); p=C.c_void_p; n=C.c_size_t; i=C.c_int
    for name,args,ret in [('create',[],p),('destroy',[p],None),('load_rom',[p,C.c_char_p,p,n],i),('run_frame',[p],i),('read_audio',[p,C.POINTER(C.c_int16),n],n)]:
        f=getattr(l,'ciphersms_'+name);f.argtypes=args;f.restype=ret
    h=l.ciphersms_create();err=C.create_string_buffer(512);buf=(C.c_int16*4096)();pcm=[]
    try:
        assert l.ciphersms_load_rom(h,str(path).encode(),err,512),err.value
        for frame in range(120):
            assert l.ciphersms_run_frame(h)
            count=l.ciphersms_read_audio(h,buf,len(buf))
            if frame>=2:pcm.extend(buf[:count])
    finally:l.ciphersms_destroy(h)
    return np.array(pcm,dtype=np.float64)

def metrics(pcm):
    centered=pcm-pcm.mean(); spectrum=np.abs(np.fft.rfft(centered*np.hanning(len(centered))))
    k=int(np.argmax(spectrum[1:])+1)
    return np.sqrt(np.mean(centered**2)), k*44100/len(centered), np.max(np.abs(pcm))

rows=[]
with tempfile.TemporaryDirectory() as tmp:
    path=P.Path(tmp)/'synthetic.sms'
    for period in (0,1,2,3,5,8,64,256):
        # DI; three LD A,n / OUT (7F),A pairs; HALT. No ISR / copyrighted code.
        code=bytearray([0xf3]);
        for b in (0x80|(period&15),(period>>4)&63,0x90):code.extend([0x3e,b,0xd3,0x7f])
        code.append(0x76);path.write_bytes(code+bytes(0x8000-len(code)))
        a,b=(capture(lib,path) for lib in sys.argv[1:3]);assert len(a)==len(b)
        ar,af,ap=metrics(a);br,bf,bp=metrics(b)
        rows.append(dict(period=period,samples=len(a),old_ac_rms=round(ar,4),new_ac_rms=round(br,4),old_peak_hz=round(af,3) if ar else '',new_peak_hz=round(bf,3) if br else '',old_peak=ap,new_peak=bp,changed_samples=int(np.count_nonzero(a!=b)),ac_change_db=round(20*np.log10(br/ar),3) if ar and br else ''))
with open(sys.argv[3],'w',newline='') as f:w=csv.DictWriter(f,fieldnames=rows[0]);w.writeheader();w.writerows(rows)
for row in rows:print(row)
