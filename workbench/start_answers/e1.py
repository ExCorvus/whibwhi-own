from lib import *
import struct
e = exe()
va, b = e._code()
data = b.tobytes()
for code, name in ((0x89240103, "WINDOW_NOT_FOREGROUND"), (0x89240104, "SUSPENDED"), (0x89245106, "NO_DEFAULT_USER"),
                   (0x89245101, "SIGNED_OUT"), (0x89245200, "APP_NOT_PACKAGED"), (0x8924010d, "0x8924010d")):
    pat = struct.pack("<I", code)
    sites = []
    i = data.find(pat)
    while i >= 0 and len(sites) < 40:
        sites.append(va + i)
        i = data.find(pat, i + 1)
    confirmed = []
    for s in sites:
        f = e.function_of(s)
        if not f:
            continue
        for x in e.instructions(*f):
            if x.address <= s < x.address + x.size and x.mnemonic in ("cmp", "mov", "sub", "add", "lea"):
                confirmed.append((hex(x.address), hex(f[0]), f"{x.mnemonic} {x.op_str}"))
                break
    print(f"{name}: {len(confirmed)} instructions: {confirmed[:12]}")
