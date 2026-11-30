# Finds where an address of the program's code is stored as data (8-byte absolute pointer = image base + rva,
# e.g. in a table of functions) and where it is loaded with lea. Read-only. Usage: python ptrscan.py out.txt rva...
import sys, struct
import numpy as np
from rd import exe

with open(sys.argv[1], "w", encoding="utf-8") as o:
    data = np.frombuffer(exe.data, dtype=np.uint8)
    for a in sys.argv[2:]:
        rva = int(a, 16)
        o.write(f"== {rva:#x}\n")
        value = exe.image_base + rva
        pat = struct.pack("<Q", value)
        start = 0
        raw = exe.data
        while True:
            i = raw.find(pat, start)
            if i < 0:
                break
            # file offset -> rva
            r = None
            for name, va, vsize, rawoff, rawsize in exe.sections:
                if rawoff <= i < rawoff + rawsize:
                    r = (name, va + i - rawoff)
            o.write(f"  stored as data at {r}\n")
            start = i + 1
        for ad, f, ins in exe.rip_references(rva):
            o.write(f"  lea/ref at {ad:#x} fn {f:#x}: {ins.mnemonic} {ins.op_str}\n")
print("ok")
