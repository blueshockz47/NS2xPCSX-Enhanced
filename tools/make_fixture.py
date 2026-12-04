#!/usr/bin/env python3
"""Generate a small original PS-X EXE, or wrap it in a synthetic bootable ISO."""
import pathlib
import struct
import sys

def exe_bytes():
    exe = bytearray(4096)
    exe[:8] = b"PS-X EXE"
    for off, value in ((0x10,0x80010000),(0x18,0x80010000),(0x1C,2048),(0x30,0x801fff00)):
        struct.pack_into("<I", exe, off, value)
    # Write 0x12345678 to guest RAM at 0x80001234, then loop.
    instructions = [0x3c088000, 0x3c091234, 0x35295678, 0xad091234, 0x3c081f80]
    def gpu(port, value):
        instructions.extend((0x3c090000 | (value >> 16),
                             0x35290000 | (value & 0xffff), 0xad090000 | port))
    # Original GPU fixture: NTSC 320x240 display, then draw a flat triangle.
    # GP1 is 1F801814, GP0 is 1F801810.
    for command in (0x08000001, 0x05000000, 0x06C60260, 0x07042010, 0x03000000):
        gpu(0x1814, command)
    for command in (0xE3000000, 0xE403BD3F, 0x20EC8033, 0x00200018, 0x00300102, 0x00CC003E):
        gpu(0x1810, command)
    loop=0x80010000+4*len(instructions)
    instructions.extend((0x08000000 | ((loop >> 2) & 0x03ffffff),0))
    struct.pack_into(f"<{len(instructions)}I",exe,2048,*instructions)
    return exe

def dual16(n):
    return struct.pack("<H", n)+struct.pack(">H", n)

def dual32(n):
    return struct.pack("<I", n)+struct.pack(">I", n)

def directory(name, lba, size, is_dir=False):
    rec=bytearray(33+len(name)+(len(name)%2==0))
    rec[0]=len(rec); rec[2:10]=dual32(lba); rec[10:18]=dual32(size)
    rec[18:25]=bytes([126,1,1,0,0,0,0])
    rec[25]=2 if is_dir else 0
    rec[28:32]=dual16(1); rec[32]=len(name); rec[33:33+len(name)]=name
    return rec

def iso_bytes():
    size=2048
    iso=bytearray(size*32)
    pvd=memoryview(iso)[16*size:17*size]
    pvd[:7]=b"\x01CD001\x01"
    pvd[8:40]=b"PLAYSTATION".ljust(32)
    pvd[40:72]=b"NS2XPCSX TEST".ljust(32)
    pvd[80:88]=dual32(32)
    pvd[120:124]=dual16(1);pvd[124:128]=dual16(1);pvd[128:132]=dual16(size)
    pvd[132:140]=dual32(10)
    pvd[140:144]=struct.pack("<I",18);pvd[148:152]=struct.pack(">I",19)
    pvd[156:190]=directory(b"\0",20,size,True)
    pvd[881]=1
    iso[17*size:17*size+7]=b"\xffCD001\x01"
    iso[18*size:18*size+10]=b"\x01\x00"+struct.pack("<IH",20,1)+b"\0\0"
    iso[19*size:19*size+10]=b"\x01\x00"+struct.pack(">IH",20,1)+b"\0\0"
    conf=b"BOOT = cdrom:\\ZZZZ_123.45;1\r\nTCB = 4\r\nEVENT = 10\r\nSTACK = 801FFF00\r\n"
    entries=directory(b"\0",20,size,True)+directory(b"\x01",20,size,True)
    entries+=directory(b"SYSTEM.CNF;1",21,len(conf))+directory(b"ZZZZ_123.45;1",22,4096)
    iso[20*size:20*size+len(entries)]=entries
    iso[21*size:21*size+len(conf)]=conf
    iso[22*size:24*size]=exe_bytes()
    return iso

path=pathlib.Path(sys.argv[1])
path.write_bytes(iso_bytes() if path.suffix==".iso" else exe_bytes())
