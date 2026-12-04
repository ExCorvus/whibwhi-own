// llvm.copysign.fxd (function xbox door): llvm.copysign written the way Windows' DXIL says it.
//
// The Xbox's DXIL calls LLVM's own copysign, llvm.copysign.f32. Windows' DXIL does not take it: Microsoft's
// validator answers "External function 'llvm.copysign.f32' is not a DXIL function." This function writes every
// such call with DXIL's own operations: the bits of the first value without their sign bit, joined with the sign bit
// of the second value (bitcast, and, or). That is copysign as IEEE 754 defines it, bit for bit, for every input:
// signed zeros, infinities and NaNs with their payloads included.
//
// It works on a module in LLVM's text form, the form Microsoft's disassembler prints (IDxcCompiler::Disassemble)
// and Microsoft's assembler reads (IDxcAssembler::AssembleToContainer). It needs nothing but the text.
//
// Written for whiwhi's door (ExCorvus, 2026-12-04: "we need to create a new llvm.copysign function for our door,
// right?... can we call it llvm.copysign.fxd (function xbox door)?").

#pragma once

#include <string>

namespace door
{
struct CopysignFxd
{
    // Calls written with DXIL's own operations.
    unsigned written = 0;
    // Calls of a form this function does not write yet (another type than float, or an operand written as an
    // expression); they stay as they were, and their lines are listed here, one per line.
    unsigned not_yet = 0;
    std::string not_yet_lines;
    // Whether the declaration of llvm.copysign.f32 was taken out (once no call of it is left).
    bool declaration_removed = false;
};

// Writes, in the module's text, every call of llvm.copysign.f32 with DXIL's own operations.
CopysignFxd llvm_copysign_fxd(std::string &module_text);
} // namespace door
