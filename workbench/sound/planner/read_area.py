"""Planner scratch, read-only: the sound area slot 0x9ae98a8, its one connect call, the send fn 0x4f20ad0."""
import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image

m = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")


def show(title, begin, end):
    print(f"==== {title} {begin:#x}-{end:#x}")
    for ins in m.instructions(begin, end):
        print(m.text(ins))


show("wrapper XApuConnect", 0x43aee50, 0x43aee78)
show("call site", 0x43ad930, 0x43ad958)
show("initializer around the descriptor", 0x5a87930, 0x5a87990)
print("descriptor .rdata 0x617c360:", [hex(m.dword(0x617c360 + 4 * i)) for i in range(4)])
show("send fn 0x4f20ad0", 0x4f20ad0, 0x4f20bd8)
show("queue fn 0x4f20990", 0x4f20990, 0x4f209e0)
show("piece 0x4f20a60", 0x4f20a60, 0x4f20ad0)
for t in (0x9ae98a8, 0x9ae98b0, 0x9ae9890):
    print(f"refs {t:#x}:", [(hex(a), hex(f)) for a, f, _i in m.rip_references(t)])
print("callers of 0x43aee50:", [hex(x) for x in m.callers_and_jumps(0x43aee50)])
print("reached_by 0x4f20ad0:", [(hex(a), f and hex(f), p and hex(p)) for a, f, p in m.reached_by(0x4f20ad0)])
print("reached_by 0x4f20a60:", [(hex(a), f and hex(f), p and hex(p)) for a, f, p in m.reached_by(0x4f20a60)])
print("reached_by 0x4f20990:", [(hex(a), f and hex(f), p and hex(p)) for a, f, p in m.reached_by(0x4f20990)])
show("reader fn 0x4e64b10 head", 0x4e64b10, 0x4e64be0)
