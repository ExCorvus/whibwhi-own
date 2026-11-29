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
// Measurement (measuring runs only, WHIWHI_MEASURE=1): what the functions on the way to an access fault inside
// the image were working on. Seeds are the registers at the fault, the registers each calling function kept
// (from the unwind), and an address a register's text spells out (the image names some of its own things by
// the text of their address). From a seed, what looks like an object (its first word points into the image: a
// method table) is shown with its first words, and the objects its words point at are followed, three steps
// deep. Read only, into the run's log only; nothing is kept and nothing of it goes anywhere else.
std::size_t readable_bytes(std::uintptr_t address) {
    if (address < 0x10000 || (address & 7) != 0) {
        return 0;
    }
    MEMORY_BASIC_INFORMATION m{};
    if (VirtualQuery(reinterpret_cast<const void*>(address), &m, sizeof(m)) != sizeof(m) || m.State != MEM_COMMIT ||
        (m.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE)) == 0 ||
        (m.Protect & PAGE_GUARD) != 0) {
        return 0;
    }
    return reinterpret_cast<std::uintptr_t>(m.BaseAddress) + m.RegionSize - address;
}

void objects_on_the_way(Line& line, const FaultImage& image, const CONTEXT& at_fault) {
    struct Entry {
        std::uintptr_t address;
        int depth;
        int from;         // index of the entry it was found in, -1 for a seed
        unsigned offset;  // where in that entry
        char seed[56];
    };
    static Entry entries[400];
    int count = 0;
    ULONG_PTR stack_low = 0, stack_high = 0;
    GetCurrentThreadStackLimits(&stack_low, &stack_high);
    const auto known = [&](std::uintptr_t address) {
        for (int i = 0; i < count; ++i) {
            if (entries[i].address == address) {
                return true;
            }
        }
        return false;
    };
    const auto add = [&](std::uintptr_t address, int depth, int from, unsigned offset, const char* seed) {
        if (count >= 400 || known(address) || in_image(image, address) ||
            (address >= stack_low && address < stack_high) || readable_bytes(address) < 64) {
            return;
        }
        Entry& e = entries[count++];
        e.address = address;
        e.depth = depth;
        e.from = from;
        e.offset = offset;
        std::snprintf(e.seed, sizeof(e.seed), "%s", seed ? seed : "");
    };
    {
        const struct { const char* name; DWORD64 value; } regs[] = {
            {"rax", at_fault.Rax}, {"rbx", at_fault.Rbx}, {"rcx", at_fault.Rcx}, {"rdx", at_fault.Rdx},
            {"rsi", at_fault.Rsi}, {"rdi", at_fault.Rdi}, {"rbp", at_fault.Rbp}, {"r8", at_fault.R8},
            {"r9", at_fault.R9},   {"r10", at_fault.R10}, {"r11", at_fault.R11}, {"r12", at_fault.R12},
            {"r13", at_fault.R13}, {"r14", at_fault.R14}, {"r15", at_fault.R15}};
        for (const auto& reg : regs) {
            char seed[56];
            std::snprintf(seed, sizeof(seed), "%s at the fault", reg.name);
            add(reg.value, 0, -1, 0, seed);
            // A text of sixteen hexadecimal digits: the address it spells out.
            const auto* p = reinterpret_cast<const unsigned char*>(reg.value);
            if (reg.value >= 0x10000 && (reg.value >= stack_low && reg.value < stack_high ? stack_high - reg.value
                                                                                         : readable_bytes(reg.value & ~7ull)) >= 24) {
                std::uintptr_t spelled = 0;
                int digits = 0;
                for (; digits < 16; ++digits) {
                    const unsigned char ch = p[digits];
                    const int v = ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'A' && ch <= 'F' ? ch - 'A' + 10
                                : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : -1;
                    if (v < 0) {
                        break;
                    }
                    spelled = spelled << 4 | static_cast<unsigned>(v);
                }
                if (digits == 16 && p[16] == 0) {
                    std::snprintf(seed, sizeof(seed), "the address the text at %s spells", reg.name);
                    add(spelled, 0, -1, 0, seed);
                }
            }
        }
        CONTEXT c = at_fault;
        for (int i = 0; i < 12; ++i) {
            DWORD64 imgbase = 0;
            auto* fn = RtlLookupFunctionEntry(c.Rip, &imgbase, nullptr);
            if (!fn) {
                break;
            }
            void* handler = nullptr;
            DWORD64 est = 0;
            RtlVirtualUnwind(0, imgbase, c.Rip, fn, &c, &handler, &est, nullptr);
            if (!c.Rip) {
                break;
            }
            put(line, "%s   the function returned to at ", image.prefix);
            if (in_image(image, c.Rip)) {
                put(line, "image+0x%llx", static_cast<unsigned long long>(c.Rip - image.base));
            } else {
                put(line, "0x%llx", static_cast<unsigned long long>(c.Rip));
            }
            put(line, " kept: rbx 0x%llx rsi 0x%llx rdi 0x%llx rbp 0x%llx r12 0x%llx r13 0x%llx r14 0x%llx r15 0x%llx\n",
                c.Rbx, c.Rsi, c.Rdi, c.Rbp, c.R12, c.R13, c.R14, c.R15);
            const struct { const char* name; DWORD64 value; } kept[] = {
                {"rbx", c.Rbx}, {"rsi", c.Rsi}, {"rdi", c.Rdi}, {"rbp", c.Rbp},
                {"r12", c.R12}, {"r13", c.R13}, {"r14", c.R14}, {"r15", c.R15}};
            for (const auto& reg : kept) {
                char seed[56];
                if (in_image(image, c.Rip)) {
                    std::snprintf(seed, sizeof(seed), "%s kept by image+0x%llx", reg.name,
                                  static_cast<unsigned long long>(c.Rip - image.base));
                } else {
                    std::snprintf(seed, sizeof(seed), "%s kept by a caller", reg.name);
                }
                add(reg.value, 0, -1, 0, seed);
            }
        }
    }
    int plain = 0;
    for (int i = 0; i < count; ++i) {
        const Entry e = entries[i];
        const std::size_t room = readable_bytes(e.address);
        const auto* words = reinterpret_cast<const std::uintptr_t*>(e.address);
        const bool object = in_image(image, words[0]);
        if (!object && (e.depth > 1 || ++plain > 90)) {
            continue;
        }
        const int shown = static_cast<int>((room / 8 < (object ? 48u : 10u)) ? room / 8 : (object ? 48u : 10u));
        put(line, "%s   %s %d at 0x%llx (", image.prefix, object ? "object" : "memory", i,
            static_cast<unsigned long long>(e.address));
        if (e.from < 0) {
            put(line, "%s", e.seed);
        } else {
            put(line, "word +0x%x of %d", e.offset, e.from);
        }
        put(line, "):");
        for (int w = 0; w < shown; ++w) {
            if (in_image(image, words[w])) {
                put(line, " image+0x%llx", static_cast<unsigned long long>(words[w] - image.base));
            } else {
                put(line, " 0x%llx", static_cast<unsigned long long>(words[w]));
            }
        }
        put(line, "\n");
        if (object && e.depth < 3) {
            for (int w = 1; w < shown; ++w) {
                add(words[w], e.depth + 1, i, static_cast<unsigned>(w * 8), nullptr);
            }
        }
    }
    put(line, "%s   (%d places looked at on the way to the fault; read only)\n", image.prefix, count);
}

// One place followed deeper (measuring runs): the user interface's host movie at the fault image+0x161b994. Read
// in the image: the step that faults reads through the parent's value holder (r13); that holder belongs to the
// root node of a movie's owner (fn 0x124a200 keeps the root node at owner+0x88, the node names its holder at
// +0x30, and fn 0x124a340 takes the movie from owner+0xc0). The holder's +0x30 was seen to name the owner (a
// leftover, not a designed link), so the owner is taken only when its root node names this very holder. From the
// movie, what its words point at is followed three steps, each place shown with its words and the texts in them.
// Read only, into the run's log only.
void host_movie_look(Line& line, const FaultImage& image, const CONTEXT& at_fault) {
    struct Entry {
        std::uintptr_t address;
        int depth;
        int from;
        unsigned offset;
        const char* name;
    };
    static Entry entries[240];
    int count = 0;
    ULONG_PTR stack_low = 0, stack_high = 0;
    GetCurrentThreadStackLimits(&stack_low, &stack_high);
    const auto word_at = [&](std::uintptr_t address, std::uintptr_t* value) {
        if (readable_bytes(address) < 8) {
            return false;
        }
        *value = *reinterpret_cast<const std::uintptr_t*>(address);
        return true;
    };
    const auto add = [&](std::uintptr_t address, int depth, int from, unsigned offset, const char* name) {
        if (count >= 240 || in_image(image, address) || (address >= stack_low && address < stack_high) ||
            readable_bytes(address) < 64) {
            return;
        }
        for (int i = 0; i < count; ++i) {
            if (entries[i].address == address) {
                return;
            }
        }
        entries[count++] = Entry{address, depth, from, offset, name};
    };
    const std::uintptr_t holder = at_fault.R13;
    std::uintptr_t owner = 0, node = 0, node_holder = 0, movie = 0;
    const bool linked = word_at(holder + 0x30, &owner) && word_at(owner + 0x88, &node) &&
                        word_at(node + 0x30, &node_holder) && node_holder == holder;
    put(line, "%s   deeper: the holder read through 0x%llx, its owner 0x%llx (%s)\n", image.prefix,
        static_cast<unsigned long long>(holder), static_cast<unsigned long long>(owner),
        linked ? "the owner's root node names this holder" : "NOT confirmed by the owner's root node: not followed");
    if (!linked || !word_at(owner + 0xc0, &movie)) {
        return;
    }
    put(line, "%s   deeper: the owner's movie 0x%llx\n", image.prefix, static_cast<unsigned long long>(movie));
    add(movie, 0, -1, 0, "the owner's movie");
    std::uintptr_t other = 0;
    if (word_at(owner + 0xb0, &other)) {
        add(other, 1, -1, 0, "owner +0xb0");
    }
    if (word_at(owner + 0xb8, &other)) {
        add(other, 1, -1, 0, "owner +0xb8");
    }
    if (word_at(owner + 0xf0, &other)) {
        add(other, 1, -1, 0, "owner +0xf0");
    }
    int plain = 0;
    for (int i = 0; i < count; ++i) {
        const Entry e = entries[i];
        const std::size_t room = readable_bytes(e.address);
        const auto* words = reinterpret_cast<const std::uintptr_t*>(e.address);
        const bool object = in_image(image, words[0]);
        if (!object && (e.depth > 2 || ++plain > 70)) {
            continue;
        }
        const unsigned want = !object ? 16u : e.depth == 0 ? 128u : 64u;
        const int shown = static_cast<int>(room / 8 < want ? room / 8 : want);
        put(line, "%s   deeper %d at 0x%llx (", image.prefix, i, static_cast<unsigned long long>(e.address));
        if (e.from < 0) {
            put(line, "%s", e.name);
        } else {
            put(line, "word +0x%x of deeper %d", e.offset, e.from);
        }
        put(line, "), %s:\n", object ? "an object" : "memory");
        for (int w = 0; w < shown; w += 8) {
            put(line, "%s     d%d +0x%03x:", image.prefix, i, static_cast<unsigned>(w * 8));
            for (int k = w; k < shown && k < w + 8; ++k) {
                if (in_image(image, words[k])) {
                    put(line, " image+0x%llx", static_cast<unsigned long long>(words[k] - image.base));
                } else {
                    put(line, " 0x%llx", static_cast<unsigned long long>(words[k]));
                }
            }
            put(line, "\n");
        }
        const auto* bytes = reinterpret_cast<const unsigned char*>(e.address);
        const int byte_count = shown * 8;
        int texts = 0;
        for (int b = 0; b < byte_count && texts < 8;) {
            int end = b, letters = 0;
            while (end < byte_count && bytes[end] >= 0x20 && bytes[end] < 0x7f) {
                const unsigned char ch = bytes[end];
                letters += (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ? 1 : 0;
                ++end;
            }
            if (end - b >= 5 && letters >= 3) {
                char text[100];
                const int n = end - b < 96 ? end - b : 96;
                std::memcpy(text, bytes + b, static_cast<std::size_t>(n));
                text[n] = 0;
                put(line, "%s     d%d text +0x%x: \"%s\"\n", image.prefix, i, static_cast<unsigned>(b), text);
                ++texts;
            }
            b = end > b ? end : b + 1;
        }
        if (e.depth < 3) {
            for (int w = object ? 1 : 0; w < shown; ++w) {
                add(words[w], e.depth + 1, i, static_cast<unsigned>(w * 8), nullptr);
            }
        }
    }
    put(line, "%s   (deeper: %d places from the movie; read only)\n", image.prefix, count);
}

// Which user-interface movies there are at that fault, and which are made ready (measuring runs). Read in the
// image: the movies' store is the object at image+0xab42f70; fn 0x1722fb0 -> fn 0x3b530 finds a movie's record by
// its number: records at [store+0x38], each of [store+0x40] bytes, with one "in use" bit per number in the map at
// [store+0x60]. In a record, +8 is the movie's definition (there once the movie was placed), +0x10 the number of
// the one thing it depends on (its texture set), +0x14 the name it was placed under (empty until then). For the
// texture set the same kind of look is tried on the object at image+0xab42e88, TAKEN to keep its records the same
// way (not read): its lines say so. Read only, into the run's log only.
void movies_look(Line& line, const FaultImage& image) {
    const auto word_at = [&](std::uintptr_t address, std::uintptr_t* value) {
        if (readable_bytes(address) < 8) {
            return false;
        }
        *value = *reinterpret_cast<const std::uintptr_t*>(address);
        return true;
    };
    struct Store {
        std::uintptr_t records = 0, map = 0;
        unsigned size = 0;
        bool known = false;
    };
    const auto store_at = [&](std::uintptr_t object) {
        Store s;
        std::uintptr_t size_word = 0;
        s.known = word_at(object + 0x38, &s.records) && word_at(object + 0x40, &size_word) &&
                  word_at(object + 0x60, &s.map);
        s.size = static_cast<unsigned>(size_word & 0xffffffffu);
        s.known = s.known && s.records && s.map && s.size >= 0x20 && s.size <= 0x1000;
        return s;
    };
    const auto record_of = [&](const Store& s, unsigned number, bool* in_use) -> std::uintptr_t {
        *in_use = false;
        const std::uintptr_t map_byte = s.map + number / 8;
        if (!s.known || readable_bytes(map_byte & ~static_cast<std::uintptr_t>(7)) < 8) {
            return 0;
        }
        *in_use = ((*reinterpret_cast<const unsigned char*>(map_byte)) >> (number & 7)) & 1;
        const std::uintptr_t record = s.records + static_cast<std::uintptr_t>(number) * s.size;
        return readable_bytes(record) >= s.size ? record : 0;
    };
    const Store movies = store_at(image.base + 0xab42f70);
    const Store sets = store_at(image.base + 0xab42e88);
    put(line, "%s   movies: the store at image+0xab42f70: %s, records of %u bytes; the texture sets' object at "
              "image+0xab42e88 read the same way (taken, not read): %s, records of %u bytes\n",
        image.prefix, movies.known ? "read" : "NOT readable as expected", movies.size,
        sets.known ? "readable" : "not readable that way", sets.size);
    if (!movies.known) {
        return;
    }
    int in_use_count = 0, placed = 0;
    for (unsigned number = 0; number < 1024; ++number) {
        bool in_use = false;
        const std::uintptr_t record = record_of(movies, number, &in_use);
        if (!record) {
            put(line, "%s   movies: the look ends at number %u (its map byte or its record cannot be read)\n",
                image.prefix, number);
            break;
        }
        if (!in_use) {
            continue;
        }
        ++in_use_count;
        std::uintptr_t first = 0, definition = 0;
        word_at(record, &first);
        word_at(record + 8, &definition);
        const unsigned depends = *reinterpret_cast<const unsigned*>(record + 0x10);
        char name[100] = {};
        const char* text = reinterpret_cast<const char*>(record + 0x14);
        std::size_t n = 0;
        while (n + 1 < sizeof(name) && 0x14 + n < movies.size && text[n] >= 0x20 && text[n] < 0x7f) {
            name[n] = text[n];
            ++n;
        }
        if (definition) {
            ++placed;
        }
        put(line, "%s   movie %u: first word 0x%llx, definition %s, placed under \"%s\", depends on number 0x%x",
            image.prefix, number, static_cast<unsigned long long>(first), definition ? "there" : "NOT there", name,
            depends);
        bool set_in_use = false;
        const unsigned set_number = depends & 0x3fffff;
        const std::uintptr_t set = (depends != 0xffffffffu && set_number != 0x3fffff)
                                       ? record_of(sets, set_number, &set_in_use)
                                       : 0;
        if (set) {
            std::uintptr_t w[4] = {};
            for (int i = 0; i < 4; ++i) {
                word_at(set + i * 8, &w[i]);
            }
            put(line, "; that texture set's record (taken): %s, words 0x%llx 0x%llx 0x%llx 0x%llx",
                set_in_use ? "in use" : "NOT in use", static_cast<unsigned long long>(w[0]),
                static_cast<unsigned long long>(w[1]), static_cast<unsigned long long>(w[2]),
                static_cast<unsigned long long>(w[3]));
        }
        put(line, "\n");
    }
    put(line, "%s   (movies: %d in use, %d with a definition; read only)\n", image.prefix, in_use_count, placed);
}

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
    if (code == 0xC0000005 && image.base && in_image(image, rip)) {
        static LONG looked = 0;
        char measure[8] = {};
        if (GetEnvironmentVariableA("WHIWHI_MEASURE", measure, sizeof(measure)) == 1 && measure[0] == '1' &&
            InterlockedIncrement(&looked) <= 2) {
            objects_on_the_way(line, image, *info->ContextRecord);
            if (rip - image.base == 0x161b994) {
                host_movie_look(line, image, *info->ContextRecord);
                movies_look(line, image);
            }
        }
    }
    finish(line);
}

} // namespace whiwhi::weave
