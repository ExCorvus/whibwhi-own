import sys, re, pickle, os
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
OUT = r"C:\Users\<user>\AppData\Local\Temp\opencode\liars"
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
target = 0x501f4a0
sites = exe.reached_by(target, 1)
pickle.dump(sites, open(f"{OUT}\\sites_501f4a0.pkl", "wb"))
out = open(f"{OUT}\\descsites.txt", "w")
want = {"dl": "format", "r8d": "width", "r9d": "height", "r8w": "width", "r9w": "height",
        "[rsp + 0x20]": "mips", "[rsp + 0x28]": "class", "[rsp + 0x30]": "layout", "[rsp + 0x38]": "depth",
        "[rsp + 0x40]": "dim"}
for s in sites:
    site, fbeg = s[0], s[1]
    if fbeg is None:
        out.write(f"{site:#x} no function\n"); continue
    ins = exe.instructions(*exe.function_of(site))
    idx = [i for i, x in enumerate(ins) if x.address == site]
    if not idx:
        continue
    i = idx[0]
    got = {}
    for x in reversed(ins[max(0, i - 40):i]):
        if x.mnemonic == "call":
            break
        if x.mnemonic == "mov":
            parts = [p.strip() for p in x.op_str.split(",", 1)]
            dst = parts[0]
            for k in want:
                if (dst == k or dst.endswith(k) and ("ptr " + k) in dst) and want[k] not in got:
                    got[want[k]] = parts[1]
    out.write(f"{site:#x} fn {fbeg:#x} " + " ".join(f"{k}={v}" for k, v in sorted(got.items())) + "\n")
out.close()
print(len(sites))
