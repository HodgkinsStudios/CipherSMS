#!/usr/bin/env python3
"""Focused AC-coupled playback desktop smoke. Run on isolated Xvfb. Uses only synthetic loop ROM."""
import ctypes as C, os, re, subprocess as sp, pathlib as P, sys, time
if len(sys.argv)!=3:raise SystemExit('usage: ac_audio_ui_smoke.py EXECUTABLE NEW_OUTPUT_DIRECTORY')
assert os.environ.get('DISPLAY'),'isolated Xvfb required'
root=P.Path(sys.argv[2]).resolve();root.mkdir(parents=True,exist_ok=False);rom=root/'loop.sms';rom.write_bytes(b'\xc3\0\0'+bytes(32765));home=root/'home';data=home/'.local/share';launch=root/'launch';launch.mkdir();cfg=data/'HodgkinsStudios/CipherSMS/config/desktop.ini';cfg.parent.mkdir(parents=True);cfg.write_text('settings 1 0 0 1 3 0 1 0 0 -1\n');exe=str(P.Path(sys.argv[1]).resolve());env=dict(os.environ,SDL_AUDIODRIVER='dummy',HOME=str(home),XDG_DATA_HOME='',GSETTINGS_BACKEND='memory',GTK_THEME='Adwaita')
x=C.CDLL('libX11.so.6');t=C.CDLL('libXtst.so.6');x.XOpenDisplay.restype=C.c_void_p;x.XOpenDisplay.argtypes=[C.c_char_p];d=x.XOpenDisplay(None);assert d
for f,args in [(x.XFlush,[C.c_void_p]),(x.XSetInputFocus,[C.c_void_p,C.c_ulong,C.c_int,C.c_ulong]),(x.XStringToKeysym,[C.c_char_p]),(x.XKeysymToKeycode,[C.c_void_p,C.c_ulong]),(x.XResizeWindow,[C.c_void_p,C.c_ulong,C.c_uint,C.c_uint]),(t.XTestFakeMotionEvent,[C.c_void_p,C.c_int,C.c_int,C.c_int,C.c_ulong]),(t.XTestFakeButtonEvent,[C.c_void_p,C.c_uint,C.c_int,C.c_ulong]),(t.XTestFakeKeyEvent,[C.c_void_p,C.c_uint,C.c_int,C.c_ulong])]:f.argtypes=args
x.XStringToKeysym.restype=C.c_ulong

def key(k,ctrl=False):
 code=x.XKeysymToKeycode(d,x.XStringToKeysym(k.encode()));cc=x.XKeysymToKeycode(d,x.XStringToKeysym(b'Control_L'));assert code
 if ctrl:t.XTestFakeKeyEvent(d,cc,1,0)
 t.XTestFakeKeyEvent(d,code,1,0);t.XTestFakeKeyEvent(d,code,0,0)
 if ctrl:t.XTestFakeKeyEvent(d,cc,0,0)
 x.XFlush(d);time.sleep(.45)

def click(a,b,button=1):
 info=sp.check_output(['xwininfo','-id',hex(wid)],text=True);ox=int(re.search(r'Absolute upper-left X:\s+(-?\d+)',info)[1]);oy=int(re.search(r'Absolute upper-left Y:\s+(-?\d+)',info)[1]);t.XTestFakeMotionEvent(d,0,ox+a,oy+b,0);t.XTestFakeButtonEvent(d,button,1,0);t.XTestFakeButtonEvent(d,button,0,0);x.XFlush(d);time.sleep(.25)

def menu(m,n,sub=None):
 key('F1',True)
 for _ in range(m):key('Right')
 for _ in range(n):key('Down')
 key('Return')
 if sub is not None:
  for _ in range(sub):key('Down')
  key('Return')

def line(tag):return next(l for l in cfg.read_text().splitlines() if l.startswith(tag+' '))
with open(root/'app.log','w') as log:
 p=sp.Popen([exe,str(rom)],env=env,cwd=launch,stdout=log,stderr=log)
 try:
  for _ in range(100):
   m=re.search(r'(0x[0-9a-f]+) "CipherSMS - loop.sms"',sp.check_output(['xwininfo','-root','-tree'],text=True))
   if m:break
   time.sleep(.1)
  assert m;wid=int(m[1],16);x.XSetInputFocus(d,wid,2,0);x.XFlush(d);time.sleep(1.0)
  menu(3,5,5);assert line('ac_audio')=='ac_audio 1',cfg.read_text()
  menu(3,5,5);assert line('ac_audio')=='ac_audio 0'
  menu(3,5,5);assert line('ac_audio')=='ac_audio 1'
  menu(0,6);assert p.wait(timeout=5)==0
  assert line('ac_audio')=='ac_audio 1'
  # A separate desktop launch must retain the setting.
  p=sp.Popen([exe,str(rom),'--frames','3','--unpaced'],env=env,cwd=launch,stdout=log,stderr=log)
  assert p.wait(timeout=10)==0;assert line('ac_audio')=='ac_audio 1'
  print('PASS: desktop AC-coupled playback toggle and persistence across launch')
 finally:
  if p.poll() is None:p.terminate();p.wait(timeout=5)
