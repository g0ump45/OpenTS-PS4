#!/usr/bin/env python3
"""Verify immediate logs without per-write sync and incremental internal archival."""
import os,subprocess,tempfile,time
from pathlib import Path
r=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as tmp:
 base=Path(tmp);exe=base/'logger';user=base/'user';usb=base/'usb';user.mkdir();(usb/'opents-ps4').mkdir(parents=True)
 subprocess.run([os.environ.get('CC','cc'),'-std=c11','-Wall','-Wextra','-Werror','-I',str(r/'src'),str(r/'src/logging.c'),str(r/'tests/logging_test.c'),str(r/'tests/logging_open_test.c'),'-Wl,--wrap=open','-o',str(exe)],check=True)
 old='OLD INTERNAL LINE\n'*100000
 (user/'menu.log').write_text(old);(user/'../boot.log').write_text('OLD BOOT\n')
 target=usb/'opents-ps4/logs/opents-ps4.log';archive=target.with_name('previous-menu.log')
 env=dict(os.environ,OPENTS_PS4_TEST_USER=str(user),OPENTS_PS4_LOG_USB0=str(usb),OPENTS_PS4_LOG_USB1=str(base/'absent'))
 for run in range(3):
  if run==2:
   with (user/'menu.log').open('a') as f:f.write('NEW INTERNAL LINE\n')
  before=target.read_bytes().count(b'WAITING_FOR_TEST') if target.exists() else 0
  child=subprocess.Popen([str(exe)],env=env,stdin=subprocess.PIPE)
  try:
   deadline=time.monotonic()+10
   while time.monotonic()<deadline:
    if target.exists() and target.read_bytes().count(b'WAITING_FOR_TEST')>before:break
    assert child.poll() is None,'logger exited before live verification'
    time.sleep(.01)
   content=target.read_text();assert all(s in content for s in ['LIVE_STDOUT','LIVE_STDERR','WAITING_FOR_TEST','elapsed_ms=','step_ms='])
   assert child.poll() is None,'log must be visible before exit'
   data=archive.read_text();assert data.count('OLD INTERNAL LINE')==100000
   assert data.count('NEW INTERNAL LINE')==(1 if run==2 else 0)
   assert data.count('INTERNAL LOG COPY')==(2 if run==2 else 1)
   child.communicate(b'q',timeout=5);assert child.returncode==0
  finally:
   if child.poll() is None:child.kill();child.wait()
  print('PASS launch',run+1,': live unbuffered log, no O_SYNC, historical bytes copied once, new bytes preserved')
