// Implementation of our XCRDAPI.dll: the program's DirectStorage, answered by Microsoft's DirectStorage for Windows.
// See xcrdapi.h and docs/console-libs/xcrdapi-dstorage.md (section 11).
//
// The program asks the console's DirectStorage. Its queue and its status array are Microsoft's DirectStorage for
// Windows place for place; five things are said differently (FINDINGS 2026-12-03, "the program's DirectStorage beside
// Microsoft's DirectStorage for Windows, call by call"): the interface names, two places in the factory, the last
// field of the queue's description, the request record, and the destinations the console's hardware serves. ExCorvus,
// 2026-12-03: "the console just using directstorage with different destinations. so direct storage has to directly
// inhale it."
//
// So Microsoft's dstorage.dll (with its dstoragecore.dll, both beside the program) answers. The program's files and
// status arrays are Microsoft's own objects. Its factory and its queues are Microsoft's, seen through a thin table
// that says the console's differences in Microsoft's words:
//   factory +0x20 OpenFile           the console's drive G: is the installation's folder; then Microsoft's OpenFile
//   factory +0x28 CreateStatusArray  Microsoft's
//   factory +0x40 the staging size   Microsoft's SetStagingBufferSize
//   factory +0x50 CreateQueue        Microsoft's CreateQueue; the description's last field (1) names no device
//   queue +0x18 EnqueueRequest       the console's 0x40-byte record, said as Microsoft's request
//   every other place of the queue   Microsoft's queue as it is (EnqueueStatus, Submit, Close, ...)
// What the console's hardware does on the way - zlib, BCPack, and writing into the pages the program's page-table
// entries name - is done in Microsoft's place for a program's own decoding (IDStorageCustomDecompressionQueue):
// Microsoft reads the bytes and hands them over; this library does the hardware's part and answers each one with what
// really happened, and Microsoft's status array tells the program. Until 2026-12-03 this library answered with
// objects of its own in the console's layout and read through Windows' I/O ring itself.
#include "xcrdapi.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "inflate.hpp"

#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <new>
#include <string>
#include <thread>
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

// The program's names. The factory's was measured at its call site, and DStorageGetFactory tells it from any other.
// At OpenFile, CreateStatusArray and CreateQueue Microsoft is asked with its own name for the thing of that place,
// and the name the program passed there is written down once (say_name): the record's names were read from the
// program file, and the file's was misread there ({43704fc6-279f-...}; the program passes {43704f9f-27c6-4a9f-8815-
// d16527894df4}, port start 2026-12-03 20:31).
const GUID kConsoleFactoryIid = {0x62959d11, 0xd45f, 0x4884, {0xa0, 0xa3, 0xf7, 0x86, 0x2e, 0xa2, 0x43, 0xae}};
const GUID kConsoleQueueIid = {0x3c02cb0c, 0xc050, 0x4195, {0x99, 0xa1, 0xa1, 0xce, 0x94, 0xba, 0x33, 0xc5}};
// Microsoft's names for the same things (dstorage.h of Microsoft.Direct3D.DirectStorage 1.4.0).
const GUID kPcFactoryIid = {0x6924ea0c, 0xc3cd, 0x4826, {0xb1, 0x0a, 0xf6, 0x4f, 0x4e, 0xd9, 0x27, 0xc1}};
const GUID kPcFileIid = {0x5de95e7b, 0x955a, 0x4868, {0xa7, 0x3c, 0x24, 0x3b, 0x29, 0xf4, 0xb8, 0xda}};
const GUID kPcStatusArrayIid = {0x82397587, 0x7cd5, 0x453b, {0xa0, 0x2e, 0x31, 0x37, 0x9b, 0xd6, 0x46, 0x56}};
const GUID kPcQueueIid = {0xcfdbd83f, 0x9e06, 0x4fda, {0x8e, 0xa5, 0x69, 0x04, 0x21, 0x37, 0xf4, 0x9b}};
const GUID kPcCustomDecompressionQueueIid = {0x97179b2f, 0x2c21, 0x49ca, {0x82, 0x91, 0x4e, 0x1b, 0xf4, 0xa1, 0x60, 0xdf}};
const GUID kIUnknownIid = {0x00000000, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};

bool same_iid(const GUID* a, const GUID* b) {
    return a && b && IsEqualGUID(*a, *b) != FALSE;
}

// A name as text, for a line that says which name was asked.
std::string iid_text(const GUID* g) {
    if (!g) {
        return "(no name)";
    }
    char text[64];
    std::snprintf(text, sizeof(text), "{%08lx-%04hx-%04hx-%02x%02x-%02x%02x%02x%02x%02x%02x}",
                  static_cast<unsigned long>(g->Data1), g->Data2, g->Data3, g->Data4[0], g->Data4[1], g->Data4[2],
                  g->Data4[3], g->Data4[4], g->Data4[5], g->Data4[6], g->Data4[7]);
    return text;
}


constexpr long kPending = static_cast<long>(0x8000000AL);   // E_PENDING: not yet
constexpr long kNotYet = static_cast<long>(0x80004001L);    // what a status says for a part not carried out yet
constexpr long kNoInterface = static_cast<long>(0x80004002L);
constexpr long kPointer = static_cast<long>(0x80004003L);
constexpr long kFail = static_cast<long>(0x80004005L);

// ---- Microsoft's DirectStorage ------------------------------------------------------------------------------------

// The places in Microsoft's tables (dstorage.h, version 1.4.0), counted in pointers.
enum MicrosoftSlot : int {
    kQueryInterface = 0,
    kRelease = 2,
    kFactoryCreateQueue = 3,
    kFactoryOpenFile = 4,
    kFactoryCreateStatusArray = 5,
    kFactorySetDebugFlags = 6,
    kFactorySetStagingBufferSize = 7,
    kQueueEnqueueRequest = 3,
    kQueueGetErrorEvent = 9,
    kQueueRetrieveErrorRecord = 10,
    kDecodingGetEvent = 3,
    kDecodingGetRequests = 4,
    kDecodingSetRequestResults = 5,
};

template <typename R, typename... A>
R call(void* object, int slot, A... args) {
    using Fn = R(__stdcall*)(void*, A...);
    return reinterpret_cast<Fn>((*reinterpret_cast<void***>(object))[slot])(object, args...);
}

// Microsoft's records, as dstorage.h 1.4.0 lays them out (checked against the header with offsetof).
struct MsQueueDesc {
    unsigned long long source_type;  // 0 file, 1 memory
    unsigned short capacity;
    signed char priority;            // 0 normal, 1 high, 2 realtime
    const char* name;
    void* device;                    // a Direct3D 12 device; null when every destination is memory
};
static_assert(sizeof(MsQueueDesc) == 32 && offsetof(MsQueueDesc, name) == 16 && offsetof(MsQueueDesc, device) == 24,
              "DSTORAGE_QUEUE_DESC");

struct MsRequest {
    unsigned char compression;       // DSTORAGE_COMPRESSION_FORMAT; 0x80 and up: the program's own decoding
    unsigned char reserved[7];
    unsigned long long types;        // bit 0 the source type (1 memory), bits 1-7 the destination type (0 memory)
    void* source;                    // the file, or the source memory
    unsigned long long source_offset_or_size;  // the file: the offset; memory: the size
    unsigned long source_size;       // the file: the size
    unsigned long pad0;
    void* destination;               // memory: the address
    unsigned long destination_size;  // memory: the size
    unsigned char destination_rest[28];
    unsigned long uncompressed_size;
    unsigned long pad1;
    unsigned long long cancellation_tag;
    const char* name;
};
static_assert(sizeof(MsRequest) == 104 && offsetof(MsRequest, source) == 16 && offsetof(MsRequest, destination) == 40 &&
                  offsetof(MsRequest, uncompressed_size) == 80 && offsetof(MsRequest, cancellation_tag) == 88,
              "DSTORAGE_REQUEST");

struct MsDecodingRequest {
    unsigned long long id;
    unsigned char compression;
    unsigned char reserved[3];
    unsigned long flags;
    unsigned long long source_size;
    const void* source;
    unsigned long long destination_size;
    void* destination;
};
static_assert(sizeof(MsDecodingRequest) == 48 && offsetof(MsDecodingRequest, destination) == 40,
              "DSTORAGE_CUSTOM_DECOMPRESSION_REQUEST");

struct MsDecodingResult {
    unsigned long long id;
    long result;
    unsigned long pad;
};
static_assert(sizeof(MsDecodingResult) == 16, "DSTORAGE_CUSTOM_DECOMPRESSION_RESULT");

constexpr unsigned char kTheConsolesHardware = 0x80;  // DSTORAGE_CUSTOM_COMPRESSION_0
constexpr std::size_t kErrorRecordBytes = 704;        // DSTORAGE_ERROR_RECORD: failure count at 0, first HRESULT at 8

// Microsoft's library, beside the program (the application's folder is where Windows looks first). Its runtime,
// dstoragecore.dll, is found by it in the same place.
using GetFactoryFn = long(__stdcall*)(const GUID*, void**);
struct Microsoft {
    GetFactoryFn get_factory = nullptr;
    wchar_t path[MAX_PATH] = {};
};
const Microsoft& microsoft() {
    static const Microsoft m = [] {
        Microsoft r;
        if (const HMODULE lib = LoadLibraryW(L"dstorage.dll")) {
            r.get_factory = reinterpret_cast<GetFactoryFn>(GetProcAddress(lib, "DStorageGetFactory"));
            GetModuleFileNameW(lib, r.path, MAX_PATH);
        }
        return r;
    }();
    return m;
}

// ---- paths --------------------------------------------------------------------------------------------------------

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

// Maps a console-style path onto the read-only game folder. The candidates are tried in order and the first that
// exists wins.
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
    return folder + L"\\" + stripped;  // best guess; Microsoft's open answers for it
}

// ---- the console hardware's part ----------------------------------------------------------------------------------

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

// The request's options, in the words of Microsoft's public documentation of the console's DSTORAGE_REQUEST_OPTIONS
// (dstorage_xs.h, docs.xbox.com): bit 0 ZlibDecompress; bits 1-4 BcpackMode; bits 5-20 SwizzleMode; bit 21
// DestinationIsPhysicalPages; bit 22 SourceType (1 memory); bit 23 SourceIsPhysicalPages.
constexpr unsigned long long kOptionZlib = 1;
constexpr unsigned long long kOptionsBcpack = 0x1E;
constexpr unsigned long long kOptionPageEntry = 1ull << 21;  // the destination is named by page-table entries
constexpr unsigned long long kOptionSourceMemory = 1ull << 22;
constexpr unsigned long long kPageBytes = 0x10000;  // one page a page-table entry names

// xmem.dll's writer into the physical pages entries name, and its memory of those pages (xmem.h), found in the
// process when first needed.
using WritePagesFn = int(__stdcall*)(const unsigned long long*, unsigned long long, const void*, unsigned long long);
using PageMemoryFn = int(__stdcall*)(const unsigned long long*, unsigned long long, void**);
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

// BCPack is unpacked through whiwhi_bcpack.dll beside this library (weave/bcpack_bridge over bcpack-rs, built
// separately, docs/BUILD-AND-RUN.md), where the console's hardware does it. Found when first needed.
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
        logf("BCPack: %s\n", fn ? "unpacked by whiwhi_bcpack.dll beside this library"
                                : "whiwhi_bcpack.dll is not beside this library - BCPack pieces are not unpacked yet");
        return fn;
    }();
    return found;
}

// What the hardware's part of one request needs, kept until Microsoft hands its bytes over. Microsoft hands each one
// back with the destination it was given: the program's memory, or (into pages) memory of this library's own that
// the decoding is done in.
struct Order {
    unsigned long long options = 0;
    unsigned long long destination = 0;  // the program's memory, or the address of its first page-table entry
    unsigned long long place = 0;        // into pages: the place in the first page
    unsigned long destination_bytes = 0;
    unsigned long intermediate = 0;      // zlib and BCPack: the size between them
    unsigned char* own = nullptr;        // into pages: this library's memory, given to Microsoft as the destination
};
std::mutex g_orders_lock;
std::map<const void*, std::deque<Order>> g_orders;

// A state of the hardware's part, said once per kind (and failures up to sixteen times).
void say_once(const char* kind, const char* format, ...) {
    static std::mutex lock;
    static std::map<std::string, int> said;
    {
        std::lock_guard<std::mutex> guard(lock);
        if (said[kind]++ >= (std::strncmp(kind, "failed", 6) == 0 ? 16 : 1)) {
            return;
        }
    }
    char text[1024];
    va_list ap;
    va_start(ap, format);
    std::vsnprintf(text, sizeof(text), format, ap);
    va_end(ap);
    logf("%s\n", text);
}

unsigned long long entries_of(const Order& o) {
    return (o.place + o.destination_bytes + kPageBytes - 1) / kPageBytes;
}

bool entries_named(const Order& o) {
    const auto* entries = reinterpret_cast<const volatile unsigned long long*>(o.destination);
    for (unsigned long long i = 0; i < entries_of(o); ++i) {
        if (entries[i] == 0) {
            return false;
        }
    }
    return true;
}

// The hardware's part of one request: unpack (zlib, then BCPack, the order of the console's hardware) and put the
// bytes in their place. Returns what really happened.
long carry_out(const Order& o, const MsDecodingRequest& r) {
    const unsigned long long other = o.options & ~(kOptionZlib | kOptionsBcpack | kOptionPageEntry | kOptionSourceMemory);
    if (other) {
        say_once("other options", "options 0x%llx: a part of the console's hardware this library does not carry out yet "
                                  "(swizzle, or a source in physical pages); the request's status says so",
                 o.options);
        return kNotYet;
    }
    const bool by_entries = (o.options & kOptionPageEntry) != 0;
    const bool zlib = (o.options & kOptionZlib) != 0;
    const unsigned bcpack = static_cast<unsigned>((o.options & kOptionsBcpack) >> 1);
    const unsigned char* bytes = static_cast<const unsigned char*>(r.source);
    std::size_t size = static_cast<std::size_t>(r.source_size);
    // Into the program's memory the bytes are unpacked in this library's memory first and handed over in one copy (the
    // program asks some of its memory as write-combined, where a decoder that reads back is about thirty times
    // slower; measured 2026-11-29). Into pages they are unpacked in the memory Microsoft was given, which is this
    // library's.
    std::vector<unsigned char> inflated, blocks;
    if (zlib) {
        const unsigned long room = bcpack ? o.intermediate : o.destination_bytes;
        if (!room) {
            say_once("failed: zlib and BCPack", "zlib and BCPack without the size between them: not unpacked");
            return kFail;
        }
        unsigned char* out = nullptr;
        if (by_entries && !bcpack) {
            out = o.own;
        } else {
            inflated.resize(room);
            out = inflated.data();
        }
        const whiwhi::weave::InflateOutcome d = whiwhi::weave::inflate_zlib(bytes, size, out, room);
        if (d.result != whiwhi::weave::InflateResult::ok) {
            say_once("failed: zlib", "a zlib piece of %zu bytes did not decode (%s; %zu bytes used, %zu of %lu made); "
                                     "nothing was written",
                     size, whiwhi::weave::inflate_result_name(d.result), d.consumed, d.produced, room);
            return kFail;
        }
        bytes = out;
        size = d.produced;
    }
    if (bcpack) {
        if (!bcpack_unpack()) {
            return kNotYet;
        }
        unsigned char* out = nullptr;
        if (by_entries) {
            out = o.own;
        } else {
            blocks.resize(o.destination_bytes);
            out = blocks.data();
        }
        char why[160] = {};
        const int u = bcpack_unpack()(bcpack, bytes, size, out, o.destination_bytes, why, sizeof(why));
        if (u != 0) {
            say_once(u == 1 ? "failed: BCPack mode" : "failed: BCPack", "BCPack mode %u, %zu bytes: %s (%s); nothing was written",
                     bcpack, size, u == 1 ? "not yet" : "did not unpack", why);
            return u == 1 ? kNotYet : kFail;
        }
        bytes = out;
        size = o.destination_bytes;
    }
    size = std::min<std::size_t>(size, o.destination_bytes);
    if (!by_entries) {
        std::memcpy(reinterpret_cast<void*>(o.destination), bytes, size);
        return 0;
    }
    // Into the pages the program's entries name when the bytes are there (as the console's storage engine writes
    // through them); a page the program has not named yet is waited for.
    if (!entries_named(o)) {
        say_once("waits", "bytes into physical pages wait until the program names their page (first seen)");
        while (!entries_named(o)) {
            Sleep(1);
        }
    }
    const WritePagesFn writer = write_pages();
    if (!writer) {
        say_once("failed: xmem", "the physical pages cannot be reached (xmem.dll is not in the process)");
        return kFail;
    }
    if (!writer(reinterpret_cast<const unsigned long long*>(o.destination), o.place, bytes, size)) {
        say_once("failed: pages", "the pages the entries at 0x%llx name, from place 0x%llx on, cannot be written (xmem.dll "
                                  "says why); nothing was written",
                 o.destination, o.place);
        return kFail;
    }
    return 0;
}

long answer(const MsDecodingRequest& r) {
    Order o;
    {
        std::lock_guard<std::mutex> guard(g_orders_lock);
        const auto it = g_orders.find(r.destination);
        if (it == g_orders.end() || it->second.empty()) {
            say_once("failed: unknown", "Microsoft handed over a request this library did not give it (destination %p)",
                     r.destination);
            return kFail;
        }
        o = it->second.front();
        it->second.pop_front();
        if (it->second.empty()) {
            g_orders.erase(it);
        }
    }
    const long result = carry_out(o, r);
    delete[] o.own;
    return result;
}

// Takes what Microsoft hands over in its place for a program's own decoding, for as long as the process lives.
void decode(void* place) {
    const HANDLE event = call<HANDLE>(place, kDecodingGetEvent);
    MsDecodingRequest requests[16];
    MsDecodingResult results[16];
    for (;;) {
        WaitForSingleObject(event, INFINITE);
        for (;;) {
            unsigned long n = 0;
            if (call<long>(place, kDecodingGetRequests, 16ul, requests, &n) < 0 || n == 0) {
                break;
            }
            for (unsigned long i = 0; i < n; ++i) {
                results[i] = MsDecodingResult{requests[i].id, answer(requests[i]), 0};
            }
            call<long>(place, kDecodingSetRequestResults, n, results);
        }
    }
}

void start_decoding(void* factory) {
    static std::once_flag once;
    std::call_once(once, [factory] {
        void* place = nullptr;
        if (call<long>(factory, kQueryInterface, &kPcCustomDecompressionQueueIid, &place) < 0 || !place) {
            logf("Microsoft's DirectStorage has no place for a program's own decoding here: zlib, BCPack and writes "
                 "into physical pages are not yet carried out\n");
            return;
        }
        const unsigned n = std::max(2u, std::min(8u, std::thread::hardware_concurrency() / 4));
        for (unsigned i = 0; i < n; ++i) {
            std::thread([place] { decode(place); }).detach();
        }
    });
}

// ---- the factory and the queue the program holds ------------------------------------------------------------------

struct Factory {
    void** vt;
    std::atomic<long> refs{1};
    void* ms = nullptr;  // Microsoft's factory
};

struct Queue {
    void** vt;
    std::atomic<long> refs{1};
    void* ms = nullptr;       // Microsoft's queue
    HANDLE errors = nullptr;  // the wait for Microsoft's first error report of this queue
};

// Microsoft's queue reports its failures through an event and a record (GetErrorEvent, RetrieveErrorRecord); the
// first report of each queue is written down, beside the program's flow (a wait of Windows' thread pool).
void CALLBACK queue_failed(void* context, BOOLEAN) {
    auto* q = static_cast<Queue*>(context);
    alignas(8) unsigned char record[kErrorRecordBytes] = {};
    call<void>(q->ms, kQueueRetrieveErrorRecord, static_cast<void*>(record));
    say_once("failed: a queue", "Microsoft's DirectStorage reports %lu failure(s) on a queue; the first: 0x%08lx "
                                "(command type %lu)",
             rd32(record), rd32(record + 8), rd32(record + 12));
}

long __stdcall f_qi(Factory* self, const GUID* riid, void** pp) {
    if (!riid || !pp) {
        return kPointer;
    }
    if (same_iid(riid, &kConsoleFactoryIid) || same_iid(riid, &kIUnknownIid)) {
        *pp = self;
        self->refs.fetch_add(1);
        return 0;
    }
    return call<long>(self->ms, kQueryInterface, riid, pp);
}
unsigned long __stdcall f_addref(Factory* self) {
    return static_cast<unsigned long>(self->refs.fetch_add(1) + 1);
}
unsigned long __stdcall f_release(Factory* self) {
    const long r = self->refs.fetch_sub(1) - 1;
    if (r == 0) {
        call<unsigned long>(self->ms, kRelease);
        delete self;
    }
    return static_cast<unsigned long>(r);
}

void** queue_vtable();

// The name the program passed at a place, written down once per place.
void say_name(const char* place, const GUID* riid) {
    char kind[48];
    std::snprintf(kind, sizeof(kind), "name at %s", place);
    say_once(kind, "%s: the program's name %s; Microsoft is asked with its own", place, iid_text(riid).c_str());
}

// +0x50 (and +0x18, where Microsoft's own CreateQueue is): the console's description has Microsoft's shape; its last
// field, 1, names no device, which is what Microsoft's queue takes when every destination is memory.
long __stdcall f_createqueue(Factory* self, const unsigned char* desc, const GUID* riid, void** out) {
    if (!out) {
        return kPointer;
    }
    *out = nullptr;
    if (!desc) {
        return kPointer;
    }
    MsQueueDesc d{};
    d.source_type = rd64(desc + 0x00);
    std::memcpy(&d.capacity, desc + 0x08, 2);
    d.priority = static_cast<signed char>(desc[0x0a]);
    d.name = reinterpret_cast<const char*>(rd64(desc + 0x10));
    d.device = nullptr;
    void* ms = nullptr;
    say_name("CreateQueue", riid);
    const long hr = call<long>(self->ms, kFactoryCreateQueue, static_cast<const void*>(&d), &kPcQueueIid, &ms);
    if (hr < 0 || !ms) {
        say_once("failed: CreateQueue", "CreateQueue (source type %llu, capacity %u, priority %d, name %s): Microsoft's "
                                        "DirectStorage answered 0x%08lx",
                 d.source_type, d.capacity, d.priority, iid_text(riid).c_str(), hr);
        return hr < 0 ? hr : kFail;
    }
    auto* q = new Queue{};
    q->vt = queue_vtable();
    q->ms = ms;
    const HANDLE event = call<HANDLE>(ms, kQueueGetErrorEvent);
    if (event) {
        RegisterWaitForSingleObject(&q->errors, event, &queue_failed, q, INFINITE, WT_EXECUTEONLYONCE);
    }
    *out = q;
    return 0;
}

long __stdcall f_openfile(Factory* self, const wchar_t* path, const GUID* riid, void** out) {
    if (!out) {
        return kPointer;
    }
    *out = nullptr;
    if (!path) {
        return kPointer;
    }
    bool existed = false;
    const std::wstring mapped = map_path(path, existed);
    say_name("OpenFile", riid);
    const long hr = call<long>(self->ms, kFactoryOpenFile, mapped.c_str(), &kPcFileIid, out);
    // Every file the program opens is named (up to 64).
    static std::atomic<int> shown{0};
    if (shown.fetch_add(1) < 64 || hr < 0) {
        logf("OpenFile: \"%ls\" -> \"%ls\" (%s), name %s: Microsoft's DirectStorage answered 0x%08lx\n", path,
             mapped.c_str(), existed ? "found" : "NOT found", iid_text(riid).c_str(), hr);
    }
    return hr;
}

long __stdcall f_createstatusarray(Factory* self, unsigned long capacity, const char* name, const GUID* riid, void** out) {
    say_name("CreateStatusArray", riid);
    const long hr = call<long>(self->ms, kFactoryCreateStatusArray, capacity, name, &kPcStatusArrayIid, out);
    if (hr < 0) {
        say_once("failed: CreateStatusArray", "CreateStatusArray (capacity %lu, name %s): Microsoft's DirectStorage answered "
                                              "0x%08lx",
                 capacity, iid_text(riid).c_str(), hr);
    }
    return hr;
}

long __stdcall f_setdebugflags(Factory* self, unsigned long flags) {
    call<void>(self->ms, kFactorySetDebugFlags, flags);
    return 0;
}

// +0x40: the console's place of the staging buffer's size (Microsoft's is +0x38).
long __stdcall f_setstaging(Factory* self, unsigned long bytes) {
    const long hr = call<long>(self->ms, kFactorySetStagingBufferSize, bytes);
    if (hr < 0) {
        say_once("failed: staging", "SetStagingBufferSize(%lu): Microsoft's DirectStorage answered 0x%08lx", bytes, hr);
    }
    return hr;
}

// +0x38 and +0x48: places the program was never seen to call; what the console has there is not known.
long __stdcall f_unknown(Factory*, void*, void*, void*, void*) {
    say_once("factory place", "factory: a place the program was not seen to call was called (not yet answered)");
    return kNotYet;
}

void** factory_vtable() {
    static void* vt[] = {reinterpret_cast<void*>(&f_qi),
                         reinterpret_cast<void*>(&f_addref),
                         reinterpret_cast<void*>(&f_release),
                         reinterpret_cast<void*>(&f_createqueue),        // +0x18 Microsoft's CreateQueue
                         reinterpret_cast<void*>(&f_openfile),           // +0x20
                         reinterpret_cast<void*>(&f_createstatusarray),  // +0x28
                         reinterpret_cast<void*>(&f_setdebugflags),      // +0x30
                         reinterpret_cast<void*>(&f_unknown),            // +0x38
                         reinterpret_cast<void*>(&f_setstaging),         // +0x40
                         reinterpret_cast<void*>(&f_unknown),            // +0x48
                         reinterpret_cast<void*>(&f_createqueue)};       // +0x50
    return vt;
}

// ---- the queue ------------------------------------------------------------------------------------------------------

void enqueue(Queue* q, const MsRequest& m) {
    call<void>(q->ms, kQueueEnqueueRequest, &m);
}

// The console's request, eight 64-bit words as the program fills them (docs/console-libs/xcrdapi-dstorage.md):
//   +0x00 options      (see kOption... above)
//   +0x08 destination  the program's memory; with bit 21 the address of its page-table entry for the first page
//   +0x10 with bit 21: the place in that first page
//   +0x18 destination bytes (32 bits)
//   +0x20 the file (Microsoft's file the program got from OpenFile); with bit 22 the source memory
//   +0x28 the place in the file
//   +0x30 source bytes (32 bits); +0x34 with zlib and BCPack the size between them
//   +0x38 (zero in every request seen; taken as the cancellation tag)
// Said as Microsoft's request: the same source, and a destination in memory. Plain bytes into the program's memory, or
// into pages the program has named when it enqueues, are read by Microsoft straight into their place; everything the
// console's hardware does on the way goes through Microsoft's place for a program's own decoding.
void __stdcall q_enqueuerequest(Queue* self, const unsigned char* r) {
    if (!r) {
        say_once("no record", "EnqueueRequest without a request: nothing given to Microsoft's queue");
        return;
    }
    const unsigned long long options = rd64(r + 0x00);
    const unsigned long long destination = rd64(r + 0x08);
    const unsigned long long place = rd64(r + 0x10);
    const unsigned long destination_bytes = rd32(r + 0x18);
    void* const source = reinterpret_cast<void*>(rd64(r + 0x20));
    const unsigned long long offset = rd64(r + 0x28);
    const unsigned long source_bytes = rd32(r + 0x30);
    const unsigned long intermediate = rd32(r + 0x34);
    const bool from_memory = (options & kOptionSourceMemory) != 0;
    const bool by_entries = (options & kOptionPageEntry) != 0;
    const bool hardware = (options & ~(kOptionPageEntry | kOptionSourceMemory)) != 0;

    MsRequest m{};
    m.types = from_memory ? 1 : 0;  // destination type 0: memory
    m.cancellation_tag = rd64(r + 0x38);
    const auto set_source = [&](unsigned long long skip, unsigned long bytes) {
        if (from_memory) {
            m.source = static_cast<unsigned char*>(source) + skip;
            m.source_offset_or_size = bytes;
        } else {
            m.source = source;
            m.source_offset_or_size = offset + skip;
            m.source_size = bytes;
        }
    };

    if (!hardware && !by_entries) {
        set_source(0, source_bytes);
        m.destination = reinterpret_cast<void*>(destination);
        m.destination_size = destination_bytes;
        m.uncompressed_size = destination_bytes;
        enqueue(self, m);
        return;
    }
    if (!hardware && by_entries && source_bytes == destination_bytes && place < kPageBytes && page_memory_of()) {
        Order o;
        o.destination = destination;
        o.place = place;
        o.destination_bytes = destination_bytes;
        const unsigned long long count = entries_of(o);
        std::vector<void*> memory(static_cast<std::size_t>(count), nullptr);
        if (entries_named(o) && page_memory_of()(reinterpret_cast<const unsigned long long*>(destination), count, memory.data())) {
            // Every page named now: Microsoft reads straight into them, one piece per run of pages that lie side by side.
            unsigned long long done = 0;
            for (std::size_t i = 0; done < source_bytes && i < memory.size(); ++i) {
                const unsigned long long start = i == 0 ? place : 0;
                unsigned char* at = static_cast<unsigned char*>(memory[i]) + start;
                unsigned long long n = std::min<unsigned long long>(source_bytes - done, kPageBytes - start);
                while (done + n < source_bytes && i + 1 < memory.size() &&
                       static_cast<unsigned char*>(memory[i + 1]) == static_cast<unsigned char*>(memory[i]) + kPageBytes) {
                    ++i;
                    n += std::min<unsigned long long>(source_bytes - done - n, kPageBytes);
                }
                MsRequest piece = m;
                set_source(done, static_cast<unsigned long>(n));
                piece.source = m.source;
                piece.source_offset_or_size = m.source_offset_or_size;
                piece.source_size = m.source_size;
                piece.destination = at;
                piece.destination_size = static_cast<unsigned long>(n);
                piece.uncompressed_size = static_cast<unsigned long>(n);
                enqueue(self, piece);
                done += n;
            }
            return;
        }
    }
    // The console's hardware's part.
    Order o;
    o.options = options;
    o.destination = destination;
    o.place = by_entries ? place : 0;
    o.destination_bytes = destination_bytes;
    o.intermediate = intermediate;
    const void* key = reinterpret_cast<const void*>(destination);
    if (by_entries) {
        o.own = new (std::nothrow) unsigned char[destination_bytes ? destination_bytes : 1];
        key = o.own;
    }
    {
        std::lock_guard<std::mutex> guard(g_orders_lock);
        g_orders[key].push_back(o);
    }
    set_source(0, source_bytes);
    m.compression = kTheConsolesHardware;
    m.destination = const_cast<void*>(key);
    m.destination_size = destination_bytes;
    m.uncompressed_size = destination_bytes;
    enqueue(self, m);
}

long __stdcall q_qi(Queue* self, const GUID* riid, void** pp) {
    if (!riid || !pp) {
        return kPointer;
    }
    if (same_iid(riid, &kConsoleQueueIid) || same_iid(riid, &kIUnknownIid)) {
        *pp = self;
        self->refs.fetch_add(1);
        return 0;
    }
    *pp = nullptr;
    return kNoInterface;
}
unsigned long __stdcall q_addref(Queue* self) {
    return static_cast<unsigned long>(self->refs.fetch_add(1) + 1);
}
unsigned long __stdcall q_release(Queue* self) {
    const long r = self->refs.fetch_sub(1) - 1;
    if (r == 0) {
        if (self->errors) {
            UnregisterWaitEx(self->errors, INVALID_HANDLE_VALUE);
        }
        call<unsigned long>(self->ms, kRelease);
        delete self;
    }
    return static_cast<unsigned long>(r);
}

// Every other place of the queue is Microsoft's queue's own place: EnqueueStatus +0x20, EnqueueSignal +0x28, Submit
// +0x30, CancelRequestsWithTag +0x38, Close +0x40, GetErrorEvent +0x48, RetrieveErrorRecord +0x50, Query +0x58, and the
// later ones. Their arguments are whole registers and go on as they came.
template <int Slot>
std::uintptr_t __stdcall q_microsofts(Queue* self, std::uintptr_t a1, std::uintptr_t a2, std::uintptr_t a3) {
    return call<std::uintptr_t>(self->ms, Slot, a1, a2, a3);
}

void** queue_vtable() {
    static void* vt[] = {reinterpret_cast<void*>(&q_qi),
                         reinterpret_cast<void*>(&q_addref),
                         reinterpret_cast<void*>(&q_release),
                         reinterpret_cast<void*>(&q_enqueuerequest),  // +0x18
                         reinterpret_cast<void*>(&q_microsofts<4>),
                         reinterpret_cast<void*>(&q_microsofts<5>),
                         reinterpret_cast<void*>(&q_microsofts<6>),
                         reinterpret_cast<void*>(&q_microsofts<7>),
                         reinterpret_cast<void*>(&q_microsofts<8>),
                         reinterpret_cast<void*>(&q_microsofts<9>),
                         reinterpret_cast<void*>(&q_microsofts<10>),
                         reinterpret_cast<void*>(&q_microsofts<11>),
                         reinterpret_cast<void*>(&q_microsofts<12>),
                         reinterpret_cast<void*>(&q_microsofts<13>),
                         reinterpret_cast<void*>(&q_microsofts<14>),
                         reinterpret_cast<void*>(&q_microsofts<15>)};
    return vt;
}

} // namespace

extern "C" __declspec(dllexport) long __stdcall DStorageGetFactory(const GUID* riid, void** factory) {
    if (!factory) {
        return kPointer;
    }
    *factory = nullptr;
    const Microsoft& m = microsoft();
    if (!m.get_factory) {
        static std::once_flag once;
        std::call_once(once, [] {
            logf("DStorageGetFactory: Microsoft's DirectStorage for Windows (dstorage.dll and dstoragecore.dll) is not "
                 "beside the program: not yet\n");
        });
        return kPending;
    }
    if (riid && !same_iid(riid, &kConsoleFactoryIid)) {
        // A name of Microsoft's own: its own factory answers.
        return m.get_factory(riid, factory);
    }
    void* ms = nullptr;
    const long hr = m.get_factory(&kPcFactoryIid, &ms);
    if (hr < 0 || !ms) {
        logf("DStorageGetFactory: Microsoft's DirectStorage (%ls) answered 0x%08lx\n", m.path, hr);
        return hr < 0 ? hr : kFail;
    }
    start_decoding(ms);
    auto* f = new Factory{};
    f->vt = factory_vtable();
    f->ms = ms;
    *factory = f;
    static std::once_flag once;
    std::call_once(once, [&m] {
        logf("DStorageGetFactory: the program's DirectStorage goes into Microsoft's DirectStorage for Windows (%ls)\n",
             m.path);
    });
    return 0;
}
