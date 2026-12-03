import sys, collections
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
O = r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs"
out = open(O + r"\s10_compilers.txt", "w")
tname, tva, tvs, traw, trs = exe.section(".text")
text = exe.data[traw:traw + trs]
rows = []
for bb, ee, u in zip(exe._begins.tolist(), exe._ends.tolist(), exe._unwind.tolist()):
    if u & 1:
        continue
    head = exe.read(u, 4)
    if (head[0] >> 3) & 4:
        continue
    n = head[2]
    codes = exe.read(u + 4, 2 * n)
    ops = []
    k = 0
    while k < n:
        op = codes[2 * k + 1] & 0xF
        ops.append(op)
        k += {0: 1, 1: 2 if (codes[2 * k + 1] >> 4) == 0 else 3, 2: 1, 3: 1, 4: 2, 5: 3, 8: 2, 9: 3, 10: 1}.get(op, 1)
    p = text[bb - tva:bb - tva + 5]
    msvc_home = p[:2] in (b"\x48\x89", b"\x4c\x89") and len(p) >= 4 and p[3] == 0x24 and p[2] in (0x5c, 0x6c, 0x74, 0x7c, 0x4c, 0x54, 0x44)
    rows.append((bb, ee - bb, 4 in ops or 5 in ops, msvc_home, 3 in ops))
c = collections.Counter((r[2], r[3]) for r in rows)
out.write(f"functions with unwind info: {len(rows)}\n(save-by-mov in unwind, starts with home-slot store): {dict(c)}\n\n")
# segment by 256 KiB: share of home-store starts
out.write("per 256 KiB: functions, share starting with a home-slot store (msvc style), share with save-by-mov\n")
bk = collections.defaultdict(lambda: [0, 0, 0])
for bb, sz, sv, hm, fp in rows:
    x = bk[bb >> 18]; x[0] += 1; x[1] += hm; x[2] += sv
prev = None
for k in sorted(bk):
    n, hm, sv = bk[k]
    tag = "MSVC-like" if hm / n > 0.25 else "clang-like" if hm / n < 0.05 else "mixed"
    if tag != prev:
        out.write(f"  from {k << 18:#010x}: {tag}   (this bucket: {n} fns, home {hm / n:.2f}, savemov {sv / n:.2f})\n")
        prev = tag
out.close()
