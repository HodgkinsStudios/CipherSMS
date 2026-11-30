#!/usr/bin/env python3
"""Exercise desktop rewind with a legacy disabled preference on isolated Xvfb."""
import ctypes as C
import os
from pathlib import Path
import re
import subprocess as sp
import sys
import time

if len(sys.argv) != 3:
    raise SystemExit('usage: rewind_smoke.py EXECUTABLE NEW_OUTPUT_DIRECTORY')
assert os.environ.get('DISPLAY'), 'Run only on an isolated Xvfb display'
exe = Path(sys.argv[1]).resolve()
root = Path(sys.argv[2]).resolve()
root.mkdir(parents=True, exist_ok=False)
rom = root / 'rewind.sms'
rom.write_bytes(b'\xc3\x00\x00' + bytes(32765))
data = root / 'data'
config = data / 'HodgkinsStudios/CipherSMS/config/desktop.ini'
config.parent.mkdir(parents=True)
# auto-region, muted, legacy rewind (off), timer, slot, region, model, FM, standard, mapper
config.write_text('settings 1 1 0 1 3 0 1 0 0 -1\n')
env = dict(os.environ, SDL_AUDIODRIVER='dummy', XDG_DATA_HOME=str(data))
assert '--no-rewind' not in sp.check_output([str(exe), '--help'], text=True)
assert sp.run([str(exe), '--no-rewind'], env=env).returncode == 2
x = C.CDLL('libX11.so.6')
t = C.CDLL('libXtst.so.6')
x.XOpenDisplay.restype = C.c_void_p
x.XOpenDisplay.argtypes = [C.c_char_p]
display = x.XOpenDisplay(None)
assert display
x.XStringToKeysym.argtypes = [C.c_char_p]
x.XStringToKeysym.restype = C.c_ulong
x.XKeysymToKeycode.argtypes = [C.c_void_p, C.c_ulong]
x.XKeysymToKeycode.restype = C.c_uint
x.XSetInputFocus.argtypes = [C.c_void_p, C.c_ulong, C.c_int, C.c_ulong]
x.XFlush.argtypes = [C.c_void_p]
x.XCloseDisplay.argtypes = [C.c_void_p]
t.XTestFakeKeyEvent.argtypes = [C.c_void_p, C.c_uint, C.c_int, C.c_ulong]
t.XTestFakeMotionEvent.argtypes = [C.c_void_p, C.c_int, C.c_int, C.c_int, C.c_ulong]
t.XTestFakeButtonEvent.argtypes = [C.c_void_p, C.c_uint, C.c_int, C.c_ulong]

def key(name, pressed):
    code = x.XKeysymToKeycode(display, x.XStringToKeysym(name.encode()))
    assert code
    t.XTestFakeKeyEvent(display, code, pressed, 0)
    x.XFlush(display)

def click(xpos, ypos):
    t.XTestFakeMotionEvent(display, 0, xpos, ypos, 0)
    t.XTestFakeButtonEvent(display, 1, 1, 0)
    t.XTestFakeButtonEvent(display, 1, 0, 0)
    x.XFlush(display)
    time.sleep(.2)

lib = C.CDLL(str(exe.parent / 'libCipherSMS.so'))
lib.ciphersms_create.restype = C.c_void_p
lib.ciphersms_destroy.argtypes = [C.c_void_p]
lib.ciphersms_load_rom.argtypes = [C.c_void_p, C.c_char_p, C.c_char_p, C.c_size_t]
lib.ciphersms_load_state.argtypes = [C.c_void_p, C.c_void_p, C.c_size_t, C.c_char_p, C.c_size_t]
lib.ciphersms_frame_count.argtypes = [C.c_void_p]
lib.ciphersms_frame_count.restype = C.c_uint64
handle = lib.ciphersms_create()
assert handle
error = C.create_string_buffer(512)
assert lib.ciphersms_load_rom(handle, os.fsencode(rom), error, len(error)), error.value

def saved_frame():
    files = list(data.rglob('*-slot3.state'))
    previous = files[0].stat().st_mtime_ns if files else None
    key('F5', True)
    time.sleep(.1)
    key('F5', False)
    for _ in range(50):
        files = list(data.rglob('*-slot3.state'))
        if files and files[0].stat().st_mtime_ns != previous:
            raw = files[0].read_bytes()
            assert lib.ciphersms_load_state(handle, raw, len(raw), error, len(error)), error.value
            return lib.ciphersms_frame_count(handle)
        time.sleep(.05)
    raise AssertionError('No new slot 3 state')

with (root / 'desktop.log').open('w') as log:
    process = sp.Popen([str(exe), str(rom)], env=env, stdout=log, stderr=log)
    try:
        for _ in range(80):
            tree = sp.check_output(['xwininfo', '-root', '-tree'], text=True)
            match = re.search(r'(0x[0-9a-f]+) "CipherSMS - rewind.sms"', tree)
            if match:
                break
            time.sleep(.1)
        assert match, tree
        wid = int(match[1], 16)
        x.XSetInputFocus(display, wid, 2, 0)
        x.XFlush(display)
        time.sleep(2)
        before = saved_frame()
        assert before > 20, before
        key('r', True)
        time.sleep(.8)
        during = saved_frame()
        key('r', False)
        time.sleep(.7)
        after = saved_frame()
        assert during < before - 5, (before, during)
        assert after > during + 5, (during, after)
        # File -> Quit (same menu layout as v0.3).
        info = sp.check_output(['xwininfo', '-id', hex(wid)], text=True)
        ox = int(re.search(r'Absolute upper-left X:\s+(-?\d+)', info)[1])
        oy = int(re.search(r'Absolute upper-left Y:\s+(-?\d+)', info)[1])
        click(ox + 40, oy + 19)
        click(ox + 40, oy + 54 + 7 * 32)
        assert process.wait(timeout=5) == 0
        settings = config.read_text().splitlines()[0].split()
        assert settings[:6] == ['settings', '1', '1', '1', '1', '3'], settings
        print(f'PASS: legacy rewind-off ignored; frames {before} -> {during} -> {after}; other settings preserved')
    finally:
        if process.poll() is None:
            process.terminate()
            process.wait(timeout=5)
        lib.ciphersms_destroy(handle)
        x.XCloseDisplay(display)
