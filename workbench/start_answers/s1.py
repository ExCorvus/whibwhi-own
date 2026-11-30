from lib import *
import time
t0 = time.time()
e = exe()
print("loaded", round(time.time() - t0, 1), "s")

def callers_of(fn, depth=1):
    r = e.reached_by(fn, depth)
    return [(hex(s), hex(f) if f else None, hex(p) if p else None) for s, f, p in r]

for name, fn in [("GetCommandLineA fn", 0x22107b0), ("argc/argv fn", 0x5a91bd0), ("GetStartupInfoW fn", 0x55e9b14),
                 ("GetModuleFileNameA fn", 0x29306f0), ("GetModuleFileNameW fn", 0x55e2910),
                 ("AppState/Constrained register fn", 0x1d10a30), ("unregister fn", 0x2218290),
                 ("AppState register (2) fn", 0x55f6360), ("GetUserDefaultLocaleName fn", 0x2217550),
                 ("GetUserDefaultGeoName fn", 0x2212f80)]:
    f = e.function_of(fn)
    print(f"\n#### {name} {fn:#x} bounds {tuple(hex(x) for x in f) if f else None}")
    print("   reached by:", callers_of(fn)[:12])
    show(name, fn, f[1] if f else None, limit=160)
print("done", round(time.time() - t0, 1), "s")
