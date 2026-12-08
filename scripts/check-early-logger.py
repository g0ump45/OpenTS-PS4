#!/usr/bin/env python3
"""Verify first .init_array relocation resolves to the early C logger."""
from pathlib import Path
import re
import subprocess
import argparse

root=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser()
parser.add_argument('--report',default='usb-early-logger.txt')
parser.add_argument('files',nargs='*')
args=parser.parse_args()
lines=[]
for file in args.files or ('build/menu-ps4/opents-ps4-menu.elf','build/startup-ps4/opents-ps4-startup.elf'):
    elf=root/file
    sections=subprocess.check_output(['readelf','-SW',str(elf)],text=True)
    address=int(re.search(r'\.init_array\s+INIT_ARRAY\s+([0-9a-f]+)',sections)[1],16)
    symbols=subprocess.check_output(['nm','-n',str(elf)],text=True)
    logger=int(re.search(r'^([0-9a-f]+) t ot_log_early$',symbols,re.M)[1],16)
    relocations=subprocess.check_output(['readelf','-rW',str(elf)],text=True)
    match=re.search(r'^'+format(address,'016x')+r'\s+\S+\s+R_X86_64_RELATIVE\s+([0-9a-f]+)',relocations,re.M)
    assert match and int(match[1],16)==logger, file
    lines.append(f'PASS {file}: first init_array relocation 0x{address:x} -> ot_log_early 0x{logger:x}')
report='\n'.join(lines)+'\n'
(root/'evidence'/args.report).write_text(report)
print(report,end='')
