// xmem.dll implementation. See xmem.h.
//
// The console's memory library is Windows' own memory calls with the console's words on them (ExCorvus, 2026-12-03:
// "the console is windows"; "we need to teach it to use the correct xmem too"; "Straight into Windows"). Each call
// goes into the Windows call it is. What the library keeps is only what Windows has no word for:
//   - The program's page numbers. The program keeps a physical page's number in 21 bits; Windows has no such number.
//     Each page is a 64 KiB piece of a pagefile-backed section, the sections made 256 MiB at a time.
//   - The ranges pages are mapped into. A range for pages is a Windows placeholder reservation. Mapping a page splits a
//     64 KiB placeholder out of it and replaces that with a view of the page; unmapping turns the view back into a
//     placeholder and merges it with its free neighbours. Each page is its own view, so changing one page never
//     disturbs another. Kept with each range: the protection the program named for it, graphics bits included, which
//     desktop Windows has no place for (the Direct3D 12 library's view of the program's page table picks its ranges by
//     it).
// Placeholders, committed memory and XMemAlloc allocations are Windows' alone: no record of them is kept here, and
// VirtualFree and XMemVirtualQuery are Windows' answers for them. Nothing is counted inside a call (AGENTS.md rule 13).
//
// All of it lies below 1 TiB, where the Windows console's memory lies, and above 4 GiB, which stays for what has
// 32-bit addresses (below_the_line). Built 2026-12-01 15:16 (27e2d17), taken out after the driver timeout of 15:17
// (c13bc5f), and put back the same night: the timeout came from the graphics library, which took the program's memory
// over as kinds of memory the driver had not named for it and, when refused, gave the graphics card a second memory of
// its own each time (FINDINGS, "the second memory"). In that start no C++ exception was thrown and the program reached
// its first upscaler dispatch.
#include "xmem.h"
#include "own_log.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <dxgi1_4.h>
#include <psapi.h>

#include <atomic>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <map>
#include <vector>

namespace {

constexpr std::uint64_t kPage = WHIWHI_XMEM_PAGE_BYTES;
constexpr std::uint64_t kLargePage = 0x200000;
constexpr std::uint64_t kLargestRequest = 1ull << 46;
constexpr std::uint32_t kSlabPages = 4096;    // 256 MiB of physical pages per section
constexpr std::uint32_t kMaxPages = 0x1FFFFE; // an image keeps a page number in 21 bits, all ones meaning none
constexpr unsigned long kPageModes = MEM_LARGE_PAGES | MEM_PHYSICAL | MEM_4MB_PAGES;
constexpr unsigned kMaxNotes = 64;

// The Windows console's memory lies within 40 bits: its own ray-tracing library (the installation's
// XboxBvhBuilder.dll) refuses a destination address with more set ("D3D12 XDXR Error: DestAccelerationStructureData can
// not have more than 40b of address set", read in the library at +0xc9da) and threw at the port start of 2026-12-01
// 15:07, when Windows had placed the memory this library hands out about 2 TiB up. So every range, committed region
// and XMemAlloc allocation is asked of Windows below 1 TiB (ExCorvus, 2026-12-01: "build it"), with Windows' own
// address requirement; a resource placed at such an address has it as its graphics address (d3d12_xs.cpp, resource
// slot 11).
// And above 4 GiB: the lowest 4 GiB hold what has 32-bit addresses, the audio chip's heap (acp_hal.cpp, ApuCreateHeap,
// one stretch of 256 MiB below 4 GiB). Windows fills from the bottom, so with only the upper end given the program's
// memory took that region first: in the port start of 2026-12-01 21:58 the audio heap found no room and the program
// stopped (FINDINGS, "the audio heap's room").
constexpr std::uint64_t kLowestAddress = 1ull << 32;
constexpr std::uint64_t kHighestAddress = (1ull << 40) - 1;

void* below_the_line(std::uint64_t bytes, ULONG type, ULONG protect, std::uint64_t alignment) {
    MEM_ADDRESS_REQUIREMENTS requirements{};
    requirements.LowestStartingAddress = reinterpret_cast<void*>(kLowestAddress);
    requirements.HighestEndingAddress = reinterpret_cast<void*>(kHighestAddress);
    requirements.Alignment = alignment > kPage ? alignment : 0;
    MEM_EXTENDED_PARAMETER parameter{};
    parameter.Type = MemExtendedParameterAddressRequirements;
    parameter.Pointer = &requirements;
    return VirtualAlloc2(GetCurrentProcess(), nullptr, static_cast<SIZE_T>(bytes), type, protect, &parameter, 1);
}

struct PhysicalPage {
    bool allocated = false;
    bool dirty = false; // has been mapped since it last read as zero
    std::uint32_t views = 0;
};

// A range pages are mapped into.
struct PageRange {
    std::uint64_t base = 0;
    std::uint64_t bytes = 0;
    unsigned long protect = 0;                           // as the program named it, graphics bits included
    DWORD access = PAGE_NOACCESS;                        // the part of it Windows takes
    std::vector<std::uint32_t> page;                     // per 64 KiB step: the page mapped there, 0 = none
    std::map<std::uint64_t, std::uint64_t> placeholders; // first step -> one past the last, as Windows has them
};

struct State {
    SRWLOCK lock = SRWLOCK_INIT;
    std::vector<HANDLE> slabs;
    std::vector<void*> windows; // per slab: its whole memory mapped once, for writes by entry (whiwhi_xmem_write_pages)
    std::vector<PhysicalPage> pages; // index = page number - 1
    std::vector<std::uint32_t> free_pages;
    std::uint64_t handed_out = 0;    // pages the program holds (XMemGetWorkingSetStatistics: what the game uses)
    std::map<std::uint64_t, PageRange> ranges; // by base address
};

State& state() {
    static State s;
    return s;
}

struct Guard {
    Guard() { AcquireSRWLockExclusive(&state().lock); }
    ~Guard() { ReleaseSRWLockExclusive(&state().lock); }
};

std::atomic<unsigned> g_notes{0};

void note(const char* format, ...) {
    const unsigned n = g_notes.fetch_add(1);
    if (n >= kMaxNotes) {
        return;
    }
    char text[512];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    whiwhi::weave::log_line("[xmem] %s\n", text);
    if (n + 1 == kMaxNotes) {
        whiwhi::weave::log_line("[xmem] further notes are not printed\n");
    }
}

// WHIWHI_XMEM_TRACE=1 logs every XMemVirtualAlloc with its arguments (diagnostic boots), uncapped.
bool trace() {
    static const bool on = [] {
        char v[8] = {};
        const DWORD n = GetEnvironmentVariableA("WHIWHI_XMEM_TRACE", v, sizeof(v));
        return n > 0 && v[0] == '1';
    }();
    return on;
}

void tracef(const char* format, ...) {
    if (!trace()) {
        return;
    }
    char text[512];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    whiwhi::weave::log_line("[xmem] %s", text);
}

std::uint64_t round_up(std::uint64_t value, std::uint64_t to) {
    return (value + to - 1) & ~(to - 1);
}

std::uint64_t address_of(const void* pointer) {
    return static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(pointer));
}

void* pointer_of(std::uint64_t address) {
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(address));
}

// ---- Physical pages ---------------------------------------------------------------------------------------

HANDLE slab_of(std::uint32_t number) {
    return state().slabs[(number - 1) / kSlabPages];
}

std::uint64_t offset_of(std::uint32_t number) {
    return static_cast<std::uint64_t>((number - 1) % kSlabPages) * kPage;
}

bool page_of_entry(std::uint64_t entry, std::uint32_t& number) {
    if (entry == 0 || (entry & 0xF) != 0 || (entry >> 4) > state().pages.size()) {
        return false;
    }
    number = static_cast<std::uint32_t>(entry >> 4);
    return true;
}

bool add_slab() {
    State& s = state();
    if (s.pages.size() + kSlabPages > kMaxPages) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return false;
    }
    const std::uint64_t bytes = kSlabPages * kPage;
    const HANDLE section = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE,
                                              static_cast<DWORD>(bytes >> 32), static_cast<DWORD>(bytes), nullptr);
    if (!section) {
        return false;
    }
    const auto first = static_cast<std::uint32_t>(s.pages.size() + 1);
    s.slabs.push_back(section);
    s.pages.resize(s.pages.size() + kSlabPages);
    for (std::uint32_t i = kSlabPages; i-- > 0;) {
        s.free_pages.push_back(first + i); // the lowest number is handed out first
    }
    return true;
}

// Under the lock: where a page's own memory can be written, through its slab's window (mapped on first use).
unsigned char* page_memory(std::uint32_t number) {
    State& s = state();
    const std::size_t slab = (number - 1) / kSlabPages;
    if (s.windows.size() < s.slabs.size()) {
        s.windows.resize(s.slabs.size(), nullptr);
    }
    if (!s.windows[slab]) {
        s.windows[slab] = MapViewOfFile(s.slabs[slab], FILE_MAP_WRITE, 0, 0, static_cast<SIZE_T>(kSlabPages) * kPage);
        if (!s.windows[slab]) {
            return nullptr;
        }
    }
    return static_cast<unsigned char*>(s.windows[slab]) + offset_of(number);
}

bool zero_page(std::uint32_t number) {
    const std::uint64_t offset = offset_of(number);
    void* view = MapViewOfFile(slab_of(number), FILE_MAP_WRITE, static_cast<DWORD>(offset >> 32),
                               static_cast<DWORD>(offset), kPage);
    if (!view) {
        return false;
    }
    std::memset(view, 0, kPage);
    UnmapViewOfFile(view);
    return true;
}

void view_gone(std::uint32_t number) {
    State& s = state();
    PhysicalPage& page = s.pages[number - 1];
    --page.views;
    if (page.views == 0 && !page.allocated) {
        s.free_pages.push_back(number);
    }
}

int allocate_pages(unsigned long long* count, unsigned long long* entries) {
    State& s = state();
    if (!count || (*count != 0 && !entries)) {
        note("XMemAllocatePhysicalPages was given no place for its result");
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    const std::uint64_t wanted = *count;
    if (wanted > kMaxPages) {
        *count = 0;
        note("XMemAllocatePhysicalPages was asked for %llu pages, more than can be named", wanted);
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return 0;
    }
    while (s.free_pages.size() < wanted) {
        if (!add_slab()) {
            const DWORD error = GetLastError();
            *count = 0;
            note("XMemAllocatePhysicalPages: Windows has no memory for %llu more pages (error %lu)",
                 wanted - s.free_pages.size(), error);
            SetLastError(error);
            return 0;
        }
    }
    for (std::uint64_t i = 0; i < wanted; ++i) {
        const std::uint32_t number = s.free_pages.back();
        PhysicalPage& page = s.pages[number - 1];
        if (page.dirty && !zero_page(number)) {
            const DWORD error = GetLastError();
            for (std::uint64_t k = i; k-- > 0;) {
                const auto taken = static_cast<std::uint32_t>(entries[k] >> 4);
                s.pages[taken - 1].allocated = false;
                s.free_pages.push_back(taken);
            }
            *count = 0;
            note("XMemAllocatePhysicalPages: a page could not be cleared (error %lu)", error);
            SetLastError(error);
            return 0;
        }
        s.free_pages.pop_back();
        page.dirty = false;
        page.allocated = true;
        entries[i] = static_cast<std::uint64_t>(number) << 4;
    }
    s.handed_out += wanted;
    return 1;
}

int free_pages(unsigned long long count, const unsigned long long* entries) {
    State& s = state();
    if (count != 0 && !entries) {
        note("XMemFreePhysicalPages was given no entries");
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    std::uint64_t unknown = 0;
    for (std::uint64_t i = 0; i < count; ++i) {
        std::uint32_t number = 0;
        if (!page_of_entry(entries[i], number) || !s.pages[number - 1].allocated) {
            ++unknown;
            continue;
        }
        PhysicalPage& page = s.pages[number - 1];
        page.allocated = false;
        --s.handed_out;
        if (page.views == 0) {
            s.free_pages.push_back(number);
        }
    }
    if (unknown) {
        note("XMemFreePhysicalPages: %llu of %llu entries name no allocated page", unknown, count);
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    return 1;
}

// ---- Ranges for pages ---------------------------------------------------------------------------------------

// Under the lock.
PageRange* find_range(std::uint64_t address) {
    auto& ranges = state().ranges;
    auto it = ranges.upper_bound(address);
    if (it == ranges.begin()) {
        return nullptr;
    }
    --it;
    return address - it->second.base < it->second.bytes ? &it->second : nullptr;
}

// Under the lock. Windows just handed out [base, base + bytes), so a range on record that overlaps it describes
// memory that is gone.
void drop_stale_ranges(std::uint64_t base, std::uint64_t bytes) {
    State& s = state();
    auto it = s.ranges.lower_bound(base);
    if (it != s.ranges.begin()) {
        auto before = std::prev(it);
        if (before->second.base + before->second.bytes > base) {
            it = before;
        }
    }
    while (it != s.ranges.end() && it->second.base < base + bytes) {
        note("the record of the range for pages at 0x%llx was out of date and is dropped", it->second.base);
        it = s.ranges.erase(it);
    }
}

// The low byte of the image's protection is the processor's access. PAGE_NOCACHE and PAGE_WRITECOMBINE next to it
// say how the processor writes the memory; Windows takes them as they are, for committed memory and for mapped
// pages (measured on the user's PC, 2026-11-26). The graphics bits above them are refused by desktop Windows
// ("not supported"); for a range for pages they are kept with the range.
bool access_of(unsigned long protect, DWORD& access) {
    switch (protect & 0xFF) {
    case PAGE_NOACCESS:
        access = PAGE_NOACCESS;
        return true;
    case PAGE_READONLY:
    case PAGE_READWRITE:
        access = (protect & 0xFF) | (protect & (PAGE_NOCACHE | PAGE_WRITECOMBINE));
        return true;
    default:
        return false;
    }
}

void* refuse_virtual_alloc(DWORD error, const char* why, void* address, unsigned long long size, unsigned long type,
                           unsigned long attributes, unsigned long protect) {
    note("XMemVirtualAlloc(address %p, size 0x%llx, type 0x%lx, attributes 0x%lx, protect 0x%lx) %s (error %lu)",
         address, size, type, attributes, protect, why, error);
    SetLastError(error);
    return nullptr;
}

void* virtual_alloc(void* address, unsigned long long size, unsigned long type, unsigned long attributes,
                    unsigned long protect) {
    const unsigned long mode = type & kPageModes;
    const unsigned long what = type & ~kPageModes;
    const std::uint64_t at = address_of(address);
    DWORD access = 0;
    if (size == 0 || size > kLargestRequest) {
        return refuse_virtual_alloc(ERROR_INVALID_PARAMETER, "has a size that cannot be given", address, size, type,
                                    attributes, protect);
    }
    if (!access_of(protect, access)) {
        return refuse_virtual_alloc(ERROR_NOT_SUPPORTED, "asks for an access that is not answered", address, size,
                                    type, attributes, protect);
    }

    // A placeholder range: Windows' own, which the program splits and replaces itself.
    if (!address && mode == 0 && what == (MEM_RESERVE | MEM_RESERVE_PLACEHOLDER)) {
        void* base = below_the_line(round_up(size, kPage), MEM_RESERVE | MEM_RESERVE_PLACEHOLDER, PAGE_NOACCESS, 0);
        if (!base) {
            return refuse_virtual_alloc(GetLastError(), "could not be reserved", address, size, type, attributes,
                                        protect);
        }
        return base;
    }

    // A range for pages: a Windows placeholder that the pages' views replace step by step.
    const bool pages = !address && mode == MEM_64K_PAGES && what == MEM_RESERVE;
    const bool replace = address && mode == MEM_64K_PAGES && what == (MEM_RESERVE | MEM_REPLACE_PLACEHOLDER);
    if (pages || replace) {
        const std::uint64_t bytes = round_up(size, kPage);
        std::uint64_t base = at;
        if (pages) {
            void* reserved = below_the_line(bytes, MEM_RESERVE | MEM_RESERVE_PLACEHOLDER, PAGE_NOACCESS, 0);
            if (!reserved) {
                return refuse_virtual_alloc(GetLastError(), "could not be reserved", address, size, type, attributes,
                                            protect);
            }
            base = address_of(reserved);
        }
        Guard guard;
        if (pages) {
            drop_stale_ranges(base, bytes);
        } else {
            // Windows says whether the address is exactly one placeholder of that size; one that is already a range
            // for pages is not a placeholder any more.
            MEMORY_BASIC_INFORMATION info{};
            if ((at % kPage) != 0 || find_range(at) || !VirtualQuery(address, &info, sizeof(info)) ||
                info.State != MEM_RESERVE || info.AllocationBase != address || info.RegionSize != bytes) {
                return refuse_virtual_alloc(ERROR_INVALID_ADDRESS, "does not name exactly one placeholder", address,
                                            size, type, attributes, protect);
            }
        }
        PageRange& range = state().ranges[base];
        range = PageRange{};
        range.base = base;
        range.bytes = bytes;
        range.protect = protect;
        range.access = access;
        range.page.assign(bytes / kPage, 0);
        range.placeholders[0] = bytes / kPage;
        return pointer_of(base);
    }

    // Committed memory: Windows' own.
    if (!address && (mode == MEM_64K_PAGES || mode == MEM_LARGE_PAGES) &&
        (what == MEM_COMMIT || what == (MEM_RESERVE | MEM_COMMIT))) {
        const std::uint64_t alignment = mode == MEM_LARGE_PAGES ? kLargePage : kPage;
        void* base = below_the_line(round_up(size, alignment), MEM_RESERVE | MEM_COMMIT, access, alignment);
        if (!base) {
            return refuse_virtual_alloc(GetLastError(), "could not be committed", address, size, type, attributes,
                                        protect);
        }
        return base;
    }

    return refuse_virtual_alloc(ERROR_NOT_SUPPORTED, "is a combination that is not answered", address, size, type,
                                attributes, protect);
}

// ---- Mapping pages (under the lock) -------------------------------------------------------------------------

void merge_placeholders(PageRange& range, std::uint64_t step) {
    auto it = range.placeholders.find(step);
    if (it == range.placeholders.end()) {
        return;
    }
    std::uint64_t first = it->first;
    std::uint64_t last = it->second;
    auto from = it;
    auto to = std::next(it);
    if (it != range.placeholders.begin() && std::prev(it)->second == first) {
        from = std::prev(it);
        first = from->first;
    }
    if (to != range.placeholders.end() && to->first == last) {
        last = to->second;
        ++to;
    }
    if (std::next(from) == to) {
        return; // no free neighbour
    }
    if (!VirtualFree(pointer_of(range.base + first * kPage), (last - first) * kPage,
                     MEM_RELEASE | MEM_COALESCE_PLACEHOLDERS)) {
        note("placeholders at 0x%llx could not be merged (error %lu)", range.base + first * kPage, GetLastError());
        return;
    }
    range.placeholders.erase(from, to);
    range.placeholders[first] = last;
}

bool unmap_step(PageRange& range, std::uint64_t step, bool merge) {
    void* at = pointer_of(range.base + step * kPage);
    if (!UnmapViewOfFile2(GetCurrentProcess(), at, MEM_PRESERVE_PLACEHOLDER)) {
        note("the page at %p could not be unmapped (error %lu)", at, GetLastError());
        return false;
    }
    const std::uint32_t number = range.page[step];
    range.page[step] = 0;
    view_gone(number);
    range.placeholders[step] = step + 1;
    if (merge) {
        merge_placeholders(range, step);
    }
    return true;
}

bool map_step(PageRange& range, std::uint64_t step, std::uint32_t number) {
    State& s = state();
    void* at = pointer_of(range.base + step * kPage);
    auto it = range.placeholders.upper_bound(step);
    if (it == range.placeholders.begin() || std::prev(it)->second <= step) {
        note("no placeholder is on record for %p", at);
        return false;
    }
    --it;
    const std::uint64_t first = it->first;
    const std::uint64_t last = it->second;
    if (last - first > 1) {
        if (!VirtualFree(at, kPage, MEM_RELEASE | MEM_PRESERVE_PLACEHOLDER)) {
            note("the placeholder at %p could not be split (error %lu)", at, GetLastError());
            return false;
        }
        range.placeholders.erase(it);
        if (step > first) {
            range.placeholders[first] = step;
        }
        range.placeholders[step] = step + 1;
        if (step + 1 < last) {
            range.placeholders[step + 1] = last;
        }
    }
    if (!MapViewOfFile3(slab_of(number), GetCurrentProcess(), at, offset_of(number), kPage, MEM_REPLACE_PLACEHOLDER,
                        range.access, nullptr, 0)) {
        note("a page could not be mapped at %p (error %lu)", at, GetLastError());
        merge_placeholders(range, step);
        return false;
    }
    range.placeholders.erase(step);
    range.page[step] = number;
    PhysicalPage& page = s.pages[number - 1];
    ++page.views;
    page.dirty = true;
    return true;
}

// Makes one 64 KiB step show the given page (0 = nothing).
bool set_step(PageRange& range, std::uint64_t step, std::uint32_t number) {
    const std::uint32_t current = range.page[step];
    if (current == number) {
        return true;
    }
    if (current && !unmap_step(range, step, number == 0)) {
        return false;
    }
    return number == 0 || map_step(range, step, number);
}

bool entry_is_mappable(std::uint64_t entry) {
    std::uint32_t number = 0;
    return entry == 0 || (page_of_entry(entry, number) && state().pages[number - 1].allocated);
}

void* map_pages(void* address, unsigned long long count, const unsigned long long* entries) {
    const std::uint64_t at = address_of(address);
    // The run may cross from one range for pages into the next one that lies directly behind it (an image maps
    // one run over two neighbouring pieces of a split placeholder range); every step must be in such a range.
    bool inside = (at % kPage) == 0;
    for (std::uint64_t i = 0; inside && i < count;) {
        const PageRange* range = find_range(at + i * kPage);
        if (!range) {
            inside = false;
            break;
        }
        i += (range->base + range->bytes - (at + i * kPage)) / kPage;
    }
    if (!inside) {
        note("XMemMapPhysicalPages(address %p, %llu pages) is not inside ranges for pages", address, count);
        SetLastError(ERROR_INVALID_ADDRESS);
        return nullptr;
    }
    for (std::uint64_t i = 0; entries && i < count; ++i) {
        if (!entry_is_mappable(entries[i])) {
            note("XMemMapPhysicalPages(address %p): entry %llu (0x%llx) names no allocated page", address, i,
                 entries[i]);
            SetLastError(ERROR_INVALID_PARAMETER);
            return nullptr;
        }
    }
    for (std::uint64_t i = 0; i < count; ++i) {
        const std::uint64_t step_at = at + i * kPage;
        PageRange* range = find_range(step_at);
        const auto number = static_cast<std::uint32_t>(entries ? entries[i] >> 4 : 0);
        if (!set_step(*range, (step_at - range->base) / kPage, number)) {
            return nullptr;
        }
    }
    return address;
}

int map_pages_scatter(void* const* addresses, unsigned long long count, const unsigned long long* entries) {
    if (count != 0 && !addresses) {
        note("XMemMapPhysicalPagesScatter was given no addresses");
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    for (std::uint64_t i = 0; i < count; ++i) {
        const std::uint64_t at = address_of(addresses[i]);
        const PageRange* range = (at % kPage) == 0 ? find_range(at) : nullptr;
        if (!range) {
            note("XMemMapPhysicalPagesScatter: address %llu (%p) is not in a range for pages", i, addresses[i]);
            SetLastError(ERROR_INVALID_ADDRESS);
            return 0;
        }
        if (entries && !entry_is_mappable(entries[i])) {
            note("XMemMapPhysicalPagesScatter: entry %llu (0x%llx) names no allocated page", i, entries[i]);
            SetLastError(ERROR_INVALID_PARAMETER);
            return 0;
        }
    }
    for (std::uint64_t i = 0; i < count; ++i) {
        const std::uint64_t at = address_of(addresses[i]);
        PageRange* range = find_range(at);
        const auto number = static_cast<std::uint32_t>(entries ? entries[i] >> 4 : 0);
        if (!set_step(*range, (at - range->base) / kPage, number)) {
            return 0;
        }
    }
    return 1;
}

// ---- XMemAlloc: Windows' committed memory -------------------------------------------------------------------

void* heap_alloc(unsigned long long size) {
    if (size > kLargestRequest) {
        note("XMemAlloc was asked for 0x%llx bytes", size);
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return nullptr;
    }
    void* base = below_the_line(round_up(size ? size : 1, 0x1000), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE, 0);
    if (!base) {
        const DWORD error = GetLastError();
        note("XMemAlloc: Windows has no memory for 0x%llx bytes below 1 TiB (error %lu)", size, error);
        SetLastError(error);
    }
    return base;
}

void heap_free(void* pointer) {
    if (!pointer) {
        return;
    }
    {
        Guard guard;
        if (find_range(address_of(pointer))) {
            note("XMemFree(%p) names a range for pages; it is released through VirtualFree", pointer);
            return;
        }
    }
    if (!VirtualFree(pointer, 0, MEM_RELEASE)) {
        note("XMemFree(%p): Windows did not release it (error %lu)", pointer, GetLastError());
    }
}

// ---- VirtualFree --------------------------------------------------------------------------------------------

// Under the lock.
int release_range(PageRange& range) {
    bool ok = true;
    for (std::uint64_t step = 0; step < range.page.size(); ++step) {
        if (!range.page[step]) {
            continue;
        }
        if (UnmapViewOfFile2(GetCurrentProcess(), pointer_of(range.base + step * kPage), 0)) {
            view_gone(range.page[step]);
        } else {
            ok = false;
        }
    }
    for (const auto& extent : range.placeholders) {
        if (!VirtualFree(pointer_of(range.base + extent.first * kPage), 0, MEM_RELEASE)) {
            ok = false;
        }
    }
    const std::uint64_t base = range.base;
    if (!ok) {
        note("the range for pages at 0x%llx was not released completely (error %lu)", base, GetLastError());
    }
    state().ranges.erase(base);
    return ok ? 1 : 0;
}

int virtual_free(void* address, unsigned long long size, unsigned long type) {
    const std::uint64_t at = address_of(address);
    {
        Guard guard;
        if (PageRange* range = find_range(at)) {
            if (type == MEM_RELEASE && at == range->base && (size == 0 || size == range->bytes)) {
                return release_range(*range);
            }
            note("VirtualFree(address %p, size 0x%llx, type 0x%lx) inside a range for pages is not answered", address,
                 size, type);
            SetLastError(ERROR_INVALID_ADDRESS);
            return 0;
        }
    }
    // The image releases what XMemVirtualAlloc gave it with that allocation's size, where Windows wants 0 (measured:
    // Windows refuses that call, error 87). Windows says whether the size is the whole allocation.
    if (type == MEM_RELEASE && size != 0) {
        MEMORY_BASIC_INFORMATION info{};
        if (VirtualQuery(address, &info, sizeof(info)) && info.AllocationBase == address &&
            info.BaseAddress == address) {
            const std::uint64_t whole = info.RegionSize;
            if (size == whole || round_up(size, kPage) == whole || round_up(size, kLargePage) == whole) {
                return VirtualFree(address, 0, MEM_RELEASE);
            }
        }
    }
    // Splits and merges of the image's own placeholders, decommits, and everything else: Windows judges.
    return VirtualFree(address, size, type);
}

} // namespace

// ---- Exports ----------------------------------------------------------------------------------------------
// No exception may leave the library: the caller is an image that was not built with this compiler's runtime.

extern "C" {

void* XMemVirtualAlloc(void* address, unsigned long long size, unsigned long type, unsigned long attributes,
                       unsigned long protect) {
    tracef("XMemVirtualAlloc(address 0x%llx, size 0x%llx, type 0x%lx, attr 0x%lx, protect 0x%lx)\n",
           static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(address)), size, type, attributes,
           protect);
    try {
        void* r = virtual_alloc(address, size, type, attributes, protect);
        tracef("  -> 0x%llx\n", static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(r)));
        return r;
    } catch (...) {
        return refuse_virtual_alloc(ERROR_NOT_ENOUGH_MEMORY, "ran out of memory for its record", address, size, type,
                                    attributes, protect);
    }
}

int XMemAllocatePhysicalPages(unsigned long flags, unsigned long long* count, unsigned long long* entries) {
    (void)flags;
    Guard guard;
    try {
        return allocate_pages(count, entries);
    } catch (...) {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return 0;
    }
}

int XMemFreePhysicalPages(unsigned long long count, const unsigned long long* entries) {
    Guard guard;
    try {
        return free_pages(count, entries);
    } catch (...) {
        return 0;
    }
}

void* XMemMapPhysicalPages(void* address, unsigned long long count, const unsigned long long* entries) {
    Guard guard;
    try {
        return map_pages(address, count, entries);
    } catch (...) {
        return nullptr;
    }
}

int XMemMapPhysicalPagesScatter(void* const* addresses, unsigned long long count, const unsigned long long* entries) {
    Guard guard;
    try {
        return map_pages_scatter(addresses, count, entries);
    } catch (...) {
        return 0;
    }
}

// The image's allocation routines, when it has given them (whiwhi_xmem_set_allocation_hooks). They are called
// with no lock of this library held, because they come back in through XMemAllocDefault / XMemFreeDefault.
std::atomic<WhiwhiXmemAllocRoutine> g_alloc_routine{nullptr};
std::atomic<WhiwhiXmemFreeRoutine> g_free_routine{nullptr};

void* XMemAllocDefault(unsigned long long size, unsigned long long attributes) {
    (void)attributes;
    try {
        return heap_alloc(size);
    } catch (...) {
        return nullptr;
    }
}

void XMemFreeDefault(void* pointer, unsigned long long attributes) {
    (void)attributes;
    try {
        heap_free(pointer);
    } catch (...) {
    }
}

void* XMemAlloc(unsigned long long size, unsigned long long attributes) {
    if (const WhiwhiXmemAllocRoutine routine = g_alloc_routine.load()) {
        return routine(size, attributes);
    }
    return XMemAllocDefault(size, attributes);
}

void XMemFree(void* pointer, unsigned long long attributes) {
    if (const WhiwhiXmemFreeRoutine routine = g_free_routine.load()) {
        routine(pointer, attributes);
        return;
    }
    XMemFreeDefault(pointer, attributes);
}

void whiwhi_xmem_set_allocation_hooks(WhiwhiXmemAllocRoutine alloc, WhiwhiXmemFreeRoutine free_routine) {
    // Both or neither: an allocation made by the image's routine has to be freed by the image's routine.
    if (!alloc || !free_routine) {
        alloc = nullptr;
        free_routine = nullptr;
    }
    g_alloc_routine.store(alloc);
    g_free_routine.store(free_routine);
}

}  // extern "C"

namespace {

// The graphics card's memory as Windows gives it to this process: the card's own (local) memory budget Windows sets
// for the process and what the process uses of it now (IDXGIAdapter3::QueryVideoMemoryInfo, Windows' own dxgi.dll), of
// the hardware adapter with the most memory of its own. The adapter is found once and kept.
bool card_memory(std::uint64_t& budget, std::uint64_t& used) {
    static IDXGIAdapter3* const adapter = []() -> IDXGIAdapter3* {
        const HMODULE dxgi = LoadLibraryExW(L"dxgi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!dxgi) {
            return nullptr;
        }
        using Create = HRESULT(WINAPI*)(REFIID, void**);
        const auto create = reinterpret_cast<Create>(GetProcAddress(dxgi, "CreateDXGIFactory1"));
        IDXGIFactory1* factory = nullptr;
        if (!create || FAILED(create(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&factory))) || !factory) {
            return nullptr;
        }
        IDXGIAdapter3* best = nullptr;
        SIZE_T most = 0;
        IDXGIAdapter1* one = nullptr;
        for (UINT i = 0; factory->EnumAdapters1(i, &one) != DXGI_ERROR_NOT_FOUND; ++i) {
            DXGI_ADAPTER_DESC1 desc{};
            IDXGIAdapter3* three = nullptr;
            if (SUCCEEDED(one->GetDesc1(&desc)) && !(desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) &&
                desc.DedicatedVideoMemory > most &&
                SUCCEEDED(one->QueryInterface(__uuidof(IDXGIAdapter3), reinterpret_cast<void**>(&three)))) {
                if (best) {
                    best->Release();
                }
                best = three;
                most = desc.DedicatedVideoMemory;
            }
            one->Release();
        }
        factory->Release();
        return best;
    }();
    if (!adapter) {
        return false;
    }
    DXGI_QUERY_VIDEO_MEMORY_INFO info{};
    if (FAILED(adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info))) {
        return false;
    }
    budget = info.Budget;
    used = info.CurrentUsage;
    return true;
}

std::atomic<bool> g_working_set_said{false};
std::atomic<bool> g_tools_said{false};

}  // namespace

extern "C" {

// The block is the game's and the tools' share (ExCorvus, 2026-12-03: "game limit, game used, tools limit, tools
// used"), four 64-bit byte counts in that order; nothing is written past them. Mapped against this PC (ExCorvus: "map
// it against my hardware, so it can use all of the ram and the vram if it needs"), each count its own number of this
// PC:
//   game limit:  the RAM the game can have: what it holds and Windows' free physical memory;
//   game used:   the RAM the game holds: this process's own committed memory (Windows: private usage) and the
//                program's physical pages handed out (Windows sections, not counted as private);
//   tools limit: the card's own memory Windows gives the process (its local budget);
//   tools used:  what the process uses of the card's own memory now.
// The partition flags are not read: the four numbers are written whichever partitions are asked for.
int XMemGetWorkingSetStatistics(unsigned long flags, void* statistics) {
    try {
        if (!statistics) {
            return 0;
        }
        PROCESS_MEMORY_COUNTERS_EX process{};
        process.cb = sizeof(process);
        MEMORYSTATUSEX machine{};
        machine.dwLength = sizeof(machine);
        if (!GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&process),
                                  sizeof(process)) ||
            !GlobalMemoryStatusEx(&machine)) {
            return 0;
        }
        std::uint64_t pages = 0;
        {
            Guard guard;
            pages = state().handed_out;
        }
        std::uint64_t card_budget = 0;
        std::uint64_t card_used = 0;
        const bool card = card_memory(card_budget, card_used);
        const std::uint64_t game_used = process.PrivateUsage + pages * kPage;
        const std::uint64_t game_limit = game_used + machine.ullAvailPhys;
        auto* q = static_cast<unsigned long long*>(statistics);
        q[0] = game_limit;
        q[1] = game_used;
        q[2] = card_budget;
        q[3] = card_used;
        if (!g_working_set_said.exchange(true)) {
            note("XMemGetWorkingSetStatistics (flags 0x%lx): game limit %llu, game used %llu (this PC's RAM), tools limit "
                 "%llu, tools used %llu (the card's own memory, %s)",
                 flags, game_limit, game_used, card_budget, card_used,
                 card ? "as Windows gives it" : "Windows gave no answer");
        }
        return 1;
    } catch (...) {
        return 0;
    }
}

// Yes only when it is true (ExCorvus, 2026-12-03: "tools memory answer true must be true"): the tools memory is the
// card's own memory, as in the working-set block's tools pair, and it is there when Windows gives the process more of
// it than the process uses now.
int XMemIsToolsMemAvailable(void) {
    std::uint64_t tools_limit = 0;
    std::uint64_t tools_used = 0;
    const bool card = card_memory(tools_limit, tools_used);
    const int available = card && tools_limit > tools_used ? 1 : 0;
    if (!g_tools_said.exchange(true)) {
        note("XMemIsToolsMemAvailable: %s - the card's own memory (%s): tools limit %llu, tools used %llu",
             available ? "yes" : "no", card ? "as Windows gives it" : "Windows gave no answer", tools_limit,
             tools_used);
    }
    return available;
}

int XMemTransferMemory(unsigned long kind, unsigned long long bytes) {
    note("XMemTransferMemory kind %lu, %llu bytes: nothing to move on a PC, answered success", kind, bytes);
    return 1;
}

unsigned long long XMemVirtualQuery(const void* address, void* buffer, unsigned long long length) {
    return VirtualQuery(address, static_cast<PMEMORY_BASIC_INFORMATION>(buffer), static_cast<SIZE_T>(length));
}

int __stdcall whiwhi_xmem_virtual_free(void* address, unsigned long long size, unsigned long type) {
    try {
        return virtual_free(address, size, type);
    } catch (...) {
        return 0;
    }
}

unsigned long long whiwhi_xmem_page_ranges(WhiwhiXmemPageRange* out, unsigned long long capacity) {
    Guard guard;
    unsigned long long i = 0;
    for (const auto& item : state().ranges) {
        if (out && i < capacity) {
            out[i].base = pointer_of(item.second.base);
            out[i].bytes = item.second.bytes;
            out[i].protect = item.second.protect;
        }
        ++i;
    }
    return i;
}

int __stdcall whiwhi_xmem_write_pages(const unsigned long long* entries, unsigned long long place, const void* bytes,
                                      unsigned long long count) {
    if (!entries || (count && !bytes) || place >= kPage) {
        return 0;
    }
    if (count == 0) {
        return 1;
    }
    const std::uint64_t pages = (place + count + kPage - 1) / kPage;
    std::vector<unsigned char*> memory(static_cast<std::size_t>(pages), nullptr);
    {
        Guard guard;
        State& s = state();
        for (std::uint64_t i = 0; i < pages; ++i) {
            std::uint32_t number = 0;
            if (!page_of_entry(entries[i], number) ||
                (!s.pages[number - 1].allocated && s.pages[number - 1].views == 0)) {
                note("a write by page-table entries: entry %llu (0x%llx) names no page that is handed out; nothing "
                     "written",
                     i, entries[i]);
                return 0;
            }
            memory[static_cast<std::size_t>(i)] = page_memory(number);
            if (!memory[static_cast<std::size_t>(i)]) {
                note("a write by page-table entries: Windows gave no view of the page's memory (error %lu)",
                     GetLastError());
                return 0;
            }
        }
        for (std::uint64_t i = 0; i < pages; ++i) {
            std::uint32_t number = 0;
            page_of_entry(entries[i], number);
            s.pages[number - 1].dirty = true;
        }
    }
    const auto* from = static_cast<const unsigned char*>(bytes);
    unsigned long long left = count;
    for (std::uint64_t i = 0; i < pages; ++i) {
        const unsigned long long start = i == 0 ? place : 0;
        const unsigned long long n = left < kPage - start ? left : kPage - start;
        std::memcpy(memory[static_cast<std::size_t>(i)] + start, from, static_cast<std::size_t>(n));
        from += n;
        left -= n;
    }
    return 1;
}

int __stdcall whiwhi_xmem_page_memory(const unsigned long long* entries, unsigned long long count, void** memory) {
    if (!entries || !memory) {
        return 0;
    }
    Guard guard;
    State& s = state();
    for (unsigned long long i = 0; i < count; ++i) {
        std::uint32_t number = 0;
        if (!page_of_entry(entries[i], number) || (!s.pages[number - 1].allocated && s.pages[number - 1].views == 0)) {
            note("pages for a reader: entry %llu (0x%llx) names no page that is handed out", i, entries[i]);
            return 0;
        }
        memory[i] = page_memory(number);
        if (!memory[i]) {
            note("pages for a reader: Windows gave no view of the page's memory (error %lu)", GetLastError());
            return 0;
        }
    }
    for (unsigned long long i = 0; i < count; ++i) {
        std::uint32_t number = 0;
        page_of_entry(entries[i], number);
        s.pages[number - 1].dirty = true;
    }
    return 1;
}

} // extern "C"
