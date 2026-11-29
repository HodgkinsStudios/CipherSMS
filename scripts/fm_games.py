#!/usr/bin/env python3
"""Usage: fm_games.py PROBE ROMDIR OUT.csv [frames=900] [BIOS|-] [japanese|markiii] [all|targeted] [press]"""
import pathlib as P,sys,subprocess,csv,concurrent.futures as F
probe,root,out=sys.argv[1:4];frames=sys.argv[4] if len(sys.argv)>4 else '900';bios=sys.argv[5] if len(sys.argv)>5 else '-';mode=sys.argv[6] if len(sys.argv)>6 else 'japanese';all_games=len(sys.argv)>7 and sys.argv[7]=='all';press=len(sys.argv)>8 and sys.argv[8]=='press'
paths=sorted(P.Path(root).glob('*.sms'));names=['After Burner','Alien Syndrome','R-Type','Shinobi','Time Soldiers','Space Harrier','Space Harrier 3-D','SpellCaster','Phantasy Star','Phantasy Star (Retranslation)','Ys - The Vanished Omens','Wonder Boy III - The Dragon\'s Trap','Wonder Boy in Monster Land','Wonder Boy in Monster World','Zillion','Zillion II - The Tri Formation','Fantasy Zone','Fantasy Zone II','Double Dragon','Thunder Blade','Kenseiden','Golvellius - Valley of Doom','Maze Hunter 3-D','Choplifter','Rampage','Cloud Master','Bomber Raid','Captain Silver','Super Wonder Boy']
if not all_games:paths=[p for p in paths if p.stem in names]
fields=['rom','mode','bios','frames','fault','address_writes','data_writes','control_writes','control_reads','fm_enabled_frames','fm_nonzero_enabled_frames','fm_nonzero_frames','pcm_samples','pcm_rms','state_restore','state_replay','routing_states','input_script']
def run(p):
 s=subprocess.check_output([probe,str(p),frames,bios,mode]+(['press'] if press else []),text=True).strip();return [p.stem,mode,bios!='-',*s.split(','),'press' if press else 'idle']
with F.ThreadPoolExecutor(max_workers=2) as ex,open(out,'w',newline='') as f:
 w=csv.writer(f);w.writerow(fields)
 for row in ex.map(run,paths):w.writerow(row);f.flush();print(row,flush=True)
