"""Planner scratch, read-only: section of the descriptor constant, writers of the slot, who reaches the reader."""
import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image

m = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
for name in (".rdata", ".data", ".text"):
    try:
        print(name, [hex(x) if isinstance(x, int) else x for x in m.section(name)])
    except Exception as e:
        print(name, "?", e)
print("slot writers:", [hex(a) for a, _f, _i in m.rip_references(0x9ae98a8) if m.writes_memory(a)])
print("0x617c360 referenced by:", [(hex(a), hex(f)) for a, f, _i in m.rip_references(0x617c360)])
print("reached_by 0x4e641f0:", [(hex(a), f and hex(f), p and hex(p)) for a, f, p in m.reached_by(0x4e641f0, depth=2)])
print("disp at 0x4f20b71:", hex(m.offset(0x4f20b71)), " n(0x4f20a87):", hex(m.number(0x4f20a87)),
      " n(0x4f20b6b):", hex(m.number(0x4f20b6b)), " dword 0x617c36c:", hex(m.dword(0x617c36c)))
print("reach:", hex(m.offset(0x4f20b71) + m.number(0x4f20a87) * m.number(0x4f20b6b)))
print("shl at 0x4f20af8:", m.number(0x4f20af8), m.at(0x4f20afb).op_str)
print("0x4f209ca:", m.at(0x4f209ca).mnemonic, m.at(0x4f209ca).op_str)
