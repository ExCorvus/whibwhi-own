import sys, pickle, time
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
OUT = r"C:\Users\<user>\AppData\Local\Temp\opencode\liars"
t = time.time()
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
print("loaded", time.time() - t)

def dump(addr, name=None):
    f = exe.function_of(addr)
    b, e = f if f else (addr, addr + 0x400)
    with open(f"{OUT}\\fn_{b:x}.txt", "w") as fh:
        for ins in exe.instructions(b, e):
            fh.write(exe.text(ins) + "\n")
    return b, e

for a in (0x4ecc940, 0xc4b030, 0xabfae0, 0x193de10):
    print(hex(a), [hex(x) for x in dump(a)])
# small unwound pieces
with open(f"{OUT}\\pieces.txt", "w") as fh:
    for a in (0x4ecc7f0, 0x4ecc800, 0x4ecc890, 0xc4b010):
        fh.write(f"--- {a:x}\n")
        for ins in exe.instructions(a, a + 0x60):
            fh.write(exe.text(ins) + "\n")
res = {}
for a in (0x4ecc7f0, 0x4ecc940, 0xc4b010, 0xc4b030, 0x4ecc800, 0x4ecc890, 0x193de10, 0x5f3ff50):
    res[a] = exe.reached_by(a, 3)
    print(hex(a), len(res[a]))
pickle.dump(res, open(f"{OUT}\\reach1.pkl", "wb"))
with open(f"{OUT}\\reach1.txt", "w") as fh:
    for a, l in res.items():
        fh.write(f"=== {a:x}\n")
        for r in l:
            fh.write("  " + " ".join(hex(x) if isinstance(x, int) else str(x) for x in r) + "\n")
print("done", time.time() - t)
