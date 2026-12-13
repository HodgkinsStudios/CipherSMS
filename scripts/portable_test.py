#!/usr/bin/env python3
"""Test native portable frontend WAV, SRAM, path validation and gun CLI with a synthetic ROM."""
import pathlib, subprocess, tempfile, sys, wave, struct, os, zlib
exe=str(pathlib.Path(sys.argv[1]).resolve())
with tempfile.TemporaryDirectory(prefix='ciphersms-portable-') as tmp:
    d=pathlib.Path(tmp);rom=d/'test.sms';sram=d/'test.sav';wav=d/'test.wav';shot=d/'test.ppm'
    # Z80: enable SRAM page zero; increment its first byte; enable PSG tone;
    # write left shutter; infinite JP loop. Entire ROM is generated here.
    code=bytes([0x3e,0x08,0x32,0xfc,0xff,0x21,0x00,0x80,0x34,
                0x3e,0x85,0xd3,0x7f,0x3e,0x02,0xd3,0x7f,0x3e,0x90,0xd3,0x7f,
                0x3e,1,0x32,0xf8,0xff,0xc3,26,0])
    rom.write_bytes(code.ljust(0x4000,b'\0'));sram.write_bytes(bytes([41])+bytes(32767))
    args=[exe,'--headless','--frames','10','--sram',str(sram),'--wav',str(wav),'--screenshot',str(shot),'--light-phaser','2','--aim','128','96','--trigger',str(rom)]
    p=subprocess.run(args,check=True,capture_output=True,text=True);assert 'shutter=1' in p.stdout,p.stdout
    assert sram.read_bytes()[0]==42 and len(sram.read_bytes())==32768
    assert shot.read_bytes().startswith(b'P6\n256 192\n255\n')
    with wave.open(str(wav),'rb') as w:
        assert (w.getnchannels(),w.getsampwidth(),w.getframerate())==(1,2,44100)
        n=w.getnframes();a=struct.unpack('<'+str(n)+'h',w.readframes(n));assert 7300<n<7400 and any(x!=0 for x in a)
    subprocess.run(args,check=True,capture_output=True,text=True);assert sram.read_bytes()[0]==43
    sram.write_bytes(b'invalid');p=subprocess.run(args,capture_output=True,text=True);assert p.returncode!=0 and sram.read_bytes()==b'invalid'
    old=rom.read_bytes();p=subprocess.run([exe,'--headless','--frames','1','--wav',str(rom),str(rom)],capture_output=True,text=True);assert p.returncode!=0 and rom.read_bytes()==old
    # Fresh home, unrelated launch directory, invalid relative XDG override.
    home=d/'home';home.mkdir();cwd=d/'launch';cwd.mkdir()
    env=dict(os.environ, HOME=str(home), XDG_DATA_HOME='relative-data')
    root=home/'.local/share/HodgkinsStudios/CipherSMS'
    default_save=root/'Saves'/f'test-{zlib.crc32(old):08X}.sav'
    legacy=root/'saves'/'test.sms.sav';legacy.parent.mkdir(parents=True)
    legacy.write_bytes(bytes([41])+bytes(32767))
    default_args=[exe,'--headless','--frames','10','--wav','sample.wav','--screenshot','sample.ppm',str(rom)]
    subprocess.run(default_args,env=env,cwd=cwd,check=True,capture_output=True)
    assert default_save.read_bytes()[0]==42 and legacy.read_bytes()[0]==41
    assert (root/'Audio/sample.wav').is_file() and (root/'Screenshots/sample.ppm').is_file()
    subprocess.run(default_args,env=env,cwd=cwd,check=True,capture_output=True)
    assert default_save.read_bytes()[0]==43 and not list(cwd.iterdir())
    subprocess.run([exe,'--headless','--frames','1','--no-sram',str(rom)],env=env,cwd=cwd,check=True,capture_output=True)
    assert default_save.read_bytes()[0]==43
    xdg=d/'xdg';env['XDG_DATA_HOME']=str(xdg)
    subprocess.run([exe,'--headless','--frames','1','--sram','custom.sav','--wav','./explicit.wav',str(rom)],env=env,cwd=cwd,check=True,capture_output=True)
    assert (xdg/'HodgkinsStudios/CipherSMS/Saves/custom.sav').is_file() and (cwd/'explicit.wav').is_file()
    assert not (cwd/'custom.sav').exists()
    print('PASS: default HOME paths, relative XDG ignored, absolute XDG override, legacy SRAM preserved, repeat persistence, no-sram, explicit path')
    print(f'Portable frontend PASS: WAV {n} samples, persistent SRAM two runs, invalid SRAM preserved, output alias rejected, gun CLI and shutter query')
