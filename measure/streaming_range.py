"""Repeats what FINDINGS 2026-11-30 "where the length of the range at the stop comes from (read in the program file and
in its own crash dumps)" reads in the executable (the crash dumps' part is not repeatable here: the dumps are the
reader's own):

- the program's texture table (0x9c3e1d0) is filled by fn 0x51fb680, which also names the program's table of sizes
  (0x65352f0) and calls the tile path (fn 0x3441f0) and the size path (fn 0x51fbd80);
- the texture streaming fn 0x43c4850 names the texture table and calls fn 0x1941b0, which asks through a method table
  at +0x228, and fn 0x4ed31e0 (a level's place), which names the texture table too; the method +0x228 of the table at
  0x62fc550 is fn 0x28c9730, which calls fn 0x4ffd520 (the request builder). Corrected 2026-12-01: the entry of
  2026-11-30 called fn 0x4ffd520 itself the method +0x228; it is not named in any table of methods;
- the three places the lengths come from: the tiles (fn 0x3441f0 asks its object's method +0x50; only fn 0x51fb680
  calls it), the table of sizes (0, then 4 KiB to 4 MiB, then sizes between), and the graphics device: fn 0x51fbd80
  calls a piece that jumps to fn 0x4ecc940, which fills a texture description with dimension 3 and eight zero bytes at
  +0x28 (the sample quality and the layout at +0x2c: layout 0, "the device chooses") and asks the texture library's
  chooser (XGSuggestSwizzleMode), then a piece that jumps to fn 0x343e80, which asks the device kept at 0x8759d00 at
  its method +0xc8, slot 25 (the public GetResourceAllocationInfo).

    python measure/streaming_range.py "<your game folder>\\game_scarlett_master.exe"

Reads the executable read-only; nothing is written.
"""
import struct

import numpy as np
from capstone.x86 import X86_OP_IMM, X86_OP_MEM

from pe_image import Checks, open_from_arguments

exe = open_from_arguments(__doc__)
c = Checks("streaming: where the length of a texture's range comes from")


def calls(function):
    """The direct calls and the calls through a method table (by offset) of a function with a .pdata entry."""
    begin, end = exe.function_of(function)
    direct, method = set(), set()
    for ins in exe.instructions(begin, end):
        if ins.mnemonic != "call" or not ins.operands:
            continue
        o = ins.operands[0]
        if o.type == X86_OP_IMM:
            direct.add(o.imm)
        elif o.type == X86_OP_MEM and exe.rip_target(ins) is None:
            method.add(o.mem.disp)
    return direct, method


def names(function):
    begin, end = exe.function_of(function)
    return {exe.rip_target(i) for i in exe.instructions(begin, end) if exe.rip_target(i) is not None}


TABLE, SIZES = 0x9C3E1D0, 0x65352F0
FILL, STREAM, ASK, LEVEL, TILES, SIZE = 0x51FB680, 0x43C4850, 0x1941B0, 0x4ED31E0, 0x3441F0, 0x51FBD80

fill_calls, _ = calls(FILL)
c.same("fn 0x51fb680 names the texture table and the table of sizes", [TABLE in names(FILL), SIZES in names(FILL)],
       [True, True])
c.same("it calls the tile path and the size path", [TILES in fill_calls, SIZE in fill_calls], [True, True])
stream_calls, _ = calls(STREAM)
c.same("the streaming fn 0x43c4850 names the texture table and calls fn 0x1941b0 and fn 0x4ed31e0",
       [TABLE in names(STREAM), ASK in stream_calls, LEVEL in stream_calls], [True, True, True])
c.same("fn 0x1941b0 asks through a method table at", sorted(calls(ASK)[1]), [0x228])
c.same("fn 0x4ed31e0 names the texture table", TABLE in names(LEVEL), True)

# The method +0x228: where a function's address lies in the file, and how far into its run of code addresses.
text = exe.section(".text")


def table_places(function):
    out = []
    for _name, va, _vsize, raw, rawsize in exe.sections:
        if rawsize < 8:
            continue
        words = np.frombuffer(exe.data[raw:raw + rawsize // 8 * 8], dtype="<u8")
        for h in np.nonzero(words == exe.image_base + function)[0].tolist():
            at = start = va + 8 * h
            while True:
                value = struct.unpack("<Q", exe.read(start - 8, 8))[0] - exe.image_base
                if text[1] <= value < text[1] + text[2]:
                    start -= 8
                else:
                    break
            out.append((start, at - start))
    return out


c.same("fn 0x28c9730 is the entry +0x228 of a table of methods (its start, the entry)", table_places(0x28C9730),
       [(0x62FC550, 0x228)])
c.same("fn 0x28c9730 calls fn 0x4ffd520; fn 0x4ffd520 is in no table of methods",
       [0x4FFD520 in calls(0x28C9730)[0], table_places(0x4FFD520)], [True, []])

tile_calls = calls(TILES)
c.same("the tile path asks its object's methods +0x8 and +0x50; only fn 0x51fb680 calls it",
       [sorted(tile_calls[1]), exe.callers_and_jumps(TILES)], [[0x8, 0x50], [FILL]])
c.same("the table of sizes", [exe.dword(SIZES + 4 * i) for i in range(29)],
       [0, 0x1000, 0x2000, 0x3000, 0x4000, 0x5000, 0x6000, 0x7000, 0x8000, 0xB000, 0xC000, 0x10000, 0x18000,
        0x20000, 0x30000, 0x40000, 0x80000, 0x100000, 0x200000, 0x400000, 0x16000, 0x12000, 0x50000, 0x60000,
        0x90000, 0xC0000, 0x110000, 0x180000, 0x210000])


def jump_of(piece):
    ins = exe.at(piece)
    return ins.operands[0].imm if ins.mnemonic == "jmp" and ins.operands[0].type == X86_OP_IMM else None


c.same("the size path calls a piece jumping to fn 0x4ecc940, then one jumping to fn 0x343e80",
       [exe.at(0x51FBDA3).op_str, jump_of(0x4ECC7F0), exe.at(0x51FBDB0).op_str, jump_of(0x51FBDD0)],
       ["0x4ecc7f0", 0x4ECC940, "0x51fbdd0", 0x343E80])
c.same("fn 0x4ecc940 writes the description: dimension 3, then eight zero bytes at +0x28 (quality and layout)",
       [exe.at(0x4ECC9B0).op_str, exe.at(0x4ECC99C).op_str, exe.at(0x4ECC9D7).op_str],
       ["dword ptr [rcx], ebx", "ebx, 3", "qword ptr [rcx + 0x28], 0"])
chooser = exe.at(0x5F3FF50)
c.same("and asks the texture library's chooser", [exe.at(0x4ECCCA2).op_str, exe.import_at(exe.rip_target(chooser))],
       ["0x5f3ff50", ("xg_xs.dll", "XGSuggestSwizzleMode")])
device_calls = calls(0x343E80)
c.same("fn 0x343e80 asks the device kept at 0x8759d00 at its method +0xc8 (slot 25)",
       [0x8759D00 in names(0x343E80), sorted(device_calls[1])], [True, [0xC8]])
c.done()
