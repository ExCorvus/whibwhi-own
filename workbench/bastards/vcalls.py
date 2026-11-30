import sys
from h import *
import numpy as np
# find indirect calls  call qword ptr [reg + disp32] with given displacement, decode-confirmed
disp = int(sys.argv[1], 16)
va, b = im._code()
d = disp.to_bytes(4, "little")
pat = np.frombuffer(d, dtype=np.uint8)
hits = []
for modrm in range(0x90, 0x98):
    if modrm == 0x94:
        continue
    seq = np.array([0xFF, modrm] + list(d), dtype=np.uint8)
    idx = np.nonzero(np.all(np.lib.stride_tricks.sliding_window_view(b, 6) == seq, axis=1))[0]
    hits += [va + int(i) for i in idx]
for h in sorted(hits):
    f = im.function_of(h)
    try:
        ins = im.at(h)
        txt = ins.mnemonic + " " + ins.op_str
    except Exception:
        txt = "?"
    print(hex(h), hex(f[0]) if f else "nopdata", txt)
