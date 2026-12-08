"""Generate an original 512px RGB diagnostic grid icon using only Python stdlib."""
import struct, sys, zlib
def chunk(kind, data):
    return struct.pack('>I', len(data))+kind+data+struct.pack('>I', zlib.crc32(kind+data))
rows = bytearray()
for y in range(512):
    rows.append(0)
    for x in range(512):
        border = x < 12 or y < 12 or x >= 500 or y >= 500
        cross = abs(x-256) < 12 or abs(y-256) < 12
        rows.extend((85,210,230) if border or cross else (15+20*((x//64+y//64)%2),30,45))
png=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',512,512,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(rows))+chunk(b'IEND',b'')
with open(sys.argv[1], 'wb') as f: f.write(png)
