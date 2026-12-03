"""Repeats what FINDINGS 2026-11-30 "the program's own compute shaders are handed back unchanged" reads in the
executable about the program's compute object and the one function that sets it on a command list:

- fn 0x247fd30 first asks fn 0x2480050 (with the pipeline store at 0x75ddb90) and keeps its answer at the compute
  object's +0x120; only when that is null it asks device slot 62, whose last argument is that same place +0x120
  (stops.py repeats the slot 62 call itself);
- after slot 62 a negative result releases the object's root signature (+0x118, fn 0x108660) and makes the function
  return false; on both roads fn 0x2a1fb0 is then called with the object;
- the compute setter fn 0x248c6b0 takes the object from its context (+0x10), reads +0x120 without a check for null,
  and when it differs from the context's last one (+0x31cc8) copies the 16 bytes at +0x10 and +0x20 of what it read
  into the command list (+0x544, +0x554), then writes a command record itself when the list has room (+0x18 below
  +0x30), else calls the list's method slot 25; the root signature (+0x118) goes to the list's slot 33;
- fn 0x248cd20 calls that setter and then the list's slot 61 with the command signature kept at 0x75e75e8 and a
  count of 1.

    python measure/compute_objects.py "<your game folder>\\game_scarlett_master.exe"

Reads the executable read-only; nothing is written.
"""
from capstone.x86 import X86_OP_IMM, X86_OP_MEM

from pe_image import Checks, open_from_arguments

exe = open_from_arguments(__doc__)
c = Checks("compute objects: what device slot 62 fills and what the compute setter reads from it")


def direct_target(ins):
    if ins is not None and ins.mnemonic in ("call", "jmp") and ins.operands[0].type == X86_OP_IMM:
        return ins.operands[0].imm
    return None


def jump_target(ins):
    if ins.mnemonic.startswith("j") and ins.operands and ins.operands[0].type == X86_OP_IMM:
        return ins.operands[0].imm
    return None


def slot(ins):
    """The method-table byte offset an indirect call goes through, as a slot number (offset / 8)."""
    if ins is None or ins.mnemonic != "call" or ins.operands[0].type != X86_OP_MEM:
        return None
    return None if exe.rip_target(ins) is not None else ins.operands[0].mem.disp // 8


def ops(*addresses):
    return [exe.at(a).op_str for a in addresses]


# fn 0x247fd30: the store first, then device slot 62 into the object's +0x120.
ASK = 0x247FD30
c.same("the function holding the slot 62 call", exe.function_of(0x247FE66)[0], ASK)
c.same("it hands the pipeline store 0x75ddb90 to fn 0x2480050 and keeps the answer at the object's +0x120",
       [exe.rip_target(exe.at(0x247FE08)), direct_target(exe.at(0x247FE25)), exe.at(0x247FE2D).op_str],
       [0x75DDB90, 0x2480050, "qword ptr [rsi + 0x120], rax"])
c.same("a non-null answer skips slot 62", [exe.at(0x247FE34).mnemonic, exe.at(0x247FE37).mnemonic,
                                          jump_target(exe.at(0x247FE37))], ["test", "jne", 0x247FE82])
c.same("slot 62's last argument is the object's +0x120, the one before it the identifier at 0x61e06b8",
       [exe.at(0x247FE40).op_str, exe.at(0x247FE55).op_str, exe.rip_target(exe.at(0x247FE5A)),
        exe.at(0x247FE61).op_str, slot(exe.at(0x247FE66))],
       ["rax, [rsi + 0x120]", "qword ptr [rsp + 0x28], rax", 0x61E06B8, "qword ptr [rsp + 0x20], rax", 62])
c.same("its third and fourth arguments are zero", ops(0x247FE4C, 0x247FE4F), ["r8d, r8d", "r9d, r9d"])
c.same("a negative result releases the root signature at +0x118 through fn 0x108660 and makes the result false",
       [exe.at(0x247FE72).mnemonic, jump_target(exe.at(0x247FE72)), exe.at(0x247FE74).op_str,
        direct_target(exe.at(0x247FE7B)), exe.at(0x247FE80).op_str],
       ["jns", 0x247FE82, "rcx, qword ptr [rsi + 0x118]", 0x108660, "edi, edi"])
c.same("on both roads fn 0x2a1fb0 is then called with the object",
       [exe.at(0x247FE82).op_str, direct_target(exe.at(0x247FE85))], ["rcx, rsi", 0x2A1FB0])

# The compute setter.
SET = 0x248C6B0
c.same("the compute setter's extent", exe.function_of(SET), (SET, 0x248CA57))
c.same("functions that call it", exe.callers_and_jumps(SET), [0x94360, 0x13E340, 0x248CD20])
c.same("it takes the command list from its context (+0x12348) and the compute object from +0x10",
       ops(0x248C6C0, 0x248C6E5), ["rdi, qword ptr [rcx + 0x12348]", "r13, qword ptr [rsi + 0x10]"])
c.same("it reads the object's +0x120 and compares it with the context's last one (+0x31cc8)",
       [exe.at(0x248C6E9).op_str, exe.at(0x248C6F0).op_str, exe.at(0x248C6F7).mnemonic,
        jump_target(exe.at(0x248C6F7))],
       ["rdx, qword ptr [r13 + 0x120]", "qword ptr [rsi + 0x31cc8], rdx", "je", 0x248C734])
between = [ins.mnemonic for ins in exe.instructions(0x248C6E9, 0x248C700)]
c.same("between reading +0x120 and using it nothing tests it for null", between, ["mov", "cmp", "je", "mov"])
c.same("it copies the 16 bytes at +0x10 and +0x20 of what it read into the list's +0x544 and +0x554",
       ops(0x248C700, 0x248C705, 0x248C70D, 0x248C712),
       ["xmm0, xmmword ptr [rdx + 0x10]", "xmmword ptr [rdi + 0x544], xmm0",
        "xmm0, xmmword ptr [rdx + 0x20]", "xmmword ptr [rdi + 0x554], xmm0"])
c.same("with room in the list (+0x18 below +0x30) it writes a record itself, else it calls the list's slot 25",
       [exe.at(0x248C71A).op_str, exe.at(0x248C71E).op_str, exe.at(0x248C722).mnemonic,
        jump_target(exe.at(0x248C722)), slot(exe.at(0x248C72E))],
       ["rax, qword ptr [rdi + 0x18]", "rax, qword ptr [rdi + 0x30]", "jb", 0x248C9D6, 25])
c.same("the root signature (+0x118) goes to the list's slot 33 when it differs from the context's (+0x31cd0)",
       [exe.at(0x248C734).op_str, exe.at(0x248C73B).op_str, slot(exe.at(0x248C74A))],
       ["rdx, qword ptr [r13 + 0x118]", "qword ptr [rsi + 0x31cd0], rdx", 33])

# fn 0x248cd20: the setter, then the list's slot 61.
RUN = 0x248CD20
c.same("fn 0x248cd20 calls the setter", direct_target(exe.at(0x248CDBA)), SET)
c.same("then the list's slot 61 with the command signature kept at 0x75e75e8 and a count of 1",
       [exe.rip_target(exe.at(0x248CDCD)), exe.at(0x248CDCD).op_str.split(",")[0], exe.at(0x248CDDE).op_str,
        slot(exe.at(0x248CDEF)), exe.function_of(0x248CDEF)[0]],
       [0x75E75E8, "rdx", "r8d, 1", 61, RUN])
c.done()
