# SPDX-License-Identifier: MIT
# Copyright (c) 2026 JimGat
# Original synthetic cartridge, NOT an external/homebrew compatibility claim.
# Emits LR35902 instructions; no commercial ROM, proprietary boot code or logo.
from pathlib import Path
import hashlib, json, sys

def cartridge():
 rom=bytearray(32768);rom[0x100:0x104]=bytes([0x00,0xc3,0x50,0x01])
 rom[0x134:0x13f]=b"CYM TEST GB";rom[0x143]=0;rom[0x147:0x14a]=bytes([0,0,0])
 code=bytearray(); labels={}; fix=[]
 def emit(*v):code.extend(v)
 def label(n):labels[n]=0x150+len(code)
 def jr(op,n):emit(op,0);fix.append((len(code)-1,n))
 def ld_io(reg,val):emit(0x3e,val,0xe0,reg)
 emit(0xf3,0x31,0xfe,0xff) # DI; LD SP,$fffe
 ld_io(0x40,0) # LCD off before VRAM writes
 emit(0x21,0x00,0x80,0x06,8) # HL tile0; B=8 rows
 label("tile");emit(0x36,0xaa,0x23,0x36,0x00,0x23,0x05);jr(0x20,"tile")
 ld_io(0x47,0xe4);ld_io(0x42,0);ld_io(0x43,0)
 for a,v in ((0x26,0x80),(0x24,0x77),(0x25,0x11),(0x11,0x80),(0x12,0xf0),(0x13,0),(0x14,0x87)):ld_io(a,v)
 emit(0x3e,0x42,0xea,0x00,0xc0) # observable CPU milestone
 ld_io(0x40,0x91)
 label("vblank");emit(0xf0,0x44,0xfe,144);jr(0x38,"vblank")
 ld_io(0,0x10);emit(0xf0,0,0xea,0x01,0xc0,0x2f,0xe6,1,0xe0,0x43) # joy A -> SCX
 label("visible");emit(0xf0,0x44,0xfe,144);jr(0x30,"visible");jr(0x18,"vblank")
 for i,n in fix:
  delta=labels[n]-(0x150+i+1);assert -128<=delta<=127;code[i]=delta&255
 rom[0x150:0x150+len(code)]=code
 rom[0x14d]=(-sum(rom[0x134:0x14d])-25)&255
 checksum=sum(rom)&65535;rom[0x14e:0x150]=checksum.to_bytes(2,"big")
 return bytes(rom)
if __name__=="__main__":
 p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True);data=cartridge();p.write_bytes(data)
 print(json.dumps(dict(path=str(p),bytes=len(data),sha256=hashlib.sha256(data).hexdigest(),license="MIT",provenance="JimGat original synthetic test cartridge; no Nintendo logo/bootrom")))
