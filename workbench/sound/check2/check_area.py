import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image

m = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")


def show(a):
    try:
        return m.text(m.at(a))
    except Exception as e:
        return f"{a:#x} ERR {e}"


for a in (0x4f20afe, 0x4f20b64, 0x4e64b45, 0x5a8797c, 0x5a8793a, 0x5a87962, 0x5a8796e, 0x4f20a87, 0x4f20af8,
          0x4f20afb, 0x4f20b6b, 0x4f20b71, 0x4f209c3, 0x4f209ca, 0x4f209cf, 0x4f20af2, 0x4f20ae9, 0x4f20aa2,
          0x43aee54, 0x43aee5b, 0x43aee62, 0x43ad945, 0x4e64b97, 0x4e64b5b, 0x4e64b6b):
    print(show(a))

print("--- o / n")
for name, f in (("o4f20afe", lambda: m.offset(0x4f20afe)), ("o4f20b64", lambda: m.offset(0x4f20b64)),
                ("o4e64b45", lambda: m.offset(0x4e64b45)), ("o5a8793a", lambda: m.offset(0x5a8793a)),
                ("o5a87962", lambda: m.offset(0x5a87962)), ("n4f20a87", lambda: m.number(0x4f20a87)),
                ("n4f20af8", lambda: m.number(0x4f20af8)), ("o4f20b71", lambda: m.offset(0x4f20b71)),
                ("n4f20b71", lambda: m.number(0x4f20b71)), ("n4f20b6b", lambda: m.number(0x4f20b6b)),
                ("mn4f20afe", lambda: m.at(0x4f20afe).mnemonic)):
    try:
        print(name, hex(f()) if not isinstance(f(), str) else f())
    except Exception as e:
        print(name, "ERR", e)

print("dwords 0x617c360", [hex(m.dword(0x617c360 + 4 * i)) for i in range(6)])
print("dword 0x617c36c", hex(m.dword(0x617c36c)))
print("refs 0x9ae98a8", [(hex(a), hex(f), m.writes_memory(a), i.mnemonic) for a, f, i in m.rip_references(0x9ae98a8)])
print("refs 0x9ae98b0", m.rip_references(0x9ae98b0))
print("refs 0x9ae9890", [(hex(a), hex(f)) for a, f, i in m.rip_references(0x9ae9890)])
print("refs 0x617c360", [(hex(a), hex(f)) for a, f, i in m.rip_references(0x617c360)])
print("callers 0x4f20ad0", [hex(x) for x in m.callers(0x4f20ad0)])
print("callers_and_jumps 0x4f20ad0", [hex(x) for x in m.callers_and_jumps(0x4f20ad0)])
print("reached_by 0x4f20ad0", [(hex(s), f and hex(f), p and hex(p)) for s, f, p in m.reached_by(0x4f20ad0)])
print("callers 0x4f20a60", [hex(x) for x in m.callers(0x4f20a60)])
print("reached_by 0x4f20a60", [(hex(s), f and hex(f), p and hex(p)) for s, f, p in m.reached_by(0x4f20a60)])
print("function_of 0x4f20a60", m.function_of(0x4f20a60), "0x4f20a87", m.function_of(0x4f20a87))
print("function_of 0x4f20ad0", m.function_of(0x4f20ad0), "0x4f209c3", m.function_of(0x4f209c3))
print("--- fn 0x4f20990 body")
f = m.function_of(0x4f20990)
for ins in m.instructions(*f):
    print(m.text(ins))
print("--- 0x4f20a60 piece")
for ins in m.instructions(0x4f20a60, 0x4f20ad0):
    print(m.text(ins))
print("--- fn 0x4f20ad0")
f = m.function_of(0x4f20ad0)
for ins in m.instructions(*f):
    print(m.text(ins))
print("--- fn 0x4e64b10 head")
for ins in m.instructions(0x4e64b10, 0x4e64be0):
    print(m.text(ins))
print("callers 0x43aee50", [hex(x) for x in m.callers(0x43aee50)], "reached", [(hex(s), f and hex(f), p and hex(p)) for s, f, p in m.reached_by(0x43aee50)])
print("reached 0x43ad8b0", [(hex(s), f and hex(f), p and hex(p)) for s, f, p in m.reached_by(0x43ad8b0)])
