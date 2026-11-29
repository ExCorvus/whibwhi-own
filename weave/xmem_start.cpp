// The memory library's start-up moment. Windows runs it when the library is connected to a process: before the
// program's first instruction when the program is the process's own program, because the program names this
// library in its import table.
//
// The program is known by what it exports: the table of its two allocation routines (__XMemAllocationHooks__),
// which a program made for the Windows console hands to this library. For such a program two things are attached
// here: the fault report (fault_report.cpp), because nothing else in the process writes down where the program
// stops, and the weave's own answers (own_process.cpp). The report only writes; every exception goes on to
// whoever handles it, and the process ends the way the program and Windows decide.
//
// In any other process - the boot tool, which places the program itself and writes the report itself, a test, a
// helper - nothing is attached.
#include "console.hpp"
#include "fault_report.hpp"
#include "own_process.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <cstdio>
#include <mutex>
#include <set>
#include <utility>

namespace {

std::mutex g_lock;
whiwhi::weave::FaultImage g_image;

double process_seconds() {
    FILETIME created{}, exited{}, kernel{}, user{}, now{};
    if (!GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user)) {
        return 0.0;
    }
    GetSystemTimeAsFileTime(&now);
    const auto ticks = [](const FILETIME& t) {
        return (static_cast<unsigned long long>(t.dwHighDateTime) << 32) | t.dwLowDateTime;
    };
    return static_cast<double>(ticks(now) - ticks(created)) / 1e7;
}

LONG WINAPI on_exception(EXCEPTION_POINTERS* info) {
    const ULONG code = info->ExceptionRecord->ExceptionCode;
    if (code == 0xE06D7363) {
        std::lock_guard<std::mutex> lock(g_lock);
        whiwhi::weave::record_cpp_exception(g_image, info->ExceptionRecord);
        return EXCEPTION_CONTINUE_SEARCH;
    }
    // The exceptions that end or mark a run: breakpoint, access violation, in-page error, stack overflow, heap
    // corruption, fail fast. Each place is written once; the program may handle some of them itself and go on.
    const bool interesting = code == 0x80000003 || code == 0xC0000005 || code == 0xC0000006 || code == 0xC00000FD ||
                             code == 0xC0000374 || code == 0xC0000409;
    if (!interesting) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    std::lock_guard<std::mutex> lock(g_lock);
    static std::set<std::pair<unsigned long, std::uintptr_t>> seen;
    if (seen.size() >= 64 || !seen.insert(std::make_pair(code, static_cast<std::uintptr_t>(info->ContextRecord->Rip))).second) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    std::fprintf(stderr, "%s at %.3f s of the process, on thread %lu:\n", g_image.prefix, process_seconds(),
                 GetCurrentThreadId());
    whiwhi::weave::report_exception(g_image, info);
    return EXCEPTION_CONTINUE_SEARCH;
}

void attach() {
    const HMODULE program = GetModuleHandleW(nullptr);
    if (!whiwhi::weave::find_image_export(program, "__XMemAllocationHooks__")) {
        return;
    }
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(program);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(reinterpret_cast<const unsigned char*>(program) + dos->e_lfanew);
    g_image.base = reinterpret_cast<std::uintptr_t>(program);
    g_image.size = nt->OptionalHeader.SizeOfImage;
    g_image.prefix = "[fault]";
    AddVectoredExceptionHandler(1, &on_exception);
    char path[MAX_PATH * 2] = "?";
    GetModuleFileNameA(program, path, sizeof(path));
    std::fprintf(stderr, "[fault] the fault report is attached; this process's own program: %s\n", path);
    std::fflush(stderr);
    whiwhi::weave::attach_to_own_program();
}

} // namespace

BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        attach();
    }
    return TRUE;
}
