// Implementation of our XCRDAPI.dll. See xcrdapi.h and docs/console-libs/xcrdapi-dstorage.md.
//
// DStorageGetFactory answers with OUR factory object in the console vtable layout (the image asks for the
// console IID and calls +0x20 OpenFile, +0x28 CreateStatusArray, +0x40 SetStagingBufferSize and +0x50
// CreateQueue; the PC factory ends at +0x38 with CreateQueue at +0x18, so a forwarded PC pointer would be
// undefined behaviour). Our queue carries each request out when it arrives, straight into the request's
// destination address in the image's own memory: a plain read, or a read whose bytes are one zlib stream and
// are decoded on the way (inflate.cpp). A request it cannot carry out is logged in full and reported as a
// failure through the next status entry; nothing is reported as done that was not done. No staging buffer, no
// GPU resource, no copy of the file on disk.
//
// Every object logs its first calls to stderr with the "[xcrdapi]" prefix. Unknown vtable slots log their
// offset once and answer E_NOTIMPL. Paths are logged and mapped onto the read-only game folder
// (WHIWHI_GAME_DIR, else the folder of the process's own program file).
#include "xcrdapi.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <ioringapi.h>
#include <intrin.h>

#include "inflate.hpp"

#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace {

std::mutex g_log;

void logf(const char* format, ...) {
    // One line, one write: every weave library has its own error stream, and a line written in two pieces could
    // be cut by another library's line.
    char text[2048];
    int used = std::snprintf(text, sizeof(text), "[xcrdapi] ");
    va_list ap;
    va_start(ap, format);
    const int n = std::vsnprintf(text + used, sizeof(text) - used, format, ap);
    va_end(ap);
    used = n < 0 ? used : (n < static_cast<int>(sizeof(text)) - used ? used + n : static_cast<int>(sizeof(text)) - 1);
    std::lock_guard<std::mutex> lock(g_log);
    std::fwrite(text, 1, static_cast<std::size_t>(used), stderr);
    std::fflush(stderr);
}

// The factory IID the retail image passes (measured at its call site). The console interface is the one publicly
// documented as IDStorageFactoryX (Microsoft Game Development Kit, dstorage_xs.h).
const GUID kConsoleFactoryIid = {0x62959d11, 0xd45f, 0x4884, {0xa0, 0xa3, 0xf7, 0x86, 0x2e, 0xa2, 0x43, 0xae}};
const GUID kPcFactoryIid = {0x6924ea0c, 0xc3cd, 0x4826, {0xb1, 0x0a, 0xf6, 0x4f, 0x4e, 0xd9, 0x27, 0xc1}};
const GUID kIUnknownIid = {0x00000000, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};

bool same_iid(const GUID* a, const GUID* b) {
    return a && b && IsEqualGUID(*a, *b) != FALSE;
}

std::wstring game_folder() {
    wchar_t buf[MAX_PATH] = {};
    if (GetEnvironmentVariableW(L"WHIWHI_GAME_DIR", buf, MAX_PATH) > 0) {
        return buf;
    }
    // The installation is where the program itself is: the folder of the process's own program file. (The boot
    // tool, which is a tool beside the program, names the folder through the variable above.)
    wchar_t self[MAX_PATH * 4] = {};
    const DWORD n = GetModuleFileNameW(nullptr, self, static_cast<DWORD>(sizeof(self) / sizeof(self[0])));
    std::wstring folder(self, n);
    const std::size_t slash = folder.find_last_of(L"\\/");
    return slash == std::wstring::npos ? folder : folder.substr(0, slash);
}

bool path_exists(const wchar_t* p) {
    return p && GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES;
}

// Maps a console-style path onto the read-only game folder. The raw path is logged; the candidates are tried
// in order and the first that exists wins.
std::wstring map_path(const wchar_t* raw, bool& existed) {
    existed = false;
    if (!raw) {
        return std::wstring();
    }
    std::wstring s = raw;
    std::wstring folder = game_folder();
    // The console mounts the package as drive G: (the image asks for "G:\<file>").
    if ((s.size() >= 3) && (s[0] == L'G' || s[0] == L'g') && s[1] == L':' && (s[2] == L'\\' || s[2] == L'/')) {
        std::wstring mapped = folder + L"\\" + s.substr(3);
        for (wchar_t& c : mapped) {
            if (c == L'/') {
                c = L'\\';
            }
        }
        existed = path_exists(mapped.c_str());
        return mapped;
    }
    if (path_exists(s.c_str())) {
        existed = true;
        return s;
    }
    std::wstring stripped = s;
    const std::size_t colon = s.find(L":/");
    if (colon != std::wstring::npos) {
        stripped = s.substr(colon + 2);
    }
    for (wchar_t& c : stripped) {
        if (c == L'/') {
            c = L'\\';
        }
    }
    std::wstring candidate = folder + L"\\" + stripped;
    if (path_exists(candidate.c_str())) {
        existed = true;
        return candidate;
    }
    candidate = folder + L"\\" + s;
    if (path_exists(candidate.c_str())) {
        existed = true;
        return candidate;
    }
    return folder + L"\\" + stripped;  // best guess; the open will fail and be logged
}

// ---- COM objects ----------------------------------------------------------------------------------------

struct Com {
    void** vt;  // must be first: the COM vtable pointer is the object's first field
    std::atomic<long> refs{1};
};

template <typename T>
long qi_impl(T* self, const GUID* riid, void** pp, const GUID* own1, const GUID* own2) {
    if (!riid || !pp) {
        return 0x80004003L;  // E_POINTER
    }
    if (same_iid(riid, &kIUnknownIid) || (own1 && same_iid(riid, own1)) || (own2 && same_iid(riid, own2))) {
        *pp = self;
        self->com.refs.fetch_add(1);
        return 0;
    }
    *pp = nullptr;
    return 0x80004002L;  // E_NOINTERFACE
}

template <typename T>
unsigned long addref_impl(T* self) {
    return static_cast<unsigned long>(self->com.refs.fetch_add(1) + 1);
}

// ---- factory --------------------------------------------------------------------------------------------

struct Factory {
    Com com;
};

struct File {
    Com com;
    HANDLE handle = nullptr;
    std::wstring path;  // the file on the PC, for the log only
};

// A measuring run (WHIWHI_MEASURE=1, scripts\run_program.ps1 -Measure): which file the program reads from, and how
// much, written at every power of two of a file's reads. In the order of the log this shows when the program starts
// on a file (its videos, its sound). Counts only.
bool measuring() {
    static const bool on = [] {
        char v[8] = {};
        return GetEnvironmentVariableA("WHIWHI_MEASURE", v, sizeof(v)) > 0 && v[0] == '1';
    }();
    return on;
}

// A request's options in the words of Microsoft's public documentation of DSTORAGE_REQUEST_OPTIONS (dstorage_xs.h,
// docs.xbox.com): bit 0 ZlibDecompress; bits 1-4 BcpackMode (1 BC1 ... 5 BC5, 6 BC6H, 7 BC7); bits 5-20 SwizzleMode;
// bit 21 DestinationIsPhysicalPages; bit 22 SourceType (1 memory); bit 23 SourceIsPhysicalPages.
std::string options_in_words(unsigned long long options) {
    static const char* const kBc[] = {"none", "BC1", "BC2", "BC3", "BC4", "BC5", "BC6H", "BC7"};
    std::string words = (options & 1) ? "zlib" : "no zlib";
    const unsigned bcpack = static_cast<unsigned>((options >> 1) & 0xF);
    if (bcpack) {
        char part[48];
        std::snprintf(part, sizeof(part), ", BCPack %s (mode %u)", bcpack < 8 ? kBc[bcpack] : "of an unknown mode", bcpack);
        words += part;
    }
    const unsigned swizzle = static_cast<unsigned>((options >> 5) & 0xFFFF);
    if (swizzle) {
        char part[40];
        std::snprintf(part, sizeof(part), ", swizzle mode %u", swizzle);
        words += part;
    }
    if (options & (1ull << 21)) {
        words += ", into physical pages";
    }
    if (options & (1ull << 22)) {
        words += ", from memory";
    }
    if (options & (1ull << 23)) {
        words += ", from physical pages";
    }
    return words;
}

// The video archive (ExCorvus, 2026-12-01: "the intro video isn't a file. it is the shader"): every read the program
// asks of this library from movies.rpf is written down, the first eight and then at every power of two, with its size
// and its place in the file, whether or not it is carried out after. Counts only. The program's plain Windows reads of
// the archive do not pass through this library.
void note_video_archive(const File* file, unsigned long long number, unsigned long bytes, unsigned long long offset) {
    const wchar_t* name = wcsrchr(file->path.c_str(), L'\\');
    name = name ? name + 1 : file->path.c_str();
    if (_wcsicmp(name, L"movies.rpf") != 0) {
        return;
    }
    static std::atomic<unsigned long long> reads{0}, total{0};
    const unsigned long long n = ++reads;
    const unsigned long long b = (total += bytes);
    if (n <= 8 || (n & (n - 1)) == 0) {
        logf("the video archive: request #%llu asks %lu bytes at %llu of movies.rpf (%llu read(s) of it asked so far, %llu "
             "bytes)\n",
             number, bytes, offset, n, b);
    }
}

constexpr long kPending = static_cast<long>(0x8000000AL);  // E_PENDING: no result yet

struct StatusEntry {
    std::atomic<long> result{kPending};
    std::atomic<bool> complete{false};
};

struct StatusArray {
    Com com;
    unsigned long capacity = 0;
    StatusEntry* entries = nullptr;
};

// One entry the queue holds until it is submitted: a request (its 64 bytes copied, as the program may reuse its own
// at once) or a status write.
struct Held {
    bool status = false;
    bool given = false;  // a request: the program handed one (a null request fails when its turn comes)
    unsigned char request[0x40] = {};
    unsigned long long number = 0;
    StatusArray* array = nullptr;
    unsigned long index = 0;
};

struct Queue {
    Com com;
    unsigned long long capacity = 0;
    unsigned long priority = 0;
    std::atomic<unsigned long long> enqueued{0};
    std::atomic<unsigned long long> carried_out{0};
    std::atomic<unsigned long long> not_carried_out{0};
    // The entries held since the last submission, in the order they came, and how many Enqueue calls filled them
    // (more than half the capacity submits on its own). Under `lock`, which also keeps one submission at a time.
    std::mutex lock;
    std::vector<Held> held;
    unsigned long long since_submit = 0;
    // Windows' I/O ring of this queue, made at its first submission (null: not made, or Windows has none).
    HIORING ring = nullptr;
    bool ring_tried = false;
    // The first failure since the last status entry was written (0 = none).
    long first_failure = 0;
};

// The objects this library has handed out and not yet released, so that a pointer found in a request or an
// argument is used as one of them only when it is one.
std::mutex g_objects_lock;
std::set<const void*> g_files;
std::set<const void*> g_status_arrays;

void remember_object(std::set<const void*>& set, const void* object) {
    std::lock_guard<std::mutex> lock(g_objects_lock);
    set.insert(object);
}
void forget_object(std::set<const void*>& set, const void* object) {
    std::lock_guard<std::mutex> lock(g_objects_lock);
    set.erase(object);
}
bool is_object(const std::set<const void*>& set, const void* object) {
    std::lock_guard<std::mutex> lock(g_objects_lock);
    return set.count(object) != 0;
}

// The name of one of this library's open files, for the log ("not one of this library's files" for anything else).
const wchar_t* file_name(const File* file) {
    if (!file || !is_object(g_files, file)) {
        return L"not one of this library's files";
    }
    const wchar_t* name = wcsrchr(file->path.c_str(), L'\\');
    return name ? name + 1 : file->path.c_str();
}

File* make_file(HANDLE h, const std::wstring& path);
StatusArray* make_status_array(unsigned long capacity);
Queue* make_queue(const unsigned char* desc);

// Console factory vtable: 0-2 IUnknown, +0x18 (unused, logged), +0x20 OpenFile, +0x28 CreateStatusArray,
// +0x30/+0x38 (unused, logged), +0x40 SetStagingBufferSize, +0x48 (unused), +0x50 CreateQueue.
long __stdcall f_qi(Factory* self, const GUID* riid, void** pp) {
    return qi_impl(self, riid, pp, &kConsoleFactoryIid, &kPcFactoryIid);
}
unsigned long __stdcall f_addref(Factory* self) {
    return addref_impl(self);
}
unsigned long __stdcall f_release(Factory* self) {
    const long r = self->com.refs.fetch_sub(1) - 1;
    if (r == 0) {
        delete self;
    }
    return static_cast<unsigned long>(r);
}
long __stdcall f_unused(Factory* self, void*, void*, void*, void*) {
    static std::once_flag once;
    std::call_once(once, [] { logf("factory: an unobserved vtable slot was called (answered E_NOTIMPL)\n"); });
    (void)self;
    return 0x80004001L;
}
long __stdcall f_openfile(Factory* self, const wchar_t* path, const GUID* riid, void** out) {
    (void)self;
    static std::atomic<int> shown{0};
    if (!out) {
        return 0x80004003L;
    }
    *out = nullptr;
    if (!path || !riid) {
        return 0x80004003L;
    }
    bool existed = false;
    const std::wstring mapped = map_path(path, existed);
    // Every file the program opens is named (up to 64; until 2026-12-01 only the first five, so that a read turned
    // down from a later file could not be told by its file).
    if (shown.fetch_add(1) < 64) {
        logf("OpenFile: \"%ls\" -> \"%ls\" (%s)\n", path, mapped.c_str(), existed ? "found" : "NOT found");
    }
    HANDLE h = CreateFileW(mapped.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        if (shown.load() <= 64) {
            logf("OpenFile: CreateFileW failed, error %lu\n", GetLastError());
        }
        return 0x80004005L;  // E_FAIL
    }
    *out = make_file(h, mapped);
    return 0;
}
long __stdcall f_createstatusarray(Factory* self, unsigned long capacity, const wchar_t* name, const GUID* riid,
                                   void** out) {
    (void)self;
    (void)name;
    if (!out) {
        return 0x80004003L;
    }
    *out = make_status_array(capacity);
    static std::once_flag once;
    std::call_once(once, [capacity] { logf("CreateStatusArray: capacity %lu (an entry has no result until the queue writes it)\n", capacity); });
    (void)riid;
    return 0;
}
long __stdcall f_setstaging(Factory* self, unsigned long long bytes) {
    (void)self;
    static std::once_flag once;
    std::call_once(once, [bytes] {
        logf("SetStagingBufferSize: %llu bytes - no staging buffer on a PC (reads go straight into the "
             "destination); answered success\n",
             bytes);
    });
    return 0;
}
long __stdcall f_createqueue(Factory* self, const unsigned char* desc, const GUID* riid, void** out) {
    (void)self;
    (void)riid;
    if (!out || !desc) {
        return 0x80004003L;
    }
    *out = make_queue(desc);
    return 0;
}

void** factory_vtable() {
    static void* vt[] = {reinterpret_cast<void*>(&f_qi),
                         reinterpret_cast<void*>(&f_addref),
                         reinterpret_cast<void*>(&f_release),
                         reinterpret_cast<void*>(&f_unused),   // +0x18
                         reinterpret_cast<void*>(&f_openfile),  // +0x20
                         reinterpret_cast<void*>(&f_createstatusarray),  // +0x28
                         reinterpret_cast<void*>(&f_unused),   // +0x30
                         reinterpret_cast<void*>(&f_unused),   // +0x38
                         reinterpret_cast<void*>(&f_setstaging),         // +0x40
                         reinterpret_cast<void*>(&f_unused),   // +0x48
                         reinterpret_cast<void*>(&f_createqueue)};       // +0x50
    return vt;
}

Factory* make_factory() {
    auto* f = new Factory{};
    f->com.vt = factory_vtable();
    return f;
}

// ---- file -----------------------------------------------------------------------------------------------

long __stdcall file_qi(File* self, const GUID* riid, void** pp) {
    return qi_impl(self, riid, pp, nullptr, nullptr);
}
unsigned long __stdcall file_addref(File* self) {
    return addref_impl(self);
}
unsigned long __stdcall file_release(File* self) {
    const long r = self->com.refs.fetch_sub(1) - 1;
    if (r == 0) {
        forget_object(g_files, self);
        if (self->handle) {
            CloseHandle(self->handle);
        }
        delete self;
    }
    return static_cast<unsigned long>(r);
}
long __stdcall file_close(File* self) {
    if (self->handle) {
        CloseHandle(self->handle);
        self->handle = nullptr;
    }
    return 0;
}
long __stdcall file_getsize(File* self, unsigned long long* size) {
    if (!size) {
        return 0x80004003L;
    }
    LARGE_INTEGER li{};
    *size = GetFileSizeEx(self->handle, &li) ? static_cast<unsigned long long>(li.QuadPart) : 0;
    return 0;
}

void** file_vtable() {
    static void* vt[] = {reinterpret_cast<void*>(&file_qi), reinterpret_cast<void*>(&file_addref),
                         reinterpret_cast<void*>(&file_release), reinterpret_cast<void*>(&file_close),  // +0x18
                         reinterpret_cast<void*>(&file_getsize)};                                       // +0x20
    return vt;
}

File* make_file(HANDLE h, const std::wstring& path) {
    auto* f = new File{};
    f->com.vt = file_vtable();
    f->handle = h;
    f->path = path;
    remember_object(g_files, f);
    return f;
}

// ---- status array -----------------------------------------------------------------------------------------
//
// An entry has no result until the queue writes it: the program asks for the write (EnqueueStatus), the queue holds
// it with the requests before it, and writes it when its go reaches it (Submit, or the automatic submission past half
// the queue's capacity). Then it holds success when every request since the previous entry was carried out, or the
// first failure among them.
//
// The method order after Release is the public one of IDStorageStatusArray (IsComplete, GetHResult,
// GetFirstFailure). The image asks for a console identifier, and no call of the image to these three methods
// has been read in its code, so the order is an inference; the first calls of each are logged.

void note_status_call(const char* name, unsigned long index, long long answer) {
    static std::atomic<int> shown{0};
    if (shown.fetch_add(1) < 12) {
        logf("status array %s(%lu) -> 0x%llx\n", name, index, static_cast<unsigned long long>(answer));
    }
}

long __stdcall sa_qi(StatusArray* self, const GUID* riid, void** pp) {
    return qi_impl(self, riid, pp, nullptr, nullptr);
}
unsigned long __stdcall sa_addref(StatusArray* self) {
    return addref_impl(self);
}
unsigned long __stdcall sa_release(StatusArray* self) {
    const long r = self->com.refs.fetch_sub(1) - 1;
    if (r == 0) {
        forget_object(g_status_arrays, self);
        delete[] self->entries;
        delete self;
    }
    return static_cast<unsigned long>(r);
}
int __stdcall sa_iscomplete(StatusArray* self, unsigned long index) {
    const int answer = index < self->capacity && self->entries[index].complete.load() ? 1 : 0;
    note_status_call("IsComplete", index, answer);
    return answer;
}
long __stdcall sa_gethresult(StatusArray* self, unsigned long index) {
    const long answer = index < self->capacity ? self->entries[index].result.load()
                                               : static_cast<long>(0x80070057L);  // E_INVALIDARG
    note_status_call("GetHResult", index, static_cast<unsigned long>(answer));
    return answer;
}
// The public method fills a record describing the first failed request. Its console layout is not known, so
// nothing is written.
void __stdcall sa_getfirstfailure(StatusArray*, unsigned long index, void*) {
    note_status_call("GetFirstFailure (nothing written: the record's layout is not known)", index, 0);
}

void** status_array_vtable() {
    static void* vt[] = {reinterpret_cast<void*>(&sa_qi),         reinterpret_cast<void*>(&sa_addref),
                         reinterpret_cast<void*>(&sa_release),     reinterpret_cast<void*>(&sa_iscomplete),   // +0x18
                         reinterpret_cast<void*>(&sa_gethresult),                                            // +0x20
                         reinterpret_cast<void*>(&sa_getfirstfailure)};                                      // +0x28
    return vt;
}

StatusArray* make_status_array(unsigned long capacity) {
    auto* s = new StatusArray{};
    s->com.vt = status_array_vtable();
    s->capacity = capacity;
    s->entries = new StatusEntry[capacity ? capacity : 1];
    remember_object(g_status_arrays, s);
    return s;
}

// ---- queue ------------------------------------------------------------------------------------------------

unsigned long rd32(const void* p) {
    unsigned long v;
    std::memcpy(&v, p, 4);
    return v;
}
unsigned long long rd64(const void* p) {
    unsigned long long v;
    std::memcpy(&v, p, 8);
    return v;
}

constexpr long kNotImplemented = static_cast<long>(0x80004001L);
constexpr long kFail = static_cast<long>(0x80004005L);
constexpr long kInvalidArgument = static_cast<long>(0x80070057L);
constexpr unsigned long long kOptionInflate = 1;        // the source bytes are one zlib stream
constexpr unsigned long long kOptionPageEntry = 0x200000;  // the destination is named by page-table entries
constexpr unsigned long long kPageBytes = 0x10000;      // one page a page-table entry names
constexpr unsigned long kLargestPiece = 0x10000000ul;   // 256 MiB: more than that in one request is refused

// Whether every page of [address, address + bytes) is committed and may be read.
bool can_read(unsigned long long address, unsigned long long bytes) {
    unsigned long long at = address;
    const unsigned long long end = address + bytes;
    if (!address || end < address) {
        return false;
    }
    while (at < end) {
        MEMORY_BASIC_INFORMATION mbi{};
        if (VirtualQuery(reinterpret_cast<void*>(at), &mbi, sizeof(mbi)) != sizeof(mbi) || mbi.State != MEM_COMMIT ||
            (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS))) {
            return false;
        }
        at = reinterpret_cast<unsigned long long>(mbi.BaseAddress) + mbi.RegionSize;
    }
    return true;
}

// xmem.dll's writer into physical pages named by their entries (xmem.h), found in the process when first needed.
using WritePagesFn = int(__stdcall*)(const unsigned long long*, unsigned long long, const void*, unsigned long long);
WritePagesFn write_pages() {
    static std::atomic<WritePagesFn> found{nullptr};
    WritePagesFn known = found.load();
    if (!known) {
        const HMODULE xmem = GetModuleHandleW(L"xmem.dll");
        known = xmem ? reinterpret_cast<WritePagesFn>(GetProcAddress(xmem, "whiwhi_xmem_write_pages")) : nullptr;
        found.store(known);
    }
    return known;
}

// Whether every page of [address, address + bytes) is committed and may be written.
bool can_write(unsigned long long address, unsigned long long bytes) {
    unsigned long long at = address;
    const unsigned long long end = address + bytes;
    if (!address || end < address) {
        return false;
    }
    while (at < end) {
        MEMORY_BASIC_INFORMATION mbi{};
        if (VirtualQuery(reinterpret_cast<void*>(at), &mbi, sizeof(mbi)) != sizeof(mbi) || mbi.State != MEM_COMMIT ||
            (mbi.Protect & PAGE_GUARD)) {
            return false;
        }
        const unsigned long access = mbi.Protect & 0xFF;
        if (access != PAGE_READWRITE && access != PAGE_WRITECOPY && access != PAGE_EXECUTE_READWRITE &&
            access != PAGE_EXECUTE_WRITECOPY) {
            return false;
        }
        at = reinterpret_cast<unsigned long long>(mbi.BaseAddress) + mbi.RegionSize;
    }
    return true;
}

// The reading thread's own event for its overlapped reads. Without one, Windows signals the file handle itself,
// and with several reads open on one file at once a wait can return for another read's completion (Windows'
// documentation of OVERLAPPED and GetOverlappedResult). Measured in game test 18:20: two reads open at once on one
// file, the read answered "end of file" inside the file, and its completion then wrote its status and byte count
// into stack memory the OVERLAPPED no longer owned.
HANDLE read_event() {
    struct Event {
        HANDLE handle = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        ~Event() {
            if (handle) {
                CloseHandle(handle);
            }
        }
    };
    thread_local Event event;
    return event.handle;
}

// Reads exactly `bytes` at `offset`. The handle was opened for overlapped use; each read has its own event and
// its result is always taken through GetOverlappedResult, which waits for that read alone.
bool read_exactly(HANDLE file, unsigned long long offset, void* to, unsigned long bytes, unsigned long& error) {
    const HANDLE event = read_event();
    if (!event) {
        error = GetLastError();
        return false;
    }
    unsigned long done = 0;
    while (done < bytes) {
        OVERLAPPED ov{};
        const unsigned long long at = offset + done;
        ov.Offset = static_cast<unsigned long>(at & 0xFFFFFFFFull);
        ov.OffsetHigh = static_cast<unsigned long>(at >> 32);
        ov.hEvent = event;
        DWORD got = 0;
        if (!ReadFile(file, static_cast<unsigned char*>(to) + done, bytes - done, nullptr, &ov)) {
            error = GetLastError();
            if (error != ERROR_IO_PENDING) {
                return false;
            }
        }
        if (!GetOverlappedResult(file, &ov, &got, TRUE)) {
            error = GetLastError();
            return false;
        }
        if (got == 0) {
            error = ERROR_HANDLE_EOF;
            return false;
        }
        done += got;
    }
    error = 0;
    return true;
}

// The failure line of a read: which file, how large it is on the PC, and where the piece lies against its end.
void log_read_failure(unsigned long long number, const File* file, unsigned long long options,
                      unsigned long long offset, unsigned long source_bytes, unsigned long destination_bytes,
                      unsigned long error, int open_at_start) {
    LARGE_INTEGER size{};
    const bool sized = GetFileSizeEx(file->handle, &size) != 0;
    const unsigned long long file_bytes = sized ? static_cast<unsigned long long>(size.QuadPart) : 0;
    const unsigned long long end = offset + source_bytes;
    logf("request #%llu: reading %lu bytes at offset 0x%llx failed, error %lu - file \"%ls\", %s%llu bytes (0x%llx); "
         "the piece ends at 0x%llx, %s; option %llu, %lu bytes asked for at the destination; thread %lu, %d "
         "read(s) open on this file when it started\n",
         number, source_bytes, offset, error, file->path.c_str(), sized ? "" : "size not read, ", file_bytes,
         file_bytes, end,
         !sized ? "against an unknown end" : offset >= file_bytes ? "and starts at or past the file's end"
                                           : end > file_bytes  ? "past the file's end"
                                                               : "inside the file",
         options, destination_bytes, GetCurrentThreadId(), open_at_start);
}

// Where the time of the requests goes (measuring runs only; ExCorvus, 2026-11-29: "the loading times are odd").
// Counted per process: the time inside this library's EnqueueRequest, split into reading the file and decoding,
// and the time that passes between one call's end and the next call's start on the same thread, which is the
// image's own. Nothing is changed by it; the numbers are said when a status entry is written and at each power of
// two of the requests.
namespace spent {

std::atomic<unsigned long long> g_requests{0}, g_plain{0}, g_packed{0};
std::atomic<unsigned long long> g_read_ticks{0}, g_decode_ticks{0}, g_copy_ticks{0}, g_inside_ticks{0}, g_between_ticks{0};
std::atomic<unsigned long long> g_bytes_read{0}, g_bytes_written{0};
std::atomic<unsigned long long> g_first_tick{0}, g_last_tick{0}, g_longest_between{0};
std::mutex g_threads_lock;
std::set<unsigned long> g_threads;
thread_local unsigned long long t_left_at = 0;

unsigned long long now() {
    LARGE_INTEGER t{};
    QueryPerformanceCounter(&t);
    return static_cast<unsigned long long>(t.QuadPart);
}

double seconds(unsigned long long ticks) {
    static const double per_second = [] {
        LARGE_INTEGER f{};
        QueryPerformanceFrequency(&f);
        return static_cast<double>(f.QuadPart);
    }();
    return static_cast<double>(ticks) / per_second;
}

void entered(unsigned long long at) {
    unsigned long long none = 0;
    g_first_tick.compare_exchange_strong(none, at);
    if (t_left_at) {
        const unsigned long long between = at - t_left_at;
        g_between_ticks += between;
        unsigned long long longest = g_longest_between.load();
        while (between > longest && !g_longest_between.compare_exchange_weak(longest, between)) {
        }
    } else {
        std::lock_guard<std::mutex> lock(g_threads_lock);
        g_threads.insert(GetCurrentThreadId());
    }
}

void say(const char* why) {
    const unsigned long long first = g_first_tick.load(), last = g_last_tick.load();
    std::size_t threads = 0;
    {
        std::lock_guard<std::mutex> lock(g_threads_lock);
        threads = g_threads.size();
    }
    logf("measure, where the requests' time goes (%s): %llu requests (%llu plain, %llu to decode) from %zu thread(s); "
         "from the first to the last %.2f s; inside this library %.2f s (reading %.2f s, decoding %.2f s, handing the decoded bytes over %.2f s); between "
         "one request's end and the same thread's next request %.2f s together, the longest %.3f s; %llu bytes read, "
         "%llu bytes written to the image's memory\n",
         why, g_requests.load(), g_plain.load(), g_packed.load(), threads, last > first ? seconds(last - first) : 0.0,
         seconds(g_inside_ticks.load()), seconds(g_read_ticks.load()), seconds(g_decode_ticks.load()), seconds(g_copy_ticks.load()),
         seconds(g_between_ticks.load()), seconds(g_longest_between.load()), g_bytes_read.load(),
         g_bytes_written.load());
}

void left(unsigned long long entered_at) {
    const unsigned long long at = now();
    g_inside_ticks += at - entered_at;
    g_last_tick.store(at);
    t_left_at = at;
    const unsigned long long n = ++g_requests;
    if (n >= 256 && (n & (n - 1)) == 0) {
        say("so far");
    }
}

} // namespace spent

// ---- carrying out: held until the program's go, read by Windows ------------------------------------------------
//
// The rule (Microsoft's public documentation of IDStorageQueueX): "A DirectStorage queue holds entries until the
// title calls Submit on the queue, or one of the Enqueue methods fills more than half of the queue's capacity since
// last submission and triggers an automatic submission. All entries in a DirectStorage queue complete in the order
// they are enqueued." ExCorvus, 2026-12-01: "there has to be something in windows, that works this out by itself";
// "it needs to replace the weave in these spots, not get it handed back by it". So EnqueueRequest and EnqueueStatus
// hold their entries; at Submit (+0x30) or the automatic submission the held reads go to Windows' own I/O ring
// (CreateIoRing, BuildIoRingReadFile, SubmitIoRing), which reads the file bytes straight into where they belong:
// the program's memory, or the physical pages the program's page-table entries name, looked up at that moment,
// after the program's go. What Windows has no part in stays here: which page an entry names (xmem.dll,
// whiwhi_xmem_page_memory), and unpacking a zlib piece, which the console's hardware does while reading (Windows
// reads its packed bytes into this library's memory, and the unpacked bytes go to their place). Then each held
// status entry is written, in order. Until 2026-12-01 every request was carried out inside EnqueueRequest, before
// the program's go, and +0x30 was answered "not implemented".
//
// A request is eight 64-bit words. Layout as the image fills it (docs/console-libs/xcrdapi-dstorage.md; the option
// bits in the words of Microsoft's public DSTORAGE_REQUEST_OPTIONS, options_in_words):
//   +0x00 options      bit 0 ZlibDecompress, bits 1-4 BcpackMode, bit 21 DestinationIsPhysicalPages
//   +0x08 destination  an address in the image's own memory; with bit 21 the address of the program's page-table
//                      entry for the first page (fn 0x4ffd8c0: one entry per 64 KiB page of the graphics-only view,
//                      in a table the program keeps beside its page record; the program writes each entry as the
//                      entry of the physical page it maps there, fn at 0x55aa6a0)
//   +0x10 with bit 21: the place in that first page (16 bits); otherwise zero
//   +0x18 destination bytes (32 bits; the 32 bits above were zero)
//   +0x20 the file object OpenFile returned
//   +0x28 offset in the file
//   +0x30 source bytes (32 bits; the 32 bits above were zero)
//   +0x38 (zero in every request seen)

// Windows' I/O ring, found in Windows' own library (kernelbase.dll); all of it or none.
struct RingApi {
    decltype(&::CreateIoRing) create = nullptr;
    decltype(&::BuildIoRingReadFile) read = nullptr;
    decltype(&::SubmitIoRing) submit = nullptr;
    decltype(&::PopIoRingCompletion) pop = nullptr;
    decltype(&::CloseIoRing) close = nullptr;
};

const RingApi& ring_api() {
    static const RingApi api = [] {
        RingApi a;
        const HMODULE kernelbase = GetModuleHandleW(L"kernelbase.dll");
        if (kernelbase) {
            a.create = reinterpret_cast<decltype(a.create)>(GetProcAddress(kernelbase, "CreateIoRing"));
            a.read = reinterpret_cast<decltype(a.read)>(GetProcAddress(kernelbase, "BuildIoRingReadFile"));
            a.submit = reinterpret_cast<decltype(a.submit)>(GetProcAddress(kernelbase, "SubmitIoRing"));
            a.pop = reinterpret_cast<decltype(a.pop)>(GetProcAddress(kernelbase, "PopIoRingCompletion"));
            a.close = reinterpret_cast<decltype(a.close)>(GetProcAddress(kernelbase, "CloseIoRing"));
        }
        if (!a.create || !a.read || !a.submit || !a.pop || !a.close) {
            a = RingApi{};
        }
        return a;
    }();
    return api;
}

constexpr UINT32 kRingEntries = 1024;  // reads handed to Windows' ring at once

// xmem.dll's own memory of the physical pages entries name (xmem.h), found in the process when first needed.
using PageMemoryFn = int(__stdcall*)(const unsigned long long*, unsigned long long, void**);
PageMemoryFn page_memory_of() {
    static std::atomic<PageMemoryFn> found{nullptr};
    PageMemoryFn known = found.load();
    if (!known) {
        const HMODULE xmem = GetModuleHandleW(L"xmem.dll");
        known = xmem ? reinterpret_cast<PageMemoryFn>(GetProcAddress(xmem, "whiwhi_xmem_page_memory")) : nullptr;
        found.store(known);
    }
    return known;
}

// One read Windows does: `bytes` at `offset` of `file`, straight into `to`.
struct Piece {
    const File* file = nullptr;
    void* to = nullptr;
    unsigned long bytes = 0;
    unsigned long long offset = 0;
    std::size_t plan = 0;
    unsigned long error = 0;  // Windows' answer: 0 when every byte arrived
};

// A held request, taken apart at the go.
struct Plan {
    const Held* held = nullptr;
    const File* file = nullptr;
    unsigned long long options = 0, destination = 0, offset = 0, place = 0;
    unsigned long source_bytes = 0, destination_bytes = 0;
    bool by_entries = false, inflate = false;
    unsigned bcpack = 0;             // DSTORAGE_BCPACK_MODE, 0 for none
    unsigned long intermediate = 0;  // with zlib and BCPack: the size between them (IntermediateSize, +0x34)
    long result = 0;
    std::vector<std::uint8_t> packed;  // a packed piece's bytes, read by Windows
};

// whiwhi_bcpack.dll beside this library: the weave's entry point to bcpack-rs (weave/bcpack_bridge; Ahmet Dedeler's
// decoder, MIT OR Apache-2.0, built separately, docs/BUILD-AND-RUN.md), which unpacks BCPack where the console's
// hardware does. Found when first needed; null when it is not there.
using BcpackUnpackFn = int (*)(unsigned, const unsigned char*, std::size_t, unsigned char*, std::size_t, char*, std::size_t);
BcpackUnpackFn bcpack_unpack() {
    static const BcpackUnpackFn found = [] {
        wchar_t path[MAX_PATH] = {};
        HMODULE self = nullptr;
        BcpackUnpackFn fn = nullptr;
        if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               reinterpret_cast<LPCWSTR>(&bcpack_unpack), &self) &&
            GetModuleFileNameW(self, path, MAX_PATH)) {
            wchar_t* slash = wcsrchr(path, L'\\');
            if (slash) {
                wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - path), L"whiwhi_bcpack.dll");
                if (const HMODULE lib = LoadLibraryW(path)) {
                    fn = reinterpret_cast<BcpackUnpackFn>(GetProcAddress(lib, "whiwhi_bcpack_unpack"));
                }
            }
        }
        logf("BCPack: %s\n", fn ? "unpacked by whiwhi_bcpack.dll beside this library (bcpack-rs)"
                                : "whiwhi_bcpack.dll is not beside this library - BCPack pieces are not unpacked yet");
        return fn;
    }();
    return found;
}

// The tally of the whole start, without a cap (ExCorvus, 2026-12-01: "do it"; the capped lines had hidden the reads
// whose page-table entries were still empty behind the BCPack ones): every request not carried out counts under its
// reason and its file, every request carried out under its file and its kind. Said in full whenever a reason and file
// appear together for the first time and whenever the number not carried out reaches a power of two (tally_said).
std::mutex g_tally_lock;
std::map<std::string, unsigned long long> g_not_by_reason;  // "reason | file"
std::map<std::string, unsigned long long> g_done_by_kind;   // "file | kind"
unsigned long long g_done_total = 0, g_not_total = 0;
bool g_tally_new = false;

std::string narrow_name(const File* file) {
    const wchar_t* w = file_name(file);
    std::string s;
    for (; *w; ++w) {
        s += *w < 128 ? static_cast<char>(*w) : '?';
    }
    return s;
}

void count_not(const File* file, const char* reason) {
    std::lock_guard<std::mutex> hold(g_tally_lock);
    unsigned long long& n = g_not_by_reason[std::string(reason) + " | " + narrow_name(file)];
    g_tally_new = g_tally_new || n == 0;
    ++n;
    ++g_not_total;
}

void count_done(const File* file, const char* kind) {
    std::lock_guard<std::mutex> hold(g_tally_lock);
    ++g_done_by_kind[narrow_name(file) + " | " + kind];
    ++g_done_total;
}

void tally_said() {
    std::lock_guard<std::mutex> hold(g_tally_lock);
    static unsigned long long said_at = 0;
    const bool power = g_not_total && (g_not_total & (g_not_total - 1)) == 0 && g_not_total != said_at;
    if (!g_tally_new && !power) {
        return;
    }
    g_tally_new = false;
    said_at = g_not_total;
    // One line each (the log takes 2048 characters a line; a tally in one line was cut off at 20:55).
    static unsigned long long tally_number = 0;
    ++tally_number;
    logf("storage tally %llu, the whole start so far: %llu requests carried out, %llu not\n", tally_number,
         g_done_total, g_not_total);
    for (const auto& item : g_not_by_reason) {
        logf("storage tally %llu: %llux not carried out: %s\n", tally_number, item.second, item.first.c_str());
    }
    for (const auto& item : g_done_by_kind) {
        logf("storage tally %llu: %llux carried out: %s\n", tally_number, item.second, item.first.c_str());
    }
}

// The request turned down, said with its file and its options in the public words.
long refuse_plan(const Plan& p, const char* why, long code) {
    count_not(p.file, why);
    static std::atomic<int> shown{0};
    const unsigned char* r = p.held->request;
    if (shown.fetch_add(1) < 64) {
        logf("request #%llu NOT carried out (%s), from \"%ls\", %lu bytes at offset 0x%llx (%s): %016llx %016llx "
             "%016llx %016llx %016llx %016llx %016llx %016llx\n",
             p.held->number, why, file_name(p.file), p.source_bytes, p.offset, options_in_words(p.options).c_str(),
             rd64(r), rd64(r + 8), rd64(r + 0x10), rd64(r + 0x18), rd64(r + 0x20), rd64(r + 0x28), rd64(r + 0x30),
             rd64(r + 0x38));
    }
    return code;
}

// Takes a held request apart and names the reads Windows is to do for it; returns 0, or the failure.
long plan_request(Plan& p, std::size_t index, std::vector<Piece>& pieces) {
    if (!p.held->given) {
        return refuse_plan(p, "no request was given", kInvalidArgument);
    }
    const unsigned char* r = p.held->request;
    p.options = rd64(r + 0x00);
    p.destination = rd64(r + 0x08);
    const unsigned long long word2 = rd64(r + 0x10);
    p.destination_bytes = rd32(r + 0x18);
    const unsigned long word3_high = rd32(r + 0x1c);
    p.file = reinterpret_cast<const File*>(rd64(r + 0x20));
    p.offset = rd64(r + 0x28);
    p.source_bytes = rd32(r + 0x30);
    const unsigned long word6_high = rd32(r + 0x34);
    const unsigned long long word7 = rd64(r + 0x38);
    p.by_entries = (p.options & kOptionPageEntry) != 0;
    const unsigned long long coding = p.options & ~kOptionPageEntry;
    p.inflate = (coding & kOptionInflate) != 0;
    p.bcpack = static_cast<unsigned>((coding >> 1) & 0xF);  // BcpackMode, bits 1-4
    p.place = p.by_entries ? (word2 & 0xFFFF) : 0;

    if (coding & ~0x1Full) {
        return refuse_plan(p, "a packing this library does not carry out yet", kNotImplemented);
    }
    if (p.bcpack && !bcpack_unpack()) {
        return refuse_plan(p, "BCPack, while whiwhi_bcpack.dll is not beside this library: not yet", kNotImplemented);
    }
    // IntermediateSize (+0x34): with zlib and BCPack the size zlib unpacks to and BCPack unpacks from; otherwise 0.
    const bool between = p.inflate && p.bcpack;
    if ((p.by_entries ? (word2 >> 16) != 0 : word2 != 0) || word3_high || (!between && word6_high) || word7) {
        return refuse_plan(p, "a field that was zero in every request seen is not zero", kNotImplemented);
    }
    p.intermediate = between ? word6_high : 0;
    if (between && (!p.intermediate || p.intermediate > kLargestPiece)) {
        return refuse_plan(p, "zlib and BCPack without the size between them", kInvalidArgument);
    }
    if (!is_object(g_files, p.file) || !p.file->handle) {
        return refuse_plan(p, "the file is not an open file of this library", kInvalidArgument);
    }
    if (!p.source_bytes || !p.destination_bytes || p.source_bytes > kLargestPiece || p.destination_bytes > kLargestPiece) {
        return refuse_plan(p, "an empty or oversized piece", kInvalidArgument);
    }
    if (!p.inflate && !p.bcpack && p.source_bytes != p.destination_bytes) {
        return refuse_plan(p, "a plain copy whose two sizes differ", kNotImplemented);
    }
    note_video_archive(p.file, p.held->number, p.source_bytes, p.offset);

    if (p.by_entries) {
        const unsigned long long count = (p.place + p.destination_bytes + kPageBytes - 1) / kPageBytes;
        if (!can_read(p.destination, count * 8)) {
            return refuse_plan(p, "the page-table entries named are not memory that can be read", kInvalidArgument);
        }
        if (!page_memory_of() || !write_pages()) {
            return refuse_plan(p, "the physical pages cannot be reached (xmem.dll is not in the process)", kFail);
        }
        if (p.inflate || p.bcpack) {
            p.packed.resize(p.source_bytes);
            pieces.push_back(Piece{p.file, p.packed.data(), p.source_bytes, p.offset, index});
            return 0;
        }
        // Plain: Windows reads straight into the pages, as they are named now, after the go.
        std::vector<void*> memory(static_cast<std::size_t>(count), nullptr);
        if (!page_memory_of()(reinterpret_cast<const unsigned long long*>(p.destination), count, memory.data())) {
            return refuse_plan(p, "the page-table entries name no physical page that is handed out, at the go; "
                                  "xmem.dll says which",
                               kFail);
        }
        unsigned long long done = 0;
        for (std::size_t i = 0; i < memory.size() && done < p.source_bytes; ++i) {
            const unsigned long long start = i == 0 ? p.place : 0;
            const unsigned long long n = std::min<unsigned long long>(p.source_bytes - done, kPageBytes - start);
            pieces.push_back(Piece{p.file, static_cast<unsigned char*>(memory[i]) + start, static_cast<unsigned long>(n),
                                   p.offset + done, index});
            done += n;
        }
        return 0;
    }
    if (!can_write(p.destination, p.destination_bytes)) {
        return refuse_plan(p, "the destination is not memory that can be written", kInvalidArgument);
    }
    if (p.inflate || p.bcpack) {
        p.packed.resize(p.source_bytes);
        pieces.push_back(Piece{p.file, p.packed.data(), p.source_bytes, p.offset, index});
        return 0;
    }
    pieces.push_back(Piece{p.file, reinterpret_cast<void*>(p.destination), p.source_bytes, p.offset, index});
    return 0;
}

// Windows reads the pieces: through the queue's I/O ring, or, where Windows has no ring, with its plain reads.
void windows_reads(Queue* q, std::vector<Piece>& pieces) {
    const RingApi& api = ring_api();
    if (!q->ring_tried) {
        q->ring_tried = true;
        if (api.create) {
            IORING_CREATE_FLAGS flags{};
            flags.Required = IORING_CREATE_REQUIRED_FLAGS_NONE;
            flags.Advisory = IORING_CREATE_ADVISORY_FLAGS_NONE;
            const HRESULT hr = api.create(IORING_VERSION_3, flags, kRingEntries, kRingEntries * 2, &q->ring);
            if (FAILED(hr)) {
                q->ring = nullptr;
            }
            static std::atomic<int> said{0};
            if (said.fetch_add(1) < 4) {
                logf("a queue's reads go to Windows' I/O ring: %s (0x%08lx)\n", q->ring ? "made" : "NOT made",
                     static_cast<unsigned long>(hr));
            }
        } else {
            static std::atomic<int> said{0};
            if (said.fetch_add(1) < 1) {
                logf("Windows has no I/O ring here (kernelbase.dll names none): its plain reads take the pieces\n");
            }
        }
    }
    if (!q->ring) {
        for (Piece& piece : pieces) {
            if (!read_exactly(piece.file->handle, piece.offset, piece.to, piece.bytes, piece.error)) {
                if (!piece.error) {
                    piece.error = ERROR_READ_FAULT;
                }
            }
        }
        return;
    }
    for (std::size_t first = 0; first < pieces.size(); first += kRingEntries) {
        const std::size_t end = std::min(pieces.size(), first + kRingEntries);
        UINT32 built = 0;
        for (std::size_t i = first; i < end; ++i) {
            Piece& piece = pieces[i];
            const HRESULT hr = api.read(q->ring, IoRingHandleRefFromHandle(piece.file->handle),
                                        IoRingBufferRefFromPointer(piece.to), piece.bytes, piece.offset,
                                        static_cast<UINT_PTR>(i), IOSQE_FLAGS_NONE);
            if (FAILED(hr)) {
                piece.error = static_cast<unsigned long>(hr);
                continue;
            }
            ++built;
        }
        if (!built) {
            continue;
        }
        UINT32 submitted = 0;
        const HRESULT hr = api.submit(q->ring, built, INFINITE, &submitted);
        if (FAILED(hr)) {
            for (std::size_t i = first; i < end; ++i) {
                if (!pieces[i].error) {
                    pieces[i].error = static_cast<unsigned long>(hr);
                }
            }
            continue;
        }
        for (UINT32 n = 0; n < built; ++n) {
            IORING_CQE done{};
            if (api.pop(q->ring, &done) != S_OK) {
                break;
            }
            const auto i = static_cast<std::size_t>(done.UserData);
            if (i < first || i >= end) {
                continue;
            }
            if (FAILED(done.ResultCode)) {
                pieces[i].error = static_cast<unsigned long>(done.ResultCode);
            } else if (done.Information != pieces[i].bytes) {
                pieces[i].error = ERROR_HANDLE_EOF;
            }
        }
    }
}

// After Windows' reads: a read that failed fails its request; a zlib piece is unpacked into its place.
long finish_plan(Plan& p, const std::vector<Piece>& pieces, std::size_t index) {
    for (const Piece& piece : pieces) {
        if (piece.plan == index && piece.error) {
            count_not(p.file, "Windows' read did not give every byte");
            log_read_failure(p.held->number, p.file, p.options, piece.offset, piece.bytes, p.destination_bytes,
                             piece.error, 0);
            return kFail;
        }
    }
    const unsigned long long number = p.held->number;
    if (!p.inflate && !p.bcpack) {
        count_done(p.file, p.by_entries ? "plain, into physical pages" : "plain, into the program's memory");
        if (p.by_entries) {
            static std::atomic<unsigned long long> shown{0};
            const unsigned long long n = shown.fetch_add(1) + 1;
            if (n <= 8 || (n & (n - 1)) == 0) {
                logf("request #%llu: %lu bytes at offset 0x%llx read by Windows straight into the physical page(s) the "
                     "program's page-table entries name at the go (the first entry at 0x%llx, from place 0x%llx) - %llu "
                     "such request(s) so far\n",
                     number, p.source_bytes, p.offset, p.destination, p.place, n);
            }
        } else if (number <= 3) {
            logf("request #%llu: %lu bytes at offset 0x%llx read by Windows into 0x%llx\n", number, p.source_bytes,
                 p.offset, p.destination);
        }
        return 0;
    }
    // Unpacked in the order the console's hardware unpacks (Microsoft's DirectStorage overview: DEFLATE, then BCPACK,
    // then the swizzle): zlib into the size between them (IntermediateSize) or into the destination's size, then BCPack
    // through whiwhi_bcpack.dll into the destination's size. Done in this library's memory and handed over in one copy
    // (measured 2026-11-29: the image has such pieces decoded into memory it asked for as write-combined, where a
    // decoder that reads back is about thirty times slower).
    const std::uint8_t* bytes = p.packed.data();
    std::size_t count = p.packed.size();
    static thread_local std::vector<std::uint8_t> inflated;
    std::size_t consumed = count;
    if (p.inflate) {
        const unsigned long room = p.bcpack ? p.intermediate : p.destination_bytes;
        if (inflated.size() < room) {
            inflated.resize(room);
        }
        const whiwhi::weave::InflateOutcome o = whiwhi::weave::inflate_zlib(bytes, count, inflated.data(), room);
        if (o.result != whiwhi::weave::InflateResult::ok) {
            count_not(p.file, "a zlib piece that did not decode");
            logf("request #%llu: the %lu bytes at offset 0x%llx did not decode (%s; %zu bytes used, %zu of %lu made); "
                 "nothing was written\n",
                 number, p.source_bytes, p.offset, whiwhi::weave::inflate_result_name(o.result), o.consumed, o.produced,
                 room);
            return kFail;
        }
        bytes = inflated.data();
        count = o.produced;
        consumed = o.consumed;
    }
    static thread_local std::vector<std::uint8_t> blocks;
    if (p.bcpack) {
        if (blocks.size() < p.destination_bytes) {
            blocks.resize(p.destination_bytes);
        }
        char why[160] = {};
        const int r = bcpack_unpack()(p.bcpack, bytes, count, blocks.data(), p.destination_bytes, why, sizeof(why));
        if (r != 0) {
            const bool later = r == 1;
            count_not(p.file, later ? "a BCPack mode not unpacked yet" : "a BCPack piece that did not unpack");
            static std::atomic<int> said{0};
            if (said.fetch_add(1) < 16) {
                logf("request #%llu: BCPack mode %u, %zu bytes from offset 0x%llx of \"%ls\", %s: %s (answer %d); nothing "
                     "was written\n",
                     number, p.bcpack, count, p.offset, file_name(p.file), later ? "not yet" : "did not unpack", why, r);
            }
            return later ? kNotImplemented : kFail;
        }
        bytes = blocks.data();
        count = p.destination_bytes;
    }
    const char* kind = p.inflate && p.bcpack ? "zlib and BCPack" : p.bcpack ? "BCPack" : "zlib";
    if (p.by_entries) {
        // The entries as they are now, after the go.
        if (!write_pages()(reinterpret_cast<const unsigned long long*>(p.destination), p.place, bytes, count)) {
            return refuse_plan(p, "the page-table entries name no physical page that is handed out, at the go; "
                                  "xmem.dll says which",
                               kFail);
        }
        count_done(p.file, p.inflate && p.bcpack ? "zlib and BCPack, into physical pages"
                           : p.bcpack            ? "BCPack, into physical pages"
                                                 : "zlib, into physical pages");
        static std::atomic<unsigned long long> shown{0};
        const unsigned long long n = shown.fetch_add(1) + 1;
        if (n <= 8 || (n & (n - 1)) == 0 || (p.bcpack && n <= 64)) {
            logf("request #%llu: %lu bytes at offset 0x%llx read by Windows and unpacked (%s) to %zu bytes into the "
                 "physical page(s) the program's page-table entries name at the go (the first entry at 0x%llx, from "
                 "place 0x%llx) - %llu such request(s) so far\n",
                 number, p.source_bytes, p.offset, kind, count, p.destination, p.place, n);
        }
        return 0;
    }
    std::memcpy(reinterpret_cast<void*>(p.destination), bytes, count);
    count_done(p.file, p.inflate && p.bcpack ? "zlib and BCPack, into the program's memory"
                       : p.bcpack            ? "BCPack, into the program's memory"
                                             : "zlib, into the program's memory");
    static std::atomic<int> sizes_shown{0};
    if (number <= 3 || (count != p.destination_bytes && sizes_shown.fetch_add(1) < 8)) {
        logf("request #%llu: %lu bytes at offset 0x%llx read by Windows and unpacked (%s) to %zu bytes at 0x%llx (room "
             "%lu, %zu of the source used)\n",
             number, p.source_bytes, p.offset, kind, count, p.destination, p.destination_bytes, consumed);
    }
    return 0;
}

// The go: everything held, in order. Under q->lock.
void submit_locked(Queue* q, const char* why) {
    std::vector<Held> held;
    held.swap(q->held);
    q->since_submit = 0;
    if (held.empty()) {
        return;
    }
    std::vector<Plan> plans(held.size());
    std::vector<Piece> pieces;
    for (std::size_t i = 0; i < held.size(); ++i) {
        plans[i].held = &held[i];
        if (!held[i].status) {
            plans[i].result = plan_request(plans[i], i, pieces);
        }
    }
    windows_reads(q, pieces);
    unsigned long long requests = 0, statuses = 0, good = 0, bad = 0;
    for (std::size_t i = 0; i < held.size(); ++i) {
        if (held[i].status) {
            ++statuses;
            StatusArray* array = held[i].array;
            if (is_object(g_status_arrays, array) && held[i].index < array->capacity) {
                const long outcome = q->first_failure;
                q->first_failure = 0;
                array->entries[held[i].index].result.store(outcome);
                array->entries[held[i].index].complete.store(true);
                static std::atomic<int> shown{0};
                if (shown.fetch_add(1) < 6 || outcome != 0) {
                    logf("status entry %lu written at the go: 0x%08lx (%llu requests carried out, %llu not, on this "
                         "queue)\n",
                         held[i].index, static_cast<unsigned long>(outcome), q->carried_out.load(),
                         q->not_carried_out.load());
                }
            }
            continue;
        }
        ++requests;
        long result = plans[i].result;
        if (result == 0) {
            result = finish_plan(plans[i], pieces, i);
        }
        if (result == 0) {
            ++good;
            q->carried_out.fetch_add(1);
        } else {
            ++bad;
            q->not_carried_out.fetch_add(1);
            if (q->first_failure == 0) {
                q->first_failure = result;
            }
        }
    }
    static std::atomic<unsigned long long> gos{0};
    const unsigned long long n = gos.fetch_add(1) + 1;
    if (n <= 8 || (n & (n - 1)) == 0) {
        logf("go #%llu (%s): %llu request(s) and %llu status entr%s, %zu read(s) by Windows%s; %llu carried out, %llu "
             "not\n",
             n, why, requests, statuses, statuses == 1 ? "y" : "ies", pieces.size(),
             q->ring ? " through its I/O ring" : "", good, bad);
    }
    tally_said();
}

// An entry held; more than half the queue's capacity filled since the last go submits on its own. Under q->lock.
void hold_locked(Queue* q, Held&& entry) {
    q->held.push_back(std::move(entry));
    ++q->since_submit;
    if (q->capacity && q->since_submit * 2 > q->capacity) {
        submit_locked(q, "automatic: more than half of the queue's places filled since the last go");
    }
}

// The public EnqueueRequest returns nothing: the request is held, and what becomes of it is said by the next status
// entry after the go.
long __stdcall q_enqueuerequest(Queue* self, const void* request) {
    const unsigned long long entered_at = measuring() ? spent::now() : 0;
    if (entered_at) {
        spent::entered(entered_at);
    }
    Held entry;
    entry.number = self->enqueued.fetch_add(1) + 1;
    entry.given = request != nullptr;
    if (request) {
        std::memcpy(entry.request, request, sizeof(entry.request));
    }
    {
        std::lock_guard<std::mutex> hold(self->lock);
        hold_locked(self, std::move(entry));
    }
    if (entered_at) {
        spent::left(entered_at);
    }
    return 0;
}

long __stdcall q_qi(Queue* self, const GUID* riid, void** pp) {
    return qi_impl(self, riid, pp, nullptr, nullptr);
}
unsigned long __stdcall q_addref(Queue* self) {
    return addref_impl(self);
}
unsigned long __stdcall q_release(Queue* self) {
    const long r = self->com.refs.fetch_sub(1) - 1;
    if (r == 0) {
        if (self->ring && ring_api().close) {
            ring_api().close(self->ring);
        }
        delete self;
    }
    return static_cast<unsigned long>(r);
}

// The queue's other methods, in Microsoft's public order of the queue (EnqueueRequest +0x18, EnqueueStatus +0x20,
// EnqueueSignal +0x28, Submit +0x30, ...): the program gives +0x20 a status array and an index, and calls +0x30 right
// after each of them, with whatever its registers hold.
//  - +0x30 is Submit: the go for everything held.
//  - a status array of this library and an index inside it (the program uses +0x20): the status write is held;
//    the entry has no result until the go reaches it.
//  - anything else is logged (the first calls per offset, with its arguments) and answered "not implemented".
template <int Offset>
long __stdcall q_method(Queue* self, void* a1, void* a2, void* a3) {
    if constexpr (Offset == 0x30) {
        (void)a1;
        (void)a2;
        (void)a3;
        std::lock_guard<std::mutex> hold(self->lock);
        submit_locked(self, "Submit");
        return 0;
    } else {
        if (is_object(g_status_arrays, a1)) {
            auto* array = static_cast<StatusArray*>(a1);
            const unsigned long index = static_cast<unsigned long>(reinterpret_cast<std::uintptr_t>(a2));
            if (index >= array->capacity) {
                logf("queue method +0x%x: status array given with index %lu outside its %lu entries - refused\n",
                     Offset, index, array->capacity);
                return kInvalidArgument;
            }
            array->entries[index].complete.store(false);
            array->entries[index].result.store(kPending);
            Held entry;
            entry.status = true;
            entry.array = array;
            entry.index = index;
            std::lock_guard<std::mutex> hold(self->lock);
            hold_locked(self, std::move(entry));
            return 0;
        }
        static std::atomic<int> shown{0};
        if (shown.fetch_add(1) < 6) {
            logf("queue method +0x%x called with (0x%llx, 0x%llx, 0x%llx), returns to %p - not recognised, answered "
                 "not implemented\n",
                 Offset, static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(a1)),
                 static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(a2)),
                 static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(a3)), _ReturnAddress());
        }
        return kNotImplemented;
    }
}

void** queue_vtable() {
    static void* vt[] = {reinterpret_cast<void*>(&q_qi),
                         reinterpret_cast<void*>(&q_addref),
                         reinterpret_cast<void*>(&q_release),
                         reinterpret_cast<void*>(&q_enqueuerequest),   // +0x18
                         reinterpret_cast<void*>(&q_method<0x20>),
                         reinterpret_cast<void*>(&q_method<0x28>),
                         reinterpret_cast<void*>(&q_method<0x30>),
                         reinterpret_cast<void*>(&q_method<0x38>),
                         reinterpret_cast<void*>(&q_method<0x40>),
                         reinterpret_cast<void*>(&q_method<0x48>),
                         reinterpret_cast<void*>(&q_method<0x50>),
                         reinterpret_cast<void*>(&q_method<0x58>),
                         reinterpret_cast<void*>(&q_method<0x60>),
                         reinterpret_cast<void*>(&q_method<0x68>),
                         reinterpret_cast<void*>(&q_method<0x70>),
                         reinterpret_cast<void*>(&q_method<0x78>)};
    return vt;
}

Queue* make_queue(const unsigned char* desc) {
    auto* q = new Queue{};
    q->com.vt = queue_vtable();
    // Descriptor (observed): +0x00 source type, +0x08 u16 capacity, +0x0a priority byte, +0x10 name, +0x18 u64.
    if (desc) {
        q->capacity = rd32(desc + 0x08) & 0xFFFF;
        q->priority = (rd32(desc + 0x08) >> 16) & 0xFF;
    }
    return q;
}

} // namespace

extern "C" __declspec(dllexport) long __stdcall DStorageGetFactory(const GUID* riid, void** factory) {
    static std::atomic<int> calls{0};
    const int call = calls.fetch_add(1);
    if (!factory) {
        return 0x80004003L;  // E_POINTER
    }
    *factory = nullptr;
    if (call == 0) {
        if (riid) {
            logf("DStorageGetFactory: riid {%08lx-%04hx-%04hx-%02x%02x-%02x%02x%02x%02x%02x%02x}%s - answering "
                 "with our own factory (console vtable layout)\n",
                 static_cast<unsigned long>(riid->Data1), riid->Data2, riid->Data3, riid->Data4[0], riid->Data4[1],
                 riid->Data4[2], riid->Data4[3], riid->Data4[4], riid->Data4[5], riid->Data4[6], riid->Data4[7],
                 same_iid(riid, &kConsoleFactoryIid) ? " (the console factory IID the image asks for)" : "");
        } else {
            logf("DStorageGetFactory: null riid - answering with our own factory\n");
        }
    }
    (void)kPcFactoryIid;
    *factory = make_factory();
    return 0;
}
