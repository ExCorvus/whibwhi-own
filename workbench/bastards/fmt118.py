from h import *
# every site that hands the number 0x76/0x77/0x78 to a call shortly after (dl/edx/r8b/r9b... or a stack slot)
import collections
va, b = im._code()
res = collections.defaultdict(list)
# candidate instruction encodings: mov dl,0x76 = b2 76 ; mov edx,0x76 = ba 76 00 00 00 ; mov r8b = 41 b0 ; mov r9b = 41 b1; mov cl = b1; mov ecx = b9
pats = {b"\xb2": "dl", b"\xba": "edx", b"\x41\xb0": "r8b", b"\x41\xb8": "r8d", b"\x41\xb1": "r9b", b"\x41\xb9": "r9d", b"\xb1": "cl", b"\xb9": "ecx"}
data = bytes(b)
for val in (0x76, 0x77, 0x78):
    for p, reg in pats.items():
        if reg.endswith("b") or reg in ("dl", "cl"):
            needle = p + bytes([val])
        else:
            needle = p + val.to_bytes(4, "little")
        start = 0
        while True:
            i = data.find(needle, start)
            if i < 0:
                break
            start = i + 1
            a = va + i
            f = im.function_of(a)
            if not f:
                continue
            ins = [x for x in im.instructions(f[0], f[1]) if x.address == a]
            if not ins:
                continue
            # next call within 12 instructions
            allins = im.instructions(a, a + 80)
            tgt = None
            for x in allins[:14]:
                if x.mnemonic == "call":
                    tgt = x.op_str
                    break
            res[val].append((hex(a), hex(f[0]), reg, tgt))
for v in res:
    print("value", hex(v), len(res[v]))
    for r in res[v]:
        print("  ", *r)
