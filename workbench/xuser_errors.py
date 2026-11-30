import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
d = exe.data
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\xuser_errors.txt", "w")
pats = [b"Failed to get User", b"user failed", b"User failed", b"FAULT INJECTION: User", b"XUser", b"are you there"]
seen = set()
for pat in pats:
    i = d.find(pat)
    while i >= 0:
        j = i
        while j > 0 and 0x20 <= d[j-1] < 0x7f: j -= 1
        k = i
        while k < len(d) and 0x20 <= d[k] < 0x7f: k += 1
        s = d[j:k].decode("ascii", "replace")
        # rva for this file offset
        rva = None
        for name, va, vs, raw, rs in exe.sections:
            if raw <= j < raw + rs: rva = va + j - raw
        if rva is not None and (rva, s) not in seen:
            seen.add((rva, s)); out.write(f"{rva:#x} {s}\n")
        i = d.find(pat, i + 1)
out.close()
