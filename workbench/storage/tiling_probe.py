import ctypes, os
dll = ctypes.CDLL(os.path.expandvars(r"%LOCALAPPDATA%\whiwhi\addrlib-build\whiwhi_addr.dll"))
class Surface(ctypes.Structure):
    _fields_ = [(n, ctypes.c_uint32) for n in ("mode","kind","element_bits","width","height","slices","levels")]
class Tiling(ctypes.Structure):
    _fields_ = [("whole", ctypes.c_uint64), ("slice", ctypes.c_uint64)] + [(n, ctypes.c_uint32) for n in ("alignment","block_bytes","bw","bh","bd","first_tail")]
class Level(ctypes.Structure):
    _fields_ = [("offset", ctypes.c_uint64)] + [(n, ctypes.c_uint32) for n in ("pitch","height","we","he")]
def show(mode, kind, bits, w, h, s, l, label):
    sf = Surface(mode, kind, bits, w, h, s, l); t = Tiling(); lv = (Level * 16)()
    r = dll.whiwhi_addr_tiling(ctypes.byref(sf), ctypes.byref(t), lv)
    print(f"{label}: r={r} whole={t.whole:#x} slice={t.slice:#x} align={t.alignment:#x} block={t.block_bytes} {t.bw}x{t.bh}x{t.bd} first_tail={t.first_tail}")
    for m in range(l):
        print(f"   level {m}: offset {lv[m].offset:#x} pitch {lv[m].pitch} height {lv[m].height} elems {lv[m].we}x{lv[m].he}")
show(10, 1, 64, 128, 128, 1, 10, "512x512 BC1 10 mips, mode 10")
show(10, 1, 128, 256, 256, 1, 11, "1024x1024 BC3 11 mips, mode 10")
show(10, 1, 32, 2048, 2048, 1, 12, "2048x2048 RGBA8 12 mips, mode 10")
