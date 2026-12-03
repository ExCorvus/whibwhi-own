"""Repeats what FINDINGS 2026-12-02 "slot 80 read: the ray-tracing library's way out when there is no room" reads in
the installation's XboxBvhBuilder.dll (the function at +0x14700, the place +0x1483d named in FINDINGS lies in it):

- when the command list's own memory has room (its position at +0x18 below its end at +0x28), the library writes
  the dispatch itself as a hardware record of five words: 0x4003cc00, the number from its loop, 1, 1, 0x8020;
- only when there is no room does it call list slot 80 (offset 0x280) with the same four values: the number from
  its loop, 1, 1 and 0x8020 on the stack;
- a little before, where a record finds no room (position +0x18 against +0x30), it calls list slot 45 (offset 0x168)
  instead, once with 1 and once with 2.

The weave keeps that room at zero (a list keeps position == end), so the library takes slot 80 every time; the weave
answers slot 80 as a dispatch on the PC list (FINDINGS 2026-12-02, "the last call before every lost device").

    python measure/builder_room.py "<your game folder>\\XboxBvhBuilder.dll"

Reads the library read-only; nothing is written.
"""
from pe_image import Checks, open_from_arguments

lib = open_from_arguments(__doc__)
c = Checks("XboxBvhBuilder.dll: the dispatch written with room, list slot 80 without")


def ops(*addresses):
    return [f"{lib.at(a).mnemonic} {lib.at(a).op_str}" for a in addresses]


c.same("the place +0x1483d lies in the function at +0x14700", lib.function_of(0x1483D)[0], 0x14700)
c.same("room for the dispatch: the list's position +0x18 against its end +0x28",
       ops(0x14968, 0x1496C, 0x14970)[:2] + [lib.at(0x14970).mnemonic],
       ["mov rax, qword ptr [rbx + 0x18]", "cmp rax, qword ptr [rbx + 0x28]", "jae"])
c.same("with room: five words 0x4003cc00, the loop's number, 1, 1, 0x8020, and the position moved on by 20 bytes",
       ops(0x14972, 0x14978, 0x1497B, 0x14982, 0x14989, 0x14990, 0x14994),
       ["mov dword ptr [rax], 0x4003cc00", "mov dword ptr [rax + 4], edi", "mov dword ptr [rax + 8], 1",
        "mov dword ptr [rax + 0xc], 1", "mov dword ptr [rax + 0x10], 0x8020", "add rax, 0x14",
        "mov qword ptr [rbx + 0x18], rax"])
c.same("without room: list slot 80 with the loop's number, 1, 1 and 0x8020",
       ops(0x149A4, 0x149AA, 0x149AD, 0x149B5, 0x149B7, 0x149BA),
       ["mov r9d, 1", "mov r8d, r9d", "mov dword ptr [rsp + 0x20], 0x8020", "mov edx, edi", "mov rcx, rbx",
        "call qword ptr [rax + 0x280]"])
c.same("both ways go on at the same place", [lib.at(0x1499F).op_str, lib.at(0x149BA).address + lib.at(0x149BA).size],
       ["0x149c0", 0x149C0])
c.same("a little before: where a record finds no room (+0x18 against +0x30), list slot 45 with 1, then with 2",
       ops(0x148E8, 0x14916, 0x1491E, 0x1492C, 0x1495A, 0x14962) + [lib.at(0x148EC).op_str, lib.at(0x14930).op_str],
       ["cmp rax, qword ptr [rbx + 0x30]", "mov edx, 1", "call qword ptr [rax + 0x168]",
        "cmp rax, qword ptr [rbx + 0x30]", "mov edx, 2", "call qword ptr [rax + 0x168]", "0x14913", "0x14957"])
c.done()
