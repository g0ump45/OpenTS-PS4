#!/usr/bin/env python3
"""Compare host-captured VQA frames with an independent FFmpeg decode."""
import argparse, hashlib, json, shutil, re, struct, subprocess
from pathlib import Path

ap=argparse.ArgumentParser()
ap.add_argument('capture', type=Path)
ap.add_argument('--allow-differences',action='store_true')
ap.add_argument('--ffmpeg', default=shutil.which('ffmpeg'))
args=ap.parse_args()
assert args.ffmpeg, 'FFmpeg is required for this optional comparison'
results=[]
for frame in sorted(args.capture.glob('*.frame*.rgb565')):
    number=int(re.search(r'\.frame(\d+)\.rgb565$',frame.name).group(1))
    movie=frame.with_name(re.sub(r'\.frame\d+\.rgb565$','',frame.name))
    reference=movie.with_name(movie.name+'.ffmpeg.rgb555')
    subprocess.run([args.ffmpeg,'-hide_banner','-loglevel','error','-i',str(movie),
        '-vf',f'select=eq(n\\,{number})','-frames:v','1','-pix_fmt','rgb555le',
        '-f','rawvideo','-y',str(reference)],check=True)
    actual=frame.read_bytes(); raw=reference.read_bytes()
    assert len(actual)==len(raw) and len(raw)>0, movie.name
    rgb555=struct.unpack('<'+'H'*(len(raw)//2),raw)
    converted=[((p&0x7c00)<<1)|((p&0x3e0)<<1)|(p&31) for p in rgb555]
    expected=struct.pack('<'+'H'*len(converted),*converted)
    different=sum(a!=b for (a,),(b,) in zip(struct.iter_unpack('<H',actual),struct.iter_unpack('<H',expected)))
    results.append(dict(movie=movie.name,frame=number,pixels=len(converted),differentPixels=different,
        uniqueColours=len(set(converted)),capturedSha256=hashlib.sha256(actual).hexdigest()))
    assert args.allow_differences or different==0, f'{movie.name}: {different} pixels differ'
assert results, 'No captured frames found'
print(json.dumps(results,indent=2))
