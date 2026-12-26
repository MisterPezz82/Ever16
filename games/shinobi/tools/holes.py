# SPDX-License-Identifier: GPL-3.0-or-later
"""The console code leaves one hole where the arcade's own colours go, 24 of them (wall in host/game.c). Writes build/fills.bin: where it is, where the ROMs have the colours, how many bytes"""
import struct
h=open('build/host.bin','rb').read(); m=b''.join(struct.pack('>H',0xa700+i) for i in range(24)); assert h.count(m)==1
open('build/fills.bin','wb').write(struct.pack('>3I',h.index(m),0x14cd2,48))
