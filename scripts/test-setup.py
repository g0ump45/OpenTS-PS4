#!/usr/bin/env python3
"""Small synthetic files only: import safety, policy, cancellation and SHA-256."""
import hashlib,lzma,os,subprocess,sys,tempfile,zipfile,zlib
from pathlib import Path
exe=Path(sys.argv[1]).resolve()
def run(*args,ok=True):
 p=subprocess.run([str(exe),*map(str,args)],capture_output=True,text=True)
 assert (p.returncode==0)==ok,(args,p.stdout,p.stderr)
 return p.stdout.strip()
with tempfile.TemporaryDirectory(prefix='opents-setup-test-') as tmp:
 root=Path(tmp)
 for n in [0,1,3,55,56,57,63,64,65,127,128,65537]:
  p=root/'hash';p.write_bytes(bytes(i%251 for i in range(n)))
  assert run('hash',p)==hashlib.sha256(p.read_bytes()).hexdigest(),n
 print('PASS streaming SHA256 including padding and multi-block boundaries')
 payload=b'raw installer fixture'*10000
 packed=root/'raw.lzma';packed.write_bytes(lzma.compress(b'prefix!'+payload,format=lzma.FORMAT_RAW,filters=[{'id':lzma.FILTER_LZMA1,'dict_size':1048576,'lc':3,'lp':0,'pb':2}]))
 rawdest=root/'rawdest';rawdest.mkdir();run('raw',packed,rawdest,len(payload),zlib.crc32(payload))
 assert (rawdest/'TIBSUN.MIX').read_bytes()==payload
 run('raw',packed,rawdest,len(payload),0,ok=False)
 print('PASS raw-LZMA installer offsets, bounded output and CRC rejection')
 source=root/'source';source.mkdir();(source/'MIX').mkdir();(source/'INI').mkdir()
 for name,content in [('MIX/tibsun.mix',b'fixture tibsun'),('MIX/local.mix',b'fixture local'),('RULES.INI',b'root rules'),('INI/RULES.INI',b'nested rules'),('SUN.INI',b'wrong settings'),('QUEST_001.SAV',b'wrong save'),('game.exe',b'executable')]:
  (source/name).write_bytes(content)
 dest=root/'dest';dest.mkdir();(dest/'SUN.INI').write_bytes(b'keep settings');(dest/'QUEST_001.SAV').write_bytes(b'keep save')
 run('import',source,dest)
 assert run('ready',dest)=='1'
 assert (dest/'TIBSUN.MIX').read_bytes()==b'fixture tibsun'
 assert (dest/'RULES.INI').read_bytes()==b'root rules'
 assert (dest/'SUN.INI').read_bytes()==b'keep settings'
 assert (dest/'QUEST_001.SAV').read_bytes()==b'keep save'
 assert not (dest/'GAME.EXE').exists()
 print('PASS folder import: MIX root, direct-file precedence, settings/saves/executable filtering')
 archive=root/'game.zip'
 with zipfile.ZipFile(archive,'w',compression=zipfile.ZIP_DEFLATED) as z:
  for p in source.rglob('*'):
   if p.is_file():z.write(p,'Game/'+p.relative_to(source).as_posix())
 target=root/'zipdest';run('import',archive,target)
 assert (target/'LOCAL.MIX').read_bytes()==b'fixture local'
 print('PASS nested deflated ZIP import')
 nested=root/'nested-local.zip'
 with zipfile.ZipFile(nested,'w') as z:z.writestr('TIBSUN.MIX',b'fixture: LOCAL.MIX may be nested inside this MIX')
 nesteddest=root/'nested-local';run('import',nested,nesteddest)
 assert run('ready',nesteddest)=='1'
 print('PASS Android-compatible detection without a separate loose LOCAL.MIX')
 for name,items in [('traversal',[('../TIBSUN.MIX',b'a'),('LOCAL.MIX',b'b')]),('duplicates',[('TIBSUN.MIX',b'a'),('TIBSUN.MIX',b'a'),('LOCAL.MIX',b'b')]),('ambiguous',[('a/TIBSUN.MIX',b'a'),('b/TIBSUN.MIX',b'a'),('LOCAL.MIX',b'b')]),('missing',[('LOCAL.MIX',b'a')])]:
  zpath=root/(name+'.zip')
  with zipfile.ZipFile(zpath,'w') as z:
   for p,v in items:z.writestr(p,v)
  before={p.name:p.read_bytes() for p in dest.iterdir() if p.is_file()}
  run('import',zpath,dest,ok=False)
  assert {p.name:p.read_bytes() for p in dest.iterdir() if p.is_file()}==before
 print('PASS unsafe/duplicate/ambiguous/incomplete ZIPs rejected; existing data unchanged')
 symlink=root/'symlink.zip'
 with zipfile.ZipFile(symlink,'w') as z:
  e=zipfile.ZipInfo('TIBSUN.MIX');e.create_system=3;e.external_attr=(0o120777<<16);z.writestr(e,'/etc/passwd')
 run('import',symlink,dest,ok=False)
 run('cancel',source,dest,ok=False)
 assert not list(dest.glob('.opents-import-*'))
 (dest/'.opents-setup-pending').write_text('interrupted')
 assert run('ready',dest)=='0'
 print('PASS link rejection, cancellation cleanup, incomplete-install startup gate')
