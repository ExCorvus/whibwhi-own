from lib import *
e = exe()
print("== 0x2257700 head")
for l in compact(0x2257700, 0x22577b0, every=True):
    print("  " + l)
for s in (0x1b50767, 0x21b7a6c, 0x2257283, 0x2257dc7, 0x2257e3a):
    f = e.function_of(s)
    ins = e.instructions(*f)
    idx = [i for i, x in enumerate(ins) if x.address == s][0]
    print(f"-- ref {s:#x} in fn {f[0]:#x}:", " | ".join(f"{x.mnemonic} {x.op_str}" for x in ins[max(0, idx-3): idx+6]))
    print("   strings:", [l.split(';', 1)[1] for l in compact(*f) if "'" in l][:5])
print("== 0x4fd1ab0")
for l in compact(0x4fd1ab0, 0x4fd1ad0, every=True):
    print("  " + l)
