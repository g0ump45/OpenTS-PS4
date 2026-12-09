#!/usr/bin/env python3
"""Exercise production native transport with an API-contract fixture, not TLS emulation."""
import os,subprocess,sys,tempfile
from pathlib import Path
exe=Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as tmp:
 root=Path(tmp);data=bytes(range(251))*1000;(root/'payload.bin').write_bytes(data)
 def run(name='payload.bin',mode='',partial=0,ok=True):
  target=root/'output';target.write_bytes(data[:partial]);env=dict(os.environ,OT_HTTP_FILES=str(root),OT_HTTP_MODE=mode)
  p=subprocess.run([str(exe),'download','https://fixture/'+name,str(target),str(len(data))],env=env,capture_output=True,text=True)
  assert (p.returncode==0)==ok,(name,mode,p.stdout,p.stderr)
  if ok:assert target.read_bytes()==data
  return p
 run();print('PASS native API contract: complete CRLF CA list, verified options, keepalive, full download')
 run(partial=32123);run(mode='range_ignore',partial=32123);run('redirect')
 print('PASS native resume, ignored Range restart and HTTPS redirect')
 run(mode='bad_range',partial=32123,ok=False);run('downgrade',ok=False);run('denied',ok=False)
 p=run(mode='unknown_ca',ok=False);assert '0x8095F00C' in p.stderr
 run(mode='trust_fail',ok=False)
 print('PASS invalid Range/downgrade/HTTP/CA failures; exact trust error remains available for the screen')
