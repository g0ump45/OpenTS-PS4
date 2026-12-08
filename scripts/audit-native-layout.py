#!/usr/bin/env python3
"""Inspect actual ELF/OELF program headers rather than only extraction bytes."""
import json
from pathlib import Path
import struct
import sys

def inspect(path):
    data=Path(path).read_bytes()
    assert data[:6]==b'\x7fELF\x02\x01', 'expected ELF64 little-endian'
    entry,offset=struct.unpack_from('<QQ',data,24)
    size,count=struct.unpack_from('<HH',data,54)
    headers=[]
    for i in range(count):
        kind,flags,pos,addr,physical,filesz,memsz,alignment=struct.unpack_from('<IIQQQQQQ',data,offset+i*size)
        headers.append(dict(type=kind,flags=flags,offset=pos,address=addr,filesz=filesz,memsz=memsz,alignment=alignment))
    interpreters=[h for h in headers if h['type']==3]
    return dict(path=str(path),entry=entry,interpreterCount=len(interpreters),headers=headers)

def validate(path,converted):
    result=inspect(path)
    assert result['interpreterCount']==(1 if converted else 0), f"{path}: unexpected interpreter count {result['interpreterCount']}"
    if converted:
        assert sum(h['type']==0x61000001 for h in result['headers'])==1,'missing or duplicate process parameter'
        assert any(h['type']==1 and h['flags']&1 and h['address']<=result['entry']<h['address']+h['memsz'] for h in result['headers']),'entry outside executable LOAD'
        for h in result['headers']:
            if h['type'] in (1,0x61000010):
                assert h['alignment']==0x4000, 'unexpected PS4 segment alignment'
                assert h['address']%0x4000==h['offset']%0x4000,'incongruent PS4 segment'
    return result

if __name__=='__main__':
    if sys.argv[1]=='--inspect':
        print(json.dumps([inspect(p) for p in sys.argv[2:]],indent=2))
    else:
        result=[validate(sys.argv[1],False),validate(sys.argv[2],True)]
        print(json.dumps(result,indent=2))
