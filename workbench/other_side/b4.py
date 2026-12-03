from oslib import *
import sys, re, time
e = exe()
d = e.data
def find_all(pat):
    res = []
    pos = d.find(pat)
    while pos != -1:
        for name, va, vsize, raw, rawsize in e.sections:
            if raw <= pos < raw + rawsize:
                res.append(va + pos - raw)
        pos = d.find(pat, pos + 1)
    return res
targets = {}
for s in [b"memory:", b"font_lib_efigs", b"gfxfontlib", b"input_icons", b"generic_movie", b"platform_xbsx", b"_root\0", b"root1", b"framesLoaded", b"bytesLoaded", b"bytesTotal", b".gfx", b"MovieView"]:
    for r in find_all(s):
        # back up to string start
        st = r
        while e.read(st - 1, 1)[0] >= 32 and st > r - 64:
            st -= 1
        txt = e.cstring(st, 80)
        print(f"{s.decode()!r}: at {r:#x} (string starts {st:#x}: {txt!r})")
        targets[st] = txt
        if st != r:
            targets[r] = txt
extra = [int(x, 16) for x in sys.argv[1:]]
for x in extra:
    targets[x] = "(given)"
t0 = time.time()
with open(OUT + r"\refs_b4.txt", "w") as fh:
    for t, txt in targets.items():
        refs = e.rip_references(t)
        line = f"refs to {t:#x} {txt!r}: " + ", ".join(f"{site:#x}(fn {fn:#x})" for site, fn, ins in refs)
        fh.write(line + "\n")
        print(line[:400])
print("seconds", int(time.time() - t0))
