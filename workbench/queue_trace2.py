import sys
import numpy as np
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
q = 0x71b90a0
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\queue_trace2.txt", "w")
for name, va, vs, raw, rs in exe.sections:
    if name != ".text": continue
    data = np.frombuffer(exe.read(va, vs), dtype=np.uint8)
    n = len(data) - 4
    d32 = (data[0:n].astype(np.int64) | (data[1:n+1].astype(np.int64) << 8) | (data[2:n+2].astype(np.int64) << 16) | (data[3:n+3].astype(np.int64) << 24))
    d32 = np.where(d32 >= 2**31, d32 - 2**32, d32)
    pos = np.arange(n, dtype=np.int64) + va
    found = set()
    for k in range(0, 5):
        hit = np.nonzero(pos + 4 + k + d32 == q)[0]
        for h in hit: found.add(int(pos[h]))
    for p in sorted(found):
        for start in range(p - 7, p - 1):
            ins = list(exe.instructions(start, p + 9))
            if ins and ins[0].address == start and ins[0].size + start > p and "rip" in ins[0].op_str:
                r = exe.function_of(start)
                out.write(f"{start:#x} {ins[0].mnemonic} {ins[0].op_str} fn {r[0]:#x}\n" if r else f"{start:#x} {ins[0].mnemonic} {ins[0].op_str}\n")
                break
out.close()
