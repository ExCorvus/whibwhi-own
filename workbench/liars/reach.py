import sys, pickle, os
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
OUT = r"C:\Users\<user>\AppData\Local\Temp\opencode\liars"
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
cache = os.path.join(OUT, "reach_cache.pkl")
res = pickle.load(open(cache, "rb")) if os.path.exists(cache) else {}
depth = 2
for a in [int(x, 16) for x in sys.argv[1:]]:
    if a not in res:
        res[a] = exe.reached_by(a, depth)
    print(f"=== {a:x}")
    for r in res[a]:
        print("  " + " ".join(hex(x) if isinstance(x, int) else str(x) for x in r))
pickle.dump(res, open(cache, "wb"))
