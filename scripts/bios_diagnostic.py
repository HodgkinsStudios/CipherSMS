#!/usr/bin/env python3
"""Boot supplied BIOS + SMS Test Suite and capture four Export profiles.
Usage: python scripts/bios_diagnostic.py LIB TEST_ROM OUTPUT BIOS
Screenshots are evidence for manual BIOS checksum/model/timing verification.
"""
from sms_test_suite import Harness, out
from PIL import Image,ImageDraw
for model in (0,1):
 for pal in (0,1):
  h=Harness(model,pal,0);prefix=f'm{model}_pal{pal}_export_bios';h.capture(prefix+'_main')
  for _ in range(3):h.press(1)
  h.press(4);h.run(45);h.capture(prefix+'_system');h.close()
canvas=Image.new('RGB',(1024,816),'black');d=ImageDraw.Draw(canvas)
for model in (0,1):
 for pal in (0,1):
  image=Image.open(out/f'm{model}_pal{pal}_export_bios_system.png');x=pal*512;y=model*408;canvas.paste(image,(x,y+24));d.text((x+8,y+4),f'SMS{model+1} / {"PAL" if pal else "NTSC"} / Export',fill='white')
canvas.save(out/'bios_contact.png')
print('4 BIOS + diagnostic profiles captured; inspect screenshots for checksum and model')
