# Remap step 1 - where the exe uses its imports (read 2026-11-28 evening, read-only)

Scripts: r1_import_sites.py, r1c_stubs.py, r1d_last18.py, r1e.py (this folder). Tables: r1_import_sites.tsv,
r1c_stub_sites.tsv, r1_import_summary.tsv, r1d_last18.txt, r1e_last18_calls.txt.

## How the exe reaches an import (all seen)
1. Directly: an instruction addresses the import slot (call/mov/jmp [slot]) - 4,035 places, 361 imports.
2. Through a stub of its own: `jmp [slot]` standing alone between int3 filler, 16-byte aligned, at the end of the
   code (from 0x5f3fd60 on) and elsewhere - 219 stubs; reached by direct call/jmp, and by stub addresses stored in
   the data (method tables of the library code) - 38,200 places together.
3. A stub with a REX prefix (48 FF 25) at the end of a small piece of code without an exception-table entry,
   e.g. the window function 0x247a660 = `jmp [DefWindowProcA]`, whose address is taken (lea at 0x24784a6) and
   handed to Windows when the window class is registered.
4. Error handlers referenced as 32-bit addresses in the exception data (__C_specific_handler 4x,
   __std_terminate 44x).

## Result
- Every one of the 587 imports has a stub or a place; none is unused by construction. A few stubs show no
  reference found by these scans (calloc, realloc, InitializeSListHead, ReleaseMutex, _lock_file, _unlock_file,
  GetCurrentThreadStackLimits, CreateMutexA): they sit at the end of code pieces and are reached by running into
  them, or by references these scans do not see. NOT a finding that they are unused.

## Lesson (for the new map's method)
- The first scan said "226 imports have no site". That was the scan's blind spot (stubs), not the exe. Each way
  above had to be added before the count was right. A "nothing found" from a scan is never a statement about the
  exe until every way of reaching is covered (also in docs/MAPPING-PITFALLS.md spirit).
