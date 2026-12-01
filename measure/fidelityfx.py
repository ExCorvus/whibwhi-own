"""Repeats what FINDINGS 2026-12-01 "the program's picture of the game read as light, and views of no texture; where
the program keeps FSR" reads in the executable about the program's FidelityFX (FSR) calls:

- the four imports of amd_fidelityfx_loader_xbox.dll (ffxCreateContext, ffxDestroyContext, ffxDispatch, ffxQuery) and
  their slots; each slot is named by one jump piece without a .pdata entry, and the pieces are reached from five
  functions only;
- those five functions are entries 2, 3, 8, 12 and 13 of one table of methods at 0x6300b50, and nothing in the file
  names that table (no rip-relative reference from code with a .pdata entry, no address, no 32-bit number);
- fn 0x28ef1d0 makes the upscaler: it writes the public upscale description type 0x10000 and a backend description
  0x1000002 holding the device kept at 0x8759d00, calls ffxCreateContext with no branch before the call, then asks the
  jitter phase count (0x10004) and loads the program's own effect "FSRCreateMasks";
- the description types the five functions write are all of FSR's upscaling family (0x1000x and the backend's
  0x1000002); none of frame generation.

    python measure/fidelityfx.py "<your game folder>\\game_scarlett_master.exe"

Reads the executable read-only; nothing is written.
"""
import struct

import numpy as np
from capstone.x86 import X86_OP_IMM, X86_OP_MEM

from pe_image import Checks, open_from_arguments

exe = open_from_arguments(__doc__)
c = Checks("FidelityFX: where the program keeps its FSR calls")


def direct_target(ins):
    if ins is not None and ins.mnemonic in ("call", "jmp") and ins.operands[0].type == X86_OP_IMM:
        return ins.operands[0].imm
    return None


# The imports and their slots.
pe = struct.unpack_from("<I", exe.data, 0x3C)[0]
rva = struct.unpack_from("<I", exe.data, pe + 24 + 112 + 8)[0]
slots = {}
while rva:
    lookup, _t, _c, name, first = struct.unpack("<IIIII", exe.read(rva, 20))
    if name == 0:
        break
    if exe.cstring(name).lower() == "amd_fidelityfx_loader_xbox.dll":
        entry, index = lookup or first, 0
        while True:
            value = struct.unpack("<Q", exe.read(entry + 8 * index, 8))[0]
            if not value:
                break
            slots[exe.cstring((value & 0x7FFFFFFF) + 2)] = first + 8 * index
            index += 1
    rva += 20
c.same("the loader's imports and their slots", sorted((k, v) for k, v in slots.items()),
       [("ffxCreateContext", 0x6793FC8), ("ffxDestroyContext", 0x6793FD0), ("ffxDispatch", 0x6793FD8),
        ("ffxQuery", 0x6793FE0)])

# Each slot: one jump piece without a .pdata entry, and who reaches it.
PIECES = {"ffxCreateContext": 0x5F3FF90, "ffxDestroyContext": 0x5F3FFA0, "ffxDispatch": 0x5F3FFB0,
          "ffxQuery": 0x5F3FFC0}
REACHED = {"ffxCreateContext": [(0x28EF2CC, 0x28EF1D0)], "ffxDestroyContext": [(0x28EF512, 0x28EF470)],
           "ffxDispatch": [(0x28F03DB, 0x28EF700)],
           "ffxQuery": [(0x28EF30F, 0x28EF1D0), (0x28EF625, 0x28EF560), (0x28F0651, 0x28F0610)]}
for function, piece in PIECES.items():
    ins = exe.at(piece)
    c.same(f"{function}: the piece at {piece:#x} jumps through its slot and has no .pdata entry",
           [ins.mnemonic, exe.rip_target(ins), exe.function_of(piece)], ["jmp", slots.get(function), None])
    c.same(f"{function}: who reaches the piece (call site, function)",
           sorted((site, fn) for site, fn, _p in exe.reached_by(piece, depth=0)), REACHED[function])

# The table of methods.
TABLE = 0x6300B50
ENTRIES = {2: 0x28EF1D0, 3: 0x28EF470, 8: 0x28EF560, 12: 0x28EF700, 13: 0x28F0610}
c.same("the table's entries 2, 3, 8, 12 and 13", {k: struct.unpack("<Q", exe.read(TABLE + 8 * k, 8))[0] - exe.image_base
                                                    for k in ENTRIES}, ENTRIES)
c.same("the word before the table is no address in the code",
       struct.unpack("<Q", exe.read(TABLE - 8, 8))[0], 0)
c.same("instructions with a .pdata entry that name the table rip-relatively", len(exe.rip_references(TABLE)), 0)
absolute, thirty_two = 0, 0
for _name, va, _vsize, raw, rawsize in exe.sections:
    if rawsize < 8:
        continue
    words = np.frombuffer(exe.data[raw:raw + rawsize // 8 * 8], dtype="<u8")
    absolute += int(np.count_nonzero(words == exe.image_base + TABLE))
    b = np.frombuffer(exe.data[raw:raw + rawsize], dtype=np.uint8).astype(np.int64)
    d = b[:-3] | (b[1:-2] << 8) | (b[2:-1] << 16) | (b[3:] << 24)
    thirty_two += int(np.count_nonzero(d == TABLE))
c.same("places in the file holding the table's address, as 8 bytes / as a 32-bit number", [absolute, thirty_two],
       [0, 0])

# fn 0x28ef1d0: the upscaler is made.
MAKE = 0x28EF1D0
c.same("fn 0x28ef1d0 writes the upscale description's type 0x10000",
       [exe.at(0x28EF244).op_str, exe.at(0x28EF292).op_str], ["qword ptr [rdi], 0x10000", "rcx, rdi"])
c.same("it writes a backend description 0x1000002 holding the device kept at 0x8759d00",
       [exe.at(0x28EF287).op_str, exe.rip_target(exe.at(0x28EF272)), exe.at(0x28EF28E).op_str],
       ["qword ptr [rdx], 0x1000002", 0x8759D00, "qword ptr [rdx + 0x10], rcx"])
c.same("the create call goes to ffxCreateContext's piece", direct_target(exe.at(0x28EF2CC)), PIECES["ffxCreateContext"])
before = [ins.mnemonic for ins in exe.instructions(MAKE, 0x28EF2CC)]
c.same("branches between the function's start and the create call",
       [m for m in before if m.startswith("j") or m == "ret"], [])
c.same("then it asks the jitter phase count (0x10004) with the render and display widths and an answer place",
       [exe.at(0x28EF2DD).op_str, exe.at(0x28EF2FD).op_str, exe.at(0x28EF2F4).op_str, exe.at(0x28EF300).op_str,
        direct_target(exe.at(0x28EF30F))],
       ["qword ptr [rdi], 0x10004", "dword ptr [rdi + 0x10], eax", "dword ptr [rdi + 0x14], eax",
        "qword ptr [rdi + 0x18], r14", PIECES["ffxQuery"]])
c.same("it loads the program's own effect \"FSRCreateMasks\"",
       [exe.cstring(exe.rip_target(exe.at(0x28EF39D))), exe.function_of(0x28EF39D)[0]], ["FSRCreateMasks", MAKE])

# The description types the five functions write.
types = []
for function in sorted(set(ENTRIES.values())):
    begin, end = exe.function_of(function)
    for ins in exe.instructions(begin, end):
        if (ins.mnemonic == "mov" and len(ins.operands) == 2 and ins.operands[0].type == X86_OP_MEM
                and ins.operands[1].type == X86_OP_IMM and ins.operands[0].size == 8):
            value = ins.operands[1].imm & 0xFFFFFFFFFFFFFFFF
            if 0x10000 <= value <= 0x3FFFF or 0x1000000 <= value <= 0x1FFFFFF:
                types.append(value)
c.same("8-byte description types the five functions write", sorted(set(types)),
       [0x10000, 0x10001, 0x10004, 0x10005, 0x10008, 0x1000B, 0x1000002])
c.same("of those, of frame generation's family (0x2000x)", [t for t in types if 0x20000 <= t <= 0x2FFFF], [])
c.done()
