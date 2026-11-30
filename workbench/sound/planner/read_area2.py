"""Planner scratch, read-only: initializer lines, thunks, descriptor words, collector fn 0x4eaa840."""
import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image

m = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")

print("fn of 0x5a87962:", [hex(x) for x in m.function_of(0x5a87962)])
for ins in m.instructions(0x5a87480):
    if 0x5a87920 <= ins.address <= 0x5a87990:
        print(m.text(ins))
for thunk in (0x5f40110, 0x5f40140, 0x5f40560):
    ins = m.at(thunk)
    slot = m.rip_target(ins)
    print(f"thunk {thunk:#x}: {m.text(ins)} -> {m.import_at(slot) if slot else None}")
    print("   called from:", [(hex(a), f and hex(f), p and hex(p)) for a, f, p in m.reached_by(thunk, depth=1)][:12])
for t in range(0x9ae9890, 0x9ae98b8, 4):
    r = m.rip_references(t)
    if r:
        print(f"refs {t:#x}:", [(hex(a), hex(f), ins.mnemonic) for a, f, ins in r])
print("reached_by 0x4e64b10:", [(hex(a), f and hex(f), p and hex(p)) for a, f, p in m.reached_by(0x4e64b10)])
print("==== collector fn 0x4eaa840")
for ins in m.instructions(0x4eaa840, 0x4eaa940):
    print(m.text(ins))
