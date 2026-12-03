import sys, struct, collections
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs\s3_toolchains.txt", "w")
tname, tva, tvs, traw, trs = exe.section(".text")
text = exe.data[traw:traw + trs]

def tb(rva):
    return text[rva - tva] if tva <= rva < tva + trs else None

handler_name = {}
def name_handler(h):
    if h in handler_name:
        return handler_name[h]
    n = f"fn {h:#x}"
    try:
        ins = exe.at(h)
        if ins.mnemonic == "jmp":
            t = exe.rip_target(ins)
            if t is not None:
                im = exe.import_at(t)
                if im:
                    n = im[1]
    except Exception:
        pass
    handler_name[h] = n
    return n

rows = []
begins, ends, unw = exe._begins.tolist(), exe._ends.tolist(), exe._unwind.tolist()
for b, e, u in zip(begins, ends, unw):
    if u & 1:
        continue
    head = exe.read(u, 4)
    ver, flags = head[0] & 7, head[0] >> 3
    ncodes = head[2]
    frame = head[3] & 0xF
    h = None
    if flags & 4:
        kind = "chain"
    elif flags & 3:
        hr = u + 4 + 2 * ((ncodes + 1) & ~1)
        h = exe.dword(hr)
        kind = name_handler(h)
    else:
        kind = "-"
    after = tb(e)
    rows.append((b, e, ver, kind, frame, b % 16, after))

out.write(f"pdata entries (not indirect): {len(rows)}\n\n")
c = collections.Counter(r[3] for r in rows)
out.write("unwind handler of the function (count):\n")
for k, v in c.most_common(30):
    out.write(f"  {v:7}  {k}\n")
c = collections.Counter(r[2] for r in rows)
out.write(f"\nunwind versions: {dict(c)}\n")
c = collections.Counter(r[6] for r in rows)
out.write(f"byte right after a function end: {[(hex(k) if k is not None else None, v) for k, v in c.most_common(8)]}\n")
c = collections.Counter(r[5] for r in rows)
out.write(f"function start mod 16: {sorted(c.items())}\n")

# regions: where do FH3 and FH4 functions lie in the address space? 1 MiB buckets
out.write("\nper 2 MiB of .text: functions, FH3, FH4, C_specific, start%16==0 share, after-byte CC share\n")
buckets = collections.defaultdict(lambda: [0, 0, 0, 0, 0, 0])
for b, e, ver, kind, frame, al, after in rows:
    k = b >> 21
    x = buckets[k]
    x[0] += 1
    x[1] += kind == "__CxxFrameHandler3"
    x[2] += kind == "__CxxFrameHandler4"
    x[3] += kind == "__C_specific_handler"
    x[4] += al == 0
    x[5] += after == 0xCC
for k in sorted(buckets):
    n, f3, f4, cs, a0, cc = buckets[k]
    out.write(f"  {k << 21:#010x}  {n:6}  FH3 {f3:5}  FH4 {f4:5}  SEH {cs:4}  al16 {a0 / n:4.2f}  cc {cc / n:4.2f}\n")
out.close()
