#!/usr/bin/env python3
"""First-frame logging must never read historical logs; explicit recovery still works."""
from pathlib import Path
import subprocess,tempfile,os,time
r=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as tmp:
 base=Path(tmp);user=base/'user';usb=base/'usb';user.mkdir();(usb/'opents-ps4').mkdir(parents=True)
 (user/'menu.log').write_text('OLD INTERNAL REPORT\n'*100000)
 (user.parent/'boot.log').write_text('OLD BOOT REPORT\n')
 exe=base/'test';subprocess.run([os.environ.get('CC','cc'),'-std=c11','-Wall','-Wextra','-Werror','-I',str(r/'src'),str(r/'src/logging.c'),str(r/'tests/first_frame_logging_test.c'),str(r/'tests/logging_open_test.c'),'-Wl,--wrap=open','-o',str(exe)],check=True)
 env=dict(os.environ,OPENTS_PS4_TEST_USER=str(user),OPENTS_PS4_LOG_USB0=str(usb),OPENTS_PS4_LOG_USB1=str(base/'absent'),OPENTS_TEST_FORBID_HISTORY='1')
 log=usb/'opents-ps4/logs/opents-ps4.log';archive=log.with_name('previous-menu.log')
 child=subprocess.Popen([str(exe)],stdin=subprocess.PIPE,env=env)
 def wait(marker):
  deadline=time.monotonic()+10
  while time.monotonic()<deadline:
   assert child.poll() is None,'read of historical logs before first frame'
   if log.exists() and marker in log.read_text():return
   time.sleep(.01)
  raise AssertionError(marker+' missing')
 try:
  wait('FIRST_FRAME_READY');assert not archive.exists()
  print('PASS first frame: no historical log reads or copies; current USB log is live')
  child.stdin.write(b'a');child.stdin.flush();wait('EXPLICIT_ARCHIVE_READY')
  assert archive.read_text().count('OLD INTERNAL REPORT')==100000
  assert 'OLD BOOT REPORT' in archive.with_name('previous-boot.log').read_text()
  child.communicate(b'q',timeout=5);assert child.returncode==0
  print('PASS explicit recovery preserves internal files and exports their history')
 finally:
  if child.poll() is None:child.kill();child.wait()
