"""Asks whiwhi_addr.dll's chooser (AMD's Addr2GetPreferredSurfaceSetting) which arrangement it picks for a few
made-up texture shapes, and how big each is in that arrangement and in plain rows. No game data.

Usage: python choose_probe.py <path to whiwhi_addr.dll>
"""
import ctypes
import sys

dll = ctypes.CDLL(sys.argv[1])

class Choice(ctypes.Structure):
    _fields_ = [(n, ctypes.c_uint32) for n in
                ('kind', 'element_bits', 'compressed', 'width', 'height', 'slices', 'levels', 'samples', 'usage')]

class Surface(ctypes.Structure):
    _fields_ = [(n, ctypes.c_uint32) for n in ('mode', 'kind', 'element_bits', 'width', 'height', 'slices', 'levels')]

class Tiling(ctypes.Structure):
    _fields_ = [('whole_bytes', ctypes.c_uint64), ('slice_bytes', ctypes.c_uint64)] + \
               [(n, ctypes.c_uint32) for n in ('alignment', 'block_bytes', 'block_width', 'block_height',
                                               'block_depth', 'first_level_in_tail')]

class Level(ctypes.Structure):
    _fields_ = [('offset', ctypes.c_uint64)] + [(n, ctypes.c_uint32) for n in
                                               ('pitch', 'height', 'width_elements', 'height_elements')]

NAMES = {0: 'LINEAR', 1: '256B_S', 2: '256B_D', 3: '256B_R', 4: '4KB_Z', 5: '4KB_S', 6: '4KB_D', 7: '4KB_R',
         8: '64KB_Z', 9: '64KB_S', 10: '64KB_D', 11: '64KB_R', 16: '64KB_Z_T', 17: '64KB_S_T', 18: '64KB_D_T',
         19: '64KB_R_T', 20: '4KB_Z_X', 21: '4KB_S_X', 22: '4KB_D_X', 23: '4KB_R_X', 24: '64KB_Z_X', 25: '64KB_S_X',
         26: '64KB_D_X', 27: '64KB_R_X'}


def rows_bytes(bits, compressed, w, h, slices, levels):
    total = 0
    for m in range(levels):
        mw = max(w >> m, 1)
        mh = max(h >> m, 1)
        if compressed:
            mw = (mw + 3) // 4
            mh = (mh + 3) // 4
        total += mw * mh * bits // 8
    return total * slices


def probe(label, kind, bits, compressed, w, h, slices, levels, usage=0):
    c = Choice(kind, bits, compressed, w, h, slices, levels, 1, usage)
    mode = ctypes.c_uint32(0)
    r = dll.whiwhi_addr_choose(ctypes.byref(c), ctypes.byref(mode))
    if r != 0:
        print('%-34s chooser refused (%d)' % (label, r))
        return
    rb = rows_bytes(bits, compressed, w, h, slices, levels)
    if mode.value == 0:
        print('%-34s %-9s rows %8d' % (label, 'LINEAR', rb))
        return
    s = Surface(mode.value, kind, bits, (w + 3) // 4 if compressed else w, (h + 3) // 4 if compressed else h,
                slices, levels)
    t = Tiling()
    lv = (Level * 16)()
    r = dll.whiwhi_addr_tiling(ctypes.byref(s), ctypes.byref(t), lv)
    print('%-34s %-9s whole %8d (%5.1f KiB, align %6d)  rows %8d' % (
        label, NAMES.get(mode.value, str(mode.value)), t.whole_bytes, t.whole_bytes / 1024.0, t.alignment, rb))


for (w, h) in ((16, 16), (32, 32), (64, 64), (128, 128), (256, 256), (512, 512), (1024, 1024), (2048, 2048)):
    import math
    full = int(math.log2(max(w, h))) + 1
    probe('BC1 %dx%d %d mips' % (w, h, full), 1, 64, 1, w, h, 1, full)
    probe('BC7 %dx%d %d mips' % (w, h, full), 1, 128, 1, w, h, 1, full)
    probe('RGBA8 %dx%d %d mips' % (w, h, full), 1, 32, 0, w, h, 1, full)
    probe('BC1 %dx%d 1 mip' % (w, h), 1, 64, 1, w, h, 1, 1)
probe('RGBA16F 1920x1080 RT', 1, 64, 0, 1920, 1080, 1, 1, 1)
probe('R32F 1920x1080 UAV', 1, 32, 0, 1920, 1080, 1, 1, 4)
probe('D32 1920x1080 depth', 1, 32, 0, 1920, 1080, 1, 1, 2)
probe('3D RGBA8 32x32x32', 2, 32, 0, 32, 32, 32, 1)
