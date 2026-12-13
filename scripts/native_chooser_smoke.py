import ctypes as C,os,re,time,subprocess as sp,pathlib,sys
# Run ONLY on an isolated Xvfb display; this sends real input events.
# Use a new output directory with lowercase ASCII path components.
if len(sys.argv)!=3: raise SystemExit('usage: native_chooser_smoke.py EXECUTABLE NEW_OUTPUT_DIRECTORY')
D=os.environ.get('DISPLAY');assert D, 'DISPLAY required (isolated Xvfb only)'
x=C.CDLL('libX11.so.6');t=C.CDLL('libXtst.so.6');x.XOpenDisplay.restype=C.c_void_p;x.XOpenDisplay.argtypes=[C.c_char_p];d=x.XOpenDisplay(None);assert d
for f,args in [(x.XFlush,[C.c_void_p]),(x.XSetInputFocus,[C.c_void_p,C.c_ulong,C.c_int,C.c_ulong]),(x.XStringToKeysym,[C.c_char_p]),(x.XKeysymToKeycode,[C.c_void_p,C.c_ulong]),(t.XTestFakeMotionEvent,[C.c_void_p,C.c_int,C.c_int,C.c_int,C.c_ulong]),(t.XTestFakeButtonEvent,[C.c_void_p,C.c_uint,C.c_int,C.c_ulong]),(t.XTestFakeKeyEvent,[C.c_void_p,C.c_uint,C.c_int,C.c_ulong])]: f.argtypes=args
x.XStringToKeysym.restype=C.c_ulong
root=pathlib.Path(sys.argv[2]).resolve();root.mkdir(parents=True,exist_ok=False);data=root/'data';custom=root/'custom';custom.mkdir(exist_ok=True);rom=root/'test.sms';rom.write_bytes(b'\xc3\0\0'+bytes(32765));logs=open(root/'stdout.log','w');env=dict(os.environ,SDL_AUDIODRIVER='dummy',XDG_DATA_HOME=str(data),GDK_BACKEND='x11',GTK_USE_PORTAL='0',GSETTINGS_BACKEND='memory');exe=str(pathlib.Path(sys.argv[1]).resolve())
p=sp.Popen([exe,str(rom)],env=env,stdout=logs,stderr=logs)
def tree():return sp.check_output(['xwininfo','-root','-tree'],text=True)
def visible(title):
 for m in re.finditer(r'(0x[0-9a-f]+) "'+re.escape(title)+'"',tree()):
  try:
   if 'Map State: IsViewable' in sp.check_output(['xwininfo','-id',m[1]],text=True,stderr=sp.DEVNULL):return int(m[1],16)
  except sp.CalledProcessError:pass
 return None
def waittitle(title):
 for _ in range(60):
  m=visible(title)
  if m:return m
  time.sleep(.1)
 raise AssertionError(title+' not found '+tree())
def focus(wid):x.XSetInputFocus(d,wid,2,0);x.XFlush(d);time.sleep(.25)
def coords(wid):
 w=sp.check_output(['xwininfo','-id',hex(wid)],text=True);return int(re.search(r'Absolute upper-left X:\s+(-?\d+)',w)[1]),int(re.search(r'Absolute upper-left Y:\s+(-?\d+)',w)[1])
def click(wid,a,b):
 ox,oy=coords(wid);t.XTestFakeMotionEvent(d,0,ox+a,oy+b,0);t.XTestFakeButtonEvent(d,1,1,0);t.XTestFakeButtonEvent(d,1,0,0);x.XFlush(d);time.sleep(.25)
def key(k,ctrl=False,delay=.15):
 code=x.XKeysymToKeycode(d,x.XStringToKeysym(k.encode()));assert code,k
 cc=x.XKeysymToKeycode(d,x.XStringToKeysym(b'Control_L'))
 if ctrl:t.XTestFakeKeyEvent(d,cc,1,0)
 t.XTestFakeKeyEvent(d,code,1,0);t.XTestFakeKeyEvent(d,code,0,0)
 if ctrl:t.XTestFakeKeyEvent(d,cc,0,0)
 x.XFlush(d);time.sleep(delay)
def typepath(path):
 key('l',True);key('a',True)
 for c in str(path):key({'/':'slash','.':'period','-':'minus',' ':'space'}.get(c,c),delay=.005)
 time.sleep(.2);key('Return');time.sleep(1.0)
def menu(a,n):click(wid,a,16);click(wid,a,47+n*30)
def recording(n):
 # Navigate via keyboard, independent of font metrics and dropdown placement.
 key('F1',True)
 for _ in range(4):key('Right')
 key('Return')
 for _ in range(n):key('Down')
 key('Return')
def cancel_dialog(wid):
 w=sp.check_output(['xwininfo','-id',hex(wid)],text=True);a=int(re.search(r'Width:\s+(\d+)',w)[1]);b=int(re.search(r'Height:\s+(\d+)',w)[1]);click(wid,a-190,b-23)
def config():return next(data.rglob('desktop.ini')).read_text()
def closewait(title):
 for _ in range(30):
  if not visible(title):return
  time.sleep(.1)
 raise AssertionError('still open '+title)

# The entire chooser window must be destroyed, not merely obscured.
def absent(title):
 for _ in range(50):
  if not re.search(r'0x[0-9a-f]+ "'+re.escape(title)+'"',tree()):return
  time.sleep(.1)
 raise AssertionError('window still exists: '+title+'\n'+tree())
def nochild():
 assert not sp.run(['ps','-o','pid=','--ppid',str(p.pid)],capture_output=True,text=True).stdout.strip(),'chooser process not reaped'
def accepted(title,expected):
 absent(title);waittitle(expected);nochild();assert p.poll() is None
def openrom(wid):
 focus(wid);click(wid,40,19);click(wid,40,47);return waittitle('Load Sega Master System ROM')
try:
 wid=waittitle('CipherSMS - test.sms');focus(wid)
 for i in range(6):
  rom2=root/(f'game {i}.sms');rom2.write_bytes(b'\xc3\0\0'+bytes(32765));dlg=openrom(wid);focus(dlg);typepath(rom2)
  if visible('Load Sega Master System ROM'):key('Return',delay=.6)
  accepted('Load Sega Master System ROM','CipherSMS - '+rom2.name);wid=waittitle('CipherSMS - '+rom2.name);print('accepted and closed',i,flush=True)
  dlg=openrom(wid);focus(dlg);time.sleep(.3);key('Escape',delay=.6)
  if visible('Load Sega Master System ROM'):cancel_dialog(dlg)
  accepted('Load Sega Master System ROM','CipherSMS - '+rom2.name);print('cancelled and closed',i,flush=True)
 focus(wid);recording(4);dlg=waittitle('Configure Output Location');focus(dlg);typepath(custom)
 if visible('Configure Output Location'):key('Return',delay=.6)
 accepted('Configure Output Location','CipherSMS - '+rom2.name);assert f'avi "{custom}"' in config();print('folder accepted and closed',flush=True)
 focus(wid);recording(4);dlg=waittitle('Configure Output Location');focus(dlg);key('Escape',delay=.6)
 if visible('Configure Output Location'):cancel_dialog(dlg)
 accepted('Configure Output Location','CipherSMS - '+rom2.name);assert f'avi "{custom}"' in config();print('folder cancel and closed',flush=True)
 focus(wid);menu(32,1);dlg=waittitle('Load SMS BIOS');focus(dlg);key('Escape',delay=.6)
 if visible('Load SMS BIOS'):cancel_dialog(dlg)
 accepted('Load SMS BIOS','CipherSMS - '+rom2.name);print('BIOS cancel and closed',flush=True)
 focus(wid);key('F1',True);key('Right');key('Right');
 for _ in range(4):key('Down')
 key('Return');time.sleep(.3);assert list(data.rglob('*.png'));print('game UI responsive after dialogs',flush=True)
 menu(32,6);p.wait(timeout=5);assert p.returncode==0;print('PASS: 15 native dialogs; all windows destroyed, children reaped, UI responsive',flush=True)
finally:
 if p.poll() is None:p.terminate();p.wait(timeout=5)
 logs.close()
