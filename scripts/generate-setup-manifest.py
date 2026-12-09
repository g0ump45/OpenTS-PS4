#!/usr/bin/env python3
"""Generate the C++ manifest from the retained Android-derived JSON."""
import json
from pathlib import Path
root=Path(__file__).resolve().parents[1]/'platform/setup'
manifest=json.loads((root/'setup-manifests.json').read_text())
entries=[];packages=[]
for language in ('en','de','fr','es'):
 for pack in manifest[language] if language=='en' else [manifest[language]]:
  index=len(entries);entries.append(pack['entries'])
  packages.append('{'+','.join([json.dumps(language),json.dumps(pack.get('name','spanish.rar')),json.dumps(pack.get('url',pack.get('page',''))),str(pack['bytes'])+'ULL',json.dumps(pack['sha256']),str(pack.get('offset',0))+'ULL',str(pack.get('packed',0))+'ULL',str(pack.get('properties',0)),str(pack.get('dictionary',0)),f'entries{index}',str(len(pack['entries']))])+'},')
lines=[]
for i,items in enumerate(entries):
 lines.append(f'static const Entry entries{i}[]={{')
 for e in items:lines.append('{'+','.join([json.dumps(e.get('path',e['name'])),json.dumps(e['name']),str(e.get('offset',0))+'ULL',str(e['bytes'])+'ULL',str(e.get('crc',0))+'U'])+'},')
 lines.append('};')
lines+=['// Generated from the retained Android-derived setup-manifests.json.','static const Package packages[]={',*packages,'};']
(root/'manifest.inc').write_bytes(('\n'.join(lines)+'\n').encode())
