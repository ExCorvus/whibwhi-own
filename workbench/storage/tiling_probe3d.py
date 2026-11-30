import ctypes, os
dll = ctypes.CDLL(r"E:\whiwhi\weave\build\whiwhi_addr.dll")
class Surface(ctypes.Structure):
    _fields_ = [(n, ctypes.c_uint32) for n in ("mode","kind","element_bits","width","height","slices","levels")]
class Tiling(ctypes.Structure):
    _fields_ = [("whole", ctypes.c_uint64), ("slice", ctypes.c_uint64)] + [(n, ctypes.c_uint32) for n in ("alignment","block_bytes","bw","bh","bd","first_tail")]
class Level(ctypes.Structure):
    _fields_ = [("offset", ctypes.c_uint64)] + [(n, ctypes.c_uint32) for n in ("pitch","height","we","he")]
for (mode, kind, bits, w, h, s, l) in [(5,2,32,33,33,33,1),(5,2,64,33,33,33,1),(5,2,8,1,1,1,1),(5,2,32,16,16,16,1),(10,2,32,64,64,64,1),(5,1,32,1,1,6,1),(5,1,8,128,1,1,1),(2,1,32,1,1,1,1),(5,0,32,128,1,1,1)]:
    sf = Surface(mode, kind, bits, w, h, s, l); t = Tiling(); lv = (Level * 16)()
    r = dll.whiwhi_addr_tiling(ctypes.byref(sf), ctypes.byref(t), lv)
    print(f"mode {mode} kind {kind} {bits}b {w}x{h}x{s} {l} lv: r={r} whole={t.whole:#x} slice={t.slice:#x} block={t.block_bytes} {t.bw}x{t.bh}x{t.bd}")
