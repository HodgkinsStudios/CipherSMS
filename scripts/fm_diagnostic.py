#!/usr/bin/env python3
"""Run the supplied SMS Test Suite's FM audio submenus with PCM measurements.
Usage: fm_diagnostic.py LIB TEST_ROM OUTPUT_DIR. No game/diagnostic media exported.
"""
import csv,hashlib,ctypes as C,numpy as np
import sms_test_suite as s
s.l.ciphersms_set_fm_mode.argtypes=[s.p,s.i];s.l.ciphersms_set_fm_mode.restype=s.i
rows=[]
for mode in (1,2):
 h=s.Harness(0,0,1);assert s.l.ciphersms_set_fm_mode(h.h,mode);h.run(180);h.press(1);h.press(4);h.run(45);h.capture(f'mode{mode}_audio_menu');menu=h.save()
 for n,label in [(1,'fm_only'),(2,'combined')]:
  h.load(menu)
  for _ in range(n):h.press(1)
  h.press(4);h.run(45);h.capture(f'mode{mode}_{label}');state=h.save()
  def collect():
   pcm=[]
   for _ in range(120):
    assert s.l.ciphersms_run_frame(h.h);k=s.l.ciphersms_read_audio(h.h,h.af,4096);pcm.extend(h.af[:k])
   return np.array(pcm,dtype='<i2')
  pcm=collect();h.load(state);replay=collect();assert np.array_equal(pcm,replay) and np.any(pcm)
  rows.append(dict(mode='Japanese SMS' if mode==1 else 'Mark III FM unit',test=label,samples=len(pcm),nonzero=int(np.count_nonzero(pcm)),rms=float(np.sqrt(np.mean(pcm.astype('float64')**2))),pcm_sha256=hashlib.sha256(pcm.tobytes()).hexdigest(),state_replay='PASS'))
 h.close()
with (s.out/'FM_DIAGNOSTIC_RESULTS.csv').open('w',newline='') as f:w=csv.DictWriter(f,fieldnames=rows[0].keys());w.writeheader();w.writerows(rows)
for r in rows:print(r)
