"""Repeats what FINDINGS 2026-12-01 "why FSR is never made: on a Series X the program takes its own upscaler" reads in
the executable about how the program chooses its upscaler:

- fn 0x75140 asks the device type once (fn 0x55deb88) and answers yes only when it is 6, the public
  XSystemDeviceType of the Xbox Series S;
- the kind (fn 0x7e93f0): 7 only when fn 0x75140 answers yes and bit 0x40 of a settings word (filled once by
  fn 0x56dcf00) is set; otherwise 6;
- the chooser (fn 0x7e93b0) hands out kind 7 the FSR object (rva 0x7b98e08, set up once by fn 0x56d9bc0 through the
  piece at 0x56d9c20 with no .pdata entry, method table 0x6300b50), kind 6 a second object (rva 0x7b99040, built by
  fn 0x56d9d80, method table 0x6300bf0), anything else none; each object holds its own kind at +8;
- the two tables have the same shape: "make" is entry 2 (FSR's fn 0x28ef1d0, kind 6's fn 0x13f3f60), the per-frame
  upscale is entry 12 (fn 0x28ef700, fn 0x28f1ea0);
- fn 0x575a080 makes an upscaler the active one (keeps the kind at 0x7b98498, sets the flag at 0x7b98468, calls the
  object's "make", keeps the object at 0x7b98478); it is called from fn 0x290b210 and fn 0x290b2a0, both with the
  kind fn 0x7e93f0 gives.

So as a Series X (device type 7) the program makes and uses its own upscaler, kind 6, and never FSR.

    python measure/upscaler_choice.py "<your game folder>\\game_scarlett_master.exe"

Reads the executable read-only; nothing is written.
"""
import struct

from capstone.x86 import X86_OP_IMM

from pe_image import Checks, open_from_arguments

exe = open_from_arguments(__doc__)
c = Checks("the upscaler the program chooses: FSR only as a Series S")


def direct_target(ins):
    if ins is not None and ins.mnemonic in ("call", "jmp") and ins.operands[0].type == X86_OP_IMM:
        return ins.operands[0].imm
    return None


def ops(*addresses):
    return [f"{exe.at(a).mnemonic} {exe.at(a).op_str}" for a in addresses]


# fn 0x75140: the Series S question.
c.same("fn 0x75140 asks the device type (fn 0x55deb88) once and keeps 'it is 6' at 0x71b63b0",
       [direct_target(exe.at(0x75185)), ops(0x7518A)[0], exe.at(0x75194).mnemonic, exe.rip_target(exe.at(0x75194))],
       [0x55DEB88, "cmp eax, 6", "sete", 0x71B63B0])
c.same("its answer is the kept byte", [exe.at(0x75165).mnemonic, exe.rip_target(exe.at(0x75165))], ["mov", 0x71B63B0])

# fn 0x7e93f0: the kind.
c.same("fn 0x7e93f0 fills the settings word once through fn 0x56dcf00",
       [direct_target(exe.at(0x7E942E)), exe.rip_target(exe.at(0x7E9433))], [0x56DCF00, 0x7B9846C])
c.same("it asks fn 0x75140, takes bit 0x40 of the settings word: 7 when set, 6 when not",
       [direct_target(exe.at(0x7E9406)), exe.rip_target(exe.at(0x7E940B))] + ops(0x7E9411, 0x7E9414, 0x7E9417,
                                                                                0x7E941C),
       [0x75140, 0x7B9846C, "and cl, 0x40", "cmp cl, 1", "mov ecx, 7", "sbb ecx, 0"])
c.same("and that kind only when fn 0x75140 said yes; otherwise 6",
       ops(0x7E941F, 0x7E9421, 0x7E9426), ["test al, al", "mov eax, 6", "cmovne eax, ecx"])

# fn 0x7e93b0: the chooser.
c.same("fn 0x7e93b0: kind 6 -> fn 0x7e9490 and the object at 0x7b99040",
       [ops(0x7E93B4)[0], direct_target(exe.at(0x7E93B9)), exe.rip_target(exe.at(0x7E93BE))],
       ["cmp ecx, 6", 0x7E9490, 0x7B99040])
c.same("kind 7 -> fn 0x56d9bc0 and the object at 0x7b98e08; anything else none",
       [ops(0x7E93CA)[0], direct_target(exe.at(0x7E93D3)), exe.rip_target(exe.at(0x7E93D8)), ops(0x7E93CF)[0]],
       ["cmp ecx, 7", 0x56D9BC0, 0x7B98E08, "xor eax, eax"])

# Who builds the two objects.
c.same("fn 0x56d9bc0 builds the FSR object once through the piece at 0x56d9c20",
       [direct_target(exe.at(0x56D9BFA)), exe.function_of(0x56D9C20)], [0x56D9C20, None])
c.same("the piece names the method table 0x6300b50 and writes kind 7 into the object (+8)",
       [exe.rip_target(exe.at(0x56D9C3E)), exe.rip_target(exe.at(0x56D9C45)), exe.at(0x56D9C45).operands[1].imm],
       [0x6300B50, 0x7B98E10, 7])
c.same("fn 0x56d9d80 names the method table 0x6300bf0 and writes kind 6 into the second object (+8)",
       [exe.rip_target(exe.at(0x56D9D93)), exe.rip_target(exe.at(0x56D9D9A)), exe.at(0x56D9D9A).operands[1].imm],
       [0x6300BF0, 0x7B99048, 6])


def entry(table, k):
    return struct.unpack("<Q", exe.read(table + 8 * k, 8))[0] - exe.image_base


c.same("the tables' entries 2 ('make') and 12 (the per-frame upscale)",
       [[entry(0x6300B50, k) for k in (2, 12)], [entry(0x6300BF0, k) for k in (2, 12)]],
       [[0x28EF1D0, 0x28EF700], [0x13F3F60, 0x28F1EA0]])

# fn 0x575a080: the active upscaler.
c.same("fn 0x575a080 keeps the kind, sets the flag, asks the chooser",
       [exe.rip_target(exe.at(0x575A085)), exe.rip_target(exe.at(0x575A08B)), direct_target(exe.at(0x575A092))],
       [0x7B98498, 0x7B98468, 0x7E93B0])
c.same("it calls the object's entry 2 ('make') and keeps the object",
       [ops(0x575A0A5)[0], exe.rip_target(exe.at(0x575A0A8))], ["call qword ptr [rax + 0x10]", 0x7B98478])
c.same("who calls fn 0x575a080", sorted((s, f) for s, f, *_ in exe.reached_by(0x575A080, depth=0)),
       [(0x290B235, 0x290B210), (0x290B2D9, 0x290B2A0)])
c.same("both callers take the kind from fn 0x7e93f0 first",
       [direct_target(exe.at(0x290B228)), direct_target(exe.at(0x290B2A4))], [0x7E93F0, 0x7E93F0])
c.done()
