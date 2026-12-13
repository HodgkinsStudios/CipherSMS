#!/usr/bin/env python3
"""Desktop default data paths with an isolated HOME and launch directory, no commercial ROMs."""
import os, pathlib as P, subprocess as sp, sys, tempfile, zlib
exe=str(P.Path(sys.argv[1]).resolve())
with tempfile.TemporaryDirectory(prefix='csms-data-') as temp:
    d=P.Path(temp);home=d/'home';home.mkdir();cwd=d/'launch';cwd.mkdir();rom=d/'loop.sms';rom.write_bytes(b'\xc3\0\0'+bytes(32765))
    env=dict(os.environ,HOME=str(home),XDG_DATA_HOME='relative-data',SDL_AUDIODRIVER='dummy',SDL_VIDEODRIVER='dummy',GSETTINGS_BACKEND='memory')
    root=home/'.local/share/HodgkinsStudios/CipherSMS'
    # A bare preview filename goes to Screenshots; all automatic directories and SRAM/config are rooted.
    sp.run([exe,str(rom),'--frames','2','--unpaced','--preview','ui.png'],env=env,cwd=cwd,check=True,capture_output=True)
    for name in ['config','BIOS','Saves','SaveState','Screenshots','Videos','TAS','Cheats','Audio']:
        assert (root/name).is_dir(), name
    assert (root/'config/desktop.ini').is_file()
    assert (root/'Screenshots/ui.png').read_bytes().startswith(b'\x89PNG')
    assert (root/'Saves'/f'loop-{zlib.crc32(rom.read_bytes()):08X}.sav').stat().st_size==32768
    assert not list(cwd.iterdir())
    # Stale relative video setting must not turn into a path relative to cwd.
    cfg=root/'config/desktop.ini';s=cfg.read_text();import re
    cfg.write_text(re.sub(r'^avi .*$', 'avi "relative-videos"',s,flags=re.M))
    sp.run([exe,'--preview','ui2.png'],env=env,cwd=cwd,check=True,capture_output=True)
    assert 'avi ""' in cfg.read_text() and not list(cwd.iterdir())
    print('PASS: desktop default root, all nine directories, SRAM, config, PNG, relative video reset and clean launch directory')
