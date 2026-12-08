#!/usr/bin/env python3
"""Regression check against actual delivered 0.4.1 and candidate 0.4.2 artifacts."""
import importlib.util
from pathlib import Path
import re
import subprocess

root=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('layout',root/'scripts/audit-native-layout.py')
layout=importlib.util.module_from_spec(spec);spec.loader.exec_module(layout)
lines=[]
for name in ['build/startup-package/startup.oelf','build/usb-logs-package/usb-logs.oelf']:
    path=root/name
    assert layout.inspect(path)['interpreterCount']==2
    try: layout.validate(path,True)
    except AssertionError: pass
    else: raise AssertionError('failed to reject delivered duplicate interpreter')
    lines.append('PASS rejects old duplicate interpreter: '+name)
for kind in ['probe','startup','engine']:
    elf=root/f'build/launch-fix/{kind}.elf'
    oelf=root/f'build/launch-fix/{kind}/{kind}.oelf'
    layout.validate(elf,False);layout.validate(oelf,True)
    lines.append('PASS input=0 and converted=1 interpreter; entry/process/alignment: '+kind)
undefined=subprocess.check_output(['nm','-u',str(root/'build/launch-fix/probe.o')],text=True)
allowed={'ot_sdk_start','sceKernelSendNotificationRequest','sceKernelMkdir','sceKernelOpen','sceKernelWrite','sceKernelFsync','sceKernelSleep'}
actual={line.split()[-1] for line in undefined.splitlines() if line.strip()}
assert actual==allowed, actual
dynamic=subprocess.check_output(['readelf','-dW',str(root/'build/launch-fix/probe.elf')],text=True)
assert re.findall(r'Shared library: \[(.*?)\]',dynamic)==['libkernel.so']
lines.append('PASS probe object only imports kernel calls/SDK entry, executable NEEDED only libkernel')
# Renaming the entry symbol must not change SDK runtime code or process parameters.
crt=root/'build/launch-fix/probe-crt1.o'
sdk=Path(__import__('os').environ['OO_PS4_TOOLCHAIN'])/'lib/crt1.o'
import tempfile
with tempfile.TemporaryDirectory() as tmp:
    a,b=Path(tmp)/'restored.o',Path(tmp)/'original.o'
    subprocess.run(['objcopy','--redefine-sym','ot_sdk_start=_start',str(crt),str(a)],check=True)
    # Canonicalize both through objcopy before byte comparison (string table layout).
    subprocess.run(['objcopy',str(sdk),str(b)],check=True)
    assert a.read_bytes()==b.read_bytes(),'SDK CRT changed beyond reversible symbol rename'
lines.append('PASS restoring renamed probe CRT symbol reproduces canonical SDK object byte-for-byte')
report='\n'.join(lines)+'\n'
(root/'evidence/launch-042-regression.txt').write_text(report)
print(report,end='')
