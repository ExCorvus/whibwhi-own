// The fault report: what is written down when the program stops at an exception - where, what the registers hold
// and point at, which calls led there. Only writing (to stderr); nothing is handled or changed here.
//
// One report for both ways the program runs: started by Windows as the process's own program (the memory library
// writes the report, prefix "[fault]") and placed by the boot tool for measuring (the tool writes it, prefix
// "[boot]").
#ifndef WHIWHI_WEAVE_FAULT_REPORT_HPP
#define WHIWHI_WEAVE_FAULT_REPORT_HPP

#include <cstddef>
#include <cstdint>

struct _EXCEPTION_POINTERS;
struct _EXCEPTION_RECORD;

namespace whiwhi::weave {

// The program's image in this process, so that addresses inside it are written as image+offset.
struct FaultImage {
    std::uintptr_t base = 0;
    std::size_t size = 0;
    const char* prefix = "[fault]";
};

// Where an address lies: in the program's image (image+offset), in a library Windows loaded (name+offset), or
// neither.
void print_place(const FaultImage& image, std::uintptr_t address);

// A C++ exception (code 0xE06D7363): what was thrown and the calls that led to the throw. The first 32 only.
void record_cpp_exception(const FaultImage& image, const _EXCEPTION_RECORD* record);

// One exception: its code and place, the registers and what they point at, stack words that point into code, and
// the calls found by unwinding. The caller decides which exceptions are worth a report.
void report_exception(const FaultImage& image, _EXCEPTION_POINTERS* info);

} // namespace whiwhi::weave

#endif // WHIWHI_WEAVE_FAULT_REPORT_HPP
