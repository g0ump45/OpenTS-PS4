#!/usr/bin/env python3
"""Check destination selection and readable logs while the process is alive."""
import os
from pathlib import Path
import subprocess
import tempfile
import time

root = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as tmp:
    base = Path(tmp)
    exe = base / 'logger-test'
    subprocess.run([os.environ.get('CC','clang-18'), '-std=c11', '-Wall', '-Wextra', '-Werror', '-I', str(root/'src'),
                    str(root/'src/logging.c'), str(root/'tests/logging_test.c'), '-o', str(exe)], check=True)
    for case in ('usb0', 'usb1', 'internal'):
        folder = base/case
        user = folder/'internal'/'user'
        user.mkdir(parents=True)
        (user/'menu.log').write_text('OLD_CRASH_REPORT\n')
        (user.parent/'boot.log').write_text('OLD_BOOT_REPORT\n')
        usb0, usb1 = folder/'usb0', folder/'usb1'
        if case == 'usb0': usb0.mkdir()
        if case == 'usb1':
            usb0.write_text('not a mount directory')
            usb1.mkdir()
        target = user/'menu.log' if case == 'internal' else (usb0 if case == 'usb0' else usb1)/'opents-ps4/logs/opents-ps4.log'
        target.parent.mkdir(parents=True, exist_ok=True)
        if case != 'internal': target.write_text('OLDER_USB_SESSION\n')
        env = dict(os.environ, OPENTS_PS4_TEST_USER=str(user), OPENTS_PS4_LOG_USB0=str(usb0), OPENTS_PS4_LOG_USB1=str(usb1))
        child = subprocess.Popen([str(exe)], env=env, stdin=subprocess.PIPE)
        try:
            until = time.monotonic()+5
            while time.monotonic() < until:
                if target.exists() and 'WAITING_FOR_TEST' in target.read_text(): break
                time.sleep(.02)
            assert child.poll() is None, 'process exited before live write check'
            content = target.read_text()
            assert all(s in content for s in ('LIVE_STDOUT','LIVE_STDERR','WAITING_FOR_TEST'))
            if case != 'internal':
                assert 'OLDER_USB_SESSION' in content
                assert 'OLD_CRASH_REPORT' in (target.parent/'previous-menu.log').read_text()
                assert 'OLD_BOOT_REPORT' in (target.parent/'previous-boot.log').read_text()
            else: assert 'OLD_CRASH_REPORT' in content
            child.communicate(b'q',timeout=5)
            assert child.returncode == 0
        finally:
            if child.poll() is None: child.kill(); child.wait()
        print('PASS',case,'live stdout/stderr/stage writes; append and previous log preservation')
