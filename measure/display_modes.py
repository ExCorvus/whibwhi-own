"""Repeats what FINDINGS 2026-12-01 "where the program's 4K comes from: not the window, not Windows' mode list, its own
display object" reads in the executable:

- the program's window functions are only CreateWindowExA, DefWindowProcA and ShowWindow: nothing that reads a
  window's size back, no screen metrics, no monitor questions;
- one table in its data, 0x615c0c0: 1280 x 720, 1664 x 936, 1920 x 1080, 2560 x 1440, 3840 x 2160, each at 60/1;
- the constructor fn 0x5a38870 (method table 0x61e0530) calls fn 0x5a38910, which first asks the runtime's display
  mode interface through the wrapper fn 0x55dcdfc and then fills the object's list with the five modes, row by row
  from that table (the only code that reads it).

So the 4K the program draws for comes from inside the program, not from the window or from Windows' modes.

    python measure/display_modes.py "<your game folder>\\game_scarlett_master.exe"

Reads the executable read-only; nothing is written.
"""
import struct

from capstone.x86 import X86_OP_IMM

from pe_image import Checks, open_from_arguments

exe = open_from_arguments(__doc__)
c = Checks("the program's own display modes")


def direct_target(ins):
    if ins is not None and ins.mnemonic in ("call", "jmp") and ins.operands[0].type == X86_OP_IMM:
        return ins.operands[0].imm
    return None


KEYS = ("Window", "Rect", "Metrics", "Monitor", "Display", "Screen", "Client")
window = sorted(n for dll, names in exe.imports() if "ntuser" in dll.lower() or "user32" in dll.lower()
                for n in names if any(k in n for k in KEYS))
c.same("the window functions the program imports", window, ["CreateWindowExA", "DefWindowProcA", "ShowWindow"])

TABLE = 0x615C0C0
rows = [struct.unpack_from("<4I", exe.read(TABLE + 16 * i, 16)) for i in range(5)]
c.same("the table at 0x615c0c0: width, height, refresh as a fraction",
       rows, [(1280, 720, 60, 1), (1664, 936, 60, 1), (1920, 1080, 60, 1), (2560, 1440, 60, 1), (3840, 2160, 60, 1)])

c.same("the constructor fn 0x5a38870 sets the method table 0x61e0530 and calls fn 0x5a38910",
       [exe.rip_target(exe.at(0x5A3887D)), direct_target(exe.at(0x5A388A6))], [0x61E0530, 0x5A38910])
c.same("fn 0x5a38910 asks the display mode interface's wrapper fn 0x55dcdfc first",
       direct_target(exe.at(0x5A38971)), 0x55DCDFC)
c.same("then it keeps five entries", [exe.at(0x5A389A6).op_str, exe.at(0x5A389AE).op_str],
       ["eax, [r15 + r15*4]", "dword ptr [rsi + 0x26c], eax"])
c.same("and fills them row by row from the table",
       [exe.rip_target(exe.at(a)) for a in (0x5A38A0E, 0x5A38A31, 0x5A38A5B, 0x5A38A7C, 0x5A38A9D)],
       [TABLE + 16 * i for i in range(5)])
readers = sorted({fn for row in range(5) for _a, fn, _ins in exe.rip_references(TABLE + 16 * row)})
c.same("the code that reads the table (covered by .pdata)", readers, [0x5A38910])
c.done()
