#!/usr/bin/env python3
"""Check real local gameplay runs and their post-mixer PCM captures."""
import array
import json
import math
from pathlib import Path
import re
import sys
import wave
root=Path(__file__).resolve().parents[1]
results={}
for mode in ('campaign','skirmish'):
    log=(root/f'evidence/controls-{mode}-run.txt').read_text()
    assert (root/f'evidence/controls-{mode}-exit.txt').read_text().strip()=='0'
    assert 'PS4_CONTROLLER_MOVE_QUEUED mission=move selected_unit=1' in log
    assert 'PS4_CONTROLLER_FAIL' not in log
    assert all('PS4_CONTROLLER_PASS '+marker in log for marker in (
        'player unit selected','Cross move order changed unit position',
        'held Cross drag selects from empty selection','right-stick camera pan',
        'sticks return to neutral without drift','disconnect releases held click',
        'reconnect waits for neutral','focus loss releases held input','focus gain waits for neutral',
        'Touchpad opened Control Groups','Touchpad groups and Circle close',
        'Options opens and closes pause menu','campaign controller sequence complete'))
    assert 'Assertion' not in log and 'Segmentation fault' not in log
    check=re.search(r'PS4_HOST_GAME_CHECK frame=(\d+) scenario=(\S+) type=(\d+)',log)
    assert check and int(check[1])>=360
    assert log.count('PS4_HOST_GAME_CHECK')==1
    assert all(f'PS4_GAMEPLAY_TICK frame={frame}' in log for frame in (100,200,300))
    summary=re.search(r'PS4_AUDIO_SUMMARY callbacks=(\d+) frames=(\d+) nonzero=(\d+) peak=([\d.]+) invalid=(\d+)',log)
    gameplay=re.search(r'PS4_AUDIO_GAMEPLAY frames=(\d+) nonzero=(\d+)',log)
    assert summary and int(summary[1])>2 and int(summary[5])==0
    assert gameplay and int(gameplay[1])>1024 and int(gameplay[2])>1024
    audio=root/f'build/controls-{mode}-user/audio.wav'
    with wave.open(str(audio),'rb') as f:
        assert (f.getnchannels(),f.getsampwidth(),f.getframerate())==(2,2,48000)
        frames=f.getnframes(); samples=array.array('h',f.readframes(frames))
    if sys.byteorder!='little': samples.byteswap()
    peak=max(abs(x) for x in samples)/32768
    rms=math.sqrt(sum(x*x for x in samples)/len(samples))/32768
    assert peak>0.001 and rms>0.0001 and frames>1024
    results[mode]={'exitCode':0,'scenarioReported':check[2],'sessionType':int(check[3]),
                   'simulationFrame':int(check[1]),'audioRate':48000,'audioChannels':2,
                   'capturedSeconds':frames/48000,'pcmPeak':peak,'pcmRMS':rms,
                   'gameplayMixedFrames':int(gameplay[1]),'gameplayNonzeroSamples':int(gameplay[2]),
                   'invalidMixerSamples':int(summary[5]),'physicalPS4Tested':False,'controllerReplay':'raw Orbis samples',
                   'controllerChecks':[line.split(' frame=')[0].removeprefix('PS4_CONTROLLER_PASS ') for line in log.splitlines() if line.startswith('PS4_CONTROLLER_PASS ')]}
(root/'evidence/controls-validation.json').write_text(json.dumps(results,indent=2)+'\n')
print(json.dumps(results,indent=2))
