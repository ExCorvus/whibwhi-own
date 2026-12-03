from oslib import *
e = exe()
f = e.function_of(0xE8950)
print("fn of 0xE8950:", [hex(x) for x in f] if f else None)
r = dump(0xE8950)
b, en, lines, calls = r
# print the 30 lines around 0xe8950
idx = [i for i, l in enumerate(lines) if l.strip().startswith("e894a") or l.strip().startswith("e8950")]
print(idx)
if idx:
    for l in lines[max(0, idx[0] - 40): idx[0] + 25]:
        print(l)
