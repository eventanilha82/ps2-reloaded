#!/usr/bin/env python3
"""Original point grids isolate GS filtering for RGB/alpha and UV/STQ."""
from pathlib import Path
import hashlib
import json
import random
import struct

import argparse
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--output', type=Path, required=True, help='Private output directory for synthetic GS inputs')
WORK = parser.parse_args().output.resolve()
WORK.mkdir(parents=True, exist_ok=True)
state_size = 4+15*8+24*8+5*8+2*4+4*1024*1024+4*20+4
state = bytearray(state_size)
struct.pack_into('<I', state, 0, 8)
struct.pack_into('<f', state, state_size-4, 1)
regs = bytearray(8192)
display = 636 | (25 << 12) | (4 << 23) | ((512*5-1) << 32) | (447 << 44)
for offset,value in [(0,0xff21),(0x10,2<<13),(0x20,0),(0x70,8<<9),(0x80,display)]:
    struct.pack_into('<Q',regs,offset,value)
packets = []


def transfer(payload):
    packets.append(struct.pack('<BBI',0,3,len(payload))+payload)


def ad(register,value):
    transfer(struct.pack('<QQQQ',1|(1<<15)|(1<<60),0xe,value,register))


def upload(base,width,height,pixels,bw):
    ad(0x50,(base<<32)|(bw<<48));ad(0x51,0);ad(0x52,width|(height<<32));ad(0x53,0)
    for offset in range(0,len(pixels),32767*16):
        chunk=pixels[offset:offset+32767*16]
        assert len(chunk)%16==0
        transfer(struct.pack('<QQ',len(chunk)//16|(1<<15)|(2<<58),0)+chunk)


# Repeated playback starts from a clean framebuffer, including alpha probes.
upload(0,512,448,bytes(512*448*4),8)
for register,value in [(0x1a,1),(0x46,1),(0x45,0),(0x4c,8<<16),
                       (0x4e,16|(1<<32)),(0x40,(511<<16)|(447<<48)),
                       (0x47,(1<<16)|(1<<17)),(0x18,0),(0x42,0x44),
                       (0x14,1|(1<<5)|(1<<6)),(8,5),(1,0x3f80000080808080)]:
    ad(register,value)
patterns = [[0x000000ff,0xff00ff00,0x80ff0000,0x40ffffff],
            [0xff000000,0x00ffffff,0x7f808080,0x01808080],
            [0x7f281973]*4]
random_source=random.Random(0xc16b)
patterns += [[random_source.getrandbits(32) for _ in range(4)] for _ in range(5)]
tiles=[]
for pattern,colors in enumerate(patterns):
    for coordinates in ['uv','stq']:
        for kind in ['rgb','alpha']:
            index=len(tiles);left=16+(index%8)*18;top=16+(index//8)*18
            pixels=colors if kind=='rgb' else [(c&0xff000000)|0x00808080 for c in colors]
            upload(4096,2,2,struct.pack('<4I',*pixels),1)
            ad(0x3f,0)
            ad(6,4096|(1<<14)|(1<<26)|(1<<30)|(1<<34)|(1<<35))
            prim=(1<<4)|((1<<8) if coordinates=='uv' else 0)|((1<<6) if kind=='alpha' else 0)
            ad(0,prim)
            for y in range(16):
                for x in range(16):
                    if coordinates=='uv':
                        ad(3,(8+x)|((8+y)<<16))
                    else:
                        s=(0.5+(x+0.5)/16)/2;t=(0.5+(y+0.5)/16)/2
                        ad(2,struct.unpack('<Q',struct.pack('<ff',s,t))[0])
                    ad(5,((left+x)*16)|(((top+y)*16)<<16)|(100<<32))
            tiles.append({'pattern':pattern,'coordinates':coordinates,'kind':kind,'left':left,'top':top})
frame=bytes([3])+regs+bytes([1,0])
payload=struct.pack('<II',0,state_size)+state+regs+b''.join(packets)+frame*4
(WORK/'texture-filter.gs').write_bytes(payload)
metadata={'patterns':patterns,'tiles':tiles,'samples_per_tile':256,'logical_rgba_samples':len(patterns)*2*256,
          'rgb_and_alpha_isolated':True,'source':'original synthetic point grids; no game data',
          'dump_sha256':hashlib.sha256(payload).hexdigest()}
(WORK/'texture-filter-inputs.json').write_text(json.dumps(metadata,indent=2)+'\n')
print('Original texture fixture:',len(payload),'bytes;',metadata['logical_rgba_samples'],'RGBA samples')
