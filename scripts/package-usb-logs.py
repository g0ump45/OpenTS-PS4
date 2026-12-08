#!/usr/bin/env python3
"""Build and inspect a separate USB logging diagnostic PKG without touching the boot test."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
sdk = Path(os.environ['OO_PS4_TOOLCHAIN']).resolve()
tools = sdk / 'bin/linux'
out = root / 'build/usb-logs-package'
out.mkdir(parents=True, exist_ok=True)
elf = root / 'build/menu-ps4/opents-ps4-menu.elf'
title_id = 'OTPS40006'
content_id = 'IV0000-OTPS40006_00-OPENTSPS4LOGS001'
assert len(title_id) == 9 and len(content_id) == 36
os.environ['DOTNET_SYSTEM_GLOBALIZATION_INVARIANT'] = '1'
evidence = root / 'evidence'
with (evidence / 'usb-logs-package.txt').open('w') as log:
    def run(*args, capture=False):
        args = [str(a) for a in args]
        log.write('RUN ' + repr(args) + '\n'); log.flush()
        return subprocess.run(args, cwd=out, check=True, stdout=subprocess.PIPE if capture else log,
                              stderr=log, text=capture)
    run(tools / 'create-fself', f'-in={elf}', f'-out={out / "usb-logs.oelf"}', '--eboot', out / 'eboot.bin', '--paid', '0x3800000000000011')
    for path in ['sce_sys/about/right.sprx', 'sce_module/libc.prx', 'sce_module/libSceFios2.prx']:
        dest = out / path
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(sdk / 'samples/SDL2' / path, dest)
    run(sys.executable, root / 'scripts/icon.py', out / 'sce_sys/icon0.png')
    sfo = out / 'sce_sys/param.sfo'
    run(tools / 'PkgTool.Core', 'sfo_new', sfo)
    fields = [('APP_TYPE', 'Integer', 4, '1'), ('APP_VER', 'Utf8', 8, '00.41'),
              ('ATTRIBUTE', 'Integer', 4, '0'), ('CATEGORY', 'Utf8', 4, 'gd'),
              ('CONTENT_ID', 'Utf8', 48, content_id), ('DOWNLOAD_DATA_SIZE', 'Integer', 4, '0'),
              ('SYSTEM_VER', 'Integer', 4, '0'), ('TITLE', 'Utf8', 128, 'OpenTS-PS4 USB Logs Test'),
              ('TITLE_ID', 'Utf8', 12, title_id), ('VERSION', 'Utf8', 8, '00.41')]
    for key, kind, size, value in fields:
        run(tools / 'PkgTool.Core', 'sfo_setentry', sfo, key, '--type', kind, '--maxsize', size, '--value', value)
    run(tools / 'create-gp4', '-out', 'menu.gp4', '--content-id=' + content_id,
        '--files', 'eboot.bin sce_sys/param.sfo sce_sys/icon0.png sce_sys/about/right.sprx sce_module/libc.prx sce_module/libSceFios2.prx')
    run(tools / 'PkgTool.Core', 'pkg_build', 'menu.gp4', '.')
    pkg = out / (content_id + '.pkg')
    with pkg.open('rb') as f:
        assert f.read(4) == b'\x7fCNT', 'Invalid PKG magic'
    run(tools / 'PkgTool.Core', 'pkg_extract', pkg, out / 'extracted')
    assert (out / 'extracted/uroot/eboot.bin').read_bytes() == (out / 'eboot.bin').read_bytes(), 'Packaged executable differs'
    for path in ['sce_module/libc.prx', 'sce_module/libSceFios2.prx', 'sce_sys/about/right.sprx']:
        assert (out / 'extracted/uroot' / path).read_bytes() == (out / path).read_bytes()
    inspection = run('readelf', '-h', '-d', elf, capture=True).stdout
    (evidence / 'usb-logs-elf-inspection.txt').write_text(inspection)
    (evidence / 'usb-logs-sfo-inspection.txt').write_text(run(tools / 'PkgTool.Core', 'sfo_listentries', sfo, capture=True).stdout)
    log.write('PASS package magic, extraction, executable and runtime module byte comparisons\n')
files = [elf, out / 'usb-logs.oelf', out / 'eboot.bin', pkg]
receipt = {'titleId': title_id, 'contentId': content_id, 'consoleTested': False,
           'files': [{'path': str(p.relative_to(root)), 'bytes': p.stat().st_size,
                      'sha256': hashlib.file_digest(p.open('rb'), 'sha256').hexdigest()} for p in files]}
(evidence / 'usb-logs-artifacts.json').write_text(json.dumps(receipt, indent=2) + '\n')
print(json.dumps(receipt, indent=2))
