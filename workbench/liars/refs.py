import sys, pickle, os, time
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
OUT = r"C:\Users\<user>\AppData\Local\Temp\opencode\liars"
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
cache = os.path.join(OUT, "refs_cache.pkl")
res = pickle.load(open(cache, "rb")) if os.path.exists(cache) else {}
for a in [int(x, 16) for x in sys.argv[1:]]:
    if a not in res:
        t = time.time()
        res[a] = [(s, f, exe.text(i)) for s, f, i in exe.rip_references(a)]
        pickle.dump(res, open(cache, "wb"))
    fns = sorted({f for _, f, _ in res[a] if f})
    print(f"=== {a:x}: {len(res[a])} refs in {len(fns)} fns: " + " ".join(hex(f) for f in fns[:12]))
    for s, f, t in res[a][:6]:
        print("   ", t)
