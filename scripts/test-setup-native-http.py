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
 for code,advice in [('8095f00b','name does not match'),('8095f00c','not trusted'),
                     ('8095f00d','clock is ahead'),('8095f00e','clock may be behind'),
                     ('8095f010','Server rejected'),('80431068','timed out'),
                     ('80431063','Network communication'),('80431022','out of memory'),
                     ('80436003','address lookup'),('804101e6','address lookup'),
                     ('80951234','Secure connection failed'),('deadbeef','Unrecognized')]:
  p=run(mode='error_'+code,ok=False)
  message=p.stderr.strip().splitlines()[-1]
  assert '0x'+code.upper() in message and advice in message,message
  if code=='8095f00e':assert 'Settings > Date and Time' in message
  assert 'PS4_SETUP_CLOCK utc=' in p.stderr
  # Mirror the production word wrapping: all advice must remain on screen.
  remaining=message
  for _ in range(3):
   n=min(92,len(remaining))
   if n<len(remaining):
    space=remaining.rfind(' ',0,n+1)
    if space>n//2:n=space
   remaining=remaining[n:].lstrip(' ')
  assert not remaining,('Setup advice clipped',message)
 for name,advice in [('denied','refused access'),('missing','no longer'),('busy','temporary problem')]:
  assert advice in run(name,ok=False).stderr
 for mode,stage in [('read_timeout','Download interrupted; retry to resume'),
                    ('status_fail','Read download status'),('headers_fail','Read download headers')]:
  assert stage in run(mode=mode,partial=32123,ok=False).stderr
  assert (root/'output').read_bytes()==data[:32123]
 print('PASS known/unknown codes retain explanation, fix and code; advice fits screen; read/header/status failures preserve partial data')
