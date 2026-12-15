#!/usr/bin/env python3
"""Desktop smoke. Run on isolated Xvfb. Uses only synthetic loop ROM."""
import ctypes as C, os, re, subprocess as sp, pathlib as P, sys, time
if len(sys.argv)!=3:raise SystemExit('usage: desktop_ui_smoke.py EXECUTABLE NEW_OUTPUT_DIRECTORY')
assert os.environ.get('DISPLAY'),'isolated Xvfb required'
root=P.Path(sys.argv[2]).resolve();root.mkdir(parents=True,exist_ok=False);rom=root/'loop.sms';rom.write_bytes(b'\xc3\0\0'+bytes(32765));home=root/'home';data=home/'.local/share';launch=root/'launch';launch.mkdir();cfg=data/'HodgkinsStudios/CipherSMS/config/desktop.ini';cfg.parent.mkdir(parents=True);cfg.write_text('settings 1 1 0 1 3 0 1 0 0 -1\n');exe=str(P.Path(sys.argv[1]).resolve());env=dict(os.environ,SDL_AUDIODRIVER='dummy',HOME=str(home),XDG_DATA_HOME='',GSETTINGS_BACKEND='memory',GTK_THEME='Adwaita')
x=C.CDLL('libX11.so.6');t=C.CDLL('libXtst.so.6');x.XOpenDisplay.restype=C.c_void_p;x.XOpenDisplay.argtypes=[C.c_char_p];d=x.XOpenDisplay(None);assert d
for f,args in [(x.XFlush,[C.c_void_p]),(x.XSetInputFocus,[C.c_void_p,C.c_ulong,C.c_int,C.c_ulong]),(x.XStringToKeysym,[C.c_char_p]),(x.XKeysymToKeycode,[C.c_void_p,C.c_ulong]),(x.XResizeWindow,[C.c_void_p,C.c_ulong,C.c_uint,C.c_uint]),(t.XTestFakeMotionEvent,[C.c_void_p,C.c_int,C.c_int,C.c_int,C.c_ulong]),(t.XTestFakeButtonEvent,[C.c_void_p,C.c_uint,C.c_int,C.c_ulong]),(t.XTestFakeKeyEvent,[C.c_void_p,C.c_uint,C.c_int,C.c_ulong])]:f.argtypes=args
x.XStringToKeysym.restype=C.c_ulong

def key(k,ctrl=False):
 code=x.XKeysymToKeycode(d,x.XStringToKeysym(k.encode()));cc=x.XKeysymToKeycode(d,x.XStringToKeysym(b'Control_L'));assert code
 if ctrl:t.XTestFakeKeyEvent(d,cc,1,0)
 t.XTestFakeKeyEvent(d,code,1,0);t.XTestFakeKeyEvent(d,code,0,0)
 if ctrl:t.XTestFakeKeyEvent(d,cc,0,0)
 x.XFlush(d);time.sleep(.20)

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
  assert m;wid=int(m[1],16);x.XSetInputFocus(d,wid,2,0);x.XFlush(d);time.sleep(.5)
  menu(3,0);click(350,219);assert line('ui')=='ui 2 1',line('ui') # dark
  click(350,253);assert line('ui')=='ui 2 0' # status toggle
  click(140,246);click(350,219);click(350,253); # Input, select Port 2 then toggle connection
  assert 'device 1 0 0' in cfg.read_text(),cfg.read_text()
  click(350,253);assert 'device 1 0 1' in cfg.read_text()
  click(140,287);click(350,185);key('Escape');assert line('settings').split()[9]=='0' # PAL cancel
  click(350,219);key('Return');assert line('settings').split()[9]=='1' # PAL apply
  click(140,367);click(350,151);key('Return');assert line('settings').split()[7]=='0' # SMS1 apply
  for _ in range(4):click(900,595,5)
  key('Escape');menu(2,3);assert line('ui')=='ui 2 1'
  menu(3,2,2);assert 'device 0 1 1' in cfg.read_text() # Light Phaser direct choice
  menu(3,2,1);assert 'device 0 0 1' in cfg.read_text() # standard pad
  menu(1,4,3);assert line('settings').split()[5]=='4'
  menu(1,2);time.sleep(.4);assert list(data.rglob('*slot4.state'))
  menu(1,3);menu(2,4);assert line('rgb')=='rgb 1';menu(2,5);time.sleep(.3);assert list(data.rglob('*.png'));menu(2,4);assert line('rgb')=='rgb 0'
  # Video and TAS commands use the same existing host backends.
  menu(4,0,0);time.sleep(.5);menu(4,0,1);assert list(data.rglob('*.avi'))
  menu(4,1,0);time.sleep(.5);menu(4,1,1);assert list(data.rglob('*.tas'))
  # Enter a valid RAM code and use the existing cheat persistence path.
  menu(4,2,0);click(150,155)
  for c in 'c00042':key(c)
  click(800,200);assert list(data.rglob('Cheats/*.txt'));assert 'C00042' in next(data.rglob('Cheats/*.txt')).read_text().upper()
  key('Escape');key('Escape') # leave field then panel
  menu(4,2,1);menu(4,2,1) # toggle on, off
  menu(3,1);click(270,205);key('k');click(668,661);key('Escape');assert 'bind 0 0 14 ' in cfg.read_text()
  key('F11');key('F11');key('Escape');key('Escape');key('Escape')
  x.XResizeWindow(d,wid,900,650);x.XFlush(d);time.sleep(.3);menu(3,0);key('Escape');menu(5,0);key('Escape');menu(5,1);key('Escape');menu(0,6);assert p.wait(timeout=5)==0
  assert line('ui')=='ui 2 1';assert line('settings').split()[3]=='1';assert line('settings').split()[5]=='4'
  base=cfg.parent.parent
  for folder,pattern in [('SaveState','*.state'),('Screenshots','*.png'),('Videos','*.avi'),('TAS','*.tas'),('Cheats','*.txt'),('Saves','*.sav')]:assert list((base/folder).glob(pattern)),folder
  assert not list(launch.iterdir()),list(launch.iterdir())
  print('PASS: measured RGB toggle/persistence, themes/status persistence, direct ports, hardware confirmation/cancel, slot/save/load, screenshot, AVI, TAS, PAR cheat storage, input remap, fullscreen cycle, resize, preferences/shortcuts/about, keyboard menus, legacy settings')
 finally:
  if p.poll() is None:p.terminate();p.wait(timeout=5)
