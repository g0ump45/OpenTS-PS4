#!/usr/bin/env python3
"""Package launch-isolation candidates; reject invalid interpreter layout."""
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import xml.etree.ElementTree as ET

root=Path(__file__).resolve().parents[1]
sdk=Path(os.environ['OO_PS4_TOOLCHAIN']).resolve()
flavor='engine'
branding=json.loads((root/'platform/ps4/assets/branding.json').read_text())
title_id,tail,title='OTPS40024','OPENTSPS4ENGN058',branding['installedTitle']
content=f'IV0000-{title_id}_00-{tail}'
assert len(content)==36
out=root/'build/engine-controls-r2'/'release'
out.mkdir(parents=True,exist_ok=True)
elf=root/'build/engine-controls-r2'/f'{flavor}.elf'
tools=sdk/'bin/linux'
os.environ['DOTNET_SYSTEM_GLOBALIZATION_INVARIANT']='1'
spec=importlib.util.spec_from_file_location('layout',root/'scripts/audit-native-layout.py')
layout=importlib.util.module_from_spec(spec);spec.loader.exec_module(layout)
layout.validate(elf,False)
with (root/f'evidence/engine-controls-r2-{flavor}-package.txt').open('w') as log:
 def run(*args):
  log.write(repr([str(a) for a in args])+'\n');log.flush()
  subprocess.run([str(a) for a in args],cwd=out,check=True,stdout=log,stderr=log)
 run(tools/'create-fself',f'-in={elf}',f'-out={out/flavor}.oelf','--eboot',out/'eboot.bin','--paid','0x3800000000000011')
 report=[layout.validate(elf,False),layout.validate(out/f'{flavor}.oelf',True)]
 (root/f'evidence/engine-controls-r2-{flavor}-layout.json').write_text(json.dumps(report,indent=2)+'\n')
 modules=['sce_sys/about/right.sprx','sce_module/libc.prx','sce_module/libSceFios2.prx']
 for path in modules:
  target=out/path;target.parent.mkdir(parents=True,exist_ok=True)
  shutil.copy2(sdk/'samples/SDL2'/path,target)
 icon=root/'platform/ps4/assets'/branding['icon']
 assert hashlib.sha256(icon.read_bytes()).hexdigest()==branding['iconSha256']
 shutil.copy2(icon,out/'sce_sys/icon0.png')
 sfo=out/'sce_sys/param.sfo'
 run(tools/'PkgTool.Core','sfo_new',sfo)
 fields=[('APP_TYPE','Integer',4,'1'),('APP_VER','Utf8',8,'00.66'),('ATTRIBUTE','Integer',4,'0'),
 ('CATEGORY','Utf8',4,'gd'),('CONTENT_ID','Utf8',48,content),('DOWNLOAD_DATA_SIZE','Integer',4,'0'),
 ('SYSTEM_VER','Integer',4,'0'),('TITLE','Utf8',128,title),('TITLE_ID','Utf8',12,title_id),('VERSION','Utf8',8,'00.66')]
 for key,kind,size,value in fields:
  run(tools/'PkgTool.Core','sfo_setentry',sfo,key,'--type',kind,'--maxsize',size,'--value',value)
 notices=['docs/CONTROLS-20261212.md','docs/SETUP-LICENSES.txt','docs/GAME-DATA.md','docs/ANDROID-PARITY.md','docs/STARTUP-058-RELEASE-NOTES.md','docs/NETWORK-TLS-LICENSE.txt','docs/PS4-BRANDING.md','LICENSE.md']
 for path in notices:
  target=out/path;target.parent.mkdir(parents=True,exist_ok=True)
  shutil.copy2(root/path,target)
 files=['eboot.bin','sce_sys/param.sfo','sce_sys/icon0.png']+modules+notices
 run(tools/'create-gp4','-out','launch.gp4','--content-id='+content,'--files',' '.join(files))
 # The SDK helper only emits its standard folders. Declare our documentation
 # directory explicitly so PkgTool can resolve the additional notice files.
 project=ET.parse(out/'launch.gp4');directories=project.getroot().find('rootdir')
 assert directories is not None
 ET.SubElement(directories,'dir',{'targ_name':'docs'})
 project.write(out/'launch.gp4',encoding='utf-8',xml_declaration=True)
 run(tools/'PkgTool.Core','pkg_build','launch.gp4','.')
 pkg=out/f'{content}.pkg'
 assert pkg.read_bytes()[:4]==b'\x7fCNT'
 run(tools/'PkgTool.Core','pkg_extract',pkg,out/'extracted')
 for path in ["eboot.bin"]+modules+notices:
  assert (out/path).read_bytes()==(out/'extracted/uroot'/path).read_bytes(),path
 log.write('PASS native layout and extracted executable and runtime modules\n')
paths=[elf,out/f'{flavor}.oelf',out/'eboot.bin',pkg]
receipt=dict(titleId=title_id,contentId=content,consoleTested=False,files=[dict(path=p.relative_to(root).as_posix(),bytes=p.stat().st_size,sha256=hashlib.sha256(p.read_bytes()).hexdigest()) for p in paths])
(root/f'evidence/engine-controls-r2-{flavor}-artifacts.json').write_text(json.dumps(receipt,indent=2)+'\n')
print(json.dumps(receipt,indent=2))
