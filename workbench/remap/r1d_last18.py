import sys, struct, collections
import numpy as np
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
OUT = r"C:\Users\<user>\AppData\Local\Temp\opencode\remap"
names = [("api-ms-win-core-heap-l2-1-0.dll","LocalFree"),("api-ms-win-core-interlocked-l1-1-0.dll","InitializeSListHead"),("api-ms-win-core-processthreads-l1-1-0.dll","GetThreadPriority"),("api-ms-win-core-processthreads-l1-1-0.dll","SuspendThread"),("api-ms-win-core-processthreads-l1-1-1.dll","GetCurrentThreadStackLimits"),("api-ms-win-core-synch-l1-1-0.dll","CreateMutexA"),("api-ms-win-core-synch-l1-1-0.dll","ReleaseMutex"),("api-ms-win-core-sysinfo-l1-1-0.dll","GetTickCount64"),("api-ms-win-crt-filesystem-l1-1-0.dll","_lock_file"),("api-ms-win-crt-filesystem-l1-1-0.dll","_unlock_file"),("api-ms-win-crt-heap-l1-1-0.dll","calloc"),("api-ms-win-crt-heap-l1-1-0.dll","realloc"),("api-ms-win-crt-string-l1-1-0.dll","strtok_s"),("api-ms-win-crt-time-l1-1-0.dll","_mkgmtime64"),("ext-ms-win-rtcore-ntuser-window-ansi-l1-1-0.dll","DefWindowProcA"),("VCRUNTIME140.dll","__C_specific_handler"),("VCRUNTIME140.dll","__std_terminate"),("WS2_32.dll","#18")]
pe = struct.unpack_from("<I", exe.data, 0x3C)[0]
rva = struct.unpack_from("<I", exe.data, pe + 24 + 112 + 8)[0]
slots = {}
while True:
    lookup, _t, _c, name, address = struct.unpack("<IIIII", exe.read(rva, 20))
    if name == 0: break
    lib = exe.cstring(name); entry, i = lookup or address, 0
    while True:
        v = struct.unpack("<Q", exe.read(entry + 8 * i, 8))[0]
        if not v: break
        fn = f"#{v & 0xFFFF}" if v >> 63 else exe.cstring((v & 0x7FFFFFFF) + 2)
        slots[address + 8 * i] = (lib, fn); i += 1
    rva += 20
want = {s: k for s, k in slots.items() if k in names}
va, b = exe._code()
# any jmp [slot] anywhere (also not 16-aligned), = stub
pos = np.nonzero((b[:-6] == 0xFF) & (b[1:-5] == 0x25))[0]
disp = (b[pos+2].astype(np.int64) | (b[pos+3].astype(np.int64)<<8) | (b[pos+4].astype(np.int64)<<16) | (b[pos+5].astype(np.int64)<<24))
disp = np.where(disp >= 1<<31, disp - (1<<32), disp)
tgt = pos + va + 6 + disp
stubs = {}
for p, t in zip((pos + va).tolist(), tgt.tolist()):
    if t in want: stubs[p] = t
print("stubs for the 18:", {hex(p): want[t][1] for p, t in stubs.items()})
# rip-relative references (lea/mov) to those stubs and to the slots, everywhere
disp4 = (b[:-3].astype(np.int64) | (b[1:-2].astype(np.int64)<<8) | (b[2:-1].astype(np.int64)<<16) | (b[3:].astype(np.int64)<<24))
disp4 = np.where(disp4 >= 1<<31, disp4 - (1<<32), disp4)
p4 = np.arange(len(disp4), dtype=np.int64) + va
targets = np.array(list(stubs) + list(want), dtype=np.int64)
res = collections.defaultdict(list)
for extra in (0, 1, 2, 4):
    t = p4 + 4 + extra + disp4
    for h in np.nonzero(np.isin(t, targets))[0].tolist():
        res[int(t[h])].append(va + h)
# 32-bit RVAs anywhere in .rdata/.data/.pdata/.xdata (unwind handler fields)
r32 = collections.defaultdict(list)
for sec in (".rdata", ".data", ".pdata"):
    _n, sva, vs, raw, rs = exe.section(sec)
    for off in range(4):
        arr = np.frombuffer(exe.data[raw+off:raw+off+(rs-off)//4*4], dtype="<u4").astype(np.int64)
        for h in np.nonzero(np.isin(arr, np.array(list(stubs), dtype=np.int64)))[0].tolist():
            r32[int(arr[h])].append((sec, sva + off + 4*h))
with open(OUT + r"\r1d_last18.txt", "w") as o:
    for s, k in want.items():
        st = [p for p, t in stubs.items() if t == s]
        line = f"{k[0]} {k[1]}: stubs {[hex(x) for x in st]}"
        refs = [hex(x) for x in res.get(s, [])[:5]] + [hex(x) for p in st for x in res.get(p, [])[:5]]
        rv = [(sec, hex(a)) for p in st for sec, a in r32.get(p, [])[:3]]
        line += f"; rip-relative byte matches {refs}; 32-bit rva matches {len([1 for p in st for _ in r32.get(p, [])])} e.g. {rv}"
        o.write(line + "\n"); print(line[:260])
