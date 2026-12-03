from lib import *
e = exe()
T = 0x9ab3020
for off in (0, 0x28, 0x48, 0x4c, 0x2a8, 0x560, 0x564, 0x568, 0x5b8, 0x5bc, 0x5c0, 0x5c8, 0x5d0, 0x660, 0x661, 0x662):
    refs = e.rip_references(T + off)
    print(f"table+{off:#x} ({T+off:#x}): {len(refs)}", [(hex(s), hex(f), i.mnemonic + ' ' + i.op_str) for s, f, i in refs][:10])
