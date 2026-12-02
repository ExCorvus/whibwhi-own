"""Repeats what FINDINGS 2026-12-02 "device slot 49 is a hint to the console's driver" and
docs/readings/2026-12-02-device-slot-49-driver-hint.md read in the executable:

- fn 0x2478440, right after the device is made, calls the device's method +0x188 (slot 49) with the two numbers
  0x11f and 1; the device comes from the program's own place 0x8759d00;
- the call is made only when the byte 0xa9438f4 of the display record is 1 and the system's version, asked through
  fn 0x55dea0c, is 10.0.26100.9628 or newer;
- just before the call the program sets its own byte 0x765a6d9 to 1, the only place that writes it;
- that byte has one reader, the per-frame function fn 0x162ddb0: when the display byte is 1 and 0x765a6d9 is 0 it
  asks fn 0x25f3a60 (called from this one place), otherwise it keeps 0; the answer goes into the table 0x765a53e,
  which no other code names.

What the console's driver switches on with hint 0x11f is not in the executable and is not checked here.

    python measure/driver_hint.py "<your game folder>\\game_scarlett_master.exe"

Reads the executable read-only; nothing is written.
"""
from capstone.x86 import X86_OP_IMM

from pe_image import Checks, open_from_arguments

exe = open_from_arguments(__doc__)
c = Checks("device slot 49: a hint to the console's driver")


def direct_target(ins):
    if ins is not None and ins.mnemonic in ("call", "jmp") and ins.operands[0].type == X86_OP_IMM:
        return ins.operands[0].imm
    return None


def ops(*addresses):
    return [f"{exe.at(a).mnemonic} {exe.at(a).op_str}" for a in addresses]


DEVICE, DISPLAY_BYTE, HINT_GIVEN, TABLE = 0x8759D00, 0xA9438F4, 0x765A6D9, 0x765A53E
VERSION = (10 << 48) | (0 << 32) | (26100 << 16) | 9628

c.same("the call lies in fn 0x2478440", exe.function_of(0x2478698)[0], 0x2478440)
c.same("the device is taken from 0x8759d00", exe.rip_target(exe.at(0x247867C)), DEVICE)
c.same("its method +0x188 (slot 49) is called with 0x11f and 1",
       ops(0x247868A, 0x247868F, 0x2478695, 0x2478698),
       ["mov edx, 0x11f", "mov r8d, 1", "mov rax, qword ptr [rcx]", "call qword ptr [rax + 0x188]"])
c.same("slot 49 is 0x188 / 8", 0x188 // 8, 49)
c.same("what comes back is not looked at: the next instruction loads a new number", ops(0x247869E),
       ["mov edx, 0x10000"])
c.same("the function first asks the display byte 0xa9438f4 for 1",
       [exe.at(0x24785CD).mnemonic, exe.rip_target(exe.at(0x24785CD))], ["cmp", DISPLAY_BYTE])
c.same("then asks the system's version through fn 0x55dea0c", direct_target(exe.at(0x2478635)), 0x55DEA0C)
c.same("and skips the call when it is older than 10.0.26100.9628",
       [exe.number(0x2478667)] + ops(0x2478677, 0x247867A),
       [VERSION, "cmp rax, rcx", "jb 0x247869e"])
c.same("just before the call it sets its own byte 0x765a6d9 to 1",
       [exe.at(0x2478683).mnemonic, exe.rip_target(exe.at(0x2478683)), exe.writes_memory(0x2478683)],
       ["mov", HINT_GIVEN, True])
places = sorted((address, exe.function_of(address)[0]) for address, *_ in exe.rip_references(HINT_GIVEN))
c.same("the places in the code that name 0x765a6d9 (the write, and one reader)", places,
       [(0x162DE33, 0x162DDB0), (0x2478683, 0x2478440)])
c.same("the reader: display byte 1 and hint byte 0, then fn 0x25f3a60, else 0",
       [exe.rip_target(exe.at(0x162DE23)), exe.at(0x162DE31).mnemonic, exe.rip_target(exe.at(0x162DE33)),
        exe.at(0x162DE3A).mnemonic] + ops(0x162DE3C) + [direct_target(exe.at(0x162DE40))],
       [DISPLAY_BYTE, "jne", HINT_GIVEN, "je", "xor eax, eax", 0x25F3A60])
c.same("the answer goes into the table 0x765a53e",
       [exe.rip_target(exe.at(0x162DE45))] + ops(0x162DE54), [TABLE, "mov byte ptr [r12 + rcx], al"])
c.same("who calls fn 0x25f3a60", sorted((s, f) for s, f, *_ in exe.reached_by(0x25F3A60, depth=0)),
       [(0x162DE40, 0x162DDB0)])
c.same("the places in the code that name the table 0x765a53e",
       sorted(address for address, _begin, _fn in exe.rip_references(TABLE)), [0x162DE45])
c.done()
