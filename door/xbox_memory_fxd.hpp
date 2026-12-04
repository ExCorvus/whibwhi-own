// xbox_memory_fxd (function xbox door): the program's twelve functions for memory by GPU address, written with DXIL's
// own raw buffer operations on views of the program's memory taken from the descriptor heap.
//
// The program's shaders read, write and change its memory by GPU virtual address: 64-bit addresses taken from the root
// constants, from memory, and worked out. Windows' DXIL has no addresses; it reaches memory through views, each read
// with a 32-bit offset. So the program's memory is seen through a window (the road of 2026-12-04, step 2: "memory by
// address through raw views of the program's memory taken from the descriptor heap"): from the memory's base address,
// a raw view every 2^step bytes, at the descriptor heap's places from the first view's on. For an address a, the view
// is number (a - base) >> step, taken from the heap (createHandleFromHeap, its index not uniform) and annotated as a
// writable raw buffer; the offset in it is the low step bits of a - base. Each view reaches at least 16 bytes past the
// next one's start, so a read or write of up to four dwords stays inside one view. The weave gives the views and says
// the base and the first view's place when a pipeline is made.
// - xbox.global_load_dword_with_cache, xbox.s_load_dword_with_cache (i32 356 / 364, i64 address, i32, i32): one
//   dword: rawBufferLoad with mask 1. The two last operands (undef in the program's shaders) are not read.
// - xbox.global_load_dwordx2 / x3 / x4_with_cache (i32 357 / 358 / 359, the same operands): two to four dwords:
//   rawBufferLoad with mask 3 / 7 / 15. The result becomes DXIL's own %dx.types.ResRet.i32, whose first words are the
//   dwords, and the extractvalue lines that read it read those.
// - xbox.global_store_dword / x3 / x4_with_cache (i32 360 / 362 / 363, i64 address, value, i32, i32): rawBufferStore
//   with mask 1 / 7 / 15; the value's elements are read as the pairs are.
// - xbox.global_atomic_add / _sub (i32 355 / 367, i64 address, i32 value): atomicBinOp Add, of the value or of 0 minus
//   it. The value the memory held before comes back.
// - xbox.global_atomic_fmax / _fmin (i32 369 / 368, i64 address, float value): GLOBAL_ATOMIC_FMAX / FMIN, which
//   AMD's public LLVM backend uses for LLVM's atomic float maximum and minimum. DXIL changes memory with integer
//   operations only, so the float's bits are used: a value with the sign bit clear goes through IMax (IMin), one with
//   it set through UMin (UMax), which is the order of floats, -0 below +0, as V_MAX_F32 and V_MIN_F32 keep it. Both
//   operations are done, the one not needed with a value that changes nothing; a NaN value changes nothing. Not the
//   same: a NaN already in the memory, with the sign bit clear for the maximum (set for the minimum), stays.
// The module needs shader model 6.6 (module_head_fxd writes it); DXIL's flags for resources from the heap and for
// 64-bit operations are added.
//
// Written for whiwhi's door (ExCorvus, 2026-12-04: "Yes, write them").

#pragma once

#include <cstdint>
#include <map>
#include <string>

namespace door
{
struct MemoryWindow
{
    uint64_t base = 0;       // the GPU virtual address the program's memory starts at
    uint32_t first_view = 0; // the descriptor heap's place of the first view
    uint32_t step_bits = 31; // a view every 2^step_bits bytes (1 to 31)
};

struct MemoryFxd
{
    // Calls written with DXIL's own raw buffer operations, by function name.
    std::map<std::string, unsigned> written;
    // Calls not written yet, by function name; they stay as they were.
    std::map<std::string, unsigned> not_yet;
    // Why they are not written yet, in words, one per line (DXIL's types and names only).
    std::string not_yet_words;
    // Declarations taken out, once no call of them is left.
    unsigned declarations_removed = 0;
    // extractvalue lines of a load's result that now read DXIL's own ResRet.
    unsigned results_read = 0;
    // Stored values read element by element without extractvalue, and those read with extractvalue.
    unsigned values_read = 0;
    unsigned values_extracted = 0;
    // insertvalue lines that made stored values, taken out because nothing uses them any more.
    unsigned value_lines_removed = 0;
    // Whether DXIL's flag for resources from the heap, and its 64-bit operations flag, were added.
    bool heap_flag_added = false;
    bool int64_flag_added = false;
};

// Writes, in the module's text, every call of the twelve functions with DXIL's own raw buffer operations, through the
// window's views.
MemoryFxd xbox_memory_fxd(std::string &module_text, const MemoryWindow &window);
} // namespace door
