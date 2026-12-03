"""Repeats what FINDINGS 2026-12-01 "a Series S: ... the texture pool" and "no answer out of the ordinary; the pool's
room is a Series S constant" read in the executable about the room of the program's texture pool:

- fn 0x1d488a0 answers 0x1290 pages of 64 KiB (297 MiB) when fn 0x75140 says Series S, 0x2c60 (710 MiB) otherwise;
- fn 0x5b056a0 keeps that answer at 0x75eaeb8, the one place in the code that writes it (code covered by .pdata);
  fn 0x5b056a0 is called from one place, in fn 0x19f4df0;
- the texture pool's builder fn 0x2473e20 asks fn 0x1a0da90 for the pool's need, compares it with the room (the
  page count at 0x75eaeb8 x 64 KiB) and stops itself at its own breakpoint image+0x2473e88 when the need is larger.

So the room is a fixed amount for the Series S: on a real Series S the pool's textures fit 297 MiB.

    python measure/texture_pool_room.py "<your game folder>\\game_scarlett_master.exe"

Reads the executable read-only; nothing is written.
"""
from capstone.x86 import X86_OP_IMM

from pe_image import Checks, open_from_arguments

exe = open_from_arguments(__doc__)
c = Checks("the texture pool's room: a Series S constant")


def direct_target(ins):
    if ins is not None and ins.mnemonic in ("call", "jmp") and ins.operands[0].type == X86_OP_IMM:
        return ins.operands[0].imm
    return None


def ops(*addresses):
    return [f"{exe.at(a).mnemonic} {exe.at(a).op_str}" for a in addresses]


ROOM = 0x75EAEB8
c.same("fn 0x1d488a0 asks fn 0x75140 (Series S or not)", direct_target(exe.at(0x1D488A5)), 0x75140)
c.same("and answers 0x1290 pages when it says yes, 0x2c60 otherwise",
       ops(0x1D488AA, 0x1D488AC, 0x1D488B1, 0x1D488B6, 0x1D488C4),
       ["test al, al", "mov eax, 0x1290", "mov esi, 0x2c60", "cmovne rsi, rax", "mov rax, rsi"])
c.same("fn 0x5b056a0 keeps that answer at 0x75eaeb8",
       [direct_target(exe.at(0x5B056B0)), exe.at(0x5B056B8).mnemonic, exe.rip_target(exe.at(0x5B056B8))],
       [0x1D488A0, "mov", ROOM])
writes = sorted(address for address, _begin, _fn in exe.rip_references(ROOM) if exe.writes_memory(address))
c.same("the places in the code that write 0x75eaeb8", writes, [0x5B056B8])
c.same("who calls fn 0x5b056a0", sorted((s, f) for s, f, *_ in exe.reached_by(0x5B056A0, depth=0)),
       [(0x19F4E87, 0x19F4DF0)])
c.same("the stop image+0x2473e88 lies in the pool's builder fn 0x2473e20", exe.function_of(0x2473E88)[0], 0x2473E20)
c.same("the builder asks fn 0x1a0da90 for the need, takes the room x 64 KiB, and stops when the need is larger",
       [direct_target(exe.at(0x2473E6B)), exe.rip_target(exe.at(0x2473E74))] + ops(0x2473E7F, 0x2473E83)
       + [exe.at(0x2473E86).mnemonic, exe.at(0x2473E88).mnemonic],
       [0x1A0DA90, ROOM, "shl rcx, 0x10", "cmp rax, rcx", "jbe", "int3"])
c.same("0x1290 and 0x2c60 pages in MiB", [0x1290 * 64 // 1024, 0x2C60 * 64 // 1024], [297, 710])
c.done()
