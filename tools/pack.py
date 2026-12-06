#!/usr/bin/env python3
"""Generate boot-ROM checksum, flat binary and RP2040 UF2 from little-endian ELF32."""
import struct
import sys
from pathlib import Path

FLASH = 0x10000000
FAMILY = 0xE48BFF56


def boot_crc(data):
    crc = 0xFFFFFFFF
    for byte in data:
        crc ^= byte << 24
        for _ in range(8):
            crc = ((crc << 1) ^ (0x04C11DB7 if crc & 0x80000000 else 0)) & 0xFFFFFFFF
    return crc


def pack(path):
    elf = bytearray(path.read_bytes())
    assert elf[:7] == b'\x7fELF\x01\x01\x01', 'Expected little-endian ELF32'
    assert struct.unpack_from('<H', elf, 18)[0] == 40, 'Expected ARM ELF'
    phoff = struct.unpack_from('<I', elf, 28)[0]
    entsize, count = struct.unpack_from('<HH', elf, 42)
    segments = []
    for i in range(count):
        typ, off, vaddr, paddr, filesz, memsz, flags, align = struct.unpack_from('<8I', elf, phoff + i*entsize)
        if typ == 1 and filesz and FLASH <= paddr < FLASH + 2*1024*1024:
            assert paddr + filesz <= FLASH + 2*1024*1024
            assert off + filesz <= len(elf)
            segments.append((paddr-FLASH, off, filesz))
    assert segments and min(s[0] for s in segments) == 0
    image = bytearray(b'\xff' * max(a+n for a,o,n in segments))
    for a,o,n in segments:
        image[a:a+n] = elf[o:o+n]
    assert len(image) >= 448
    crc = boot_crc(image[:252])
    struct.pack_into('<I', image, 252, crc)
    # Also patch the ELF so it matches the flash image for debugging.
    for a,o,n in segments:
        if a <= 252 and 256 <= a+n:
            struct.pack_into('<I', elf, o+252-a, crc)
            break
    else:
        raise ValueError('Missing boot2 checksum location')
    sp, pc = struct.unpack_from('<II', image, 256)
    assert sp == 0x20042000 and pc & 1 and FLASH+256 <= pc < FLASH+len(image)
    path.write_bytes(elf)
    path.with_suffix('.bin').write_bytes(image)
    blocks = (len(image)+255)//256
    uf2 = bytearray()
    for i in range(blocks):
        payload = image[i*256:(i+1)*256].ljust(256, b'\xff')
        uf2 += struct.pack('<8I', 0x0A324655, 0x9E5D5157, 0x2000, FLASH+i*256,
                           256, i, blocks, FAMILY)
        uf2 += payload.ljust(476, b'\0') + struct.pack('<I', 0x0AB16F30)
    path.with_suffix('.uf2').write_bytes(uf2)
    print(f'{len(image)} flash bytes, {blocks} UF2 blocks, boot2 CRC 0x{crc:08x}')


if __name__ == '__main__':
    pack(Path(sys.argv[1]))
