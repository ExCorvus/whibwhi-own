"""Read only: in each function that names the texture table at 0x9c3e1d0, the instructions that write memory, to find
who fills an entry's per-level words (+0x18 start pages, +0x20 page counts). Not for the repository (a listing)."""
import re
import sys

sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image  # noqa: E402

exe = Image(r"C:\whiwhi-alpha\game\game_scarlett_master.exe")
fns = [0x5bce0, 0xe9be0, 0xfcf00, 0xfcfb0, 0x121c70, 0x122ce0, 0x41bc50, 0x10e85b0, 0x15be960, 0x2080860,
       0x43c4bf0, 0x43c4d90, 0x43c50a0, 0x4ed31e0, 0x4fd22d0, 0x4fd2620, 0x4fd26e0, 0x4ff7420, 0x513fe10,
       0x516b5d0, 0x51fb680, 0x5204d60]
for a in (0x123075, 0x4fd23ed, 0x4fd1e88, 0x4fd1ae5):
    f = exe.function_of(a)
    print(f"return {a:#x} lies in fn {f[0]:#x}..{f[1]:#x}" if f else f"return {a:#x}: no function")
store = re.compile(r"^\s*\S+\s+(mov|movups|movdqu|movaps|movq|movd|or|and|add|sub|inc|dec|xchg|lock)\S*\s+(byte|word|dword|qword|xmmword) ptr \[")
for fa in fns:
    f = exe.function_of(fa)
    if not f:
        continue
    lines = [exe.text(i) for i in exe.instructions(f[0], f[1])]
    stores = [l for l in lines if store.match(l) and "rsp" not in l.split(",")[0]]
    print(f"\n== fn {f[0]:#x}..{f[1]:#x}: {len(lines)} instructions, {len(stores)} writes to memory (not the stack)")
    for l in stores[:40]:
        print(l)
