#!/usr/bin/env python3
"""Check access-before-path ordering, prepared USB roots and root-file fallback."""
import os
from pathlib import Path
import subprocess
import tempfile
import time
root=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as tmp:
    base=Path(tmp);exe=base/'logger'
    subprocess.run(['clang-18','-std=c11','-Wall','-Wextra','-Werror','-DOPENTS_PS4_ACCESS_ENABLED','-I',str(root/'src'),
                    str(root/'src/logging.c'),str(root/'tests/logging_test.c'),str(root/'tests/logging_access_stub.c'),'-o',str(exe)],check=True)
    for case in ['access_first','root_fallback','unprepared_root','probe_anchor']:
        folder=base/case;user=folder/'user';user.mkdir(parents=True)
        usb=folder/'usb';pending=folder/'pending'
        if case=='access_first': (pending/'opents-ps4').mkdir(parents=True)
        else: usb.mkdir()
        if case=='root_fallback':
            (usb/'opents-ps4').mkdir();(usb/'opents-ps4/logs').write_text('not a directory')
        if case=='probe_anchor': (usb/'OpenTS-PS4-USB-TEST.log').write_text('console marker')
        target=user/'menu.log' if case=='unprepared_root' else usb/'OpenTS-PS4.log' if case=='root_fallback' else usb/'opents-ps4/logs/opents-ps4.log'
        env=dict(os.environ,OPENTS_PS4_TEST_USER=str(user),OPENTS_PS4_LOG_USB0=str(usb),OPENTS_PS4_LOG_USB1=str(folder/'absent'))
        if case=='access_first': env['OPENTS_LOG_TEST_PENDING']=str(pending)
        child=subprocess.Popen([str(exe)],env=env,stdin=subprocess.PIPE)
        try:
            deadline=time.monotonic()+5
            while time.monotonic()<deadline:
                if target.exists() and 'WAITING_FOR_TEST' in target.read_text(): break
                time.sleep(.02)
            assert child.poll() is None
            text=target.read_text()
            assert all(s in text for s in ['LIVE_STDOUT','LIVE_STDERR','PS4_ACCESS before=0x80020002','version_cf=1','requested=1'])
            if case=='access_first': assert not pending.exists()
            if case=='unprepared_root': assert not (usb/'opents-ps4').exists()
            if case=='probe_anchor': assert (usb/'OpenTS-PS4-USB-TEST.log').read_text()=='console marker'
            child.communicate(b'q',timeout=5);assert child.returncode==0
        finally:
            if child.poll() is None: child.kill();child.wait()
        print('PASS',case,'live logs and measured access status')
