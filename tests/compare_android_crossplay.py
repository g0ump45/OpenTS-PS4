#!/usr/bin/env python3
"""Compare captured Android and PS4-host game states; never operate either app."""
import argparse,json,re
from pathlib import Path
ap=argparse.ArgumentParser();ap.add_argument('android',type=Path);ap.add_argument('ps4',type=Path);ap.add_argument('--minimum-frame',type=int,default=3584);args=ap.parse_args()
a=args.android.read_text(encoding='utf-8',errors='replace');b=args.ps4.read_text(encoding='utf-8',errors='replace')
start=b.rfind('PS4_ENGINE_START ')
if start>=0:b=b[start:]
pat=r'NET_STATE frame=(\d+) crc=([0-9a-f]+) infantry=(\d+) units=(\d+) buildings=(\d+) logic=(\d+) rng=(\d+/\d+)'
def states(s):return {int(v[0]):v[1:] for v in re.findall(pat,s)}
x,y=states(a),states(b);common=sorted(x.keys()&y.keys());bad=[f for f in common if x[f]!=y[f]]
result=dict(samples=len(common),lastFrame=common[-1] if common else None,mismatchedFrames=bad,physicalPS4Tested=False)
print(json.dumps(result,indent=2))
assert common and common[-1]>=args.minimum_frame,'Comparison did not reach the required frame'
assert not bad,'Peer simulation states differ'
assert 'PS4_HOST_GAME_CHECK frame=3600' in b,'Scheduled host completion missing'
