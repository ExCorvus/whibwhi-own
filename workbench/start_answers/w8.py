import sys, struct, uuid
exec(open("w1.py").read().split("# RTTI")[0])
sys.path.insert(0, r"C:\Users\<user>\AppData\Local\Temp\opencode\start_answers")
from lib import exe
gx = exe().data
for g in (0x132b0, 0x134c0, 0x13630, 0x13770, 0x13780, 0x13920, 0x13ac0, 0x13c00, 0x13de0, 0x13e50, 0x13ff0, 0x14200,
          0x14240, 0x143e0, 0x14550, 0x14700, 0x14710, 0x14850, 0x14a60, 0x14a70, 0x14bb0, 0x14cf0):
    x = w.instructions(g, g + 8, limit=1)[0]
    t = w.rip_target(x)
    if t is None:
        print(hex(g), x.mnemonic, x.op_str); continue
    guid = uuid.UUID(bytes_le=w.read(t, 16))
    in_exe = gx.find(guid.bytes_le) >= 0
    print(f"getter {g:#x} -> provider {{{guid}}} ; in the program's exe: {in_exe}")
