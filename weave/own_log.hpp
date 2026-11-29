// One line of the weave's log, written with one write to the process's standard error handle, which is asked for
// at each write.
//
// Why not the C runtime's error stream here: every weave library carries its own C runtime, and a C runtime looks
// for the standard error handle once, when it starts. A program started by itself (a double click) has none at
// that moment. The memory library's start-up gives the process a log file as its standard error handle
// (xmem_start.cpp), but its own C runtime has already started and would not see it. So the files of the memory
// library write this way; libraries that start later find the handle through their C runtime.
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstdarg>
#include <cstddef>
#include <cstdio>

namespace whiwhi::weave {

inline void log_write(const char* text, std::size_t count) {
    const HANDLE out = GetStdHandle(STD_ERROR_HANDLE);
    if (!out || out == INVALID_HANDLE_VALUE || !text || !count) {
        return;
    }
    DWORD written = 0;
    WriteFile(out, text, static_cast<DWORD>(count), &written, nullptr);
}

inline void log_line(const char* format, ...) {
    char text[2048];
    va_list args;
    va_start(args, format);
    int n = std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    if (n < 0) {
        return;
    }
    if (static_cast<std::size_t>(n) >= sizeof(text)) {
        n = static_cast<int>(sizeof(text)) - 1;
        text[n - 1] = '\n';
    }
    log_write(text, static_cast<std::size_t>(n));
}

} // namespace whiwhi::weave
