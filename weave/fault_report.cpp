// Fault report implementation. See fault_report.hpp.
#include "fault_report.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace whiwhi::weave {
namespace {

// One line of the report is written with one write. Every weave library carries its own C++ runtime and so its
// own error stream: a line written in several pieces could be cut by another library's line.
struct Line {
    char text[8192];
    std::size_t used = 0;
};

void write_out(Line& line, std::size_t count) {
    if (count) {
        std::fwrite(line.text, 1, count, stderr);
        std::fflush(stderr);
        std::memmove(line.text, line.text + count, line.used - count);
        line.used -= count;
    }
}

void put(Line& line, const char* format, ...) {
    for (int attempt = 0; attempt < 2; ++attempt) {
        va_list ap;
        va_start(ap, format);
        const int n = std::vsnprintf(line.text + line.used, sizeof(line.text) - line.used, format, ap);
        va_end(ap);
        if (n < 0) {
            return;
        }
        if (static_cast<std::size_t>(n) < sizeof(line.text) - line.used) {
            line.used += static_cast<std::size_t>(n);
            break;
        }
        write_out(line, line.used);  // no room: what is there goes out, then the piece is written again
        if (attempt == 1) {
            line.used = sizeof(line.text) - 1;
        }
    }
    std::size_t end = line.used;
    while (end > 0 && line.text[end - 1] != '\n') {
        --end;
    }
    write_out(line, end);
}

void finish(Line& line) {
    write_out(line, line.used);
}

// Dumps a COM-ish object's vtable (called from the exception handler; no C++ objects here so __try is allowed).
void dump_vtable(Line& line, std::uintptr_t rcx) {
    if (rcx <= 0x10000 || rcx >= 0x7FFFFFFFFFFF) {
        return;
    }
    // Only read what is readable: a fault here would run the handler again and add noise to the log.
    MEMORY_BASIC_INFORMATION readable{};
    if (VirtualQuery(reinterpret_cast<const void*>(rcx), &readable, sizeof(readable)) != sizeof(readable) ||
        readable.State != MEM_COMMIT || (readable.Protect & 0xFF) == PAGE_NOACCESS || (readable.Protect & PAGE_GUARD)) {
        return;
    }
    __try {
        put(line, " [rcx] 0x%llx bytes:", static_cast<unsigned long long>(rcx));
        for (int i = 0; i < 0x20; ++i) {
            put(line, " %02x", *reinterpret_cast<const unsigned char*>(rcx + i));
        }
        const std::uintptr_t vt = *reinterpret_cast<const std::uintptr_t*>(rcx);
        if (vt > 0x10000 && vt < 0x7FFFFFFFFFFF) {
            put(line, " [rcx] 0x%llx vt 0x%llx:", static_cast<unsigned long long>(rcx),
                         static_cast<unsigned long long>(vt));
            for (int i = 0; i < 24; ++i) {
                put(line, " +0x%02x=0x%llx", i * 8,
                             static_cast<unsigned long long>(
                                 *reinterpret_cast<const std::uintptr_t*>(vt + i * 8)));
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

bool in_image(const FaultImage& image, std::uintptr_t address) {
    return image.base && address >= image.base && address < image.base + image.size;
}

void place(Line& line, const FaultImage& image, std::uintptr_t address) {
    if (in_image(image, address)) {
        put(line, " image+0x%llx", static_cast<unsigned long long>(address - image.base));
        return;
    }
    HMODULE module = nullptr;
    char name[MAX_PATH] = {};
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<const char*>(address), &module) &&
        GetModuleFileNameA(module, name, sizeof(name))) {
        const char* file = std::strrchr(name, '\\');
        put(line, " %s+0x%llx", file ? file + 1 : name,
                     static_cast<unsigned long long>(address - reinterpret_cast<std::uintptr_t>(module)));
        return;
    }
    put(line, " 0x%llx", static_cast<unsigned long long>(address));
}

} // namespace

// Only recording; the exception goes on to whoever handles it. The layout read here is the x64 one the Microsoft
// C++ runtime passes: parameter 1 the thrown object, 2 its throw description, 3 the base the description's offsets
// count from.
void record_cpp_exception(const FaultImage& image, const _EXCEPTION_RECORD* record) {
    Line line;
    static volatile LONG seen = 0;
    if (InterlockedIncrement(&seen) > 32) {
        return;
    }
    put(line, "%s C++ exception thrown, thread %lu:", image.prefix, GetCurrentThreadId());
    __try {
        if (record->NumberParameters >= 4) {
            const auto object = static_cast<std::uintptr_t>(record->ExceptionInformation[1]);
            const auto throw_info = static_cast<std::uintptr_t>(record->ExceptionInformation[2]);
            const auto base = static_cast<std::uintptr_t>(record->ExceptionInformation[3]);
            bool is_std_exception = false;
            if (throw_info && base) {
                const auto types = base + *reinterpret_cast<const std::int32_t*>(throw_info + 12);
                const std::int32_t count = *reinterpret_cast<const std::int32_t*>(types);
                for (std::int32_t i = 0; i < count && i < 8; ++i) {
                    const auto type = base + *reinterpret_cast<const std::int32_t*>(types + 4 + 4 * i);
                    const char* name = reinterpret_cast<const char*>(base + *reinterpret_cast<const std::int32_t*>(type + 4) + 16);
                    put(line, " type %s", name);
                    if (std::strcmp(name, ".?AVexception@std@@") == 0) {
                        is_std_exception = true;
                    }
                    if (object && (std::strcmp(name, ".J") == 0 || std::strcmp(name, ".H") == 0 ||
                                   std::strcmp(name, ".K") == 0 || std::strcmp(name, ".I") == 0)) {
                        put(line, " value 0x%08lx", *reinterpret_cast<const unsigned long*>(object));
                    }
                }
            }
            if (is_std_exception && object) {
                const char* what = *reinterpret_cast<const char* const*>(object + 8);
                if (what) {
                    put(line, "; text \"%.200s\"", what);
                }
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        put(line, " (the throw description could not be read)");
    }
    void* frames[24] = {};
    const USHORT n = RtlCaptureStackBackTrace(0, 24, frames, nullptr);
    put(line, "; calls:");
    for (USHORT i = 0; i < n; ++i) {
        place(line, image, reinterpret_cast<std::uintptr_t>(frames[i]));
    }
    put(line, "\n");
    finish(line);
}

void report_exception(const FaultImage& image, _EXCEPTION_POINTERS* info) {
    Line line;
    const ULONG code = info->ExceptionRecord->ExceptionCode;
    const std::uintptr_t at = reinterpret_cast<std::uintptr_t>(info->ExceptionRecord->ExceptionAddress);
    const std::uintptr_t rip = info->ContextRecord->Rip;
    const std::uintptr_t data = info->ExceptionRecord->NumberParameters > 1
                                     ? static_cast<std::uintptr_t>(info->ExceptionRecord->ExceptionInformation[1])
                                     : 0;
    const unsigned long rw = info->ExceptionRecord->NumberParameters > 0
                                 ? static_cast<unsigned long>(info->ExceptionRecord->ExceptionInformation[0])
                                 : 0;
    put(line, "%s exception 0x%08lx", image.prefix, code);
    if (code == 0xC0000005) {
        put(line, " (%s at 0x%llx)", rw == 0 ? "read" : rw == 1 ? "write" : "exec", static_cast<unsigned long long>(data));
    }
    put(line, " at 0x%llx, instruction 0x%llx", static_cast<unsigned long long>(at), static_cast<unsigned long long>(rip));
    put(line, ", rcx 0x%llx rdx 0x%llx rsp 0x%llx [rsp] 0x%llx",
                 static_cast<unsigned long long>(info->ContextRecord->Rcx),
                 static_cast<unsigned long long>(info->ContextRecord->Rdx),
                 static_cast<unsigned long long>(info->ContextRecord->Rsp),
                 static_cast<unsigned long long>(*reinterpret_cast<const std::uintptr_t*>(info->ContextRecord->Rsp)));
    if (image.base) {
        if (in_image(image, rip)) {
            put(line, " (instruction image+0x%llx)", static_cast<unsigned long long>(rip - image.base));
        }
        if (in_image(image, data)) {
            put(line, " (data image+0x%llx)", static_cast<unsigned long long>(data - image.base));
        }
        const std::uintptr_t ret = *reinterpret_cast<const std::uintptr_t*>(info->ContextRecord->Rsp);
        if (in_image(image, ret)) {
            put(line, " (return image+0x%llx)", static_cast<unsigned long long>(ret - image.base));
        }
        // If rcx looks like a COM-ish object, dump its vtable pointer and first slots.
        dump_vtable(line, info->ContextRecord->Rcx);
    }
    put(line, "\n%s   [rsp] lies in:", image.prefix);
    place(line, image, *reinterpret_cast<const std::uintptr_t*>(info->ContextRecord->Rsp));
    // The stack words nearest the fault that point into a loaded library or the image. These are candidates for
    // the calls that led here, not an unwound chain: a word on the stack can be an old value.
    put(line, "\n%s   stack words pointing into code (candidates):", image.prefix);
    {
        const auto* stack = reinterpret_cast<const std::uintptr_t*>(info->ContextRecord->Rsp);
        int shown = 0;
        for (int i = 0; i < 64 && shown < 12; ++i) {
            HMODULE module = nullptr;
            const std::uintptr_t word = stack[i];
            if (in_image(image, word) || GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                                                GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                                            reinterpret_cast<const char*>(word), &module)) {
                put(line, " [rsp+0x%x]", i * 8);
                place(line, image, word);
                ++shown;
            }
        }
    }
    put(line, "\n");
    // Measurement: every general register at the fault, and for one that points at readable memory, what lies
    // there - as text when it starts with printable characters (a name), else its first four words. Shown in the
    // run's log only.
    {
        const CONTEXT& r = *info->ContextRecord;
        const struct { const char* name; DWORD64 value; } regs[] = {
            {"rax", r.Rax}, {"rbx", r.Rbx}, {"rcx", r.Rcx}, {"rdx", r.Rdx}, {"rsi", r.Rsi}, {"rdi", r.Rdi},
            {"rbp", r.Rbp}, {"r8", r.R8},   {"r9", r.R9},   {"r10", r.R10}, {"r11", r.R11}, {"r12", r.R12},
            {"r13", r.R13}, {"r14", r.R14}, {"r15", r.R15}};
        for (const auto& reg : regs) {
            put(line, "%s   %s 0x%llx", image.prefix, reg.name, static_cast<unsigned long long>(reg.value));
            MEMORY_BASIC_INFORMATION m{};
            const auto* p = reinterpret_cast<const unsigned char*>(reg.value);
            const bool readable =
                reg.value >= 0x10000 && VirtualQuery(p, &m, sizeof(m)) == sizeof(m) && m.State == MEM_COMMIT &&
                (m.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ |
                              PAGE_EXECUTE_READWRITE)) != 0 &&
                (m.Protect & PAGE_GUARD) == 0 &&
                reinterpret_cast<const unsigned char*>(m.BaseAddress) + m.RegionSize >= p + 32;
            if (readable) {
                int text = 0;
                while (text < 64 && p[text] >= 0x20 && p[text] < 0x7f &&
                       reinterpret_cast<const unsigned char*>(m.BaseAddress) + m.RegionSize > p + text + 1) {
                    ++text;
                }
                if (text >= 4) {
                    put(line, " -> text \"%.*s\"", text, reinterpret_cast<const char*>(p));
                } else {
                    const auto* q = reinterpret_cast<const unsigned long long*>(p);
                    put(line, " -> words 0x%llx 0x%llx 0x%llx 0x%llx", q[0], q[1], q[2], q[3]);
                }
                place(line, image, reg.value);
            }
            put(line, "\n");
        }
    }
    // Backtrace by unwinding the faulting context.
    {
        CONTEXT c = *info->ContextRecord;
        put(line, "%s unwind:", image.prefix);
        for (int i = 0; i < 12; ++i) {
            DWORD64 imgbase = 0;
            auto* fn = RtlLookupFunctionEntry(c.Rip, &imgbase, nullptr);
            if (!fn) {
                break;
            }
            void* handler = nullptr;
            DWORD64 est = 0;
            RtlVirtualUnwind(0, imgbase, c.Rip, fn, &c, &handler, &est, nullptr);
            if (image.base) {
                if (in_image(image, c.Rip)) {
                    put(line, " +0x%llx", static_cast<unsigned long long>(c.Rip - image.base));
                } else {
                    put(line, " [0x%llx]", static_cast<unsigned long long>(c.Rip));
                }
            }
            if (!c.Rip) {
                break;
            }
        }
        put(line, "\n");
    }
    finish(line);
}

} // namespace whiwhi::weave
