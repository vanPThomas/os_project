#!/usr/bin/env python3
"""Verify packed UF2 blocks, CRC, vectors and flat image against ARM ELF."""
import struct
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from pack import boot_crc

for name in sys.argv[1:]:
    path=Path(name)
    binary=path.with_suffix('.bin').read_bytes()
    uf2=path.with_suffix('.uf2').read_bytes()
    elf=path.with_suffix('.elf').read_bytes()
    assert len(uf2)%512==0
    blocks=len(uf2)//512
    assert blocks==(len(binary)+255)//256
    data=bytearray()
    for i in range(blocks):
        block=uf2[i*512:(i+1)*512]
        assert struct.unpack_from('<8I',block)==(0x0A324655,0x9E5D5157,0x2000,0x10000000+i*256,256,i,blocks,0xE48BFF56)
        assert struct.unpack_from('<I',block,508)[0]==0x0AB16F30
        data+=block[32:288]
    assert data[:len(binary)]==binary
    assert all(v==255 for v in data[len(binary):])
    assert struct.unpack_from('<I',binary,252)[0]==boot_crc(binary[:252])
    sp,pc=struct.unpack_from('<II',binary,256)
    assert sp==0x20042000 and pc&1 and 0x100001c0<=pc<0x10000000+len(binary)
    assert struct.unpack_from('<I',elf,24)[0]==pc
    # Verify flash-resident PT_LOAD data, including initialized RAM's flash copy.
    phoff=struct.unpack_from('<I',elf,28)[0]
    entsize,count=struct.unpack_from('<HH',elf,42)
    for i in range(count):
        typ,off,vaddr,paddr,filesz,memsz,flags,align=struct.unpack_from('<8I',elf,phoff+i*entsize)
        assert typ not in (2,3) # no dynamic/interpreter segment
        if typ==1 and filesz and 0x10000000<=paddr<0x10200000:
            pos=paddr-0x10000000
            assert binary[pos:pos+filesz]==elf[off:off+filesz]
    print(f'PASS {path}: {len(binary)} bytes, {blocks} blocks, reset 0x{pc:08x}')
