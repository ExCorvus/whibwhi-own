// Implementation of our d3d12_xs.dll. See d3d12_xs.h.
//
// The device the game gets is a wrapper around a real PC D3D12 device (D3D12CreateDevice from d3d12.dll). The
// wrapper's vtable forwards the standard slots to the PC object and answers the console-only slots itself.
// Every slot the game calls is logged the first time, so a boot shows exactly which slots it uses and in what
// order; the ones not implemented return E_NOTIMPL. Implemented beyond forwarding:
//
//   device slot 8    CreateCommandQueue    real PC queue, itself wrapped
//   device slot 9    CreateCommandAllocator  real PC allocator, itself wrapped (the console allocator's own slot 9
//                                            names the program's function for the allocator's memory; kept on it)
//   device slot 14   CreateDescriptorHeap  real PC descriptor heap, itself wrapped
//   device slot 48   the console's second queue-creating call: a real PC queue of the type and priority asked
//   queue  slot 10   ExecuteCommandLists   forwarded with each list translated back to its PC object
//   any forwarded call: an argument that is one of our wrappers is replaced by the PC object behind it
//   structure-returning methods (device 25, 26, 43; descriptor heap 8, 9, 10; queue 18): forwarded with the
//                                          first two arguments swapped, see struct_return_thunk
//   device slot 73   the console's command-list creating call: a real PC command list, wrapped
//   device slot 74   pool registration     the pool's own memory is opened as a heap on the PC device (no copy)
//   device slot 76   a committed resource  (asked by the installation's upscaler) the PC device's CreateCommittedResource
//   device slots 78, 79, 80  the frame clock (interval, event offsets, waiting for a frame event): the frames
//                                          begin at the screen's refreshes as Windows gives them
//   device slot 133  a buffer placed at an address of the image's memory: that memory opened as a heap, a PC
//                                          buffer placed in it (no copy); a texture is a PC texture of its own
//   queue  slot 16   Signal; slot 18 GetTimestampFrequency; slot 35 the console's submission of command lists
//   queue  slot 31   CopyPageMappingsBatchX  recorded exactly (which pool page each page of the GPU-only view
//                                          shows); nothing reads the record yet
//   queue  slot 32   PresentX              the image's display surface is copied into a swap chain on the
//                                          window the image created and shown at the screen's next refresh
//   command list slot 148  upload memory     cut out of the program's own frame memory by the function it named
//                                          on the list's allocator
//   command list     slots written out one by one, each checking its arguments; draws are held while no
//                                          pipeline state is set (shaders are not translated yet)
//
// The slot numbers are the public D3D12 method indices, which is what the image's own calls use (its call sites
// were read and matched: 8 queue, 9 allocator, 14 descriptor heap, 26 custom heap properties, 41 command
// signature, and the console-only methods above slot 43). From the old map (deleted 2026-11-30), not read again.
#include "d3d12_xs.h"
#include "addr_bridge.h"         // the weave's own interface of whiwhi_addr.dll (AMD's address library, built on the PC)
#include "shader_access.hpp"     // what a memory, interpolation or export instruction reaches, for the look
#include "shader_check.hpp"      // a second, minimal reader of the shader tables, for the check
#include "shader_container.hpp"  // the chunks of a shader container
#include "shader_dxbc.hpp"       // the rectangle geometry shader
#include "shader_isa.hpp"        // the console instruction reader
#include "shader_pc.hpp"         // the pass that writes a PC shader for a console program, and the weave's layout
#include "shader_program.hpp"    // the packed program inside a shader container, unpacked in memory
#include "shader_shape.hpp"      // the shape of a decoded program, for the look at kept finished code
#include "shader_walk.hpp"       // the instruction walk (formats and opcodes), for the ray census
#include "xg_xs.h"  // the texture description; the library's functions are looked up by name at run time
#include "xmem.h"   // the memory library's region records; its functions are looked up by name at run time

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>  // K32GetModuleInformation: the address range of the game's FSR file (fsr_shader)

// d3d12.h declares D3D12SerializeVersionedRootSignature with C++ linkage; rename it out of the way so this
// library can export the plain name for the image's import.
#define D3D12SerializeVersionedRootSignature d3d12_pc_declared_serialize
#define D3D12CreateRootSignatureDeserializer d3d12_pc_declared_deserializer
#include <d3d12.h>
#undef D3D12SerializeVersionedRootSignature
#undef D3D12CreateRootSignatureDeserializer

#include <dxgi1_2.h>  // the swap chain description the PC library takes
#include <dxgi1_4.h>  // Windows' adapter by its LUID, for the device's IDXGIDevice
#include <intrin.h>

#include <algorithm>
#include <atomic>
#include <climits>
#include <condition_variable>
#include <deque>
#include <string>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <tlhelp32.h>
#include <cwctype>
#include <thread>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#pragma comment(lib, "d3d12.lib")

namespace {

std::mutex g_log;
std::set<unsigned long long> g_seen;  // (kind id << 32) | vtable slot, logged once each

void logf(const char* format, ...) {
    std::lock_guard<std::mutex> lock(g_log);
    std::fprintf(stderr, "[d3d12_xs] ");
    va_list ap;
    va_start(ap, format);
    std::vfprintf(stderr, format, ap);
    va_end(ap);
    std::fflush(stderr);
}

// The first call of a method that is not provided yet says where it was called from (the address the call
// returns to) and what it was given, so the call can be read in the image.
void want(const void* from, const char* format, ...);

// Measuring is a run of its own (ExCorvus, 2026-11-28: "the test script might introduce delay too", "we need to make
// 2 runs all the time"). The notes below that only measure - where a request comes from, where its pieces lie, the
// shapes of its code, the flow of requests, the rhythm, the heaps compared and listened to, the frame ring, the ray
// census - run on the program's own threads and on its clock. They are on only when WHIWHI_MEASURE=1; without it the
// library only answers. What it answers is the same either way.
bool measuring() {
    static const bool on = [] {
        char v[8] = {};
        return GetEnvironmentVariableA("WHIWHI_MEASURE", v, sizeof(v)) > 0 && v[0] == '1';
    }();
    return on;
}

bool can_read(const void* address, std::size_t bytes);  // defined below, with the command-list checks

// The trail (a measuring run with the first way accepted, WHIWHI_FIRST_WAY=1): what the program asks of a command
// list, call by call, as the last lines of a ring kept per thread - so that at a draw the calls before it can be
// said in their order. It answers what the program itself sets around a draw (ExCorvus, 2026-11-29: "measure
// first"): a stored pipeline drawn with directly carries no cull or fill setting in its notes, and what stands in
// for it is read from the program's calls, not taken from Windows' defaults. Numbers and words only.
namespace trail {
constexpr int kLines = 160;
constexpr int kWidth = 200;
struct Ring {
    char line[kLines][kWidth];
    unsigned long long next = 0;
};

bool on() {
    static const bool value = [] {
        char text[8] = {};
        return measuring() && GetEnvironmentVariableA("WHIWHI_FIRST_WAY", text, sizeof(text)) == 1 && text[0] == '1';
    }();
    return value;
}

Ring& ring() {
    thread_local std::unique_ptr<Ring> mine;
    if (!mine) {
        mine = std::make_unique<Ring>();
    }
    return *mine;
}

void note(const char* format, ...) {
    if (!on()) {
        return;
    }
    Ring& r = ring();
    char* line = r.line[r.next++ % kLines];
    va_list ap;
    va_start(ap, format);
    std::vsnprintf(line, kWidth, format, ap);
    va_end(ap);
}

// A call of a list method the weave does not look into: its slot, its first four arguments, and for an argument
// that points at readable memory the first six words there (a viewport, a rectangle, four blend numbers).
void call(const char* how, const void* list, int slot, void* const* a) {
    if (!on()) {
        return;
    }
    char words[96] = {};
    int at = 0;
    for (int i = 0; i < 3 && at == 0; ++i) {
        if (reinterpret_cast<std::uintptr_t>(a[i]) > 0x10000 && (reinterpret_cast<std::uintptr_t>(a[i]) & 3) == 0 &&
            can_read(a[i], 24)) {
            const auto* w = static_cast<const unsigned*>(a[i]);
            at = std::snprintf(words, sizeof(words), " | at argument %d: %08x %08x %08x %08x %08x %08x", i + 1, w[0],
                               w[1], w[2], w[3], w[4], w[5]);
        }
    }
    note("list %p slot %d (%s): %p %p %p %p%s", list, slot, how, a[0], a[1], a[2], a[3], words);
}

// This thread's last lines, oldest first.
void say(const char* why, int last) {
    if (!on()) {
        return;
    }
    Ring& r = ring();
    const unsigned long long have = r.next < static_cast<unsigned long long>(kLines) ? r.next : kLines;
    const unsigned long long n = have < static_cast<unsigned long long>(last) ? have : last;
    std::lock_guard<std::mutex> lock(g_log);
    std::fprintf(stderr, "[d3d12_xs] [trail] %s - the %llu call(s) before it on this thread (%lu), oldest first:\n", why,
                 n, GetCurrentThreadId());
    for (unsigned long long i = r.next - n; i < r.next; ++i) {
        std::fprintf(stderr, "[d3d12_xs] [trail]   %s\n", r.line[i % kLines]);
    }
    std::fflush(stderr);
}
}  // namespace trail

// Fingerprints of shaders, for comparing the two ways the program hands its shaders over (measuring run): the 16
// bytes a shader's own description carries about it - a container's 'HASH' part, a finished program's note. Kept
// in memory and written as text to %LOCALAPPDATA%\whiwhi\fingerprints\<name>.txt. A fingerprint is not the shader
// (AGENTS.md rule 5); nothing of it belongs in the repository.
namespace fingerprints {
struct Set {
    const char* name;
    SRWLOCK lock = SRWLOCK_INIT;
    std::set<std::string> seen;
};

void write_locked(Set& set) {
    char base[MAX_PATH];
    const DWORD n = GetEnvironmentVariableA("LOCALAPPDATA", base, sizeof(base));
    if (n == 0 || n >= sizeof(base)) {
        return;
    }
    const std::string folder = std::string(base) + "\\whiwhi\\fingerprints";
    CreateDirectoryA((std::string(base) + "\\whiwhi").c_str(), nullptr);
    CreateDirectoryA(folder.c_str(), nullptr);
    std::FILE* file = nullptr;
    if (fopen_s(&file, (folder + "\\" + set.name + ".txt").c_str(), "wb") != 0 || !file) {
        return;
    }
    for (const std::string& text : set.seen) {
        std::fprintf(file, "%s\n", text.c_str());
    }
    std::fclose(file);
}

// Written again each time the number of different ones reaches a power of two (from 16 on), and by write().
void add(Set& set, const std::uint8_t* bytes, std::size_t size) {
    static const char digits[] = "0123456789abcdef";
    std::string text;
    for (std::size_t i = 0; i < size; ++i) {
        text += digits[bytes[i] >> 4];
        text += digits[bytes[i] & 15];
    }
    AcquireSRWLockExclusive(&set.lock);
    if (set.seen.insert(std::move(text)).second) {
        const std::size_t count = set.seen.size();
        if (count >= 16 && (count & (count - 1)) == 0) {
            write_locked(set);
        }
    }
    ReleaseSRWLockExclusive(&set.lock);
}

std::size_t write(Set& set) {
    AcquireSRWLockExclusive(&set.lock);
    write_locked(set);
    const std::size_t count = set.seen.size();
    ReleaseSRWLockExclusive(&set.lock);
    return count;
}

Set g_containers{"containers"};
Set g_notes{"notes"};
}  // namespace fingerprints

namespace flow {
void note_order(int slot);
double run_seconds();
}

// The rhythm of the program's other systems, looked at from outside (ExCorvus, 2026-11-28: "we should look at the
// other boys, the watchdog, framepacer and all that"): once a second, on its own thread, how many pictures the
// program presented, how many frame events it waited for and how long those waits took, how many command lists it
// handed to its queues, and the longest stretch without a present - on the clock of the process, like the boot
// tool's watchdog reports. A second in which nothing came is written too. Counts only; nothing answered differently.
void compare_heaps(double seconds);  // defined below, after can_read
void listen_beat();                  // defined below, after compare_heaps
namespace rhythm {
std::atomic<unsigned long long> presents{0}, waits{0}, waited_us{0}, submits{0}, lists{0};
// Draws and dispatches recorded on the PC lists, and those held because no pipeline this library made was set.
std::atomic<unsigned long long> draws_done{0}, draws_held{0}, dispatches_done{0}, dispatches_held{0};
std::atomic<long long> last_present_us{-1}, longest_gap_us{0};

long long now_us() {
    return static_cast<long long>(flow::run_seconds() * 1e6);
}

void start() {
    static std::once_flag once;
    std::call_once(once, [] {
        std::thread([] {
            for (unsigned tick = 1;; ++tick) {
                Sleep(1000);
                const long long now = now_us();
                if (tick % 10 == 0) {
                    compare_heaps(now / 1e6);
                }
                const long long last = last_present_us.load();
                long long gap = longest_gap_us.exchange(0);
                if (last >= 0 && now - last > gap) {
                    gap = now - last;  // a present that has not come yet counts as a gap up to now
                }
                const unsigned long long p = presents.exchange(0), w = waits.exchange(0), wu = waited_us.exchange(0),
                                         s = submits.exchange(0), l = lists.exchange(0);
                logf("[rhythm] %.1f s of the process: %llu presents, the longest stretch without one %.0f ms; %llu frame "
                     "waits, %.0f ms waited together; %llu submissions to the queues, %llu command lists; draws %llu "
                     "recorded, %llu held; dispatches %llu recorded, %llu held (no pipeline)\n",
                     now / 1e6, p, gap / 1e3, w, wu / 1e3, s, l, draws_done.exchange(0), draws_held.exchange(0),
                     dispatches_done.exchange(0), dispatches_held.exchange(0));
            }
        }).detach();
    });
}

void note_present() {
    if (!measuring()) {
        return;
    }
    start();
    ++presents;
    const long long now = now_us();
    const long long last = last_present_us.exchange(now);
    if (last >= 0) {
        long long gap = now - last, seen = longest_gap_us.load();
        while (gap > seen && !longest_gap_us.compare_exchange_weak(seen, gap)) {
        }
    }
}

void note_wait(long long us) {
    if (!measuring()) {
        return;
    }
    start();
    ++waits;
    waited_us += static_cast<unsigned long long>(us > 0 ? us : 0);
}

void note_submit(unsigned count) {
    if (!measuring()) {
        return;
    }
    start();
    ++submits;
    lists += count;
    listen_beat();
}
}  // namespace rhythm
bool can_read(const void* address, std::size_t bytes);  // defined below, with the command-list checks

// Is the compiled code handed to device slots 57 and 67 the same code as inside the containers this library
// translates (slot 86)? Each program is named by a hash of its words, first word through the end-of-program word;
// only the hashes are kept, and only counts are logged.
namespace compiled_match {
SRWLOCK lock = SRWLOCK_INIT;
std::unordered_set<unsigned long long> translated;  // programs inside the containers this library translates
std::unordered_set<unsigned long long> handed[2];   // programs handed to slot 57 [0] and slot 67 [1]

unsigned long long hash(const std::uint8_t* bytes, std::size_t count) {
    unsigned long long h = 0xcbf29ce484222325ull;
    for (std::size_t i = 0; i < count; ++i) {
        h = (h ^ bytes[i]) * 0x100000001b3ull;
    }
    return h;
}

std::string summary() {
    AcquireSRWLockShared(&lock);
    std::size_t both[2] = {};
    for (int s = 0; s < 2; ++s) {
        for (unsigned long long h : handed[s]) {
            both[s] += translated.count(h);
        }
    }
    char text[400];
    std::snprintf(text, sizeof(text),
                  "compiled code: %zu different programs inside the containers translated (slot 86); slot 57 handed "
                  "%zu different, %zu of them the same as one of those; slot 67 handed %zu different, %zu the same",
                  translated.size(), handed[0].size(), both[0], handed[1].size(), both[1]);
    ReleaseSRWLockShared(&lock);
    return text;
}

void note_translated(const std::uint8_t* code, std::size_t bytes) {
    if (!measuring()) {
        return;
    }
    const unsigned long long h = hash(code, bytes);
    AcquireSRWLockExclusive(&lock);
    const bool added = translated.insert(h).second;
    const std::size_t n = translated.size();
    ReleaseSRWLockExclusive(&lock);
    if (added && n >= 256 && (n & (n - 1)) == 0) {
        logf("%s\n", summary().c_str());
    }
}

void note_handed(int slot, const std::uint8_t* code, std::size_t bytes) {
    const unsigned long long h = hash(code, bytes);
    AcquireSRWLockExclusive(&lock);
    handed[slot == 57 ? 0 : 1].insert(h);
    ReleaseSRWLockExclusive(&lock);
}
}  // namespace compiled_match

// Device slots 57 and 67: their first argument is a root signature followed by (pointer, length) pairs
// (FINDINGS 2026-11-28). Each pair is looked at for its shape only - its length, whether its place is 0x100-aligned,
// and, for an aligned one, whether a walk of the console's instruction formats (shader_walk) from its first word
// lands on an end-of-program word and the rest up to the length is the filler word 0xBF9F0000, as in the
// program's modules. No bytes are logged: shapes and counts only. The first 6 calls each, then a count of shapes
// per pair at every power of two of calls.
void* xmem_function(const char* name);  // defined below

// Where a piece handed to slot 57 or 67 lies (ExCorvus, 2026-11-28: some shaders are handed over, some are
// "heaped" - already in the program's memory). Named by what holds the place: one of the memory library's regions
// (its kind, size, and the type, protect and attributes words as the program gave them, not read further), or what
// Windows reports for it (private, mapped, or a loaded file and its module). The first time a region is named is
// kept, on the process clock.
namespace code_place {
std::mutex lock;
std::vector<WhiwhiXmemRegion> regions;
std::map<std::string, double> first_seen;

std::string of(unsigned long long address) {
    std::lock_guard<std::mutex> hold(lock);
    using Regions = unsigned long long (*)(WhiwhiXmemRegion*, unsigned long long);
    static const auto list = reinterpret_cast<Regions>(xmem_function("whiwhi_xmem_regions"));
    for (int pass = 0; pass < 2; ++pass) {
        for (const WhiwhiXmemRegion& r : regions) {
            const auto base = reinterpret_cast<unsigned long long>(r.base);
            if (address >= base && address < base + r.bytes) {
                char text[220];
                std::snprintf(text, sizeof(text),
                              "memory library region kind %lu at 0x%llx, 0x%llx bytes, type 0x%lx, protect 0x%lx, "
                              "attributes 0x%llx",
                              r.kind, base, r.bytes, r.type, r.protect, r.attributes);
                return text;
            }
        }
        if (pass == 0 && list) {
            regions.resize(static_cast<std::size_t>(list(nullptr, 0)) + 256);
            regions.resize(static_cast<std::size_t>(std::min<unsigned long long>(
                list(regions.data(), regions.size()), regions.size())));
        }
    }
    MEMORY_BASIC_INFORMATION info{};
    if (!VirtualQuery(reinterpret_cast<void*>(address), &info, sizeof(info))) {
        return "no memory Windows knows";
    }
    char text[MAX_PATH + 160];
    if (info.Type == MEM_IMAGE) {
        char file[MAX_PATH] = "?";
        GetModuleFileNameA(static_cast<HMODULE>(info.AllocationBase), file, sizeof(file));
        const char* name = std::strrchr(file, '\\');
        std::snprintf(text, sizeof(text), "a loaded file, %s (protect 0x%lx)", name ? name + 1 : file, info.Protect);
    } else {
        std::snprintf(text, sizeof(text), "Windows memory type 0x%lx from 0x%llx (not the memory library's), protect 0x%lx",
                      info.Type, reinterpret_cast<unsigned long long>(info.AllocationBase), info.Protect);
    }
    return text;
}

void note_first(const std::string& place, int slot) {
    std::lock_guard<std::mutex> hold(lock);
    if (first_seen.emplace(place, flow::run_seconds()).second) {
        logf("device slot %d: a piece first seen in %s, at %.3f s\n", slot, place.c_str(), first_seen[place]);
    }
}
// For the containers of slots 62 and 86: the place of each one counted by slot and stage; the counts are written
// at every power of two (from 8) of the slot's containers.
void count(int slot, const char* what, const void* address) {
    if (!measuring()) {
        return;
    }
    ULONG_PTR low = 0, high = 0;
    GetCurrentThreadStackLimits(&low, &high);
    const auto at = reinterpret_cast<ULONG_PTR>(address);
    const std::string place = (at >= low && at < high) ? std::string("the stack of the thread that asks")
                                                       : of(reinterpret_cast<unsigned long long>(address));
    note_first(place, slot);
    static std::map<std::string, unsigned long long> counts;
    static std::map<int, unsigned long long> per_slot;
    std::lock_guard<std::mutex> hold(lock);
    ++counts["slot " + std::to_string(slot) + " " + what + " in " + place];
    const unsigned long long n = ++per_slot[slot];
    if (n >= 8 && (n & (n - 1)) == 0) {
        logf("device slot %d after %llu containers, where they lie:\n", slot, n);
        const std::string prefix = "slot " + std::to_string(slot) + " ";
        for (const auto& [key, c] : counts) {
            if (key.rfind(prefix, 0) == 0) {
                logf("  %s: %llu\n", key.c_str(), c);
            }
        }
    }
}
}  // namespace code_place

// Which of the program's passes a pipeline request comes from (ExCorvus, 2026-11-28: the lighting is one setting
// made of parts that take different paths). The passes are the functions the set-up function fn 0xcba630 calls,
// each named by the shader names it hands to the effect loader (FINDINGS 2026-11-28 "how the program's passes hand
// over their shaders"). At each request the thread's stack is walked (the image's unwind tables are registered by
// the loader); the innermost frame inside one of these functions names the pass. Without one, the two outermost
// frames in the image are named instead. Counts per slot at every power of two from 8; the first 3 walks per slot
// are written out as image offsets.
namespace lighting_map {
struct Pass {
    unsigned long long start, bytes;
    const char* name;
};
constexpr Pass kPasses[] = {
    {0xcc5160, 1649, "bvh_skinning"},          {0x5708f50, 2154, "indirect_light_probes"},
    {0xcc4b00, 1618, "indirect_diffuse_lighting"}, {0xccc430, 3133, "sr_tracing / sr_denoising"},
    {0xcbd110, 399, "tiled / deferred lighting"},  {0xcbd670, 1418, "wdcascade"},
    {0x5704e30, 1019, "subsurfacescatter"},     {0x56ffe70, 267, "depth_pyramid"},
    {0x570c130, 4240, "compute_graph_ops"},     {0xcc69e0, 1931, "vehicleglass"},
    {0xcc7900, 2042, "weathering"},            {0xccb860, 3021, "deepsurface"},
    {0x56fffa0, 269, "shadtexture_ld"},        {0x57042b0, 799, "prefilter_env_map"},
    {0x56ff7c0, 445, "deferredmirror"},        {0x57010f0, 421, "puddledetect"},
    {0x5703690, 693, "entitymask"},            {0x570a160, 2398, "unlit_draw"},
    {0xcba630, 816, "the set-up function itself"},
};
std::mutex lock;

void note(int slot, const void* caller) {
    MEMORY_BASIC_INFORMATION info{};
    if (!measuring() || !caller || !VirtualQuery(caller, &info, sizeof(info))) {
        return;
    }
    const auto image = reinterpret_cast<unsigned long long>(info.AllocationBase);
    // Walked by hand: Windows' own walk stops at the first frame of the image (run 19:57), which is not a module it
    // has loaded. Each frame is unwound by its function's unwind data; a function without any is a leaf.
    void* frames[64] = {};
    int n = 0;
    {
        CONTEXT c{};
        RtlCaptureContext(&c);
        ULONG_PTR low = 0, high = 0;
        GetCurrentThreadStackLimits(&low, &high);
        while (n < 64 && c.Rip) {
            frames[n++] = reinterpret_cast<void*>(c.Rip);
            DWORD64 base = 0;
            if (auto* fn = RtlLookupFunctionEntry(c.Rip, &base, nullptr)) {
                void* handler = nullptr;
                DWORD64 frame = 0;
                RtlVirtualUnwind(0, base, c.Rip, fn, &c, &handler, &frame, nullptr);
            } else {
                if (c.Rsp < low || c.Rsp + 8 > high) {
                    break;
                }
                c.Rip = *reinterpret_cast<DWORD64*>(c.Rsp);
                c.Rsp += 8;
            }
            if (c.Rsp < low || c.Rsp >= high) {
                break;
            }
        }
    }
    std::vector<unsigned long long> in_image;
    const char* pass = nullptr;
    for (int i = 0; i < n; ++i) {
        const auto at = reinterpret_cast<unsigned long long>(frames[i]);
        if (at < image || at >= image + 0x10000000ull) {
            continue;
        }
        const unsigned long long offset = at - image;
        in_image.push_back(offset);
        for (const Pass& p : kPasses) {
            if (!pass && offset >= p.start && offset < p.start + p.bytes) {
                pass = p.name;
            }
        }
    }
    char key[200];
    if (pass) {
        std::snprintf(key, sizeof(key), "slot %d from the pass %s", slot, pass);
    } else if (in_image.size() >= 2) {
        std::snprintf(key, sizeof(key), "slot %d, no pass on the stack; outermost frames image+0x%llx <- image+0x%llx",
                      slot, in_image[in_image.size() - 2], in_image.back());
    } else {
        std::snprintf(key, sizeof(key), "slot %d, no pass on the stack", slot);
    }
    static std::map<std::string, unsigned long long> counts;
    static std::map<int, unsigned long long> per_slot;
    std::lock_guard<std::mutex> hold(lock);
    ++counts[key];
    const unsigned long long nth = ++per_slot[slot];
    if (nth <= 3) {
        std::string walk;
        for (unsigned long long o : in_image) {
            char item[24];
            std::snprintf(item, sizeof(item), " 0x%llx", o);
            walk += item;
        }
        logf("[lighting map] slot %d request %llu, the program's frames, innermost first:%s\n", slot, nth,
             walk.c_str());
    }
    if (nth >= 8 && (nth & (nth - 1)) == 0) {
        logf("[lighting map] slot %d after %llu requests:\n", slot, nth);
        const std::string prefix = "slot " + std::to_string(slot) + " ";
        const std::string prefix2 = "slot " + std::to_string(slot) + ",";
        for (const auto& [k, c] : counts) {
            if (k.rfind(prefix, 0) == 0 || k.rfind(prefix2, 0) == 0) {
                logf("[lighting map]   %s: %llu\n", k.c_str(), c);
            }
        }
    }
}
}  // namespace lighting_map

void note_compiled_pairs(int slot, const void* caller, const void* description) {
    static std::map<std::string, unsigned long long> shapes;
    static unsigned long long calls[2] = {};
    const auto* base = static_cast<const std::uint8_t*>(description);
    constexpr int kPairs = 12;
    if (!measuring() || !base || !can_read(base, 8 + kPairs * 16)) {
        return;
    }
    std::vector<std::string> pair_shapes;
    std::vector<std::string> places;
    std::string detail;
    for (int i = 0; i < kPairs; ++i) {
        std::uint64_t pointer = 0, length = 0;
        std::memcpy(&pointer, base + 8 + i * 16, 8);
        std::memcpy(&length, base + 16 + i * 16, 8);
        char text[200];
        if (!pointer && !length) {
            std::snprintf(text, sizeof(text), "pair %d: empty", i);
            pair_shapes.push_back(text);
            detail += std::string(" | ") + text;
            continue;
        } else if (length > (16u << 20) || !can_read(reinterpret_cast<const void*>(pointer), length ? length : 1)) {
            std::snprintf(text, sizeof(text), "pair %d: not a readable (pointer, length)", i);
            pair_shapes.push_back(text);
            detail += std::string(" | ") + text;
            break;
        }
        {
            const std::string place = code_place::of(pointer);
            code_place::note_first(place, slot);
            places.push_back("pair " + std::to_string(i) + " in " + place);
        }
        if ((pointer & 0xff) != 0 || (length & 3) != 0 || length == 0) {
            // What the block begins with, by the two container forms this library reads (their magic words only).
            std::string form;
            if (length >= 0x20) {
                const whiwhi::weave::ShaderContainer parts = whiwhi::weave::read_shader_container(
                    reinterpret_cast<const std::uint8_t*>(pointer), static_cast<std::size_t>(length));
                if (parts.kind == whiwhi::weave::ContainerKind::kDxbc && parts.ok()) {
                    form = " - a DXBC container, parts";
                    for (const whiwhi::weave::ShaderChunk& c : parts.chunks) {
                        form += std::string(" ") + c.name;
                    }
                } else if (parts.kind != whiwhi::weave::ContainerKind::kNotRecognised) {
                    form = std::string(" - ") + whiwhi::weave::container_kind_name(parts.kind) +
                           (parts.ok() ? "" : " (refused: " + parts.reason + ")");
                } else {
                    form = " - no container";
                }
            }
            std::snprintf(text, sizeof(text), "pair %d: %s, %llu bytes", i,
                          length == 0         ? "a place with length 0"
                          : (pointer & 0xff)  ? "unaligned place"
                                              : "aligned place, length not whole words",
                          static_cast<unsigned long long>(length));
            const std::string shape = text;
            pair_shapes.push_back(shape.substr(0, shape.rfind(',')) + form);
            detail += std::string(" | ") + text + form;
            continue;
        } else {
            const auto* words = reinterpret_cast<const std::uint32_t*>(pointer);
            const std::size_t count = static_cast<std::size_t>(length / 4);
            const whiwhi::weave::WalkResult walk = whiwhi::weave::walk_program(words, count);
            bool filler = walk.reached_end;
            for (std::size_t w = walk.end_word_index + 1; filler && w < count; ++w) {
                filler = words[w] == 0xBF9F0000u;
            }
            if (walk.reached_end) {
                compiled_match::note_handed(slot, reinterpret_cast<const std::uint8_t*>(pointer),
                                            (walk.end_word_index + 1) * 4);
            }
            std::snprintf(text, sizeof(text), "pair %d: aligned place, %llu bytes, walk %s%s", i,
                          static_cast<unsigned long long>(length),
                          walk.reached_end ? "reaches end-of-program" :
                          walk.stopped_unknown ? "stops on a word of no format" : "runs past the length",
                          walk.reached_end ? (filler ? ", the rest filler" : ", the rest not all filler") : "");
            const std::string shape = text;
            pair_shapes.push_back(shape.substr(0, shape.find(',')) + shape.substr(shape.find(", walk")));
            detail += std::string(" | ") + text;
            continue;
        }
        pair_shapes.push_back(text);
        detail += std::string(" | ") + text;
    }
    std::lock_guard<std::mutex> hold(g_log);
    const unsigned long long nth = ++calls[slot == 57 ? 0 : 1];
    for (const std::string& s : pair_shapes) {
        ++shapes["slot " + std::to_string(slot) + " " + s];
    }
    for (const std::string& p : places) {
        ++shapes["slot " + std::to_string(slot) + " where: " + p];
    }
    if (nth <= 6) {
        std::fprintf(stderr, "[d3d12_xs] device slot %d call %llu (returns to %p), its pairs:%s\n", slot, nth, caller,
                     detail.c_str());
        for (const std::string& p : places) {
            std::fprintf(stderr, "[d3d12_xs]   %s\n", p.c_str());
        }
    }
    if ((nth & (nth - 1)) == 0 && nth >= 8) {
        std::fprintf(stderr, "[d3d12_xs] device slot %d after %llu calls, the shapes of its pairs (%s):\n", slot, nth,
                     compiled_match::summary().c_str());
        for (const auto& [shape, n] : shapes) {
            if (shape.rfind("slot " + std::to_string(slot) + " ", 0) == 0) {
                std::fprintf(stderr, "[d3d12_xs]   %s: %llu\n", shape.c_str(), n);
            }
        }
    }
    std::fflush(stderr);
}

std::string handle_place(unsigned long long handle);

void log_slot(const char* kind, int kind_id, int slot, const void* caller, void* const* arguments) {
    want(caller, "not provided | %s method slot %d | answered not implemented", kind, slot);
    if (std::strcmp(kind, "device") == 0 && (slot == 57 || slot == 67)) {
        flow::note_order(slot);
        lighting_map::note(slot, caller);
        note_compiled_pairs(slot, caller, arguments[0]);
    }
    std::lock_guard<std::mutex> lock(g_log);
    const unsigned long long key = (static_cast<unsigned long long>(kind_id) << 32) |
                                    static_cast<unsigned>(slot);
    if (g_seen.insert(key).second) {
        std::fprintf(stderr,
                     "[d3d12_xs] %s: method slot %d (offset 0x%x) called - not provided yet, answered not "
                     "implemented (returns to %p; arguments %p %p %p %p %p %p)\n",
                     kind, slot, slot * 8, caller, arguments[0], arguments[1], arguments[2], arguments[3],
                     arguments[4], arguments[5]);
        std::fflush(stderr);
    }
    // Device slots 57, 61 and 67 (the old map, deleted 2026-11-30; not read again): what the
    // program hands them, as words - the first 0x60 bytes behind each of the first two arguments that point at
    // readable memory, and the thread. Slot 61 is the program's only way to make a sampler; its 0x54-byte
    // description is logged for every call up to 64, slots 57 and 67 for their first 6. A measurement only: the
    // answer stays "not implemented".
    if (std::strcmp(kind, "device") == 0 && (slot == 57 || slot == 61 || slot == 67)) {
        static unsigned counts[3] = {};
        unsigned& count = counts[slot == 57 ? 0 : slot == 61 ? 1 : 2];
        if (count < (slot == 61 ? 64u : 6u)) {
            ++count;
            std::fprintf(stderr, "[d3d12_xs] device slot %d call %u (thread %lu, returns to %p):\n", slot, count,
                         GetCurrentThreadId(), caller);
            for (int a = 0; a < 2; ++a) {
                MEMORY_BASIC_INFORMATION info{};
                const auto* p = static_cast<const unsigned char*>(arguments[a]);
                if (!p || !VirtualQuery(p, &info, sizeof(info)) || info.State != MEM_COMMIT ||
                    (info.Protect & (PAGE_NOACCESS | PAGE_GUARD)) ||
                    static_cast<const unsigned char*>(info.BaseAddress) + info.RegionSize < p + 0x60) {
                    std::fprintf(stderr, "[d3d12_xs]   argument %d %p: not readable memory\n", a + 1, p);
                    continue;
                }
                std::fprintf(stderr, "[d3d12_xs]   argument %d %p:", a + 1, p);
                for (int w = 0; w < 0x60; w += 4) {
                    unsigned word = 0;
                    std::memcpy(&word, p + w, 4);
                    std::fprintf(stderr, "%s%08x", w % 0x20 == 0 ? (w ? "\n[d3d12_xs]     " : " ") : " ", word);
                }
                std::fprintf(stderr, "\n");
            }
            if (slot == 61) {
                // Where the sampler would go: the place of argument 2 among the descriptor heaps made here.
                std::fprintf(stderr, "[d3d12_xs]   slot 61: argument 2 lies %s; arguments 3 and 4: %llu %llu\n",
                             handle_place(reinterpret_cast<unsigned long long>(arguments[1])).c_str(),
                             reinterpret_cast<unsigned long long>(arguments[2]),
                             reinterpret_cast<unsigned long long>(arguments[3]));
            }
            std::fflush(stderr);
        }
    }
}

// The wants ledger: a measurement only, on when WHIWHI_WANTS_LEDGER names a file. At each place where the program
// meets the weave it counts one line per (step of the program's flow, what the program asked for, what the weave
// gave), with the time of the first one (milliseconds after the ledger's first line) and the place in the program
// the first one returns to. No answer changes. The file is rewritten whenever a new line appears and at every
// 4096th call, so a run that ends early still leaves it. Numbers and words only, never the program's data.
struct Want {
    unsigned long long count = 0;
    unsigned long long first_ms = 0;
    const void* first_from = nullptr;
};
SRWLOCK g_wants_lock = SRWLOCK_INIT;
std::map<std::string, Want> g_wants;
constexpr std::size_t kWantLines = 4000;

const std::string& wants_path() {
    static const std::string path = [] {
        char value[MAX_PATH] = {};
        const DWORD n = GetEnvironmentVariableA("WHIWHI_WANTS_LEDGER", value, MAX_PATH);
        return n > 0 && n < MAX_PATH ? std::string(value) : std::string();
    }();
    return path;
}

void write_wants_locked() {
    FILE* file = nullptr;
    if (fopen_s(&file, wants_path().c_str(), "wb") != 0 || !file) {
        return;
    }
    std::fprintf(file, "# count\tfirst at (ms)\tfirst returns to\tstep | what the program asked for | what the weave "
                       "gave\n");
    for (const auto& w : g_wants) {
        std::fprintf(file, "%llu\t%llu\t%p\t%s\n", w.second.count, w.second.first_ms, w.second.first_from,
                     w.first.c_str());
    }
    std::fclose(file);
}

void want(const void* from, const char* format, ...) {
    if (wants_path().empty()) {
        return;
    }
    static const unsigned long long start = GetTickCount64();
    static std::atomic<unsigned long long> calls{0};
    char key[320];
    va_list ap;
    va_start(ap, format);
    std::vsnprintf(key, sizeof(key), format, ap);
    va_end(ap);
    const unsigned long long nth = ++calls;
    AcquireSRWLockExclusive(&g_wants_lock);
    std::string line = key;
    if (g_wants.size() >= kWantLines && g_wants.find(line) == g_wants.end()) {
        line = "ledger | more kinds of line than it keeps | counted here";
    }
    Want& w = g_wants[line];
    const bool fresh = w.count == 0;
    if (fresh) {
        w.first_ms = GetTickCount64() - start;
        w.first_from = from;
    }
    ++w.count;
    if (fresh || nth % 4096 == 0) {
        write_wants_locked();
    }
    ReleaseSRWLockExclusive(&g_wants_lock);
}

void write_wants() {
    if (wants_path().empty()) {
        return;
    }
    AcquireSRWLockExclusive(&g_wants_lock);
    write_wants_locked();
    ReleaseSRWLockExclusive(&g_wants_lock);
}

// The kinds of object the image is handed. Each is a wrapper around the PC object of the same kind.
constexpr int kDevice = 1;
constexpr int kQueue = 2;
constexpr int kList = 3;
constexpr int kHeap = 4;        // descriptor heap
constexpr int kAllocator = 5;
constexpr int kResource = 6;
constexpr int kMemoryHeap = 7;
constexpr int kPipeline = 8;
constexpr int kRootSignature = 9;
constexpr int kFence = 10;
constexpr int kQueryHeap = 11;
constexpr int kCommandSignature = 12;
constexpr int kVtableSlots = 160;

// The console's objects are not opaque to the image: it reads and writes fields inside them. Measured in the
// image's own code (the old map, deleted 2026-11-30; not read again):
//   - a command list: +0x18 current write position and +0x30 end of its command memory (when position < end the
//     image writes a command record itself, otherwise it calls a method), bytes +0x140 and +0x141, two tables of
//     dwords at +0x144 and +0x344 that it only reads, two 16-byte blocks at +0x544 and +0x554 that it writes
//     without any check, a flag byte at +0x548;
//   - the device: a byte at +0x18; when it is zero the image copies descriptor records in its own memory itself,
//     when it is non-zero it asks the device to copy (device slot 24).
// So every object the image is given starts with the method table and then this many bytes that belong to the
// image, zeroed; the weave's own fields come after them, where the image's writes cannot reach.
constexpr std::size_t kImageAreaEnd = 0x1000;
constexpr std::size_t kListWritePosition = 0x18;
constexpr std::size_t kListWriteEnd = 0x30;
constexpr std::size_t kDeviceCopiesDescriptors = 0x18;

struct Wrap {
    void** vt;  // must be first: the COM vtable pointer is the object's first field
    unsigned char image_area[kImageAreaEnd - sizeof(void*)];  // offsets 8..0xfff of the object, the image's
    void* pc;  // the PC COM object; the wrapper holds one reference on it
    std::atomic<long> refs;
    int kind_id;
    const char* kind;
    // For a resource the image placed at an address of its own: that address. For a descriptor heap: the address
    // the image sees as the heap's start (see "descriptor heaps" below), and the bytes that belong to it.
    unsigned long long title_address = 0;
    unsigned long long title_bytes = 0;
    // A buffer placed over the image's own memory (device slot 133): the PC buffer starts at the 64 KiB
    // boundary below the image's address, because a PC device places resources only on such boundaries;
    // placed_delta is the distance from that boundary to the image's address, added wherever the image names
    // an offset inside the buffer.
    bool over_image_memory = false;
    unsigned long long placed_delta = 0;
    // A depth texture the program also marked 'writable by compute' (device slot 133): the PC has no such texture,
    // so it was made as a depth target and the other mark is remembered here.
    bool wanted_writable = false;
    // A texture in rows the program placed at an address of its view for the graphics side only, made by the fork on
    // the pool's own pages (device slot 133, record_road): the pool's address of its bytes - where the processor can
    // read them. 0 for every other resource.
    unsigned long long pool_bytes_at = 0;
    // A texture the program placed at an address of its own (device slot 133): listed by that address, so that a
    // view the program asks for by the address names this texture (see "placed textures").
    bool placed_texture = false;
    // A texture the program placed at an address of its own that has a PC texture of its own (device slot 133): the
    // layout number the program described it with, and whether the follow carries its bytes to the card since the
    // program first asked to write it (resource slot 8, Map).
    unsigned console_layout = 0;
    std::atomic<bool> carried{false};
    // For a surface that can be displayed: the block asked of XMemAlloc on its behalf (see device slot 127), given
    // back with XMemFree and the same attributes when the surface goes.
    unsigned long long requested_block = 0;
    unsigned long long requested_bytes = 0;
    unsigned long long requested_attributes = 0;
    // For a fence: the completed value, at an address the image reads by itself (see "fences" below).
    volatile long long live_value = 0;
    // For a command allocator: the program's own function for the allocator's memory and the context it named with it
    // (command allocator slot 9); nullptr while the program has named none. For a command list: the allocator it
    // records with (device slot 73, command list slot 139), whose memory its upload memory comes from (slot 148).
    std::atomic<void*> memory_function{nullptr};
    std::atomic<void*> memory_context{nullptr};
    std::atomic<Wrap*> list_allocator{nullptr};
    // For a command list: what the program named for the list's own memory right after making it (command list
    // slots 132 and 131): the two sizes and the second call's number, kept as told.
    std::atomic<unsigned> own_memory_132{0};
    std::atomic<unsigned> own_memory_131{0};
    std::atomic<unsigned> own_memory_131_number{0};
    // For a command list: whether the PC list behind it is recording (between its start and its Close), and
    // what has been set on it since it started: the PC library reads the root signature and the pipeline state
    // without checking that there is one, so calls that depend on them are not passed on before they are set.
    std::atomic<bool> recording{false};
    std::atomic<bool> compute_root{false};
    std::atomic<bool> graphics_root{false};
    std::atomic<bool> pipeline_set{false};
    // Whether the last primitive topology the image set on the list is one the PC library has. Draws are held
    // while it is not: the PC library would draw them as something else.
    std::atomic<bool> topology_known{true};
    // The PC pipeline state last set on the list, and whether the topology set is the console's rectangle list
    // (drawn through the rectangle pipelines, see "rectangles" below).
    std::atomic<void*> pipeline_pc{nullptr};
    std::atomic<bool> rectangles{false};
    // For a command list: the pipeline last set on it when that one is finished code the weave keeps (see "the
    // first way" below); nullptr otherwise. Draws and dispatches are held while it is set.
    std::atomic<const Wrap*> kept_pipeline{nullptr};
    // For a command list: whether the pipeline last set on it is a compute shader of the program's handed back
    // unchanged (see "handed back unchanged" below). Draws, dispatches and indirect executions are held while it is.
    std::atomic<bool> unchanged_set{false};
    // For a pipeline: a compute shader of the program's handed back unchanged (device slot 62), nothing behind it.
    bool handed_back = false;
    // For a pipeline of a calculating shader of the program's own (device slot 62): the door's fingerprint of its
    // container (FNV-1a over its bytes) and its size, to name the frame's calculating jobs (see "the frame's
    // calculating jobs").
    unsigned long long shader_print = 0;
    unsigned long long shader_bytes = 0;
    // For a command list: the calculating shader of the program's last set on it (made through the door or handed
    // back), or nullptr.
    std::atomic<const Wrap*> program_compute{nullptr};
    // For a command list: the PC descriptor heaps last set on it (console list slot 32), set on it again after the
    // driver's FidelityFX library recorded into it with heaps of its own (ffx_border).
    ID3D12DescriptorHeap* pc_heaps[2] = {nullptr, nullptr};
    unsigned pc_heap_count = 0;
    // For a command list with the first way on (the drawing step): the graphics root signature object the program
    // set last and the PC root signature set on the PC list for graphics right now; the graphics root arguments the
    // program set since its root signature, as they were handed to the PC list (handed on again when a kept
    // pipeline's own PC root signature has to be set: setting a root signature empties them); and whether the
    // program's vertex buffers were answered since the list started.
    struct RootArgument {
        int kind = 0;  // 0 a table, 1 one constant, 2 a run of constants
        unsigned index = 0;
        unsigned position = 0;
        unsigned long long handle = 0;
        std::vector<std::uint32_t> values;
    };
    std::atomic<Wrap*> graphics_root_wrap{nullptr};
    std::atomic<void*> graphics_root_pc{nullptr};
    std::atomic<bool> vertex_buffers{false};
    std::vector<RootArgument> graphics_arguments;
    // The first vertex view the program set last (measuring: the corners of a draw are read from it).
    unsigned long long vertex_view_address = 0;
    unsigned vertex_view_bytes = 0;
    unsigned vertex_view_stride = 0;
    // For a command list in a measuring run: what the render targets last bound on it show (the first target's and
    // the depth target's format and size as note_target_view packs them, and how many targets), for the trail.
    std::atomic<unsigned long long> target_shows{0};
    std::atomic<unsigned long long> depth_shows{0};
    std::atomic<unsigned> targets_bound{0};
    // For a root signature the program's own code created (device slot 16): one letter for each parameter
    // (program_layout_signature) and each table's number of places. Empty for any other.
    std::string layout_shape;
    std::vector<UINT> layout_places;
    UINT layout_fixed_samplers = 0;  // the fixed samplers its description carries inside itself
    std::string layout_fixed_text;   // those fixed samplers as the description gives them (for the measuring notes)
    std::vector<std::uint8_t> layout_pc_blob;  // the PC description it was made from (program_layout_signature)
    UINT layout_flags = 0;           // its description's flags
    // The parameter the weave added for the sampler heap, indexed directly (program_layout_signature); UINT_MAX none.
    UINT sampler_heap_parameter = UINT_MAX;
    // For a command list: the start of the shader-visible sampler heap set on it, as the PC's shaders see it (0 none),
    // and the sampler heap parameter of the graphics and compute root signatures set on it (UINT_MAX none).
    std::atomic<unsigned long long> sampler_heap_gpu{0};
    std::atomic<UINT> graphics_heap_parameter{UINT_MAX};
    std::atomic<UINT> compute_heap_parameter{UINT_MAX};
    // For a command list, for the rectangle look (look): the PC handles of the render targets and the depth target set
    // last, and the graphics root arguments set since the graphics root signature, by parameter (kind 1 a table, by
    // the PC's shader-visible handle; 2 root constants; 3, 4, 5 a constant, read-only or writable buffer by the
    // program's address).
    unsigned long long look_targets[8] = {};
    unsigned look_target_count = 0;
    unsigned long long look_depth = 0;
    // For a command list, for the fold look: the first drawing area and cutting rectangle set last (slots 21 and 22).
    D3D12_VIEWPORT fold_viewport{};
    D3D12_RECT fold_scissor{};
    bool fold_has_viewport = false;
    bool fold_has_scissor = false;
    struct LookArgument {
        int kind = 0;
        unsigned long long value = 0;
        std::vector<std::uint32_t> constants;
    };
    std::map<unsigned, LookArgument> look_arguments;

    Wrap(void* pc_object, int kind_number, const char* kind_name)
        : vt(nullptr), image_area{}, pc(pc_object), refs(1), kind_id(kind_number), kind(kind_name) {}

    // The byte of the object at `offset` (8 or more), as the image addresses it.
    unsigned char* at(std::size_t offset) { return image_area + (offset - sizeof(void*)); }
    const unsigned char* at(std::size_t offset) const { return image_area + (offset - sizeof(void*)); }
};
static_assert(offsetof(Wrap, image_area) == sizeof(void*), "the image's area starts right after the method table");
static_assert(offsetof(Wrap, pc) == kImageAreaEnd, "the weave's fields start after the image's area");

// Every live wrapper, so that a wrapper the image passes back as an argument can be recognised. The PC library
// checks that the objects it is handed are its own, so it must never see one of ours.
SRWLOCK g_wraps_lock = SRWLOCK_INIT;
std::unordered_set<const void*> g_wraps;

void register_wrap(const Wrap* w) {
    AcquireSRWLockExclusive(&g_wraps_lock);
    g_wraps.insert(w);
    ReleaseSRWLockExclusive(&g_wraps_lock);
}

void unregister_wrap(const Wrap* w) {
    AcquireSRWLockExclusive(&g_wraps_lock);
    g_wraps.erase(w);
    ReleaseSRWLockExclusive(&g_wraps_lock);
}

bool is_wrap(const void* value) {
    if (reinterpret_cast<std::uintptr_t>(value) < 0x10000) {
        return false;
    }
    AcquireSRWLockShared(&g_wraps_lock);
    const bool found = g_wraps.find(value) != g_wraps.end();
    ReleaseSRWLockShared(&g_wraps_lock);
    return found;
}

// If the value is the address of a live wrapper, the PC object behind it; otherwise the value unchanged. An
// argument that is a number and not a pointer can only be mistaken for a wrapper if it equals the address of a
// live heap block of ours.
void* to_pc(void* value) {
    if (reinterpret_cast<std::uintptr_t>(value) < 0x10000) {
        return value;
    }
    void* result = value;
    AcquireSRWLockShared(&g_wraps_lock);
    if (g_wraps.find(value) != g_wraps.end()) {
        result = static_cast<Wrap*>(value)->pc;
    }
    ReleaseSRWLockShared(&g_wraps_lock);
    return result;
}

namespace fsr_shader {
bool from_game_fsr(void* returns_to);
void heard_view(int slot, void* returns_to, void* pc_resource, const void* description,
                unsigned long long pc_cpu_handle);
void heard_table(const Wrap* list, unsigned parameter, unsigned long long handle, bool in_heap);
void heard_constants(const Wrap* list, unsigned parameter, unsigned long long address);
void heard_view_copy(void* returns_to, unsigned long long pc_to, unsigned long long pc_from, unsigned count,
                     unsigned type);
void heard_content_copy(void* returns_to, const char* how, void* pc_destination, unsigned long long destination_offset,
                        void* pc_source, unsigned long long source_offset, unsigned long long bytes);
void heard_open(void* returns_to, void* pc_resource, unsigned subresource);
void heard_forward(const Wrap* self, int slot, void* const* arguments, void* returns_to, HRESULT result);
}

// Slots 3..forward_last go to the PC object's vtable; the rest are stubs; overrides win over both. Arguments
// that are wrappers are replaced by their PC objects. This covers objects passed directly; an object named
// inside a structure or an array the image passes needs a method of its own (see w_queue_execute).
template <int I>
HRESULT __stdcall forward_thunk(Wrap* self, void* a1, void* a2, void* a3, void* a4, void* a5, void* a6, void* a7,
                                void* a8) {
    using Fn = HRESULT(__stdcall*)(void*, void*, void*, void*, void*, void*, void*, void*, void*);
    if (self->kind_id == kList && trail::on()) {
        void* const arguments[4] = {a1, a2, a3, a4};
        trail::call("passed on by the public order", self, I, arguments);
    }
    const HRESULT result = reinterpret_cast<Fn>(reinterpret_cast<void***>(self->pc)[0][I])(
        self->pc, to_pc(a1), to_pc(a2), to_pc(a3), to_pc(a4), to_pc(a5), to_pc(a6), to_pc(a7), to_pc(a8));
    void* const returns_to = _ReturnAddress();
    if (fsr_shader::from_game_fsr(returns_to)) {
        void* const arguments[6] = {a1, a2, a3, a4, a5, a6};
        fsr_shader::heard_forward(self, I, arguments, returns_to, result);
    }
    return result;
}

// Slot 5 of every object, SetPrivateDataInterface(identifier, object): the object to keep is handed to the PC object
// as the caller gave it, a wrapper included. What is kept is given back by slot 3 (GetPrivateData) to whoever asks,
// and that caller works with the wrapper; replaced by its PC object (as forward_thunk does), it came back bare, and a
// caller using it the Windows console's way (a heap's start asked with the heap alone) made the PC library write its
// answer to address 0 (the installation's upscaler, port start 2026-12-01 23:11; this path not proven to be the one
// it took). The PC library holds the kept object by AddRef and Release, which the wrapper has.
HRESULT __stdcall w_set_private_interface(Wrap* self, const GUID* identifier, void* object) {
    if (!self->pc) {
        return static_cast<HRESULT>(0x8000000AL);  // E_PENDING: not yet - no PC object to keep it on
    }
    using Fn = HRESULT(__stdcall*)(void*, const GUID*, void*);
    return reinterpret_cast<Fn>(reinterpret_cast<void***>(self->pc)[0][5])(self->pc, identifier, object);
}

template <int I>
HRESULT __stdcall stub_thunk(Wrap* self, void* a1, void* a2, void* a3, void* a4, void* a5, void* a6, void*, void*) {
    void* const arguments[6] = {a1, a2, a3, a4, a5, a6};
    if (self->kind_id == kList) {
        trail::call("not provided", self, I, arguments);
    }
    log_slot(self->kind, self->kind_id, I, _ReturnAddress(), arguments);
    return 0x80004001L;  // E_NOTIMPL
}

// Methods that return a structure. Two argument orders were measured in the image:
//   the device  (slots 25, 26, 108):  rcx = the place for the structure, rdx = the device, then the arguments;
//   a resource  (slot 10, a 56-byte description, +0x501f80b): rcx = the resource, rdx = the place.
// And a descriptor heap's start (8 bytes) is asked with the heap alone and read from the register.
// So the thunk looks at what it was given. Place first: the PC method writes to that place. Object first: a
// structure of eight bytes or less is answered in the register; a larger one is written to the place that
// follows the object. Bytes is the structure's size in the public interface. The first call of each kind and
// slot logs which order was seen.
template <int I, int Bytes>
void* __stdcall struct_return_thunk(void* a1, void* a2, void* a3, void* a4, void* a5, void* a6) {
    using Fn = void*(__stdcall*)(void*, void*, void*, void*, void*, void*);
    static std::once_flag once;
    if (is_wrap(a1)) {
        Wrap* self = static_cast<Wrap*>(a1);
        void* const returns_to = _ReturnAddress();
        if (Bytes > 8) {
            std::call_once(once, [self, returns_to, a2] {
                logf("%s: structure-returning slot %d (%d bytes) was called with the object first and the place %p "
                     "second (returns to %p)\n",
                     self->kind, I, Bytes, a2, returns_to);
            });
            if (!a2) {
                return nullptr;
            }
            reinterpret_cast<Fn>(reinterpret_cast<void***>(self->pc)[0][I])(self->pc, a2, to_pc(a3), to_pc(a4),
                                                                            to_pc(a5), to_pc(a6));
            return a2;
        }
        alignas(16) unsigned char place[64] = {};
        reinterpret_cast<Fn>(reinterpret_cast<void***>(self->pc)[0][I])(self->pc, place, to_pc(a2), to_pc(a3),
                                                                        to_pc(a4), to_pc(a5));
        std::call_once(once, [self, returns_to] {
            logf("%s: structure-returning slot %d (%d bytes) was called with the object first (returns to %p); "
                 "answered in the register\n",
                 self->kind, I, Bytes, returns_to);
        });
        void* value = nullptr;
        std::memcpy(&value, place, sizeof(value));
        return value;
    }
    if (is_wrap(a2)) {
        Wrap* self = static_cast<Wrap*>(a2);
        std::call_once(once, [self] {
            logf("%s: structure-returning slot %d (%d bytes) was called with the place first, the object second\n",
                 self->kind, I, Bytes);
        });
        reinterpret_cast<Fn>(reinterpret_cast<void***>(self->pc)[0][I])(self->pc, a1, to_pc(a3), to_pc(a4),
                                                                        to_pc(a5), to_pc(a6));
        return a1;
    }
    logf("structure-returning slot %d was called with no object of ours in the first two arguments; nothing done\n",
         I);
    return nullptr;
}

// ---- the device's IDXGIDevice: the display, answered by Windows in the console's shape ----------------------
//
// Measured in the image (fn 0x2481ca0, FINDINGS 2026-11-27 20:05), in the same order as Microsoft's public sample
// Simple120Hz: device QueryInterface(IDXGIDevice) -> +0x38 GetAdapter -> adapter +0x38 EnumOutputs(0) -> output
// +0xa8 GetDisplayModeListX(format, flags, &count, list) twice (count first, then the list), 32-byte entries
// whose refresh numerator (+8) it compares with 120; then it sets its frame interval. A PC D3D12 device does not
// give IDXGIDevice, so the weave gives these three objects, each with the method order the image calls, and every
// answer comes from Windows' own adapter (the one the device runs on, by its LUID) and its output.
// The weave's choice (stated): the image passes format 0, for which Windows lists no modes (measured on the user's
// PC); the modes are then asked for in format 28 (R8G8B8A8_UNORM), the format of the picture the image presents
// (measured). An entry is Windows' DXGI_MODE_DESC (28 bytes) followed by a flags word, 0 (console mode flags such
// as variable refresh are not given).
namespace dxgi_way_back {

constexpr int kSlots = 32;
constexpr GUID kIdxgiDevice = {0x54ec77fa, 0x1377, 0x44e6, {0x8c, 0x32, 0x88, 0xfd, 0x5f, 0x44, 0xc8, 0x4c}};
constexpr DXGI_FORMAT kFormatForZero = DXGI_FORMAT_R8G8B8A8_UNORM;

enum Kind { kDxgiDevice, kDxgiAdapter, kDxgiOutput };
const char* const kKindNames[] = {"IDXGIDevice", "IDXGIAdapter", "IDXGIOutput"};

struct Object {
    void** vt = nullptr;
    std::atomic<long> refs{1};
    Kind kind = kDxgiDevice;
    IUnknown* pc = nullptr;   // the device's PC object (device), Windows' adapter or Windows' output
};

void** table_of(Kind kind);

Object* make(Kind kind, IUnknown* pc) {
    auto* o = new Object;
    o->kind = kind;
    o->pc = pc;
    o->vt = table_of(kind);
    return o;
}

HRESULT __stdcall qi(Object* self, const GUID* riid, void** pp) {
    if (!riid || !pp) {
        return 0x80004003L;
    }
    *pp = nullptr;
    static const GUID unknown = {0, 0, 0, {0xc0, 0, 0, 0, 0, 0, 0, 0x46}};
    if (std::memcmp(riid, &unknown, sizeof(GUID)) == 0 ||
        (self->kind == kDxgiDevice && std::memcmp(riid, &kIdxgiDevice, sizeof(GUID)) == 0)) {
        self->refs.fetch_add(1);
        *pp = self;
        return 0;
    }
    logf("%s (the weave's, for the display): asked for interface {%08lx-%04x-%04x-...}; refused\n",
         kKindNames[self->kind], riid->Data1, riid->Data2, riid->Data3);
    return 0x80004002L;
}

ULONG __stdcall addref(Object* self) {
    return static_cast<ULONG>(self->refs.fetch_add(1) + 1);
}

ULONG __stdcall release(Object* self) {
    const long r = self->refs.fetch_sub(1) - 1;
    if (r == 0) {
        if (self->pc && self->kind != kDxgiDevice) {
            self->pc->Release();
        }
        delete self;
    }
    return static_cast<ULONG>(r < 0 ? 0 : r);
}

template <int K, int S>
HRESULT __stdcall missing(Object*) {
    static std::atomic<int> said{0};
    if (said.fetch_add(1) == 0) {
        logf("%s (the weave's, for the display): method slot %d (offset 0x%x) called - not provided, answered not "
             "implemented (returns to %p)\n",
             kKindNames[K], S, S * 8, _ReturnAddress());
    }
    return 0x80004001L;
}

// IDXGIDevice +0x38: GetAdapter. Windows' adapter the device runs on (by the device's LUID).
HRESULT __stdcall get_adapter(Object* self, void** out) {
    if (!out) {
        return 0x887A0001L;  // DXGI_ERROR_INVALID_CALL
    }
    *out = nullptr;
    auto* device = static_cast<ID3D12Device*>(self->pc);
    const LUID luid = device->GetAdapterLuid();
    using Create = HRESULT(WINAPI*)(REFIID, void**);
    const HMODULE dxgi = LoadLibraryA("dxgi.dll");
    const auto create = dxgi ? reinterpret_cast<Create>(GetProcAddress(dxgi, "CreateDXGIFactory1")) : nullptr;
    IDXGIFactory4* factory = nullptr;
    HRESULT hr = create ? create(__uuidof(IDXGIFactory4), reinterpret_cast<void**>(&factory)) : 0x80004005L;
    IDXGIAdapter* adapter = nullptr;
    if (hr == 0) {
        hr = factory->EnumAdapterByLuid(luid, __uuidof(IDXGIAdapter), reinterpret_cast<void**>(&adapter));
        factory->Release();
    }
    logf("IDXGIDevice (the weave's, for the display): GetAdapter - Windows' adapter of LUID %08lx:%08lx, 0x%08lx\n",
         static_cast<unsigned long>(luid.HighPart), luid.LowPart, static_cast<unsigned long>(hr));
    if (hr != 0 || !adapter) {
        return hr ? hr : 0x80004005L;
    }
    *out = make(kDxgiAdapter, adapter);
    return 0;
}

// IDXGIAdapter +0x38: EnumOutputs. Windows' own answer for the same index.
HRESULT __stdcall enum_outputs(Object* self, UINT index, void** out) {
    if (!out) {
        return 0x887A0001L;
    }
    *out = nullptr;
    IDXGIOutput* output = nullptr;
    const HRESULT hr = static_cast<IDXGIAdapter*>(self->pc)->EnumOutputs(index, &output);
    DXGI_OUTPUT_DESC desc{};
    if (hr == 0 && output) {
        output->GetDesc(&desc);
    }
    logf("IDXGIAdapter (the weave's, for the display): EnumOutputs(%u) - Windows answered 0x%08lx%s%ls\n", index,
         static_cast<unsigned long>(hr), hr == 0 ? ", " : "", hr == 0 ? desc.DeviceName : L"");
    if (hr != 0 || !output) {
        return hr ? hr : 0x887A0002L;  // DXGI_ERROR_NOT_FOUND
    }
    *out = make(kDxgiOutput, output);
    return 0;
}

// IDXGIOutput +0xa8: GetDisplayModeListX. Windows' mode list, in the console's 32-byte entries.
HRESULT __stdcall display_modes(Object* self, DXGI_FORMAT format, UINT flags, UINT* count, unsigned char* list) {
    if (!count) {
        return 0x887A0001L;
    }
    const DXGI_FORMAT asked = format == DXGI_FORMAT_UNKNOWN ? kFormatForZero : format;
    auto* output = static_cast<IDXGIOutput*>(self->pc);
    UINT n = 0;
    HRESULT hr = output->GetDisplayModeList(asked, flags, &n, nullptr);
    std::vector<DXGI_MODE_DESC> modes(n);
    if (hr == 0 && n) {
        hr = output->GetDisplayModeList(asked, flags, &n, modes.data());
        modes.resize(n);
    }
    if (hr != 0) {
        logf("IDXGIOutput (the weave's, for the display): GetDisplayModeListX(format %d, flags 0x%x) - Windows "
             "answered 0x%08lx\n",
             static_cast<int>(format), flags, static_cast<unsigned long>(hr));
        return hr;
    }
    constexpr std::size_t kEntry = 32;
    UINT written = 0;
    if (list) {
        written = std::min<UINT>(*count, n);
        for (UINT i = 0; i < written; ++i) {
            std::memset(list + i * kEntry, 0, kEntry);
            std::memcpy(list + i * kEntry, &modes[i], sizeof(DXGI_MODE_DESC));
        }
    }
    const HRESULT answer = list && *count < n ? static_cast<HRESULT>(0x887A0003L) : 0;  // DXGI_ERROR_MORE_DATA
    *count = list ? written : n;
    std::set<std::pair<UINT, UINT>> rates;
    for (const DXGI_MODE_DESC& m : modes) {
        rates.emplace(m.RefreshRate.Numerator, m.RefreshRate.Denominator);
    }
    std::string text;
    for (const auto& r : rates) {
        if (text.size() < 200) {
            text += " " + std::to_string(r.first) + "/" + std::to_string(r.second);
        }
    }
    logf("IDXGIOutput (the weave's, for the display): GetDisplayModeListX(format %d -> asked Windows in format %d, "
         "flags 0x%x, %s) - %u modes, %u written, 0x%08lx; refresh rates:%s\n",
         static_cast<int>(format), static_cast<int>(asked), flags, list ? "the list" : "the count", n, written,
         static_cast<unsigned long>(answer), text.c_str());
    return answer;
}

template <int K, std::size_t... Is>
void fill(void** t, std::index_sequence<Is...>) {
    ((t[Is] = reinterpret_cast<void*>(&missing<K, static_cast<int>(Is)>)), ...);
}

void** table_of(Kind kind) {
    static void* tables[3][kSlots] = {};
    static std::once_flag once;
    std::call_once(once, [] {
        fill<kDxgiDevice>(tables[kDxgiDevice], std::make_index_sequence<kSlots>{});
        fill<kDxgiAdapter>(tables[kDxgiAdapter], std::make_index_sequence<kSlots>{});
        fill<kDxgiOutput>(tables[kDxgiOutput], std::make_index_sequence<kSlots>{});
        for (auto& t : tables) {
            t[0] = reinterpret_cast<void*>(&qi);
            t[1] = reinterpret_cast<void*>(&addref);
            t[2] = reinterpret_cast<void*>(&release);
        }
        tables[kDxgiDevice][7] = reinterpret_cast<void*>(&get_adapter);
        tables[kDxgiAdapter][7] = reinterpret_cast<void*>(&enum_outputs);
        tables[kDxgiOutput][21] = reinterpret_cast<void*>(&display_modes);
    });
    return tables[kind];
}

// For the screen's beat (the frame clock): Windows' own output behind one of the outputs above, with a reference for
// the caller, or nullptr when `object` is not one of them.
IDXGIOutput* windows_output_of(void* object) {
    auto* o = static_cast<Object*>(object);
    if (!o || !can_read(o, sizeof(Object)) || o->vt != table_of(kDxgiOutput) || !o->pc) {
        return nullptr;
    }
    o->pc->AddRef();
    return static_cast<IDXGIOutput*>(o->pc);
}

// For the screen's beat: Windows' output of the device's own adapter (by its LUID) that shows the main screen, which
// the program's window covers, with a reference for the caller; when the main screen is not on that adapter, the
// adapter's first output. nullptr when Windows gives none.
IDXGIOutput* windows_main_output(ID3D12Device* device) {
    const LUID luid = device->GetAdapterLuid();
    using Create = HRESULT(WINAPI*)(REFIID, void**);
    const HMODULE dxgi = LoadLibraryA("dxgi.dll");
    const auto create = dxgi ? reinterpret_cast<Create>(GetProcAddress(dxgi, "CreateDXGIFactory1")) : nullptr;
    IDXGIFactory4* factory = nullptr;
    if (!create || create(__uuidof(IDXGIFactory4), reinterpret_cast<void**>(&factory)) != 0 || !factory) {
        return nullptr;
    }
    IDXGIAdapter* adapter = nullptr;
    const HRESULT hr = factory->EnumAdapterByLuid(luid, __uuidof(IDXGIAdapter), reinterpret_cast<void**>(&adapter));
    factory->Release();
    if (hr != 0 || !adapter) {
        return nullptr;
    }
    const HMONITOR main_screen = MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
    IDXGIOutput* first = nullptr;
    IDXGIOutput* found = nullptr;
    IDXGIOutput* output = nullptr;
    for (UINT i = 0; !found && adapter->EnumOutputs(i, &output) == 0 && output; ++i) {
        DXGI_OUTPUT_DESC desc{};
        if (output->GetDesc(&desc) == 0 && desc.Monitor == main_screen) {
            found = output;
        } else if (!first) {
            first = output;
        } else {
            output->Release();
        }
        output = nullptr;
    }
    adapter->Release();
    if (found) {
        if (first) {
            first->Release();
        }
        return found;
    }
    return first;
}

}  // namespace dxgi_way_back

// QueryInterface. The console has one object per kind that carries all of that kind's methods, so when the PC
// object has the interface asked for, the answer is this same wrapper (never the bare PC object, which has a
// different method order above the shared part). An identifier the PC object does not know is logged and
// refused - except the device's IDXGIDevice, which the weave gives (dxgi_way_back above).
HRESULT __stdcall w_qi(Wrap* self, const GUID* riid, void** pp) {
    if (!riid || !pp) {
        return 0x80004003L;  // E_POINTER
    }
    *pp = nullptr;
    if (self->kind_id == kDevice && self->pc &&
        std::memcmp(riid, &dxgi_way_back::kIdxgiDevice, sizeof(GUID)) == 0) {
        *pp = dxgi_way_back::make(dxgi_way_back::kDxgiDevice, static_cast<IUnknown*>(self->pc));
        static std::atomic<int> said{0};
        if (said.fetch_add(1) == 0) {
            logf("device: asked for IDXGIDevice - the weave's object for the display, answered from Windows' "
                 "adapter and output\n");
        }
        return 0;
    }
    void* pc_interface = nullptr;
    using Fn = HRESULT(__stdcall*)(void*, const GUID*, void**);
    const HRESULT hr = self->pc ? reinterpret_cast<Fn>(reinterpret_cast<void***>(self->pc)[0][0])(self->pc, riid,
                                                                                                 &pc_interface)
                                : static_cast<HRESULT>(0x80004002L);
    if (hr != 0 || !pc_interface) {
        logf("%s: asked for interface {%08lx-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x}, which the PC object "
             "does not have; refused\n",
             self->kind, riid->Data1, riid->Data2, riid->Data3, riid->Data4[0], riid->Data4[1], riid->Data4[2],
             riid->Data4[3], riid->Data4[4], riid->Data4[5], riid->Data4[6], riid->Data4[7]);
        return 0x80004002L;  // E_NOINTERFACE
    }
    using Rel = ULONG(__stdcall*)(void*);
    reinterpret_cast<Rel>(reinterpret_cast<void***>(pc_interface)[0][2])(pc_interface);
    *pp = self;
    self->refs.fetch_add(1);
    return 0;
}

ULONG __stdcall w_addref(Wrap* self) {
    return static_cast<ULONG>(self->refs.fetch_add(1) + 1);
}

void forget_descriptor_heap(Wrap* heap);
void give_back_requested_block(Wrap* surface);
void forget_console_signature(const Wrap* signature);
void note_pipeline_let_go();
namespace first_way {
bool on();
void forget(const Wrap* pipeline);
}
namespace unchanged {
void forget(const Wrap* pipeline);
}
namespace fsr_shader {
void let_go(const Wrap* object);
void heard_on_list(const Wrap* list, const void* pipeline, const char* what);
}
namespace placed_textures {
void forget(Wrap* texture);
std::string describe_at(unsigned long long address);
}
std::string memory_at(unsigned long long address, unsigned long long bytes);
// The lens's eye on what the program's shaders write (defined after the file textures, further down).
namespace written_eye {
bool on();
void forget(const void* pc);
void note_barriers(const void* list, const D3D12_RESOURCE_BARRIER* pc, unsigned count);
void note_job(const void* list);
void after_execute(ID3D12CommandQueue* queue, unsigned count, void* const* lists);
void watch(ID3D12Resource* pc, unsigned long long address, const D3D12_RESOURCE_DESC1& desc, unsigned layout);
}  // namespace written_eye
// The follow of the textures the weave filled from the program's memory (defined with the file textures, further down).
namespace file_textures {
void before_execute(ID3D12CommandQueue* queue);
}

// The PC card's own addresses the weave has answered (resource slot 11, for a buffer that does not lie in the
// program's memory: the buffers the installation's upscaler makes at device slot 76, for one). Whoever was told such
// an address names it again later, at the root views, the constant-buffer view and the vertex and index views; it is
// the PC's address already and is passed on as it is. An entry leaves when its buffer goes (w_release).
namespace card_addresses {
struct Range {
    unsigned long long base;
    unsigned long long bytes;
    const Wrap* owner;
};
SRWLOCK lock = SRWLOCK_INIT;
std::vector<Range> ranges;

void answered(const Wrap* owner, unsigned long long base, unsigned long long bytes) {
    if (!base || !bytes) {
        return;
    }
    AcquireSRWLockExclusive(&lock);
    bool known = false;
    for (Range& range : ranges) {
        if (range.owner == owner) {
            range.base = base;
            range.bytes = bytes;
            known = true;
            break;
        }
    }
    if (!known) {
        ranges.push_back(Range{base, bytes, owner});
    }
    ReleaseSRWLockExclusive(&lock);
}

void forget(const Wrap* owner) {
    AcquireSRWLockExclusive(&lock);
    for (std::size_t i = 0; i < ranges.size(); ++i) {
        if (ranges[i].owner == owner) {
            ranges[i] = ranges.back();
            ranges.pop_back();
            break;
        }
    }
    ReleaseSRWLockExclusive(&lock);
}

// How many bytes of an answered buffer lie from `address` on; 0 when the address is in none.
unsigned long long within(unsigned long long address) {
    unsigned long long left = 0;
    AcquireSRWLockShared(&lock);
    for (const Range& range : ranges) {
        if (address >= range.base && address - range.base < range.bytes) {
            left = range.bytes - (address - range.base);
            break;
        }
    }
    ReleaseSRWLockShared(&lock);
    return left;
}

// The buffer an address lies in when `bytes` from it on all lie in that buffer, and how far into it; nullptr when
// they lie in none.
const Wrap* owner_of(unsigned long long address, unsigned long long bytes, unsigned long long& offset) {
    const Wrap* owner = nullptr;
    AcquireSRWLockShared(&lock);
    for (const Range& range : ranges) {
        if (address >= range.base && address - range.base < range.bytes &&
            bytes <= range.bytes - (address - range.base)) {
            owner = range.owner;
            offset = address - range.base;
            break;
        }
    }
    ReleaseSRWLockShared(&lock);
    return owner;
}
}  // namespace card_addresses

ULONG __stdcall w_release(Wrap* self) {
    const long r = self->refs.fetch_sub(1) - 1;
    if (r == 0) {
        unregister_wrap(self);
        if (self->kind_id == kResource) {
            card_addresses::forget(self);
        }
        if (self->placed_texture) {
            placed_textures::forget(self);
        }
        if (self->kind_id == kResource && self->pc) {
            written_eye::forget(self->pc);
        }
        if (self->kind_id == kHeap) {
            forget_descriptor_heap(self);
        }
        if (self->kind_id == kPipeline) {
            note_pipeline_let_go();
            if (self->handed_back) {
                unchanged::forget(self);
                fsr_shader::let_go(self);
            } else if (!self->pc) {
                first_way::forget(self);
            }
        }
        if (self->pc) {
            using Fn = ULONG(__stdcall*)(void*);
            reinterpret_cast<Fn>(reinterpret_cast<void***>(self->pc)[0][2])(self->pc);
        } else {
            forget_console_signature(self);  // the one kind of object with no PC object behind it
        }
        // After the PC surface: a screen surface can lie on its block, which it lets go of first.
        if (self->requested_block) {
            give_back_requested_block(self);
        }
        delete[] self->vt;
        delete self;
    }
    return static_cast<ULONG>(r);
}

template <int... Is>
void fill_vtable(void** vt, int forward_last, const std::map<int, void*>& overrides,
                 std::integer_sequence<int, Is...>) {
    ((vt[Is + 3] = (Is + 3 <= forward_last ? reinterpret_cast<void*>(&forward_thunk<Is + 3>)
                                           : reinterpret_cast<void*>(&stub_thunk<Is + 3>))),
     ...);
    if (5 <= forward_last) {
        vt[5] = reinterpret_cast<void*>(&w_set_private_interface);
    }
    for (const auto& o : overrides) {
        vt[o.first] = o.second;
    }
}

// Wraps a PC object. The wrapper takes over the caller's reference on the PC object and gives it back when the
// wrapper's own count reaches zero.
Wrap* wrap_object(void* pc, int kind_id, const char* kind, int forward_last,
                  const std::map<int, void*>& overrides) {
    auto* w = new Wrap(pc, kind_id, kind);  // one reference: the one handed to whoever asked for the object
    if (kind_id == kDevice) {
        // The image then sends every descriptor copy through device slot 24, where the same copy can be made in
        // the PC heap. With zero it would copy the records in its own memory and the PC heap would never hear of
        // it. Which value the console's own library has here is not known; this one is the weave's choice.
        *w->at(kDeviceCopiesDescriptors) = 1;
    }
    // A command list keeps position == end (both zero): the image then sends every command as a method call and
    // never writes a hardware command record, which the weave would have no way to carry out.
    w->vt = new void*[kVtableSlots];
    w->vt[0] = reinterpret_cast<void*>(&w_qi);
    w->vt[1] = reinterpret_cast<void*>(&w_addref);
    w->vt[2] = reinterpret_cast<void*>(&w_release);
    fill_vtable(w->vt, forward_last, overrides, std::make_integer_sequence<int, kVtableSlots - 3>{});
    register_wrap(w);
    return w;
}

// ---- the console-only slots that are implemented ------------------------------------------------------

HRESULT __stdcall w_presentx(Wrap*, unsigned int, const unsigned char*, const void*);
HRESULT __stdcall w_queue_slot31(Wrap*, void*, void*, void*, void*, void*, void*, void*, void*);
unsigned long long __stdcall w_resource_gpu_address(Wrap* self);
HRESULT __stdcall w_resource_map(Wrap* self, unsigned int subresource, const D3D12_RANGE* range, void** data);
void __stdcall w_resource_unmap(Wrap* self, unsigned int subresource, const D3D12_RANGE* range);
void* __stdcall w_resource_desc(void* first, void* second);
HRESULT __stdcall w_queue_timestamp_frequency(Wrap* self, unsigned long long* frequency);

// Queue slot 10, ExecuteCommandLists(count, lists): the lists arrive as an array, so each entry is translated
// here.
void __stdcall w_queue_execute(Wrap* self, unsigned int count, void* const* lists) {
    rhythm::note_submit(count);
    using Fn = void(__stdcall*)(void*, unsigned int, void* const*);
    void** pc_vt = reinterpret_cast<void***>(self->pc)[0];
    if (!lists || count == 0) {
        reinterpret_cast<Fn>(pc_vt[10])(self->pc, count, lists);
        return;
    }
    std::vector<void*> pc_lists(count);
    for (unsigned int i = 0; i < count; ++i) {
        pc_lists[i] = to_pc(lists[i]);
    }
    file_textures::before_execute(static_cast<ID3D12CommandQueue*>(self->pc));
    reinterpret_cast<Fn>(pc_vt[10])(self->pc, count, pc_lists.data());
    written_eye::after_execute(static_cast<ID3D12CommandQueue*>(self->pc), count, lists);
}

// The structures these three methods take are the public D3D12 ones; that the console's have the same layout
// is an inference from the shared method order, not something measured yet.

// List slot 26, ResourceBarrier(count, barriers): each barrier names one or two resources.
void __stdcall w_list_barrier(Wrap* self, unsigned int count, const D3D12_RESOURCE_BARRIER* barriers) {
    using Fn = void(__stdcall*)(void*, unsigned int, const D3D12_RESOURCE_BARRIER*);
    void** pc_vt = reinterpret_cast<void***>(self->pc)[0];
    if (trail::on()) {
        const bool readable = barriers && count && can_read(barriers, sizeof(D3D12_RESOURCE_BARRIER));
        trail::note("list %p slot 26, %u barrier(s); the first: type %u, states 0x%x -> 0x%x", static_cast<void*>(self),
                    count, readable ? static_cast<unsigned>(barriers[0].Type) : 0u,
                    readable && barriers[0].Type == D3D12_RESOURCE_BARRIER_TYPE_TRANSITION
                        ? static_cast<unsigned>(barriers[0].Transition.StateBefore) : 0u,
                    readable && barriers[0].Type == D3D12_RESOURCE_BARRIER_TYPE_TRANSITION
                        ? static_cast<unsigned>(barriers[0].Transition.StateAfter) : 0u);
    }
    if (!barriers || count == 0) {
        reinterpret_cast<Fn>(pc_vt[26])(self->pc, count, barriers);
        return;
    }
    std::vector<D3D12_RESOURCE_BARRIER> pc(barriers, barriers + count);
    for (D3D12_RESOURCE_BARRIER& b : pc) {
        if (b.Type == D3D12_RESOURCE_BARRIER_TYPE_TRANSITION) {
            b.Transition.pResource = static_cast<ID3D12Resource*>(to_pc(b.Transition.pResource));
        } else if (b.Type == D3D12_RESOURCE_BARRIER_TYPE_ALIASING) {
            b.Aliasing.pResourceBefore = static_cast<ID3D12Resource*>(to_pc(b.Aliasing.pResourceBefore));
            b.Aliasing.pResourceAfter = static_cast<ID3D12Resource*>(to_pc(b.Aliasing.pResourceAfter));
        } else if (b.Type == D3D12_RESOURCE_BARRIER_TYPE_UAV) {
            b.UAV.pResource = static_cast<ID3D12Resource*>(to_pc(b.UAV.pResource));
        }
    }
    reinterpret_cast<Fn>(pc_vt[26])(self->pc, count, pc.data());
    written_eye::note_barriers(self, pc.data(), count);
}

// The fold look (defined after the rectangle look, further down).
namespace fold {
void copy(ID3D12Resource* destination, unsigned x, unsigned y, ID3D12Resource* source, const D3D12_BOX* box);
void draw(const Wrap* list, int slot, unsigned long long a1, unsigned long long a2, unsigned long long a3);
}  // namespace fold

// List slots 21 and 22 (RSSetViewports, RSSetScissorRects, the public order): handed on unchanged; the first area of
// each is kept for the fold look.
void __stdcall w_list_viewports(Wrap* self, unsigned int count, const D3D12_VIEWPORT* viewports) {
    if (count && viewports && can_read(viewports, sizeof(D3D12_VIEWPORT))) {
        self->fold_viewport = viewports[0];
        self->fold_has_viewport = true;
    }
    using Fn = void(__stdcall*)(void*, unsigned int, const D3D12_VIEWPORT*);
    reinterpret_cast<Fn>(reinterpret_cast<void***>(self->pc)[0][21])(self->pc, count, viewports);
}

void __stdcall w_list_scissors(Wrap* self, unsigned int count, const D3D12_RECT* rects) {
    if (count && rects && can_read(rects, sizeof(D3D12_RECT))) {
        self->fold_scissor = rects[0];
        self->fold_has_scissor = true;
    }
    using Fn = void(__stdcall*)(void*, unsigned int, const D3D12_RECT*);
    reinterpret_cast<Fn>(reinterpret_cast<void***>(self->pc)[0][22])(self->pc, count, rects);
}

// List slot 16, CopyTextureRegion(destination, x, y, z, source, box): both locations name a resource.
void __stdcall w_list_copy_texture(Wrap* self, const D3D12_TEXTURE_COPY_LOCATION* destination, unsigned int x,
                                   unsigned int y, unsigned int z, const D3D12_TEXTURE_COPY_LOCATION* source,
                                   const D3D12_BOX* box) {
    using Fn = void(__stdcall*)(void*, const D3D12_TEXTURE_COPY_LOCATION*, unsigned int, unsigned int, unsigned int,
                                const D3D12_TEXTURE_COPY_LOCATION*, const D3D12_BOX*);
    void** pc_vt = reinterpret_cast<void***>(self->pc)[0];
    D3D12_TEXTURE_COPY_LOCATION d{}, s{};
    if (destination) {
        d = *destination;
        d.pResource = static_cast<ID3D12Resource*>(to_pc(d.pResource));
    }
    if (source) {
        s = *source;
        s.pResource = static_cast<ID3D12Resource*>(to_pc(s.pResource));
    }
    fold::copy(destination ? d.pResource : nullptr, x, y, source ? s.pResource : nullptr, box);
    reinterpret_cast<Fn>(pc_vt[16])(self->pc, destination ? &d : nullptr, x, y, z, source ? &s : nullptr, box);
    fsr_shader::heard_content_copy(_ReturnAddress(), "a picture copy", destination ? d.pResource : nullptr, 0,
                                   source ? s.pResource : nullptr, 0, 0);
}

Wrap* g_device = nullptr;  // the one device wrapper

// Slot 7 of every object the device creates, GetDevice(identifier, out): the device the image knows is our
// wrapper, so that is the one handed back.
HRESULT __stdcall w_get_device(Wrap*, const GUID*, void** out, void*, void*, void*, void*, void*, void*) {
    if (!out) {
        return 0x80004003L;  // E_POINTER
    }
    *out = g_device;
    if (!g_device) {
        return 0x80004005L;  // E_FAIL
    }
    g_device->refs.fetch_add(1);
    return 0;
}

// ---- descriptor heaps ---------------------------------------------------------------------------------------
//
// Measured in the image (function at +0x1cf3280): when it creates a descriptor heap it may first choose an
// address in its own memory, and after the creating call it compares the heap's start with that address and
// stops if they differ. The image hands that address over through its own allocation routines: for the length
// of the creating call it registers a routine that answers one request - the heap's size, with 4 in the low 14
// bits of the attributes, in allocator class 0x80 (bits 16 to 23) - with the chosen address. So on the console
// the graphics library gets a descriptor heap's memory from the memory library, and the image's routines decide
// where it is. That the console library asks exactly this way is inferred from the image's side of it; the
// attributes below are the smallest value the image's routine accepts.
//
// So: the PC heap is created as usual, and the address the image sees as the heap's start comes from
// xmem.dll's XMemAlloc (the image's choice, or plain memory when it made none). Descriptor handles the image
// then passes are addresses in that range. For the heaps shaders see (types 0 and 1) they are moved to the
// same position in the PC heap before the PC library sees them. For render-target and depth heaps (types 2
// and 3) the address is handed down to the PC library unchanged: it treats such a handle as a plain address,
// writes the view's 32 bytes there and reads them back through it, so the view lives in the heap memory the
// image was given - the same 32 bytes the image copies raw between its heaps. A handle outside every such
// range is passed on unchanged.
//
// Not established: whether the image also writes descriptor records into that memory itself. What a
// view-creating call leaves there is counted (measure_view_in_image_heap below).
constexpr unsigned long long kDescriptorHeapAttributes = 0x00800004ull;

struct HeapRange {
    Wrap* wrap;
    unsigned long long title;   // start as the image sees it
    unsigned long long bytes;
    unsigned int type;          // the heap's kind, as the creating description names it
    unsigned long long pc_cpu;  // the PC heap's own start handles
    unsigned long long pc_gpu;  // 0 when the heap is not visible to shaders
};
SRWLOCK g_heaps_lock = SRWLOCK_INIT;
std::vector<HeapRange> g_heaps;

void* xmem_function(const char* name) {
    const HMODULE xmem = GetModuleHandleA("xmem.dll");
    return xmem ? reinterpret_cast<void*>(GetProcAddress(xmem, name)) : nullptr;
}

// One memory for each descriptor heap shaders reach (ExCorvus, 2026-11-28: "it needs to have a single memory,
// ofc"; measured at 17:02: the program's memory and the PC heap held different things in the same slot). On the
// Windows console the graphics library asks the memory library for a heap's memory, and the program's own routine
// answers with the address it chose (see "descriptor heaps" above). vkd3d-xbox takes the same way when it is given
// the memory library: vkd3d_xbox_set_descriptor_heap_memory (d3d12core.dll). Its heaps of types 0 and 1 are then
// made on memory from XMemAlloc, called inside the creating call, and that memory is the heap: the CPU sees the
// slots at the address the memory library gave, the GPU reads the heaps shaders see from it.
namespace heap_memory {
bool g_on = false;
thread_local void* t_given = nullptr;
thread_local unsigned long long t_given_bytes = 0;

void* allocate(void*, std::uint64_t bytes, std::uint32_t type, std::uint32_t flags) {
    const auto alloc = reinterpret_cast<void* (*)(unsigned long long, unsigned long long)>(xmem_function("XMemAlloc"));
    void* at = alloc ? alloc(bytes, kDescriptorHeapAttributes) : nullptr;
    t_given = at;
    t_given_bytes = bytes;
    static std::atomic<int> shown{0};
    if (shown.fetch_add(1) < 8) {
        logf("descriptor heap memory: the graphics library asked the memory library for %llu bytes (heap type %u, "
             "flags 0x%x) and got 0x%llx\n",
             static_cast<unsigned long long>(bytes), type, flags,
             static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(at)));
    }
    return at;
}

void release(void*, void* address) {
    if (const auto free_memory = reinterpret_cast<void (*)(void*, unsigned long long)>(xmem_function("XMemFree"))) {
        free_memory(address, kDescriptorHeapAttributes);
    }
}

void attach(ID3D12Device* pc) {
    char choice[8] = {};
    if (GetEnvironmentVariableA("WHIWHI_ONE_HEAP_MEMORY", choice, sizeof(choice)) > 0 && choice[0] == '0') {
        logf("descriptor heap memory: WHIWHI_ONE_HEAP_MEMORY=0 - not handed to the graphics library; each heap "
             "shaders reach is held twice (the program's memory and the PC heap)\n");
        return;
    }
    const HMODULE core = GetModuleHandleA("d3d12core.dll");
    using Set = HRESULT(__stdcall*)(ID3D12Device*, void* (*)(void*, std::uint64_t, std::uint32_t, std::uint32_t),
                                    void (*)(void*, void*), void*);
    const auto set = core ? reinterpret_cast<Set>(GetProcAddress(core, "vkd3d_xbox_set_descriptor_heap_memory")) : nullptr;
    if (!set) {
        logf("descriptor heap memory: the graphics library has no way to take the memory library's memory - each "
             "heap shaders reach is held twice (the program's memory and the PC heap)\n");
        return;
    }
    const HRESULT hr = set(pc, &allocate, &release, nullptr);
    g_on = hr == 0;
    logf("descriptor heap memory: handed to the graphics library: 0x%lx - heaps of types 0 and 1 are %s\n",
         static_cast<unsigned long>(hr), g_on ? "made on the memory library's memory (one memory)" : "held twice");
}
}  // namespace heap_memory

void forget_descriptor_heap(Wrap* heap) {
    AcquireSRWLockExclusive(&g_heaps_lock);
    for (std::size_t i = 0; i < g_heaps.size(); ++i) {
        if (g_heaps[i].wrap == heap) {
            g_heaps.erase(g_heaps.begin() + static_cast<std::ptrdiff_t>(i));
            break;
        }
    }
    ReleaseSRWLockExclusive(&g_heaps_lock);
    if (heap->title_address) {
        if (const auto release = reinterpret_cast<void (*)(void*, unsigned long long)>(xmem_function("XMemFree"))) {
            release(reinterpret_cast<void*>(heap->title_address), kDescriptorHeapAttributes);
        }
        heap->title_address = 0;
    }
}

void give_back_requested_block(Wrap* surface) {
    if (const auto release = reinterpret_cast<void (*)(void*, unsigned long long)>(xmem_function("XMemFree"))) {
        release(reinterpret_cast<void*>(surface->requested_block), surface->requested_attributes);
    }
    surface->requested_block = 0;
    surface->requested_bytes = 0;
}

bool is_target_heap_type(unsigned int type) {
    return type == D3D12_DESCRIPTOR_HEAP_TYPE_RTV || type == D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
}

// A handle as the image has it -> the handle the PC library is given. For render-target and depth heaps the
// image's own address is handed down unchanged: the view's 32 bytes live there (see above).
unsigned long long handle_to_pc(unsigned long long handle, bool gpu) {
    unsigned long long result = handle;
    AcquireSRWLockShared(&g_heaps_lock);
    for (const HeapRange& r : g_heaps) {
        if (r.title && handle >= r.title && handle < r.title + r.bytes) {
            if (!gpu && is_target_heap_type(r.type)) {
                break;
            }
            result = (gpu ? r.pc_gpu : r.pc_cpu) + (handle - r.title);
            break;
        }
    }
    ReleaseSRWLockShared(&g_heaps_lock);
    return result;
}

// The shell speaks a written descriptor into the memory the program sees (ExCorvus, 2026-11-28: "listen to these
// heaps and speak them out in cpu code"; "stitch it"). The heaps shaders do not see are still held twice: the PC
// library writes a view there into its own memory, which keeps its bookkeeping beside the slots (the program's
// request is exactly the slots, so there is no room for it in the program's memory). The program then copies such
// a slot itself, raw, from the memory it sees (old map; not re-read) - and found nothing there: run 18:29, not one
// slot of these heaps changed in the program's memory. So after each call that writes into such a heap, the shell
// writes the same bytes into the program's memory at the same place: the two hold the same descriptor, and the
// program's raw copy is a real copy. Heaps that are one memory need nothing; nothing else is touched.
std::atomic<unsigned long long> g_spoken{0};

// Who wrote a heap place last (measuring run with the first way on; nothing the program gets changes). Every call
// that writes a descriptor (device slots 17, 18, 19, 22, 23, 24, 61, 70) notes, per place, which call it was and a
// fingerprint of the place's bytes right after it; the fingerprints of all records calls ever wrote are kept too.
// At a sampled draw the places its tables name are compared with that: still as a call left them, bytes a call
// wrote somewhere else and the program brought here itself, bytes no call wrote, or empty. Only fingerprints and
// "all zero or not" - what the bytes say is not read (how the heap acts, not what is in it).
namespace writers {

bool on() {
    return measuring() && first_way::on();
}

struct Last {
    int by = 0;
    unsigned long long print = 0;
};
SRWLOCK g_lock = SRWLOCK_INIT;
std::unordered_map<unsigned long long, Last> g_last;       // by the place's address as the program sees it
std::unordered_map<unsigned long long, int> g_written;     // fingerprint of a record a call wrote -> the call
std::unordered_map<unsigned long long, int> g_unanswered;  // a place a call named and the weave wrote nothing to

// What a call was told about the one place it wrote: in words, and where the thing it names lies in the
// program's own memory when it does (constants; a texture in rows), so that a draw can say what is there now.
struct Told {
    int by = 0;
    std::string text;
    unsigned long long address = 0;
    unsigned long long bytes = 0;
};
std::unordered_map<unsigned long long, Told> g_told;  // by the fingerprint of the record the call wrote
thread_local Told t_tell;

// Before a call writes its one place: what it was told. Taken by note() for that call on this thread.
void tell(int by, const std::string& text, unsigned long long address, unsigned long long bytes) {
    t_tell.by = by;
    t_tell.text = text;
    t_tell.address = address;
    t_tell.bytes = bytes;
}

unsigned long long print_of(const unsigned char* at, unsigned step) {
    unsigned long long hash = 1469598103934665603ull;
    for (unsigned i = 0; i < step; ++i) {
        hash = (hash ^ at[i]) * 1099511628211ull;
    }
    return hash;
}

bool empty(const unsigned char* at, unsigned step) {
    for (unsigned i = 0; i < step; ++i) {
        if (at[i]) {
            return false;
        }
    }
    return true;
}

// The heap of types 0 or 1 a place lies in, by the address the program sees; its step in bytes. 0 when in none.
unsigned step_at(unsigned long long program_handle, unsigned long long& room) {
    unsigned step = 0;
    AcquireSRWLockShared(&g_heaps_lock);
    for (const HeapRange& r : g_heaps) {
        if (r.type <= 1 && r.title && program_handle >= r.title && program_handle < r.title + r.bytes) {
            step = r.type == 1 ? 16u : 32u;
            room = r.title + r.bytes - program_handle;
            break;
        }
    }
    ReleaseSRWLockShared(&g_heaps_lock);
    return step;
}

// After a call wrote `count` places from `program_handle` (and the shell spoke them, where a heap is held twice).
void note(unsigned long long program_handle, unsigned count, int by) {
    unsigned long long room = 0;
    const unsigned step = step_at(program_handle, room);
    if (!step) {
        return;
    }
    if (static_cast<unsigned long long>(count) * step > room) {
        count = static_cast<unsigned>(room / step);
    }
    if (!can_read(reinterpret_cast<const void*>(program_handle), static_cast<std::size_t>(count) * step)) {
        return;
    }
    AcquireSRWLockExclusive(&g_lock);
    for (unsigned i = 0; i < count; ++i) {
        const unsigned long long at = program_handle + static_cast<unsigned long long>(i) * step;
        const auto* bytes = reinterpret_cast<const unsigned char*>(at);
        const unsigned long long print = print_of(bytes, step);
        if (g_last.size() < 4000000) {
            g_last[at] = Last{by, print};
        }
        if (!empty(bytes, step) && g_written.size() < 4000000) {
            g_written.emplace(print, by);
            if (count == 1 && t_tell.by == by && g_told.size() < 400000) {
                g_told[print] = t_tell;
            }
        }
        g_unanswered.erase(at);
    }
    ReleaseSRWLockExclusive(&g_lock);
    t_tell.by = 0;
}

// What the call that wrote these bytes was told, and what lies there now. The lock is held.
std::string told_of(unsigned long long print) {
    const auto told = g_told.find(print);
    if (told == g_told.end()) {
        return std::string();
    }
    std::string out = " {the call was told: " + told->second.text;
    const Told& t = told->second;
    if (t.address && t.bytes && t.by == 17) {
        const unsigned words = static_cast<unsigned>(t.bytes < 128 ? t.bytes / 4 : 32);
        if (can_read(reinterpret_cast<const void*>(t.address), words * 4u)) {
            out += "; there now, as floating-point numbers:";
            for (unsigned i = 0; i < words; ++i) {
                float value;
                std::memcpy(&value, reinterpret_cast<const void*>(t.address + i * 4ull), 4);
                char one[32];
                std::snprintf(one, sizeof(one), "%s%.4g", i % 4 == 0 ? (i ? " / " : " ") : " ", static_cast<double>(value));
                out += one;
            }
        } else {
            out += "; its memory cannot be read now";
        }
    } else if (t.address && t.bytes) {
        if (can_read(reinterpret_cast<const void*>(t.address), static_cast<std::size_t>(t.bytes))) {
            const auto* p = reinterpret_cast<const unsigned char*>(t.address);
            unsigned long long not_zero = 0;
            for (unsigned long long i = 0; i < t.bytes; ++i) {
                not_zero += p[i] != 0;
            }
            char one[96];
            std::snprintf(one, sizeof(one), "; of its %llu bytes in the program's memory %llu are not zero now", t.bytes,
                          not_zero);
            out += one;
        } else {
            out += "; its memory cannot be read now";
        }
    }
    return out + "}";
}

void note_unanswered(unsigned long long program_handle, int by) {
    AcquireSRWLockExclusive(&g_lock);
    if (g_unanswered.size() < 1000000) {
        g_unanswered[program_handle] = by;
    }
    ReleaseSRWLockExclusive(&g_lock);
}

// One place, in words. The lock is held.
std::string of(unsigned long long at, unsigned step) {
    const auto* bytes = reinterpret_cast<const unsigned char*>(at);
    char text[200];
    const auto asked = g_unanswered.find(at);
    const auto last = g_last.find(at);
    if (empty(bytes, step)) {
        if (asked != g_unanswered.end()) {
            std::snprintf(text, sizeof(text), "empty; device slot %d named it and the weave wrote nothing", asked->second);
        } else if (last != g_last.end()) {
            std::snprintf(text, sizeof(text), "empty; device slot %d wrote here last", last->second.by);
        } else {
            std::snprintf(text, sizeof(text), "empty; no call ever wrote here");
        }
        return text;
    }
    const unsigned long long print = print_of(bytes, step);
    if (last != g_last.end() && last->second.print == print) {
        std::snprintf(text, sizeof(text), "as device slot %d left it here", last->second.by);
        return text + told_of(print);
    }
    const auto elsewhere = g_written.find(print);
    const char* before = asked != g_unanswered.end() ? "; a call named this place and the weave wrote nothing"
                         : last != g_last.end()     ? "; a call wrote here before"
                                                    : "; no call ever wrote here";
    if (elsewhere != g_written.end()) {
        std::snprintf(text, sizeof(text), "bytes device slot %d wrote at another place, brought here without a call%s",
                      elsewhere->second, before);
    } else {
        std::snprintf(text, sizeof(text), "bytes no call wrote, put here without a call%s", before);
    }
    return text + told_of(print);
}

// The places a table names, from the address the program sees: runs of places in the same state, in words.
std::string table(unsigned long long program_handle, unsigned places) {
    unsigned long long room = 0;
    const unsigned step = step_at(program_handle, room);
    if (!step) {
        return "not in a heap of this library";
    }
    if (places > 48) {
        places = 48;
    }
    if (static_cast<unsigned long long>(places) * step > room) {
        places = static_cast<unsigned>(room / step);
    }
    if (!places || !can_read(reinterpret_cast<const void*>(program_handle), static_cast<std::size_t>(places) * step)) {
        return "cannot be read";
    }
    std::string out;
    AcquireSRWLockShared(&g_lock);
    std::string run;
    unsigned run_from = 0;
    for (unsigned i = 0; i <= places; ++i) {
        const std::string now = i < places ? of(program_handle + static_cast<unsigned long long>(i) * step, step)
                                           : std::string();
        if (i == 0) {
            run = now;
        } else if (now != run) {
            char head[48];
            if (i - 1 == run_from) {
                std::snprintf(head, sizeof(head), "%splace %u: ", out.empty() ? "" : " | ", run_from);
            } else {
                std::snprintf(head, sizeof(head), "%splaces %u-%u: ", out.empty() ? "" : " | ", run_from, i - 1);
            }
            out += head + run;
            run = now;
            run_from = i;
        }
    }
    ReleaseSRWLockShared(&g_lock);
    return out;
}

}  // namespace writers

void speak_slots(unsigned long long program_handle, unsigned count, int by) {
    if (!program_handle || !count) {
        return;
    }
    struct Noted {
        unsigned long long handle;
        unsigned count;
        int by;
        ~Noted() {
            if (writers::on()) {
                writers::note(handle, count, by);
            }
        }
    } noted{program_handle, count, by};
    AcquireSRWLockShared(&g_heaps_lock);
    for (const HeapRange& r : g_heaps) {
        if (r.type > 1 || !r.title || program_handle < r.title || program_handle >= r.title + r.bytes) {
            continue;
        }
        const unsigned long long pc_base = r.pc_cpu & ~0x3Full;  // the PC library's handles carry marks in these bits
        if (pc_base == r.title) {
            break;  // one memory
        }
        const unsigned step = r.type == 1 ? 16u : 32u;
        const unsigned long long offset = program_handle - r.title;
        unsigned long long bytes = static_cast<unsigned long long>(count) * step;
        if (offset + bytes > r.bytes) {
            bytes = r.bytes - offset;
        }
        std::memcpy(reinterpret_cast<void*>(program_handle), reinterpret_cast<const void*>(pc_base + offset), bytes);
        g_spoken.fetch_add(bytes / step);
        break;
    }
    ReleaseSRWLockShared(&g_heaps_lock);
}

// ---- the rectangle look ------------------------------------------------------------------------------------------
//
// ExCorvus, 2026-12-01: "yes, we should look at the rectangle". In every frame the program runs three calculating jobs
// and draws one rectangle over the whole picture (through the rectangle pipeline, see "rectangles"), and the screen
// stays black. The look says at that draw what the rectangle draws into and what the root parameters of its drawing
// shaders name: of each table its first places (the view written there through this library: which picture, its size
// and format, which way it was made; or a constant buffer with its first numbers as they lie in the program's memory
// now), the root constants, and the buffers named by their address. At the first four rectangles and at every power of
// two up to 4096. Words only: nothing the program is answered changes. On with the lens's eye (the file
// %LOCALAPPDATA%\whiwhi\lens-written).
namespace look {

struct Seen {
    int kind = 0;  // 1 a picture to read, 2 a writable view, 3 constants, 4 a view of nothing, 5 a render target, 6 a depth
    const char* source = "";
    unsigned view_format = 0, view_dimension = 0, format = 0, height = 0, depth = 0;
    unsigned long long width = 0, address = 0, bytes = 0;
    const void* pc = nullptr;  // the PC resource, kept only to tell two views of the same one apart (never used)
};

SRWLOCK g_lock = SRWLOCK_INIT;
std::unordered_map<unsigned long long, Seen> g_views;  // by the handle the PC library was given

bool on() {
    return written_eye::on();
}

void note(unsigned long long pc_handle, const Seen& seen) {
    if (!on() || !pc_handle) {
        return;
    }
    AcquireSRWLockExclusive(&g_lock);
    if (g_views.size() < 2000000 || g_views.count(pc_handle)) {
        g_views[pc_handle] = seen;
    }
    ReleaseSRWLockExclusive(&g_lock);
}

// A view of this PC resource, or of nothing, with the view's own format and dimension.
Seen of_resource(int kind, const char* source, ID3D12Resource* resource, unsigned view_format, unsigned view_dimension,
                 unsigned long long address) {
    Seen s;
    s.kind = resource ? kind : 4;
    s.source = source;
    s.view_format = view_format;
    s.view_dimension = view_dimension;
    s.address = address;
    s.pc = resource;
    if (resource) {
        const D3D12_RESOURCE_DESC d = resource->GetDesc();
        s.format = static_cast<unsigned>(d.Format);
        s.width = d.Width;
        s.height = d.Height;
        s.depth = d.DepthOrArraySize;
        if (d.Dimension == D3D12_RESOURCE_DIMENSION_BUFFER) {
            s.bytes = d.Width;
        }
    }
    return s;
}

// The program's copies of descriptors: what was written at each source is written at its target.
void copy(const std::vector<unsigned long long>& to, const std::vector<unsigned long long>& from) {
    if (!on()) {
        return;
    }
    AcquireSRWLockExclusive(&g_lock);
    for (std::size_t i = 0; i < to.size() && i < from.size(); ++i) {
        const auto found = g_views.find(from[i]);
        if (found == g_views.end()) {
            g_views.erase(to[i]);
            continue;
        }
        const Seen value = found->second;
        if (g_views.size() < 2000000 || g_views.count(to[i])) {
            g_views[to[i]] = value;
        }
    }
    ReleaseSRWLockExclusive(&g_lock);
}

void copy_run(unsigned long long to, unsigned long long from, unsigned count, unsigned step) {
    if (!on() || !step) {
        return;
    }
    std::vector<unsigned long long> t, f;
    for (unsigned i = 0; i < count && i < 65536u; ++i) {
        t.push_back(to + static_cast<unsigned long long>(i) * step);
        f.push_back(from + static_cast<unsigned long long>(i) * step);
    }
    copy(t, f);
}

}  // namespace look
namespace texture_proof {
std::size_t through_page_record(unsigned long long address, std::size_t want, std::vector<std::uint8_t>& bytes,
                                unsigned& named, bool& in_a_row);
}
namespace look {

// The table a looked-at rectangle reads (its place in the program's memory and its step), read again at the next
// present: the look reads a table when the draw is recorded, and a program may write a table's descriptions only
// before it hands the list over. 0 when none is waiting.
std::atomic<unsigned long long> g_table_again{0};
std::atomic<unsigned> g_table_again_step{0};
std::atomic<double> g_table_again_seconds{0};

// The first numbers at an address of the program's memory, as floating-point numbers: read where the processor can
// read them, or through the program's page record when they lie in its view for the graphics side only.
std::string numbers_at(unsigned long long address, unsigned long long bytes) {
    const unsigned words = static_cast<unsigned>((std::min)(bytes ? bytes / 4 : 16ull, 16ull));
    std::vector<std::uint8_t> got;
    const char* how = "";
    if (address && words && can_read(reinterpret_cast<const void*>(address), words * 4u)) {
        got.resize(words * 4u);
        std::memcpy(got.data(), reinterpret_cast<const void*>(address), got.size());
    } else if (address && words) {
        unsigned named = 0;
        bool in_a_row = true;
        if (texture_proof::through_page_record(address, words * 4u, got, named, in_a_row) != words * 4u) {
            got.clear();
        }
        how = " (through the page record)";
    }
    if (got.empty()) {
        return " (its memory cannot be read now)";
    }
    std::string out = std::string("; now") + how + ":";
    for (unsigned i = 0; i < words; ++i) {
        float value;
        std::memcpy(&value, got.data() + i * 4u, 4);
        char one[32];
        std::snprintf(one, sizeof(one), "%s%.4g", i % 4 == 0 ? (i ? " / " : " ") : " ", static_cast<double>(value));
        out += one;
    }
    return out;
}

std::string words(const Seen& s) {
    char text[320];
    switch (s.kind) {
    case 1:
    case 2:
    case 5:
    case 6: {
        const char* what = s.kind == 1 ? "a picture to read" : s.kind == 2 ? "a picture its shaders write" :
                           s.kind == 5 ? "a render target" : "a depth target";
        if (s.bytes) {
            std::snprintf(text, sizeof(text), "%s: a buffer of %llu bytes (view format %u; %s)", what, s.bytes,
                          s.view_format, s.source);
        } else {
            char at[48] = "";
            if (s.address) {
                std::snprintf(at, sizeof(at), " at the program's 0x%llx", s.address);
            }
            std::snprintf(text, sizeof(text), "%s: %llu x %u x %u, format %u%s (view format %u, dimension %u; %s)", what,
                          s.width, s.height, s.depth, s.format, at, s.view_format, s.view_dimension, s.source);
        }
        return text;
    }
    case 3:
        std::snprintf(text, sizeof(text), "constants: %llu bytes at the program's 0x%llx", s.bytes, s.address);
        return text + numbers_at(s.address, s.bytes);
    case 4:
        std::snprintf(text, sizeof(text), "a view of nothing (view format %u, dimension %u; %s)", s.view_format,
                      s.view_dimension, s.source);
        return text;
    default:
        return "no view was written here through this library";
    }
}

std::string at_handle(unsigned long long pc_handle) {
    AcquireSRWLockShared(&g_lock);
    const auto found = g_views.find(pc_handle);
    const std::string out = found != g_views.end() ? words(found->second) : words(Seen{});
    ReleaseSRWLockShared(&g_lock);
    return out;
}

// The picture the last rectangle drew into (its first target), to compare with the surface the program presents.
SRWLOCK g_target_lock = SRWLOCK_INIT;
const void* g_rectangle_target = nullptr;
std::string g_rectangle_target_words;

// The rectangle's draw: what it draws into and what its root parameters name.
void report(Wrap* list, unsigned long long n) {
    if (!on()) {
        return;
    }
    if (list->look_target_count) {
        AcquireSRWLockShared(&g_lock);
        const auto found = g_views.find(list->look_targets[0]);
        const Seen target = found != g_views.end() ? found->second : Seen{};
        ReleaseSRWLockShared(&g_lock);
        AcquireSRWLockExclusive(&g_target_lock);
        if (g_rectangle_target != target.pc || g_rectangle_target_words.empty()) {
            g_rectangle_target = target.pc;
            g_rectangle_target_words = words(target);
        }
        ReleaseSRWLockExclusive(&g_target_lock);
    }
    if (!(n <= 4 || ((n & (n - 1)) == 0 && n <= 4096))) {
        return;
    }
    std::string out;
    char head[200];
    std::snprintf(head, sizeof(head), "[rectangle look] rectangle %llu (at %.1f s), %u render target(s)", n,
                  flow::run_seconds(), list->look_target_count);
    out = head;
    for (unsigned i = 0; i < list->look_target_count && i < 8; ++i) {
        out += "; target " + std::to_string(i) + ": " + at_handle(list->look_targets[i]);
    }
    out += list->look_depth ? "; depth: " + at_handle(list->look_depth) : std::string("; no depth target");
    logf("%s\n", out.c_str());
    for (const auto& entry : list->look_arguments) {
        const Wrap::LookArgument& a = entry.second;
        std::snprintf(head, sizeof(head), "[rectangle look]   parameter %u: ", entry.first);
        std::string line = head;
        if (a.kind == 1) {
            unsigned long long cpu = 0, title = 0;
            unsigned step = 0, type = 0;
            AcquireSRWLockShared(&g_heaps_lock);
            for (const HeapRange& r : g_heaps) {
                if (r.pc_gpu && a.value >= r.pc_gpu && a.value < r.pc_gpu + r.bytes) {
                    cpu = r.pc_cpu + (a.value - r.pc_gpu);
                    title = r.title ? r.title + (a.value - r.pc_gpu) : 0;
                    type = r.type;
                    step = r.type == 1 ? 16u : 32u;
                    break;
                }
            }
            ReleaseSRWLockShared(&g_heaps_lock);
            if (!cpu) {
                line += "a table in no heap shaders see";
            } else {
                char t[400];
                unsigned long long heap_title = 0, heap_bytes = 0, heap_pc = 0;
                AcquireSRWLockShared(&g_heaps_lock);
                for (const HeapRange& r : g_heaps) {
                    if (r.pc_gpu && a.value >= r.pc_gpu && a.value < r.pc_gpu + r.bytes) {
                        heap_title = r.title;
                        heap_bytes = r.bytes;
                        heap_pc = r.pc_cpu;
                        break;
                    }
                }
                ReleaseSRWLockShared(&g_heaps_lock);
                const unsigned long long offset = cpu - heap_pc;
                std::snprintf(t, sizeof(t),
                              "a table of a heap of type %u (%llu bytes; the program sees it at 0x%llx, the PC heap at "
                              "0x%llx; the table %llu bytes in, place %llu; the memory there: %s), its first places: ",
                              type, heap_bytes, heap_title, heap_pc, offset, offset / step,
                              title ? memory_at(title, step * 8ull).c_str() : "no address of the program's");
                line += t;
                if (title && g_table_again.load() == 0) {
                    g_table_again_step = step;
                    g_table_again_seconds = flow::run_seconds();
                    g_table_again = title;
                }
                for (unsigned k = 0; k < 8; ++k) {
                    const unsigned long long place = cpu + static_cast<unsigned long long>(k) * step;
                    std::string said = at_handle(place);
                    if (said == words(Seen{}) && title) {
                        // Not noted: what the place itself holds in the heap's memory (the program's own, which the
                        // card reads), in words.
                        const unsigned long long at = title + static_cast<unsigned long long>(k) * step;
                        if (can_read(reinterpret_cast<const void*>(at), step)) {
                            bool zero = true;
                            for (unsigned i = 0; i < step && zero; ++i) {
                                zero = reinterpret_cast<const unsigned char*>(at)[i] == 0;
                            }
                            said += zero ? " - its bytes in the heap's memory are all zero"
                                         : " - its bytes in the heap's memory are NOT zero (written by a way the look "
                                           "does not follow)";
                            if (!zero) {
                                // Its words, and the address they hold if they are the Windows console's own image
                                // descriptor (AMD's: the base address in 256-byte steps, bits 0-31 of word 0 and
                                // bits 0-7 of word 1), and whether the program placed a texture there.
                                std::uint32_t w[8] = {};
                                std::memcpy(w, reinterpret_cast<const void*>(at), step < 32 ? step : 32);
                                char t[200];
                                std::snprintf(t, sizeof(t), " [words %08x %08x %08x %08x %08x %08x %08x %08x", w[0],
                                              w[1], w[2], w[3], w[4], w[5], w[6], w[7]);
                                said += t;
                                const unsigned long long base = (static_cast<unsigned long long>(w[1] & 0xffu) << 40) |
                                                                (static_cast<unsigned long long>(w[0]) << 8);
                                const std::string placed = placed_textures::describe_at(base);
                                std::snprintf(t, sizeof(t), "; read as the console's: address 0x%llx", base);
                                said += t;
                                said += placed.empty() ? ", where the program placed no texture]"
                                                       : ", where the program placed a texture: " + placed + "]";
                            }
                        }
                    }
                    line += (k ? " | " : "") + std::to_string(k) + ": " + said;
                }
            }
        } else if (a.kind == 2) {
            line += "root constants:";
            for (std::size_t k = 0; k < a.constants.size() && k < 32; ++k) {
                float f;
                std::memcpy(&f, &a.constants[k], 4);
                char one[48];
                std::snprintf(one, sizeof(one), " 0x%x (%.4g)", a.constants[k], static_cast<double>(f));
                line += one;
            }
        } else {
            static const char* const kinds[3] = {"a constant buffer", "a read-only buffer", "a writable buffer"};
            char t[120];
            std::snprintf(t, sizeof(t), "%s by its address, the program's 0x%llx", kinds[(a.kind - 3) % 3], a.value);
            line += t + numbers_at(a.value, 64);
        }
        logf("%s\n", line.c_str());
    }
}

// The program presents a surface (PresentX): which one, and whether it is the picture the last rectangle drew into.
// At the first four presents and at every power of two up to 4096.
void present(const Wrap* surface) {
    static std::atomic<unsigned long long> presents{0};
    const unsigned long long n = ++presents;
    if (const unsigned long long table = on() ? g_table_again.exchange(0) : 0) {
        const unsigned step = g_table_again_step.load();
        std::string text;
        for (unsigned k = 0; k < 4; ++k) {
            const unsigned long long at = table + static_cast<unsigned long long>(k) * step;
            std::uint32_t w[8] = {};
            if (!can_read(reinterpret_cast<const void*>(at), step)) {
                text += " | " + std::to_string(k) + ": cannot be read";
                continue;
            }
            std::memcpy(w, reinterpret_cast<const void*>(at), step < 32 ? step : 32);
            char t[160];
            std::snprintf(t, sizeof(t), "%s%u: %08x %08x %08x %08x %08x %08x %08x %08x", k ? " | " : "", k, w[0], w[1],
                          w[2], w[3], w[4], w[5], w[6], w[7]);
            text += t;
        }
        logf("[rectangle look] the table of the rectangle at %.1f s (the program's 0x%llx), read again at present %llu "
             "(%.1f s), after the program handed its lists over: %s\n",
             g_table_again_seconds.load(), table, n, flow::run_seconds(), text.c_str());
    }
    if (!on() || !surface || !(n <= 4 || ((n & (n - 1)) == 0 && n <= 4096))) {
        return;
    }
    const D3D12_RESOURCE_DESC d = static_cast<ID3D12Resource*>(surface->pc)->GetDesc();
    char what[240];
    if (surface->requested_block) {
        std::snprintf(what, sizeof(what), "%llu x %u, format %u, made at device slot 127 (%s a block of the memory "
                      "library at 0x%llx)", static_cast<unsigned long long>(d.Width), d.Height,
                      static_cast<unsigned>(d.Format), surface->over_image_memory ? "lying on" : "beside",
                      surface->requested_block);
    } else if (surface->title_address) {
        std::snprintf(what, sizeof(what), "%llu x %u, format %u, placed by the program at 0x%llx",
                      static_cast<unsigned long long>(d.Width), d.Height, static_cast<unsigned>(d.Format),
                      surface->title_address);
    } else {
        std::snprintf(what, sizeof(what), "%llu x %u, format %u", static_cast<unsigned long long>(d.Width), d.Height,
                      static_cast<unsigned>(d.Format));
    }
    AcquireSRWLockShared(&g_target_lock);
    const bool same = g_rectangle_target && g_rectangle_target == surface->pc;
    const std::string drew = g_rectangle_target_words.empty() ? std::string("no rectangle drawn yet")
                                                                : g_rectangle_target_words;
    ReleaseSRWLockShared(&g_target_lock);
    logf("[rectangle look] present %llu (at %.1f s): the surface shown is %s; it %s the picture the last rectangle drew "
         "into (%s)\n",
         n, flow::run_seconds(), what, same ? "IS" : "is NOT", drew.c_str());
}

}  // namespace look

// The fold look (ExCorvus, 2026-12-01: "they are not really 4k, isn't it... they are folded"; "the video is drawn with
// the textures, not with a video file... it continuously folders them to the front of the screen. we need to test it").
// As a Series S the program's texture pool plans nine pictures of 3840 x 2160 although it draws its frames at 1280 x
// 720 and has FSR make 1920 x 1080 of them; 3840 x 2160 is two by two of 1920 x 1080. The fold look writes where inside
// a picture of 3840 x 2160 (or larger) the program works: for each draw into one (its render target or depth target,
// known through the rectangle look's notes of the views, so only with the look on), the drawing area and cutting
// rectangle set last and the draw's first numbers; for each copy into or out of one, the place it lands and the box it
// takes. Each different combination is written once (up to 96 draws, 64 copies), and the count of all such draws at
// every power of two. Only words; nothing the program is answered changes.
namespace fold {
std::mutex g_lock;
std::set<std::string> g_draws_seen, g_copies_seen;
std::atomic<unsigned long long> g_draws{0};
std::atomic<bool> g_said_off{false};

bool big(unsigned long long width, unsigned height) {
    return width >= 3840 && height >= 2160;
}

void draw(const Wrap* list, int slot, unsigned long long a1, unsigned long long a2, unsigned long long a3) {
    if (!list) {
        return;
    }
    if (!look::on()) {
        if (!g_said_off.exchange(true)) {
            logf("[fold look] off: it knows a draw's pictures through the rectangle look, which is on with the file "
                 "%%LOCALAPPDATA%%\\whiwhi\\lens-written\n");
        }
        return;
    }
    look::Seen target, depth;
    bool has_target = false, has_depth = false;
    AcquireSRWLockShared(&look::g_lock);
    if (list->look_targets[0]) {
        const auto t = look::g_views.find(list->look_targets[0]);
        if (t != look::g_views.end()) {
            target = t->second;
            has_target = true;
        }
    }
    if (list->look_depth) {
        const auto t = look::g_views.find(list->look_depth);
        if (t != look::g_views.end()) {
            depth = t->second;
            has_depth = true;
        }
    }
    ReleaseSRWLockShared(&look::g_lock);
    const bool target_big = has_target && big(target.width, target.height);
    const bool depth_big = has_depth && big(depth.width, depth.height);
    if (!target_big && !depth_big) {
        return;
    }
    const unsigned long long n = ++g_draws;
    char area[160] = "no drawing area set";
    if (list->fold_has_viewport) {
        const D3D12_VIEWPORT& v = list->fold_viewport;
        std::snprintf(area, sizeof(area), "drawing area at %.0f,%.0f, %.0f x %.0f", v.TopLeftX, v.TopLeftY, v.Width,
                      v.Height);
    }
    char cut[120] = "no cutting rectangle set";
    if (list->fold_has_scissor) {
        const D3D12_RECT& r = list->fold_scissor;
        std::snprintf(cut, sizeof(cut), "cutting rectangle %ld,%ld to %ld,%ld (%ld x %ld)", r.left, r.top, r.right,
                      r.bottom, r.right - r.left, r.bottom - r.top);
    }
    char into[240];
    const look::Seen& which = target_big ? target : depth;
    std::snprintf(into, sizeof(into), "%s %llu x %u, format %u, at the program's 0x%llx%s", target_big ? "target" : "depth",
                  which.width, which.height, which.format, which.address,
                  target_big && depth_big ? " (and a depth target of that size)" : "");
    const std::string key = std::string(into) + "|" + area + "|" + cut;
    bool first = false;
    {
        std::lock_guard<std::mutex> hold(g_lock);
        first = g_draws_seen.size() < 96 && g_draws_seen.insert(key).second;
    }
    if (first) {
        logf("[fold look] %.1f s: %s into the %s: %s; %s; numbers %llu %llu %llu\n", flow::run_seconds(),
             slot == 13 ? "an indexed draw" : "a draw", into, area, cut, a1, a2, a3);
    }
    if ((n & (n - 1)) == 0) {
        logf("[fold look] %.1f s: %llu draws into pictures of 3840 x 2160 or larger so far, %zu different ways\n",
             flow::run_seconds(), n, g_draws_seen.size());
    }
}

void copy(ID3D12Resource* destination, unsigned x, unsigned y, ID3D12Resource* source, const D3D12_BOX* box) {
    D3D12_RESOURCE_DESC to{}, from{};
    if (destination) {
        to = destination->GetDesc();
    }
    if (source) {
        from = source->GetDesc();
    }
    const bool into_big = destination && to.Dimension != D3D12_RESOURCE_DIMENSION_BUFFER && big(to.Width, to.Height);
    const bool out_of_big = source && from.Dimension != D3D12_RESOURCE_DIMENSION_BUFFER && big(from.Width, from.Height);
    if (!into_big && !out_of_big) {
        return;
    }
    char text[320];
    char taken[96] = "all of it";
    if (box && can_read(box, sizeof(D3D12_BOX))) {
        std::snprintf(taken, sizeof(taken), "the box %u,%u to %u,%u (%u x %u)", box->left, box->top, box->right,
                      box->bottom, box->right - box->left, box->bottom - box->top);
    }
    std::snprintf(text, sizeof(text), "a copy from a picture of %llu x %u (format %u), %s, into one of %llu x %u (format "
                  "%u) at %u,%u", static_cast<unsigned long long>(from.Width), from.Height,
                  static_cast<unsigned>(from.Format), taken, static_cast<unsigned long long>(to.Width), to.Height,
                  static_cast<unsigned>(to.Format), x, y);
    bool first = false;
    {
        std::lock_guard<std::mutex> hold(g_lock);
        first = g_copies_seen.size() < 64 && g_copies_seen.insert(text).second;
    }
    if (first) {
        logf("[fold look] %.1f s: %s\n", flow::run_seconds(), text);
    }
}
}  // namespace fold

// For the wants ledger: where a handle the program hands over lies, in words - inside a heap this library made,
// as the program sees that heap or as the PC sees it, or in none.
std::string handle_place(unsigned long long handle) {
    char text[96];
    std::snprintf(text, sizeof(text), "in no heap made here");
    AcquireSRWLockShared(&g_heaps_lock);
    for (const HeapRange& r : g_heaps) {
        const char* seen = nullptr;
        if (r.title && handle >= r.title && handle < r.title + r.bytes) {
            seen = "as the program sees it";
        } else if (r.pc_cpu && handle >= r.pc_cpu && handle < r.pc_cpu + r.bytes) {
            seen = "as the PC sees it";
        } else if (r.pc_gpu && handle >= r.pc_gpu && handle < r.pc_gpu + r.bytes) {
            seen = "as the PC's shaders see it";
        }
        if (seen) {
            std::snprintf(text, sizeof(text), "in a heap of type %u%s, %s", r.type,
                          r.pc_gpu ? " (shader-visible)" : "", seen);
            break;
        }
    }
    ReleaseSRWLockShared(&g_heaps_lock);
    return text;
}

bool heap_range_of(const Wrap* heap, HeapRange& out) {
    bool found = false;
    AcquireSRWLockShared(&g_heaps_lock);
    for (const HeapRange& r : g_heaps) {
        if (r.wrap == heap) {
            out = r;
            found = true;
            break;
        }
    }
    ReleaseSRWLockShared(&g_heaps_lock);
    return found;
}

// Descriptor heap slots 9 and 10: the start handles. The CPU start is the address the image sees; the GPU start
// is the PC heap's own. Both argument orders are answered (see struct_return_thunk); the image was measured
// calling slot 9 with the object first.
template <int Gpu>
unsigned long long* __stdcall w_heap_start(void* a1, void* a2) {
    Wrap* self = nullptr;
    unsigned long long* place = nullptr;
    if (is_wrap(a1)) {
        self = static_cast<Wrap*>(a1);
    } else if (is_wrap(a2)) {
        self = static_cast<Wrap*>(a2);
        place = static_cast<unsigned long long*>(a1);
    } else {
        return nullptr;
    }
    HeapRange r{};
    unsigned long long value = 0;
    if (heap_range_of(self, r)) {
        value = Gpu ? r.pc_gpu : (r.title ? r.title : r.pc_cpu);
    }
    if (place) {
        *place = value;
        return place;
    }
    return reinterpret_cast<unsigned long long*>(value);  // a structure of 8 bytes comes back in the register
}

// A handle as the image has it -> the handle the PC library reads, when it names a position inside a
// descriptor heap this library made (as the image sees the heap, or as the PC library does). False for
// anything else. For render-target and depth heaps the image's address comes back unchanged: that is where
// the PC library reads the view.
bool cpu_handle_in_heap(unsigned long long handle, unsigned long long& pc) {
    bool found = false;
    AcquireSRWLockShared(&g_heaps_lock);
    for (const HeapRange& r : g_heaps) {
        if (r.title && handle >= r.title && handle < r.title + r.bytes) {
            pc = is_target_heap_type(r.type) ? handle : r.pc_cpu + (handle - r.title);
            found = true;
            break;
        }
        if (r.pc_cpu && handle >= r.pc_cpu && handle < r.pc_cpu + r.bytes) {
            pc = handle;
            found = true;
            break;
        }
    }
    ReleaseSRWLockShared(&g_heaps_lock);
    return found;
}

// The same for a handle shaders use; only heaps that are visible to shaders have such handles.
bool gpu_handle_in_heap(unsigned long long handle, unsigned long long& pc) {
    bool found = false;
    AcquireSRWLockShared(&g_heaps_lock);
    for (const HeapRange& r : g_heaps) {
        if (!r.pc_gpu) {
            continue;
        }
        if (r.title && handle >= r.title && handle < r.title + r.bytes) {
            pc = r.pc_gpu + (handle - r.title);
            found = true;
            break;
        }
        if (handle >= r.pc_gpu && handle < r.pc_gpu + r.bytes) {
            pc = handle;
            found = true;
            break;
        }
    }
    ReleaseSRWLockShared(&g_heaps_lock);
    return found;
}

// Whether an address lies in the heap memory the image was given for a render-target or depth heap.
bool target_title_range(unsigned long long address) {
    bool found = false;
    AcquireSRWLockShared(&g_heaps_lock);
    for (const HeapRange& r : g_heaps) {
        if (r.title && is_target_heap_type(r.type) && address >= r.title && address < r.title + r.bytes) {
            found = true;
            break;
        }
    }
    ReleaseSRWLockShared(&g_heaps_lock);
    return found;
}

// Which handles hold a render-target or depth view that was made through a call this library answered: the
// handle as it was handed to the PC library (for types 2 and 3, the image's own address). The PC library reads
// a view's record without checking that one was ever written there, so a clear or a render-target binding that
// names any other position is not passed on (see the command-list methods).
SRWLOCK g_views_lock = SRWLOCK_INIT;
// handles as handed to the PC library -> what the view shows, for the trail of a measuring run: format in the low
// 16 bits, width in the next 24, height above (0 when it was not asked)
std::unordered_map<unsigned long long, unsigned long long> g_target_views;

void note_target_view(unsigned long long pc_handle, bool present, unsigned long long shows = 0) {
    AcquireSRWLockExclusive(&g_views_lock);
    if (present) {
        g_target_views[pc_handle] = shows;
    } else {
        g_target_views.erase(pc_handle);
    }
    ReleaseSRWLockExclusive(&g_views_lock);
}

bool is_target_view(unsigned long long pc_handle, unsigned long long* shows = nullptr) {
    AcquireSRWLockShared(&g_views_lock);
    const auto found = g_target_views.find(pc_handle);
    const bool is = found != g_target_views.end();
    if (is && shows) {
        *shows = found->second;
    }
    ReleaseSRWLockShared(&g_views_lock);
    return is;
}

// What a render-target or depth view shows, packed for note_target_view (measuring run only; 0 otherwise): the
// format its description names, or the resource's own when the description names none, and the resource's size.
unsigned long long view_shows(void* pc_resource, const void* description) {
    if (!measuring() || !pc_resource) {
        return 0;
    }
    const D3D12_RESOURCE_DESC d = static_cast<ID3D12Resource*>(pc_resource)->GetDesc();
    unsigned format = static_cast<unsigned>(d.Format);
    if (description && can_read(description, 4) && *static_cast<const unsigned*>(description) != 0) {
        format = *static_cast<const unsigned*>(description);
    }
    return (format & 0xffffu) | ((d.Width & 0xffffffull) << 16) | (static_cast<unsigned long long>(d.Height & 0xffffffu) << 40);
}

// A measurement of where a view-creating call leaves the view: counts of render-target and depth views whose
// 32 bytes in the heap memory the image was given are filled or empty. The first four results are shown, one
// line each; the counts are logged once by whiwhi_d3d12_report_image_writes. The bytes are never logged.
std::atomic<unsigned long long> g_image_heap_views_filled{0};
std::atomic<unsigned long long> g_image_heap_views_empty{0};

bool can_read(const void* address, std::size_t bytes);  // defined below, with the command-list checks

void measure_view_in_image_heap(unsigned long long address) {
    if (!target_title_range(address) || !can_read(reinterpret_cast<const void*>(address), 32)) {
        return;
    }
    const auto* bytes = reinterpret_cast<const unsigned char*>(address);
    bool filled = false;
    for (unsigned i = 0; i < 32; ++i) {
        if (bytes[i] != 0) {
            filled = true;
            break;
        }
    }
    if (filled) {
        g_image_heap_views_filled.fetch_add(1);
    } else {
        g_image_heap_views_empty.fetch_add(1);
    }
    static std::atomic<int> shown{0};
    if (shown.fetch_add(1) < 4) {
        logf("view written into the image's heap memory: %s\n", filled ? "yes" : "no");
    }
}

// Device slot 61 (old map; not re-read): the program's only way to make a sampler, (description,
// destination). The program builds the 0x54-byte description from its own sampler record, whose flags word is
// Windows' own filter number (the default 0x15 is MIN_MAG_MIP_LINEAR; bit 0x40 anisotropic, bits 7 and 8 the
// reduction), and writes it to a place in its sampler heap (type 1); right after, it copies that place into its
// shader-visible sampler heap itself with the public copy (slot 24, one descriptor, type 1). The answer is Windows'
// own sampler at that place: each field is taken back the way fn 0x12b96b0 put it there - +0x04 is 1 when the mag
// filter is linear and 3 when anisotropic, +0x08 1 when the min filter is linear, +0x0c 2 when the mip filter is
// linear, +0x14 the reduction (table 0x6172fa0: 0 standard or comparison, 1 minimum, 2 maximum), +0x18..+0x20 the
// address modes in Windows' numbering, +0x24/+0x28 MinLOD/MaxLOD, +0x30 the LOD bias, +0x34 the maximum anisotropy,
// +0x40 the comparison function (1, Windows' NEVER, unless the record's comparison bit is set), +0x44 the border
// colour. Stated choices: a comparison sampler is told by its function not being 1 (the description carries the
// comparison bit only through it); an address mode of 0 (the program leaves W at 0 for a 2D texture) is given as 1,
// the record's own default.
void __stdcall w_device_slot61(Wrap* self, const void* description, void* destination) {
    if (!description || !can_read(description, 0x54)) {
        static std::atomic<int> said{0};
        if (said.fetch_add(1) < 4) {
            logf("device slot 61: the sampler description cannot be read (%p)\n", description);
        }
        return;
    }
    std::uint32_t w[21];
    float f[21];
    std::memcpy(w, description, 0x54);
    std::memcpy(f, description, 0x54);
    const bool anisotropic = w[1] == 3;
    const unsigned mip = w[3] == 2 ? 1u : 0u;
    const unsigned mag = w[1] == 1 || w[4] == 2 ? 1u : 0u;
    const unsigned min = w[2] == 1 ? 1u : 0u;
    const unsigned reduction = w[5] == 1 ? 2u : w[5] == 2 ? 3u : (w[16] != 1 ? 1u : 0u);
    D3D12_SAMPLER_DESC d{};
    d.Filter = static_cast<D3D12_FILTER>((anisotropic ? 0x54u | mip : (min << 4) | (mag << 2) | mip) |
                                         (reduction << 7));
    const auto mode = [](std::uint32_t m) { return static_cast<D3D12_TEXTURE_ADDRESS_MODE>(m ? m : 1u); };
    d.AddressU = mode(w[6]);
    d.AddressV = mode(w[7]);
    d.AddressW = mode(w[8]);
    d.MinLOD = f[9];
    d.MaxLOD = f[10];
    d.MipLODBias = f[12];
    d.MaxAnisotropy = w[13];
    d.ComparisonFunc = static_cast<D3D12_COMPARISON_FUNC>(w[16]);
    for (int i = 0; i < 4; ++i) {
        d.BorderColor[i] = f[17 + i];
    }
    const unsigned long long pc = handle_to_pc(reinterpret_cast<unsigned long long>(destination), false);
    using Fn = void(__stdcall*)(void*, const D3D12_SAMPLER_DESC*, unsigned long long);
    reinterpret_cast<Fn>(reinterpret_cast<void***>(self->pc)[0][22])(self->pc, &d, pc);
    speak_slots(reinterpret_cast<unsigned long long>(destination), 1, 61);
    static std::atomic<int> said{0};
    if (said.fetch_add(1) < 64) {
        logf("device slot 61: Windows' sampler written at %s: filter 0x%x, address %u %u %u, LOD %g..%g bias %g, "
             "anisotropy %u, comparison %u\n",
             handle_place(reinterpret_cast<unsigned long long>(destination)).c_str(), static_cast<unsigned>(d.Filter),
             static_cast<unsigned>(d.AddressU), static_cast<unsigned>(d.AddressV), static_cast<unsigned>(d.AddressW),
             d.MinLOD, d.MaxLOD, d.MipLODBias, d.MaxAnisotropy, static_cast<unsigned>(d.ComparisonFunc));
    }
}

// What the constant-buffer call leaves behind (measuring run with the first way on; nothing the program gets
// changes). Device slot 17 is the public CreateConstantBufferView (description {where the constants are, how many
// bytes}, place). Counted per call, after it: what kind of memory the address the program names lies in, whether
// the size is a multiple of 256, and whether the place the call wrote is empty afterwards.
const char* address_kind(unsigned long long address, unsigned long long bytes);  // defined below, after span_heap

namespace constants_measure {

SRWLOCK g_lock = SRWLOCK_INIT;
std::map<std::string, unsigned long long> g_kinds;
unsigned long long g_calls = 0;

void note(const void* description, unsigned long long written_at) {
    struct Description {
        unsigned long long location;
        unsigned bytes;
    } d{};
    char text[420];
    if (!can_read(description, 12)) {
        std::snprintf(text, sizeof(text), "its description cannot be read");
    } else {
        std::memcpy(&d, description, 12);
        unsigned long long room = 0;
        const unsigned step = writers::step_at(written_at, room);
        const char* left = !step || !can_read(reinterpret_cast<const void*>(written_at), step)
                               ? "not in a heap the program sees"
                               : writers::empty(reinterpret_cast<const unsigned char*>(written_at), step)
                                     ? "EMPTY after the call"
                                     : "filled after the call";
        std::snprintf(text, sizeof(text), "the constants lie %s; their size is %sa multiple of 256; the place (%s) is %s",
                      d.location ? address_kind(d.location, d.bytes ? d.bytes : 1) : "at no address (0)",
                      d.bytes % 256 == 0 ? "" : "NOT ", handle_place(written_at).c_str(), left);
    }
    AcquireSRWLockExclusive(&g_lock);
    const unsigned long long n = ++g_calls;
    if (g_kinds.size() < 60 || g_kinds.find(text) != g_kinds.end()) {
        ++g_kinds[text];
    }
    std::vector<std::pair<std::string, unsigned long long>> all;
    if ((n & (n - 1)) == 0) {
        all.assign(g_kinds.begin(), g_kinds.end());
    }
    ReleaseSRWLockExclusive(&g_lock);
    if (n <= 4) {
        logf("[constants] device slot 17, call %llu: %u bytes of constants - %s\n", n, d.bytes, text);
    }
    if (!all.empty()) {
        logf("[constants] device slot 17 after %llu call(s):\n", n);
        for (const auto& kind : all) {
            logf("[constants]   %llu x %s\n", kind.second, kind.first.c_str());
        }
    }
}

}  // namespace constants_measure

// Measuring: what a shader-resource view call (device slot 18) was told - the resource it shows, in words, and
// where its bytes lie when they lie in the program's own memory (so a draw can say whether anything is in them).
void tell_shown_resource(void* program_resource, const void* view) {
    char text[300];
    unsigned long long address = 0, bytes = 0;
    if (!program_resource) {
        std::snprintf(text, sizeof(text), "no resource");
    } else if (!is_wrap(program_resource)) {
        std::snprintf(text, sizeof(text), "a resource this library did not make (%p)", program_resource);
    } else {
        const Wrap* w = static_cast<const Wrap*>(program_resource);
        const D3D12_RESOURCE_DESC d = static_cast<ID3D12Resource*>(w->pc)->GetDesc();
        unsigned view_format = 0, view_kind = 0;
        if (view && can_read(view, 8)) {
            std::memcpy(&view_format, view, 4);
            std::memcpy(&view_kind, static_cast<const unsigned char*>(view) + 4, 4);
        }
        const bool in_program = w->over_image_memory && w->title_address && w->title_bytes;
        std::snprintf(text, sizeof(text),
                      "a resource of dimension %d, %llu x %u x %u, %u level(s), format %d, flags 0x%x (the view: format "
                      "%u, kind %u); %s, the program's address for it 0x%llx",
                      static_cast<int>(d.Dimension), static_cast<unsigned long long>(d.Width), d.Height,
                      static_cast<unsigned>(d.DepthOrArraySize), static_cast<unsigned>(d.MipLevels),
                      static_cast<int>(d.Format), static_cast<unsigned>(d.Flags), view_format, view_kind,
                      in_program ? "its bytes lie in the program's memory" : "its bytes lie in the PC library's memory",
                      w->title_address);
        if (in_program && w->title_bytes <= (64ull << 20)) {
            // A texture on the pool's own pages is read where the processor has its bytes: at the pool.
            address = w->pool_bytes_at ? w->pool_bytes_at : w->title_address;
            bytes = w->title_bytes;
        }
    }
    writers::tell(18, text, address, bytes);
}

// Device methods that take descriptor handles by value (one 8-byte value each). First and Second are the
// positions of the handle arguments after the object (Second 0 = none).
template <int Slot, int First, int Second>
void __stdcall cpu_handle_thunk(Wrap* self, void* a1, void* a2, void* a3, void* a4, void* a5, void* a6) {
    void* a[7] = {nullptr, to_pc(a1), to_pc(a2), to_pc(a3), to_pc(a4), to_pc(a5), to_pc(a6)};
    if (Slot == 19 && a1 && is_wrap(a1) && static_cast<const Wrap*>(a1)->wanted_writable) {
        // A writable view of a depth texture the program also marked 'writable by compute' (device slot 133). The
        // PC's texture is a depth target only, and a writable view of it is something the graphics driver has no
        // rule for. So the view is made of no resource: what a shader writes through it goes nowhere. That is
        // said here and counted - it is work NOT done, never shown as done.
        static std::atomic<unsigned long long> asked{0};
        const unsigned long long n = asked.fetch_add(1) + 1;
        if (n <= 8 || (n & (n - 1)) == 0) {
            unsigned view_format = 0, view_kind = 0;
            if (a3 && can_read(a3, 8)) {
                std::memcpy(&view_format, a3, 4);
                std::memcpy(&view_kind, static_cast<const unsigned char*>(a3) + 4, 4);
            }
            logf("device slot 19: A WRITABLE VIEW IS ASKED of a depth texture the image marked 'writable by compute' "
                 "(at the image's 0x%llx; view format %u, kind %u; the %llu. time; returns to %p). The PC "
                 "cannot give it on this texture: the view is made of no resource, writes through it are NOT done\n",
                 static_cast<const Wrap*>(a1)->title_address, view_format, view_kind, n, _ReturnAddress());
        }
        a[1] = nullptr;
        a[2] = nullptr;
    }
    if (!wants_path().empty()) {
        static const char* const names[] = {"a constant-buffer view", "a shader-resource view",
                                            "an unordered-access view", "a render-target view", "a depth view",
                                            "a sampler", "descriptors copied", "descriptors copied"};
        const char* name = Slot >= 17 && Slot <= 24 ? names[Slot - 17] : "a handle";
        const std::string first = handle_place(reinterpret_cast<unsigned long long>(a[First]));
        if (Second) {
            const std::string second = handle_place(reinterpret_cast<unsigned long long>(a[Second]));
            want(_ReturnAddress(), "4 device | slot %d, %s, heap type %u | first handle %s; second handle %s", Slot,
                 name, Slot == 24 ? static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(a[4])) : 0u,
                 first.c_str(), second.c_str());
        } else {
            want(_ReturnAddress(), "4 device | slot %d, %s%s | handle %s", Slot, name,
                 (Slot >= 18 && Slot <= 21 && !a[1]) ? " of no resource" : "", first.c_str());
        }
    }
    const unsigned long long written_at = reinterpret_cast<unsigned long long>(a[First]);  // as the program sees it
    a[First] = reinterpret_cast<void*>(handle_to_pc(reinterpret_cast<unsigned long long>(a[First]), false));
    if (Second) {
        a[Second] = reinterpret_cast<void*>(handle_to_pc(reinterpret_cast<unsigned long long>(a[Second]), false));
    }
    using Fn = void(__stdcall*)(void*, void*, void*, void*, void*, void*, void*);
    reinterpret_cast<Fn>(reinterpret_cast<void***>(self->pc)[0][Slot])(self->pc, a[1], a[2], a[3], a[4], a[5], a[6]);
    if (Slot == 24) {
        // Views the game's FSR copies to the places its passes shine with: followed for the map of its passes.
        fsr_shader::heard_view_copy(_ReturnAddress(), reinterpret_cast<unsigned long long>(a[2]),
                                    reinterpret_cast<unsigned long long>(a[3]),
                                    static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(a[1])),
                                    static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(a[4])));
    }
    if (Slot == 18 || Slot == 19) {
        // A view the game's FSR makes for one of its passes: written down for the map of its passes (fsr_shader).
        fsr_shader::heard_view(Slot, _ReturnAddress(), a[1], Slot == 19 ? a3 : a2,
                               reinterpret_cast<unsigned long long>(a[First]));
    }
    if (look::on() && Slot >= 18 && Slot <= 21) {
        // The view as the rectangle look tells it: (resource, description, handle), the writable one (resource,
        // counter, description, handle). The description starts with its format and its dimension.
        const void* description = Slot == 19 ? a3 : a2;
        unsigned view_format = 0, view_dimension = 0;
        if (description && can_read(description, 8)) {
            std::memcpy(&view_format, description, 4);
            std::memcpy(&view_dimension, static_cast<const unsigned char*>(description) + 4, 4);
        }
        static const int kinds[4] = {1, 2, 5, 6};
        static const char* const sources[4] = {"a view made at device slot 18", "a view made at device slot 19",
                                               "a view made at device slot 20", "a view made at device slot 21"};
        look::note(reinterpret_cast<unsigned long long>(a[First]),
                   look::of_resource(kinds[Slot - 18], sources[Slot - 18], static_cast<ID3D12Resource*>(a[1]), view_format,
                                     view_dimension,
                                     a1 && is_wrap(a1) ? static_cast<const Wrap*>(a1)->title_address : 0ull));
    } else if (look::on() && Slot == 24) {
        const unsigned type = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(a[4]));
        look::copy_run(reinterpret_cast<unsigned long long>(a[2]), reinterpret_cast<unsigned long long>(a[3]),
                       static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(a[1])),
                       static_cast<ID3D12Device*>(self->pc)->GetDescriptorHandleIncrementSize(
                           static_cast<D3D12_DESCRIPTOR_HEAP_TYPE>(type)));
    }
    if (Slot == 17 || Slot == 18 || Slot == 19 || Slot == 22) {
        if (Slot == 18 && writers::on()) {
            tell_shown_resource(a1, a[2]);
        }
        speak_slots(written_at, 1, Slot);
        if (Slot == 17 && writers::on()) {
            constants_measure::note(a[1], written_at);
        }
    } else if (Slot == 24) {
        speak_slots(written_at, static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(a[1])), Slot);
    }
    if (Slot == 20 || Slot == 21) {
        // A render-target or depth view (resource, description, handle): a view of no resource is not one a
        // clear or a binding can use.
        note_target_view(reinterpret_cast<unsigned long long>(a[First]), a[1] != nullptr, view_shows(a[1], a[2]));
        measure_view_in_image_heap(reinterpret_cast<unsigned long long>(a[First]));
    } else if (Slot == 24) {
        // The simple copy (count, to, from, heap type): a copied view is a view where it lands.
        const unsigned type = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(a[4]));
        if (is_target_heap_type(type)) {
            const unsigned count = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(a[1]));
            const unsigned step = static_cast<ID3D12Device*>(self->pc)->GetDescriptorHandleIncrementSize(
                static_cast<D3D12_DESCRIPTOR_HEAP_TYPE>(type));
            const unsigned long long to = reinterpret_cast<unsigned long long>(a[2]);
            const unsigned long long from = reinterpret_cast<unsigned long long>(a[3]);
            for (unsigned i = 0; i < count && i < 65536u; ++i) {
                unsigned long long shows = 0;
                const bool is = is_target_view(from + static_cast<unsigned long long>(i) * step, &shows);
                note_target_view(to + static_cast<unsigned long long>(i) * step, is, shows);
            }
        }
    }
}

// Device slot 23, CopyDescriptors: the handles arrive in two arrays.
void __stdcall w_device_copy_descriptors(Wrap* self, unsigned int dest_count, const unsigned long long* dest_starts,
                                         const unsigned int* dest_sizes, unsigned int source_count,
                                         const unsigned long long* source_starts, const unsigned int* source_sizes,
                                         unsigned int type) {
    if (!wants_path().empty()) {
        const std::string to = dest_starts && dest_count ? handle_place(dest_starts[0]) : "none";
        const std::string from = source_starts && source_count ? handle_place(source_starts[0]) : "none";
        want(_ReturnAddress(), "4 device | slot 23, descriptors copied in ranges, heap type %u | first target %s; "
                               "first source %s", type, to.c_str(), from.c_str());
    }
    std::vector<D3D12_CPU_DESCRIPTOR_HANDLE> dest(dest_starts ? dest_count : 0), source(source_starts ? source_count : 0);
    for (std::size_t i = 0; i < dest.size(); ++i) {
        dest[i].ptr = static_cast<SIZE_T>(handle_to_pc(dest_starts[i], false));
    }
    for (std::size_t i = 0; i < source.size(); ++i) {
        source[i].ptr = static_cast<SIZE_T>(handle_to_pc(source_starts[i], false));
    }
    static_cast<ID3D12Device*>(self->pc)->CopyDescriptors(dest_count, dest_starts ? dest.data() : nullptr, dest_sizes,
                                                          source_count, source_starts ? source.data() : nullptr,
                                                          source_sizes, static_cast<D3D12_DESCRIPTOR_HEAP_TYPE>(type));
    for (std::size_t i = 0; dest_starts && i < dest.size(); ++i) {
        speak_slots(dest_starts[i], dest_sizes ? dest_sizes[i] : 1u, 23);
    }
    if (fsr_shader::from_game_fsr(_ReturnAddress())) {
        // The game's FSR copies its views in ranges: followed range by range when both lists are in step (one
        // source range for each target range, of the same length), and said when they are not.
        bool in_step = dest.size() == source.size();
        for (std::size_t i = 0; in_step && i < dest.size(); ++i) {
            in_step = (dest_sizes ? dest_sizes[i] : 1u) == (source_sizes ? source_sizes[i] : 1u);
        }
        for (std::size_t i = 0; in_step && i < dest.size(); ++i) {
            fsr_shader::heard_view_copy(_ReturnAddress(), dest[i].ptr, source[i].ptr, dest_sizes ? dest_sizes[i] : 1u,
                                        type);
        }
        if (!in_step) {
            logf("[fsr map] FSR copies views in ranges that are not in step (%u target range(s), %u source range(s)) - "
                 "not followed\n", dest_count, source_count);
        }
    }
    if (look::on()) {
        // For the rectangle look: what was written at each source is written at its target, both lists in step.
        const unsigned step = static_cast<ID3D12Device*>(self->pc)->GetDescriptorHandleIncrementSize(
            static_cast<D3D12_DESCRIPTOR_HEAP_TYPE>(type));
        const auto positions = [step](const std::vector<D3D12_CPU_DESCRIPTOR_HANDLE>& starts, const unsigned int* sizes) {
            std::vector<unsigned long long> out;
            for (std::size_t i = 0; i < starts.size(); ++i) {
                const unsigned n = sizes ? sizes[i] : 1u;
                for (unsigned j = 0; j < n && out.size() < 65536u; ++j) {
                    out.push_back(starts[i].ptr + static_cast<unsigned long long>(j) * step);
                }
            }
            return out;
        };
        look::copy(positions(dest, dest_sizes), positions(source, source_sizes));
    }
    if (is_target_heap_type(type)) {
        // A copied render-target or depth view is a view where it lands: walk both lists of ranges in step.
        const unsigned step = static_cast<ID3D12Device*>(self->pc)->GetDescriptorHandleIncrementSize(
            static_cast<D3D12_DESCRIPTOR_HEAP_TYPE>(type));
        const auto flatten = [step](const std::vector<D3D12_CPU_DESCRIPTOR_HANDLE>& starts, const unsigned int* sizes) {
            std::vector<unsigned long long> positions;
            for (std::size_t i = 0; i < starts.size(); ++i) {
                const unsigned n = sizes ? sizes[i] : 1u;
                for (unsigned j = 0; j < n && positions.size() < 65536u; ++j) {
                    positions.push_back(starts[i].ptr + static_cast<unsigned long long>(j) * step);
                }
            }
            return positions;
        };
        const std::vector<unsigned long long> to = flatten(dest, dest_sizes);
        const std::vector<unsigned long long> from = flatten(source, source_sizes);
        for (std::size_t i = 0; i < to.size() && i < from.size(); ++i) {
            unsigned long long shows = 0;
            const bool is = is_target_view(from[i], &shows);
            note_target_view(to[i], is, shows);
        }
    }
}

// ---- command-list methods above the part of the order that was measured directly -----------------------------
//
// The console list's methods from slot 32 to slot 52 are answered as the public methods four slots lower
// (public 28 to 48). What that rests on: two calls seen in a run with all their arguments - slot 32 with a count
// of 2 and an array of two descriptor heaps (SetDescriptorHeaps, public 28) and slot 52 with a descriptor handle
// and a pointer to numbers (ClearRenderTargetView, public 48) - and the argument shapes read at the image's call
// sites of 33/34, 35/36, 39/40, 43 to 46, 47 and 48 (old map; not re-read), which are the shapes of
// the public methods four lower. It is still an identification by shape, so every method here checks what it is
// given, passes on only what has that shape, and shows its first calls; anything else is said and not passed on.
//
// Slots 41 to 48 (root buffer addresses, index and vertex buffers) take addresses in the image's own memory. Since
// 2026-12-01 they are answered by Windows' library with the PC's address of the same bytes (w_list_root_view,
// w_list_index_buffer, w_list_vertex_buffers); until then they were not answered.

int kind_of(void* object) {
    return is_wrap(object) ? static_cast<Wrap*>(object)->kind_id : 0;
}

// Whether `bytes` bytes at `address` can be read (they lie in committed, readable memory).
bool can_read(const void* address, std::size_t bytes) {
    if (!address) {
        return false;
    }
    const auto begin = reinterpret_cast<std::uintptr_t>(address);
    std::uintptr_t at = begin;
    const std::uintptr_t end = begin + bytes;
    while (at < end) {
        MEMORY_BASIC_INFORMATION info{};
        if (VirtualQuery(reinterpret_cast<const void*>(at), &info, sizeof(info)) != sizeof(info) ||
            info.State != MEM_COMMIT || (info.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0) {
            return false;
        }
        at = reinterpret_cast<std::uintptr_t>(info.BaseAddress) + info.RegionSize;
    }
    return true;
}

// The heaps shaders see (types 0 and 1) exist twice: the memory the program sees (from the memory library) and
// the PC heap the driver reads (ExCorvus, 2026-11-28: "i think the driver does take it just right away"). Every
// 10 s, for each such heap, slot by slot: what is in the program's memory, what is in the driver's, and whether
// they are the same. Counts, and the first slot of each kind of difference as words. Read only.
void compare_heaps(double seconds) {
    if (!measuring()) {
        return;
    }
    std::vector<HeapRange> heaps;
    AcquireSRWLockShared(&g_heaps_lock);
    heaps = g_heaps;
    ReleaseSRWLockShared(&g_heaps_lock);
    for (const HeapRange& r : heaps) {
        if (r.type > 1 || !r.title || !r.bytes) {
            continue;
        }
        const unsigned step = r.type == 1 ? 16u : 32u;
        const auto* mine = reinterpret_cast<const unsigned char*>(r.title);
        // The PC library's handles of heaps shaders do not see carry marks in their low bits.
        const auto* driver = reinterpret_cast<const unsigned char*>(r.pc_cpu & ~0x3Full);
        if (reinterpret_cast<unsigned long long>(driver) == r.title) {
            unsigned long long filled = 0;
            static const unsigned char none[32] = {};
            const unsigned long long slots_here = can_read(mine, r.bytes) ? r.bytes / step : 0;
            for (unsigned long long i = 0; i < slots_here; ++i) {
                filled += std::memcmp(mine + i * step, none, step) != 0;
            }
            logf("[heaps] %.0f s: heap type %u (%s), %llu slots of %u bytes: one memory (the program's and the "
                 "driver's are the same), %llu slots filled\n",
                 seconds, r.type, r.pc_gpu ? "shaders see it" : "shaders do not see it", r.bytes / step, step, filled);
            continue;
        }
        if (!can_read(mine, r.bytes) || !can_read(driver, r.bytes)) {
            logf("[heaps] %.0f s: heap type %u at 0x%llx (%llu bytes, %s): the %s memory cannot be read (driver's "
                 "start 0x%llx)\n",
                 seconds, r.type, r.title, r.bytes, r.pc_gpu ? "shaders see it" : "shaders do not see it",
                 can_read(mine, r.bytes) ? "driver's" : "program's", r.pc_cpu);
            continue;
        }
        unsigned long long slots = r.bytes / step, only_mine = 0, only_driver = 0, same = 0, differ = 0;
        long long first_only_mine = -1, first_only_driver = -1, first_differ = -1;
        static const unsigned char zero[32] = {};
        for (unsigned long long i = 0; i < slots; ++i) {
            const unsigned char* a = mine + i * step;
            const unsigned char* b = driver + i * step;
            const bool az = std::memcmp(a, zero, step) == 0, bz = std::memcmp(b, zero, step) == 0;
            if (az && bz) {
                continue;
            }
            if (!az && bz) {
                if (only_mine++ == 0) first_only_mine = static_cast<long long>(i);
            } else if (az && !bz) {
                if (only_driver++ == 0) first_only_driver = static_cast<long long>(i);
            } else if (std::memcmp(a, b, step) == 0) {
                ++same;
            } else if (differ++ == 0) {
                first_differ = static_cast<long long>(i);
            }
        }
        logf("[heaps] %.0f s: heap type %u (%s), %llu slots of %u bytes: filled only in the program's memory %llu, "
             "only in the driver's %llu, the same in both %llu, different in both %llu\n",
             seconds, r.type, r.pc_gpu ? "shaders see it" : "shaders do not see it", slots, step, only_mine, only_driver,
             same, differ);
        const auto words = [&](const char* what, long long slot) {
            if (slot < 0) {
                return;
            }
            char text[400];
            int at = std::snprintf(text, sizeof(text), "[heaps]   first %s: slot %lld, program", what, slot);
            const auto* a = reinterpret_cast<const unsigned*>(mine + slot * step);
            const auto* b = reinterpret_cast<const unsigned*>(driver + slot * step);
            for (unsigned k = 0; k < step / 4; ++k) at += std::snprintf(text + at, sizeof(text) - at, " %08x", a[k]);
            at += std::snprintf(text + at, sizeof(text) - at, " | driver");
            for (unsigned k = 0; k < step / 4; ++k) at += std::snprintf(text + at, sizeof(text) - at, " %08x", b[k]);
            logf("%s\n", text);
        };
        words("filled only in the program's memory", first_only_mine);
        words("filled only in the driver's", first_only_driver);
        words("different in both", first_differ);
    }
}

// The shell listens to the heaps at its own beat (ExCorvus, 2026-11-28: "the shell isn't only a layer it is an active
// part too"; "listen to these heaps and speak them out in cpu code"). Listening only, for now: at a submission to a
// queue (at most one beat each 33 ms), on its own thread, for each heap of types 0 and 1 in the memory the program
// sees, which slots changed since the last beat - kept as a copy in memory, nothing on disk. Windows' write watch
// cannot do it: the large heap's memory is a mapped view (run 17:02, memory type 0x40000), and write watch is only
// for private memory. Once a second: beats, and per heap kind the slots that changed (together, most in one beat),
// split into slots that got content and slots that were emptied. Counts only; nothing is said yet.
namespace listen {
struct Shadow {
    unsigned long long title = 0, bytes = 0;
    unsigned type = 0;
    bool visible = false;
    std::vector<unsigned char> copy;
    bool seen = false;
};
struct Count {
    unsigned long long changed = 0, filled = 0, emptied = 0, most = 0, heaps = 0;
};
HANDLE g_wake = nullptr;
std::once_flag g_once;

void run() {
    std::vector<Shadow> shadows;
    unsigned long long beats = 0;
    Count counts[4];  // [type * 2 + visible]
    double last_log = flow::run_seconds(), last_beat = 0;
    for (;;) {
        WaitForSingleObject(g_wake, 1000);
        const double now = flow::run_seconds();
        if (now - last_beat >= 0.033) {
            last_beat = now;
            ++beats;
            AcquireSRWLockShared(&g_heaps_lock);
            for (Shadow& s : shadows) s.seen = false;
            for (const HeapRange& r : g_heaps) {
                if (r.type > 1 || !r.title || !r.bytes) continue;
                const unsigned step = r.type == 1 ? 16u : 32u;
                const auto* mem = reinterpret_cast<const unsigned char*>(r.title);
                Shadow* s = nullptr;
                for (Shadow& x : shadows) {
                    if (x.title == r.title && x.bytes == r.bytes) { s = &x; break; }
                }
                if (!s) {
                    if (!can_read(mem, r.bytes)) continue;
                    // First sight of a heap: what is in it now is the start, not a change.
                    shadows.push_back(Shadow{r.title, r.bytes, r.type, r.pc_gpu != 0,
                                             std::vector<unsigned char>(mem, mem + r.bytes), true});
                    continue;
                }
                s->seen = true;
                Count& c = counts[r.type * 2 + (r.pc_gpu ? 1 : 0)];
                ++c.heaps;
                unsigned long long here = 0;
                static const unsigned char none[32] = {};
                for (unsigned long long i = 0; i < r.bytes / step; ++i) {
                    unsigned char* old = s->copy.data() + i * step;
                    const unsigned char* cur = mem + i * step;
                    if (std::memcmp(old, cur, step) != 0) {
                        ++here;
                        const bool was_empty = std::memcmp(old, none, step) == 0;
                        const bool is_empty = std::memcmp(cur, none, step) == 0;
                        c.filled += was_empty && !is_empty;
                        c.emptied += !was_empty && is_empty;
                        std::memcpy(old, cur, step);
                    }
                }
                c.changed += here;
                if (here > c.most) c.most = here;
            }
            ReleaseSRWLockShared(&g_heaps_lock);
            shadows.erase(std::remove_if(shadows.begin(), shadows.end(), [](const Shadow& x) { return !x.seen; }),
                          shadows.end());
        }
        if (now - last_log >= 1.0) {
            last_log = now;
            static const char* names[4] = {"resource heaps shaders do not see", "resource heaps shaders see",
                                           "sampler heaps shaders do not see", "sampler heaps shaders see"};
            char text[900];
            int at = std::snprintf(text, sizeof(text), "[listen] %.1f s: %llu beats, %llu slots spoken into the program's "
                                   "memory of heaps held twice", now, beats, g_spoken.exchange(0));
            for (int k = 0; k < 4; ++k) {
                if (!counts[k].heaps) continue;
                at += std::snprintf(text + at, sizeof(text) - at,
                                    "; %s: %llu slots changed (%llu got content, %llu emptied), most in one beat %llu",
                                    names[k], counts[k].changed, counts[k].filled, counts[k].emptied, counts[k].most);
            }
            logf("%s\n", text);
            beats = 0;
            for (Count& c : counts) c = Count{};
        }
    }
}
}  // namespace listen

void listen_beat() {
    std::call_once(listen::g_once, [] {
        listen::g_wake = CreateEventA(nullptr, FALSE, FALSE, nullptr);
        std::thread(listen::run).detach();
    });
    SetEvent(listen::g_wake);
}

// True for the first few calls: used to show a method's first calls, and to keep refusals from filling the log.
bool few(std::atomic<int>& counter, int limit = 4) {
    return counter.fetch_add(1) < limit;
}

// The sampler heap's table (program_layout_signature): set to the start of the shader-visible sampler heap the list
// has, for the graphics and the compute root signature set on it, whenever either changes. Counted.
void set_sampler_heap_tables(Wrap* self) {
    static std::atomic<unsigned long long> set{0};
    const unsigned long long gpu = self->sampler_heap_gpu.load();
    if (!gpu) {
        return;
    }
    auto* list = static_cast<ID3D12GraphicsCommandList*>(self->pc);
    const UINT graphics = self->graphics_heap_parameter.load();
    const UINT compute = self->compute_heap_parameter.load();
    if (graphics != UINT_MAX && self->graphics_root.load()) {
        list->SetGraphicsRootDescriptorTable(graphics, D3D12_GPU_DESCRIPTOR_HANDLE{gpu});
        set.fetch_add(1);
    }
    if (compute != UINT_MAX && self->compute_root.load()) {
        list->SetComputeRootDescriptorTable(compute, D3D12_GPU_DESCRIPTOR_HANDLE{gpu});
        set.fetch_add(1);
    }
    const unsigned long long n = set.load();
    if (n && (n & (n - 1)) == 0 && n >= 1) {
        logf("sampler heap: its table set to the start of the list's sampler heap %llu time(s)\n", n);
    }
}

// Console list slot 32: SetDescriptorHeaps(count, heaps). A PC list takes at most one heap of each of the two
// kinds shaders see.
void __stdcall w_list_set_heaps(Wrap* self, unsigned int count, void* const* heaps) {
    static std::atomic<int> shown{0}, refused{0};
    trail::note("list %p slot 32, descriptor heaps: %u", static_cast<void*>(self), count);
    ID3D12DescriptorHeap* pc[2] = {};
    bool ok = count >= 1 && count <= 2 && can_read(heaps, count * sizeof(void*));
    for (unsigned int i = 0; ok && i < count; ++i) {
        ok = kind_of(heaps[i]) == kHeap;
        if (ok) {
            pc[i] = static_cast<ID3D12DescriptorHeap*>(to_pc(heaps[i]));
        }
    }
    if (!ok) {
        if (few(refused)) {
            logf("command list slot 32: (%u, %p) is not a count of one or two descriptor heaps of this library - "
                 "not passed on\n",
                 count, static_cast<const void*>(heaps));
        }
        return;
    }
    if (few(shown)) {
        logf("command list slot 32: %u descriptor heap(s) set on the PC list\n", count);
    }
    auto* list = static_cast<ID3D12GraphicsCommandList*>(self->pc);
    list->SetDescriptorHeaps(count, pc);
    self->pc_heaps[0] = pc[0];
    self->pc_heaps[1] = count > 1 ? pc[1] : nullptr;
    self->pc_heap_count = count;
    for (unsigned int i = 0; i < count; ++i) {
        HeapRange r{};
        if (heap_range_of(static_cast<Wrap*>(heaps[i]), r) && r.type == D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER && r.pc_gpu) {
            self->sampler_heap_gpu.store(r.pc_gpu);
        }
    }
    set_sampler_heap_tables(self);
}

// Console list slots 33 and 34: Set{Compute,Graphics}RootSignature(root signature).
template <int Graphics>
void __stdcall w_list_root_signature(Wrap* self, void* signature) {
    static std::atomic<int> shown{0}, refused{0};
    if (trail::on()) {
        trail::note("list %p slot %d, %s root signature %p%s", static_cast<void*>(self), 33 + Graphics,
                    Graphics ? "graphics" : "compute", signature,
                    kind_of(signature) == kRootSignature ? "" : " - not one of this library, NOT passed on");
    }
    want(_ReturnAddress(), "8 recording | list slot %d, %s root signature | %s", 33 + Graphics,
         Graphics ? "graphics" : "compute",
         kind_of(signature) == kRootSignature ? "set on the PC list" : "not one of this library - not passed on");
    if (kind_of(signature) != kRootSignature) {
        if (few(refused)) {
            logf("command list slot %d: %p is not a root signature of this library - not passed on\n", 33 + Graphics,
                 signature);
        }
        return;
    }
    auto* list = static_cast<ID3D12GraphicsCommandList*>(self->pc);
    auto* pc = static_cast<ID3D12RootSignature*>(to_pc(signature));
    if (Graphics) {
        list->SetGraphicsRootSignature(pc);
        self->graphics_root.store(true);
        self->graphics_heap_parameter.store(static_cast<Wrap*>(signature)->sampler_heap_parameter);
        self->look_arguments.clear();
        if (first_way::on()) {
            self->graphics_root_wrap.store(static_cast<Wrap*>(signature));
            self->graphics_root_pc.store(pc);
            self->graphics_arguments.clear();
        }
    } else {
        list->SetComputeRootSignature(pc);
        self->compute_root.store(true);
        self->compute_heap_parameter.store(static_cast<Wrap*>(signature)->sampler_heap_parameter);
    }
    set_sampler_heap_tables(self);
    if (few(shown)) {
        logf("command list slot %d: %s root signature set on the PC list\n", 33 + Graphics,
             Graphics ? "graphics" : "compute");
    }
}

// The first way's drawing step: a graphics root argument as it was handed to the PC list, remembered on the list
// (one per table; constants in the order they came, a bounded number).
void remember_graphics_argument(Wrap* self, Wrap::RootArgument argument) {
    std::vector<Wrap::RootArgument>& all = self->graphics_arguments;
    if (argument.kind == 0) {
        for (Wrap::RootArgument& have : all) {
            if (have.kind == 0 && have.index == argument.index) {
                have.handle = argument.handle;
                return;
            }
        }
    }
    if (all.size() < 512) {
        all.push_back(std::move(argument));
    }
}

// Hands the remembered graphics root arguments to the PC list again (after a root signature was set on it).
void hand_on_graphics_arguments(Wrap* self) {
    auto* list = static_cast<ID3D12GraphicsCommandList*>(self->pc);
    for (const Wrap::RootArgument& a : self->graphics_arguments) {
        if (a.kind == 0) {
            list->SetGraphicsRootDescriptorTable(a.index, D3D12_GPU_DESCRIPTOR_HANDLE{a.handle});
        } else if (a.kind == 1 && !a.values.empty()) {
            list->SetGraphicsRoot32BitConstant(a.index, a.values[0], a.position);
        } else if (a.kind == 2 && !a.values.empty()) {
            list->SetGraphicsRoot32BitConstants(a.index, static_cast<UINT>(a.values.size()), a.values.data(), a.position);
        }
    }
}

bool graphics_or_compute_root(Wrap* self, int graphics) {
    return graphics ? self->graphics_root.load() : self->compute_root.load();
}

// Whether the list has the root signature a root argument belongs to; says so (a few times) when it has not.
bool root_ready(Wrap* self, int graphics, int slot, std::atomic<int>& refused) {
    if (graphics ? self->graphics_root.load() : self->compute_root.load()) {
        return true;
    }
    if (few(refused)) {
        logf("command list slot %d: a %s root argument was set before any %s root signature - not passed on\n", slot,
             graphics ? "graphics" : "compute", graphics ? "graphics" : "compute");
    }
    return false;
}

// Console list slots 35 and 36: Set{Compute,Graphics}RootDescriptorTable(parameter, handle).
template <int Graphics>
void __stdcall w_list_root_table(Wrap* self, unsigned int index, unsigned long long handle) {
    static std::atomic<int> shown{0}, refused{0};
    const bool ready = graphics_or_compute_root(self, Graphics);
    unsigned long long pc = 0;
    const bool in_heap = index < 64 && gpu_handle_in_heap(handle, pc);
    if (!Graphics && fsr_shader::from_game_fsr(_ReturnAddress())) {
        fsr_shader::heard_table(self, index, in_heap ? pc : handle, in_heap);
    }
    if (trail::on()) {
        trail::note("list %p slot %d, %s table: parameter %u, handle %s%s", static_cast<void*>(self), 35 + Graphics,
                    Graphics ? "graphics" : "compute", index, handle_place(handle).c_str(),
                    !ready ? " - no root signature set, NOT passed on" : in_heap ? "" : " - NOT passed on");
    }
    if (!wants_path().empty()) {
        const std::string place = handle_place(handle);
        want(_ReturnAddress(), "8 recording | list slot %d, %s table at parameter %u | handle %s; %s", 35 + Graphics,
             Graphics ? "graphics" : "compute", index, place.c_str(),
             !ready ? "no root signature set yet - not passed on"
                    : in_heap ? "passed on" : "not a position shaders can see - not passed on");
    }
    if (!root_ready(self, Graphics, 35 + Graphics, refused)) {
        return;
    }
    if (!in_heap) {
        if (few(refused)) {
            logf("command list slot %d: (parameter %u, handle 0x%llx) does not name a position in a descriptor heap "
                 "shaders can see - not passed on\n",
                 35 + Graphics, index, handle);
        }
        return;
    }
    D3D12_GPU_DESCRIPTOR_HANDLE base{};
    base.ptr = pc;
    auto* list = static_cast<ID3D12GraphicsCommandList*>(self->pc);
    if (Graphics) {
        list->SetGraphicsRootDescriptorTable(index, base);
        if (look::on()) {
            Wrap::LookArgument& a = self->look_arguments[index];
            a.kind = 1;
            a.value = pc;
            a.constants.clear();
        }
        if (first_way::on()) {
            remember_graphics_argument(self, Wrap::RootArgument{0, index, 0, pc, {}});
        }
    } else {
        list->SetComputeRootDescriptorTable(index, base);
    }
    if (few(shown)) {
        logf("command list slot %d: %s root descriptor table %u set (handle 0x%llx as the image has it)\n",
             35 + Graphics, Graphics ? "graphics" : "compute", index, handle);
    }
}

// Console list slots 37 and 38: Set{Compute,Graphics}Root32BitConstant(parameter, value, position).
template <int Graphics>
void __stdcall w_list_root_constant(Wrap* self, unsigned int index, unsigned int value, unsigned int position) {
    static std::atomic<int> shown{0}, refused{0};
    trail::note("list %p slot %d, %s root constant: parameter %u, value 0x%x, position %u", static_cast<void*>(self),
                37 + Graphics, Graphics ? "graphics" : "compute", index, value, position);
    if (!root_ready(self, Graphics, 37 + Graphics, refused)) {
        return;
    }
    if (index >= 64 || position >= 64) {
        if (few(refused)) {
            logf("command list slot %d: (parameter %u, value 0x%x, position %u) is not a root constant - not passed "
                 "on\n",
                 37 + Graphics, index, value, position);
        }
        return;
    }
    auto* list = static_cast<ID3D12GraphicsCommandList*>(self->pc);
    if (Graphics) {
        list->SetGraphicsRoot32BitConstant(index, value, position);
        if (look::on()) {
            Wrap::LookArgument& a = self->look_arguments[index];
            a.kind = 2;
            if (a.constants.size() <= position) {
                a.constants.resize(position + 1, 0u);
            }
            a.constants[position] = value;
        }
        if (first_way::on()) {
            remember_graphics_argument(self, Wrap::RootArgument{1, index, position, 0, {value}});
        }
    } else {
        list->SetComputeRoot32BitConstant(index, value, position);
    }
    if (few(shown)) {
        logf("command list slot %d: %s root constant set (parameter %u, position %u)\n", 37 + Graphics,
             Graphics ? "graphics" : "compute", index, position);
    }
}

// Console list slots 39 and 40: Set{Compute,Graphics}Root32BitConstants(parameter, count, values, position).
template <int Graphics>
void __stdcall w_list_root_constants(Wrap* self, unsigned int index, unsigned int count, const void* values,
                                     unsigned int position) {
    static std::atomic<int> shown{0}, refused{0};
    trail::note("list %p slot %d, %s root constants: parameter %u, %u value(s) from position %u",
                static_cast<void*>(self), 39 + Graphics, Graphics ? "graphics" : "compute", index, count, position);
    if (!root_ready(self, Graphics, 39 + Graphics, refused)) {
        return;
    }
    if (index >= 64 || count == 0 || count > 64 || position >= 64 || !can_read(values, count * 4u)) {
        if (few(refused)) {
            logf("command list slot %d: (parameter %u, count %u, values %p, position %u) is not a run of root "
                 "constants - not passed on\n",
                 39 + Graphics, index, count, values, position);
        }
        return;
    }
    auto* list = static_cast<ID3D12GraphicsCommandList*>(self->pc);
    if (Graphics) {
        list->SetGraphicsRoot32BitConstants(index, count, values, position);
        if (look::on()) {
            Wrap::LookArgument& a = self->look_arguments[index];
            a.kind = 2;
            if (a.constants.size() < position + count) {
                a.constants.resize(position + count, 0u);
            }
            std::memcpy(a.constants.data() + position, values, count * 4u);
        }
        if (first_way::on()) {
            Wrap::RootArgument argument{2, index, position, 0, {}};
            argument.values.resize(count);
            std::memcpy(argument.values.data(), values, count * 4u);
            remember_graphics_argument(self, std::move(argument));
        }
    } else {
        list->SetComputeRoot32BitConstants(index, count, values, position);
    }
    if (few(shown)) {
        logf("command list slot %d: %u %s root constants set (parameter %u, position %u)\n", 39 + Graphics, count,
             Graphics ? "graphics" : "compute", index, position);
    }
}

unsigned long long pc_address_of(Wrap* device, unsigned long long address, unsigned long long bytes, HRESULT& hr);
ID3D12Resource* view_buffer(Wrap* device, unsigned long long address, unsigned long long bytes,
                            unsigned long long& delta, HRESULT& hr);

// How many bytes from `address` on a buffer named by its address alone may take: up to `most`, and no further than the
// stretch of memory Windows says is committed there reaches. Bytes Windows does not call committed may still be the
// program's page pool (the page record); they are given the length of one constant buffer.
unsigned long long reachable_bytes(unsigned long long address, unsigned long long most) {
    MEMORY_BASIC_INFORMATION info{};
    if (VirtualQuery(reinterpret_cast<const void*>(address), &info, sizeof(info)) != sizeof(info) ||
        info.State != MEM_COMMIT) {
        return (std::min)(most, 65536ull);
    }
    const unsigned long long end = reinterpret_cast<unsigned long long>(info.BaseAddress) + info.RegionSize;
    return (std::min)(most, end - address);
}

// Console list slots 41 to 46: Set{Compute,Graphics}Root{ConstantBuffer,ShaderResource,UnorderedAccess}View
// (parameter, address), the public methods four lower by the shapes read at the program's call sites (above). The
// address names bytes in the program's own memory; Windows' library takes the PC's address of the same bytes
// (pc_address_of: the memory opened on the PC device as it is, nothing copied). ExCorvus, 2026-12-01: "the solution is
// to translate these adresses". A buffer named by its address alone has no length: a constant buffer is taken as up to
// 64 KiB, the others as far as the stretch of committed memory there reaches, at most 256 MiB.
template <int Slot>
void __stdcall w_list_root_view(Wrap* self, unsigned int index, unsigned long long address) {
    constexpr int graphics = (Slot % 2) == 0 ? 1 : 0;
    constexpr int kind = (Slot - 41) / 2;  // 0 constant buffer, 1 read-only buffer, 2 writable buffer
    static const char* const kinds[3] = {"constant buffer", "read-only buffer", "writable buffer"};
    static std::atomic<int> shown{0}, refused{0};
    if (!graphics && fsr_shader::from_game_fsr(_ReturnAddress())) {
        fsr_shader::heard_constants(self, index, address);
    }
    trail::note("list %p slot %d, %s root %s: parameter %u, address 0x%llx", static_cast<void*>(self), Slot,
                graphics ? "graphics" : "compute", kinds[kind], index, address);
    if (!root_ready(self, graphics, Slot, refused)) {
        return;
    }
    HRESULT hr = 0;
    // An address the weave answered as the PC card's own (resource slot 11) is the PC's already: passed on as it is.
    const unsigned long long on_card = address ? card_addresses::within(address) : 0;
    const unsigned long long bytes =
        on_card ? on_card : address ? reachable_bytes(address, kind == 0 ? 65536ull : (256ull << 20)) : 0;
    const unsigned long long pc =
        index >= 64 ? 0 : on_card ? address : bytes && g_device ? pc_address_of(g_device, address, bytes, hr) : 0;
    if (!pc) {
        if (few(refused)) {
            logf("command list slot %d: (parameter %u, address 0x%llx) - the program's memory there could not be "
                 "opened on the PC device (0x%lx); not passed on\n",
                 Slot, index, address, static_cast<unsigned long>(hr));
        }
        return;
    }
    auto* list = static_cast<ID3D12GraphicsCommandList*>(self->pc);
    switch (Slot) {
    case 41: list->SetComputeRootConstantBufferView(index, pc); break;
    case 42: list->SetGraphicsRootConstantBufferView(index, pc); break;
    case 43: list->SetComputeRootShaderResourceView(index, pc); break;
    case 44: list->SetGraphicsRootShaderResourceView(index, pc); break;
    case 45: list->SetComputeRootUnorderedAccessView(index, pc); break;
    default: list->SetGraphicsRootUnorderedAccessView(index, pc); break;
    }
    if (graphics && look::on()) {
        Wrap::LookArgument& a = self->look_arguments[index];
        a.kind = 3 + kind;
        a.value = address;
        a.constants.clear();
    }
    static std::atomic<int> shown_on_card{0};
    if (on_card) {
        if (few(shown_on_card)) {
            logf("command list slot %d: %s root %s set (parameter %u): 0x%llx is the PC card's own address the weave "
                 "answered at resource slot 11 (%llu bytes of that buffer from there) - passed on as it is\n",
                 Slot, graphics ? "graphics" : "compute", kinds[kind], index, address, on_card);
        }
    } else if (few(shown)) {
        logf("command list slot %d: %s root %s set (parameter %u): the program's memory at 0x%llx, %llu bytes of it "
             "opened as it is\n",
             Slot, graphics ? "graphics" : "compute", kinds[kind], index, address, bytes);
    }
}

// Console list slot 47: IASetIndexBuffer(view), the public method four lower; the view is the public 16-byte one (the
// address of the indices in the program's memory, their size in bytes, their format), as the vertex buffers' views of
// slot 48 are. The PC list is told the PC's address of the same bytes; no view takes the index buffer away.
void __stdcall w_list_index_buffer(Wrap* self, const D3D12_INDEX_BUFFER_VIEW* view) {
    static std::atomic<int> shown{0}, refused{0};
    auto* list = static_cast<ID3D12GraphicsCommandList*>(self->pc);
    if (!view) {
        list->IASetIndexBuffer(nullptr);
        return;
    }
    if (!can_read(view, sizeof(*view))) {
        if (few(refused)) {
            logf("command list slot 47: the view at %p cannot be read - not passed on\n", static_cast<const void*>(view));
        }
        return;
    }
    D3D12_INDEX_BUFFER_VIEW pc = *view;
    trail::note("list %p slot 47, index buffer: %u bytes at 0x%llx, format %u", static_cast<void*>(self), pc.SizeInBytes,
                static_cast<unsigned long long>(pc.BufferLocation), static_cast<unsigned>(pc.Format));
    if (pc.BufferLocation && pc.SizeInBytes) {
        unsigned long long delta = 0;
        HRESULT hr = 0;
        ID3D12Resource* buffer = g_device ? view_buffer(g_device, pc.BufferLocation, pc.SizeInBytes, delta, hr) : nullptr;
        if (!buffer) {
            if (few(refused)) {
                logf("command list slot 47: the memory of the index buffer (%u bytes at 0x%llx) could not be opened on "
                     "the PC device (0x%lx) - not passed on\n",
                     pc.SizeInBytes, static_cast<unsigned long long>(pc.BufferLocation), static_cast<unsigned long>(hr));
            }
            return;
        }
        pc.BufferLocation = buffer->GetGPUVirtualAddress() + delta;
    }
    list->IASetIndexBuffer(&pc);
    if (few(shown)) {
        logf("command list slot 47: index buffer set on the PC list: %u bytes at 0x%llx of the program's memory, format "
             "%u, opened as it is\n",
             view->SizeInBytes, static_cast<unsigned long long>(view->BufferLocation), static_cast<unsigned>(view->Format));
    }
}

// A render-target or depth handle as the image has it -> the PC handle, if a view was made there.
bool target_view_to_pc(unsigned long long handle, D3D12_CPU_DESCRIPTOR_HANDLE& pc) {
    unsigned long long position = 0;
    if (!cpu_handle_in_heap(handle, position) || !is_target_view(position)) {
        return false;
    }
    pc.ptr = static_cast<SIZE_T>(position);
    return true;
}

// Console list slot 50: OMSetRenderTargets(count, handles, one range?, depth handle).
void __stdcall w_list_set_render_targets(Wrap* self, unsigned int count, const unsigned long long* targets,
                                         int single_range, const unsigned long long* depth) {
    static std::atomic<int> shown{0}, refused{0};
    D3D12_CPU_DESCRIPTOR_HANDLE pc_targets[8] = {};
    D3D12_CPU_DESCRIPTOR_HANDLE pc_depth{};
    const unsigned int given = single_range ? (count ? 1u : 0u) : count;
    bool ok = count <= 8 && (single_range == 0 || single_range == 1) &&
              (given == 0 || can_read(targets, given * sizeof(unsigned long long))) &&
              (!depth || can_read(depth, sizeof(unsigned long long)));
    for (unsigned int i = 0; ok && i < given; ++i) {
        ok = target_view_to_pc(targets[i], pc_targets[i]);
    }
    if (ok && single_range && count > 1) {
        // One handle names a run of consecutive views: every one of them has to be a view.
        ok = g_device != nullptr;
        const unsigned step = ok ? static_cast<ID3D12Device*>(g_device->pc)->GetDescriptorHandleIncrementSize(
                                       D3D12_DESCRIPTOR_HEAP_TYPE_RTV)
                                 : 0u;
        for (unsigned int i = 1; ok && i < count; ++i) {
            ok = is_target_view(pc_targets[0].ptr + static_cast<unsigned long long>(i) * step);
        }
    }
    if (ok && depth) {
        ok = target_view_to_pc(*depth, pc_depth);
    }
    if (!ok) {
        trail::note("list %p slot 50, render targets: count %u, one range %d, depth %s - NOT passed on (not views made "
                    "through this library)", static_cast<void*>(self), count, single_range, depth ? "named" : "none");
        if (few(refused)) {
            logf("command list slot 50: (count %u, handles %p, one range %d, depth %p) does not name render-target "
                 "views made through this library - not passed on\n",
                 count, static_cast<const void*>(targets), single_range, static_cast<const void*>(depth));
        }
        return;
    }
    if (trail::on()) {
        unsigned long long first = 0, deep = 0;
        if (count) {
            is_target_view(pc_targets[0].ptr, &first);
        }
        if (depth) {
            is_target_view(pc_depth.ptr, &deep);
        }
        self->target_shows.store(first);
        self->depth_shows.store(deep);
        self->targets_bound.store(count);
        trail::note("list %p slot 50, render targets: count %u, one range %d; the first shows format %u, %llu x %llu; "
                    "depth %s format %u, %llu x %llu", static_cast<void*>(self), count, single_range,
                    static_cast<unsigned>(first & 0xffff), (first >> 16) & 0xffffff, first >> 40,
                    depth ? "named:" : "none:", static_cast<unsigned>(deep & 0xffff), (deep >> 16) & 0xffffff,
                    deep >> 40);
    }
    static_cast<ID3D12GraphicsCommandList*>(self->pc)->OMSetRenderTargets(count, count ? pc_targets : nullptr,
                                                                          single_range, depth ? &pc_depth : nullptr);
    if (look::on()) {
        const unsigned step = single_range && count > 1 && g_device
                                  ? static_cast<ID3D12Device*>(g_device->pc)->GetDescriptorHandleIncrementSize(
                                        D3D12_DESCRIPTOR_HEAP_TYPE_RTV)
                                  : 0u;
        self->look_target_count = count;
        for (unsigned int i = 0; i < count; ++i) {
            self->look_targets[i] = single_range ? pc_targets[0].ptr + static_cast<unsigned long long>(i) * step
                                                 : pc_targets[i].ptr;
        }
        self->look_depth = depth ? pc_depth.ptr : 0;
    }
    if (few(shown)) {
        logf("command list slot 50: %u render target(s)%s set on the PC list\n", count, depth ? " and a depth target" : "");
    }
}

// Rectangles of a clear: none, or a readable run of at most 64.
bool rects_ok(unsigned int count, const D3D12_RECT* rects) {
    return count == 0 || (count <= 64 && can_read(rects, count * sizeof(D3D12_RECT)));
}

// Console list slot 51: ClearDepthStencilView(handle, flags, depth, stencil, rectangle count, rectangles). The
// depth is a floating-point argument.
void __stdcall w_list_clear_depth(Wrap* self, unsigned long long handle, unsigned int flags, float depth,
                                  unsigned char stencil, unsigned int rect_count, const D3D12_RECT* rects) {
    static std::atomic<int> shown{0}, refused{0};
    D3D12_CPU_DESCRIPTOR_HANDLE pc{};
    trail::note("list %p slot 51, depth clear: flags %u, depth %g, stencil %u, %u rectangle(s)", static_cast<void*>(self),
                flags, static_cast<double>(depth), static_cast<unsigned>(stencil), rect_count);
    if (!target_view_to_pc(handle, pc) || flags == 0 || flags > 3 || !(depth >= 0.0f && depth <= 1.0f) ||
        !rects_ok(rect_count, rects)) {
        if (few(refused)) {
            logf("command list slot 51: (handle 0x%llx, flags %u, depth %g, stencil %u, %u rectangles) is not a "
                 "clear of a depth view made through this library - not passed on\n",
                 handle, flags, static_cast<double>(depth), static_cast<unsigned>(stencil), rect_count);
        }
        return;
    }
    static_cast<ID3D12GraphicsCommandList*>(self->pc)->ClearDepthStencilView(
        pc, static_cast<D3D12_CLEAR_FLAGS>(flags), depth, stencil, rect_count, rect_count ? rects : nullptr);
    if (few(shown)) {
        logf("command list slot 51: depth view cleared on the PC list (flags %u, depth %g, stencil %u)\n", flags,
             static_cast<double>(depth), static_cast<unsigned>(stencil));
    }
}

// Console list slot 52: ClearRenderTargetView(handle, four colour numbers, rectangle count, rectangles).
void __stdcall w_list_clear_target(Wrap* self, unsigned long long handle, const float* colour, unsigned int rect_count,
                                   const D3D12_RECT* rects) {
    static std::atomic<int> shown{0}, refused{0};
    D3D12_CPU_DESCRIPTOR_HANDLE pc{};
    if (trail::on()) {
        const bool readable = can_read(colour, 4 * sizeof(float));
        trail::note("list %p slot 52, target clear to (%g, %g, %g, %g), %u rectangle(s)", static_cast<void*>(self),
                    readable ? static_cast<double>(colour[0]) : -1.0, readable ? static_cast<double>(colour[1]) : -1.0,
                    readable ? static_cast<double>(colour[2]) : -1.0, readable ? static_cast<double>(colour[3]) : -1.0,
                    rect_count);
    }
    if (!target_view_to_pc(handle, pc) || !can_read(colour, 4 * sizeof(float)) || !rects_ok(rect_count, rects)) {
        if (few(refused)) {
            logf("command list slot 52: (handle 0x%llx, colour %p, %u rectangles) is not a clear of a render-target "
                 "view made through this library - not passed on\n",
                 handle, static_cast<const void*>(colour), rect_count);
        }
        return;
    }
    static_cast<ID3D12GraphicsCommandList*>(self->pc)->ClearRenderTargetView(pc, colour, rect_count,
                                                                             rect_count ? rects : nullptr);
    if (few(shown)) {
        logf("command list slot 52: render target cleared on the PC list to (%g, %g, %g, %g)\n",
             static_cast<double>(colour[0]), static_cast<double>(colour[1]), static_cast<double>(colour[2]),
             static_cast<double>(colour[3]));
    }
}

// Console list slot 53: ClearUnorderedAccessViewUint(the view's place as shaders see it, the same place as the
// processor sees it, the resource, four numbers, rectangle count, rectangles) - the public method 49, four places on
// as the other list slots. Seen at the call of the installation's upscaler (amd_fidelityfx_upscaler_xbox.dll), right
// before its first dispatch (port starts 2026-12-01 23:11 and 23:37, 2026-12-02 00:33): a place 0x120 into a heap as
// the shaders see it and as the processor sees it, a resource, the numbers on its stack, no rectangles. Until
// 2026-12-02 it was answered "not provided yet, not implemented" (ExCorvus: "yes, your suggestion is good"). Both places
// are translated to the PC heap's (cpu_handle_in_heap, gpu_handle_in_heap), the resource to its PC object; where one does
// not hold, the clear is "not yet" and the log says which.
void __stdcall w_list_clear_writable_uint(Wrap* self, unsigned long long gpu_handle, unsigned long long cpu_handle,
                                          void* resource, const unsigned int* values, unsigned int rect_count,
                                          const D3D12_RECT* rects) {
    static std::atomic<int> shown{0}, refused{0};
    trail::note("list %p slot 53, writable clear: gpu 0x%llx, cpu 0x%llx, %u rectangle(s)", static_cast<void*>(self),
                gpu_handle, cpu_handle, rect_count);
    unsigned long long pc_gpu = 0, pc_cpu = 0;
    const char* why = nullptr;
    if (!gpu_handle_in_heap(gpu_handle, pc_gpu)) {
        why = "the place as shaders see it lies in no shader-visible heap made through this library";
    } else if (!cpu_handle_in_heap(cpu_handle, pc_cpu)) {
        why = "the place as the processor sees it lies in no heap made through this library";
    } else if (kind_of(resource) != kResource || !to_pc(resource)) {
        why = "the resource is not one made through this library";
    } else if (!can_read(values, 4 * sizeof(unsigned int))) {
        why = "the four numbers cannot be read";
    } else if (!rects_ok(rect_count, rects)) {
        why = "the rectangles cannot be read";
    }
    if (why) {
        if (few(refused)) {
            logf("command list slot 53: clear of a writable view (gpu 0x%llx, cpu 0x%llx, resource %p, %u rectangles) - "
                 "not yet: %s\n",
                 gpu_handle, cpu_handle, resource, rect_count, why);
        }
        return;
    }
    D3D12_GPU_DESCRIPTOR_HANDLE g{pc_gpu};
    D3D12_CPU_DESCRIPTOR_HANDLE c{static_cast<SIZE_T>(pc_cpu)};
    static_cast<ID3D12GraphicsCommandList*>(self->pc)->ClearUnorderedAccessViewUint(
        g, c, static_cast<ID3D12Resource*>(to_pc(resource)), values, rect_count, rect_count ? rects : nullptr);
    if (few(shown)) {
        logf("command list slot 53: writable view cleared on the PC list to (%u, %u, %u, %u) (gpu 0x%llx -> 0x%llx, cpu "
             "0x%llx -> 0x%llx)\n",
             values[0], values[1], values[2], values[3], gpu_handle, pc_gpu, cpu_handle, pc_cpu);
    }
}

// ---- the first way: finished code, kept (a trial, only with WHIWHI_FIRST_WAY=1) ------------------------------------
//
// ExCorvus, 2026-11-29: "maybe we don't need to do anything with them, but literally just hand them on unchanged
// from the install files right into the gamecode", and: "if it is a shader something that our driver refuses, we
// need to make the weave accept it, but also not make it have a different shape when it gets handed back."
//
// The program asks for its pipelines a first way (FINDINGS 2026-11-28): device slot 57 (graphics, from a job at load
// time) and device slot 67 (compute) hand a root signature and pieces of finished code with small pieces beside
// them; a pipeline slot 57 made goes into the program's own table, and at draw time the program asks device slot
// 55 for a variant of a stored one (the stored pipeline, a count, records of 0x14c bytes). Only when that way gives
// nothing does it send whole containers (slots 86 and 62). Without the switch the weave does not answer the first
// way, as before.
//
// With the switch the weave accepts: it makes a pipeline object of the shape the program gets from slot 86, with
// no PC object behind it, and keeps in memory, byte for byte, what was handed over - the pieces the description
// names and the first bytes of the description itself (how long the description is, is not measured). Nothing is
// translated and the PC device is not asked. The border to the driver is not built: when the program sets such a
// pipeline on a list, nothing is set on the PC list, and every draw or dispatch with it is HELD and counted here
// (which kind of kept pipeline, how many different ones). Nothing is answered as drawn.
namespace first_way {

bool on() {
    static const bool value = [] {
        char text[8] = {};
        return GetEnvironmentVariableA("WHIWHI_FIRST_WAY", text, sizeof(text)) == 1 && text[0] == '1';
    }();
    return value;
}

using Bytes = std::shared_ptr<const std::vector<std::uint8_t>>;

struct Kept {
    int slot = 0;                    // 57, 67 or 55
    Wrap* base = nullptr;            // slot 55: the kept pipeline this is a variant of (one reference held)
    Wrap* root_signature = nullptr;  // slots 57 and 67: the root signature named first (one reference held)
    Bytes description;               // the first bytes of the description (slot 55: the records)
    std::vector<Bytes> pieces;       // the pieces the description names, in its order; nullptr for an empty pair
    std::vector<bool> code_aligned;  // per piece: handed over at an address on the GPU's code alignment (256 bytes)
    std::size_t bytes = 0;
    unsigned records = 0;            // slot 55: the count handed over
    unsigned long long sets = 0;
    unsigned long long held = 0;
    unsigned long long ordinal = 0;  // the how-manieth different kept pipeline the program drew with (0: none yet)
    // Slot 57: the PC pipeline made from the pieces when the program asked (make_pc below), or why there is none.
    // Draws with a kept pipeline are held either way until the drawing step is built.
    ID3D12PipelineState* pc = nullptr;
    std::string pc_reason;
    std::string pc_sampler_note;            // measuring: the samplers its programs put together themselves
    // The PC root signature the PC pipeline was made with, when it is not the program's own PC form: that one plus
    // the samplers the pipeline's programs bring in their code. The drawing step sets it on the PC list.
    ID3D12RootSignature* pc_root = nullptr;
    std::vector<std::uint8_t> pc_stream;    // the stream it was made from
    std::shared_ptr<const void> pc_shaders;  // the written shaders the stream points into
    // The root signature object the stored pipeline was asked with (a variant: its base's; not held here, the base
    // is), and whether the PC pipeline takes vertices from vertex buffers.
    Wrap* stored_root = nullptr;
    bool pc_vertices = false;
    unsigned long long drawn = 0;
};

void make_pc(Kept& kept);
void make_variant(Kept& kept);
HRESULT __stdcall slot67_not_yet(Wrap*, const void* description, const GUID*, void** out, void*, void*, void*, void*,
                                 void*);

// What a draw with a kept pipeline needs of it.
struct Drawn {
    ID3D12PipelineState* pc = nullptr;
    ID3D12RootSignature* own_root = nullptr;
    Wrap* stored_root = nullptr;
    bool vertices = false;
};
void pc_picture(const char* why);

SRWLOCK g_lock = SRWLOCK_INIT;
std::map<const Wrap*, std::unique_ptr<Kept>> g_kept;
std::unordered_map<unsigned long long, std::vector<Bytes>> g_same;  // equal pieces are kept once
unsigned long long g_made[3] = {};       // by slot: 57, 67, 55
unsigned long long g_not_kept[3] = {};
unsigned long long g_bytes = 0, g_bytes_once = 0;
unsigned long long g_sets = 0, g_set_different = 0;
unsigned long long g_held_draws = 0, g_held_dispatches = 0, g_held_different = 0;
unsigned long long g_held_by_slot[3] = {};
unsigned long long g_let_go = 0;
unsigned long long g_drawn = 0;                              // draws passed on to the PC list
std::map<std::string, unsigned long long> g_hold_reasons;    // why draws with a kept pipeline were held
unsigned long long g_variants_made = 0;
std::map<std::string, unsigned long long> g_variant_reasons;

int index_of(int slot) {
    return slot == 57 ? 0 : slot == 67 ? 1 : 2;
}

bool copy_guarded(std::uint8_t* to, const void* from, std::size_t bytes) {
    __try {
        std::memcpy(to, from, bytes);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// A copy of `bytes` bytes at `from`; nullptr when they cannot be read. The lock is held.
Bytes keep(const void* from, std::size_t bytes) {
    std::vector<std::uint8_t> copy(bytes);
    if (bytes && !copy_guarded(copy.data(), from, bytes)) {
        return nullptr;
    }
    unsigned long long hash = 1469598103934665603ull;
    for (const std::uint8_t b : copy) {
        hash = (hash ^ b) * 1099511628211ull;
    }
    g_bytes += bytes;
    std::vector<Bytes>& same = g_same[hash];
    for (const Bytes& have : same) {
        if (*have == copy) {
            return have;
        }
    }
    g_bytes_once += bytes;
    same.push_back(std::make_shared<const std::vector<std::uint8_t>>(std::move(copy)));
    return same.back();
}

void whole_picture(const char* why) {
    logf("[first way] %s: kept - slot 57: %llu, slot 67: %llu, slot 55 (variants): %llu; not kept: %llu / %llu / "
         "%llu; let go by the program: %llu; bytes kept %llu (%llu with equal pieces counted once); set on a list "
         "%llu times (%llu different); held: %llu draws, %llu dispatches, with %llu different kept pipelines (of "
         "slot 57: %llu, of slot 67: %llu, variants: %llu)\n",
         why, g_made[0], g_made[1], g_made[2], g_not_kept[0], g_not_kept[1], g_not_kept[2], g_let_go, g_bytes,
         g_bytes_once, g_sets, g_set_different, g_held_draws, g_held_dispatches, g_held_different,
         g_held_by_slot[0], g_held_by_slot[1], g_held_by_slot[2]);
    // ("held" above counts every draw asked with a kept pipeline; of those, this many went to the PC list.)
    logf("[first way] %s: of the draws with kept pipelines %llu were PASSED ON to the PC list; variants (slot 55) with "
         "a PC pipeline: %llu\n",
         why, g_drawn, g_variants_made);
    for (const auto& r : g_hold_reasons) {
        logf("[first way]   held %llu x %s\n", r.second, r.first.c_str());
    }
    unsigned shown_reasons = 0;
    for (const auto& r : g_variant_reasons) {
        if (shown_reasons++ < 24) {
            logf("[first way]   variant without a PC pipeline %llu x %s\n", r.second, r.first.c_str());
        }
    }
    pc_picture(why);
}

Wrap* object_for(std::unique_ptr<Kept> kept) {
    Wrap* made = wrap_object(nullptr, kPipeline,
                             kept->slot == 55 ? "pipeline state (a variant of kept finished code)"
                                              : "pipeline state (finished code, kept)",
                             2, {{7, reinterpret_cast<void*>(&w_get_device)}});
    const int i = index_of(kept->slot);
    AcquireSRWLockExclusive(&g_lock);
    g_kept[made] = std::move(kept);
    const unsigned long long n = ++g_made[i];
    const unsigned long long all = g_made[0] + g_made[1] + g_made[2];
    const bool say = (all & (all - 1)) == 0 && all >= 8;
    if (say) {
        whole_picture("so far");
    }
    ReleaseSRWLockExclusive(&g_lock);
    (void)n;
    return made;
}

// The census of everything handed at device slot 57 (measuring run): which values each word of the fixed-state
// piece (pair 0) takes over all pipelines, how many different input layouts (pair 1) there are, what the notes
// beside the programs hold, and which registers the programs start from. Values of the descriptions and counts;
// of the code only what the weave's readers make of it.
namespace census {
struct Values {
    std::map<std::uint32_t, unsigned> seen;
    bool more = false;
    void add(std::uint32_t value) {
        const auto found = seen.find(value);
        if (found != seen.end()) {
            ++found->second;
        } else if (seen.size() < 24) {
            seen[value] = 1;
        } else {
            more = true;
        }
    }
};

SRWLOCK g_census_lock = SRWLOCK_INIT;
unsigned long long g_calls = 0;
std::map<std::size_t, unsigned> g_state_sizes;
std::map<std::size_t, std::vector<Values>> g_state_words;
std::map<unsigned long long, std::pair<unsigned, Bytes>> g_layouts;
std::map<std::string, unsigned> g_facts;
bool g_facts_full = false;

void fact(const char* format, ...) {
    char text[320];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    const auto found = g_facts.find(text);
    if (found != g_facts.end()) {
        ++found->second;
    } else if (g_facts.size() < 400) {
        g_facts[text] = 1;
    } else {
        g_facts_full = true;
    }
}

void note_of(int pair, const std::vector<std::uint8_t>& bytes) {
    std::vector<std::uint32_t> w(bytes.size() / 4);
    std::memcpy(w.data(), bytes.data(), w.size() * 4);
    if (w.size() < 4) {
        fact("pair %d note: shorter than its four header words", pair);
        return;
    }
    fact("pair %d note: header word 0 = 0x%x", pair, w[0]);
    fact("pair %d note: header word 1 %s the note's size minus 12", pair, w[1] + 12 == bytes.size() ? "is" : "is NOT");
    fact("pair %d note: header word 2 = 0x%x", pair, w[2]);
    fact("pair %d note: header word 3 = 0x%x", pair, w[3]);
    std::size_t at = 4;
    unsigned reached = 0;
    std::string order;
    for (; at + 8 <= w.size(); at += 8) {
        const std::uint32_t tag = w[at];
        order += tag == 0x41 ? 'A' : tag == 0x42 ? 'B' : tag == 0x43 ? 'C' : '?';
        if (tag == 0x41) {
            ++reached;
            const std::uint32_t kind = w[at + 1], last = w[at + 5];
            fact("record 0x41: class %u arriving as %u, a descriptor of %u word(s), through scalar register %u", kind & 0xff,
                 kind >> 8 & 0xff, last & 0xff, last >> 8 & 0xff);
            fact("record 0x41: class %u arriving as %u, third byte of the last word = %u", kind & 0xff, kind >> 8 & 0xff,
                 last >> 16 & 0xff);
            fact("record 0x41: class %u, word 3 = 0x%x", kind & 0xff, w[at + 4]);
            if (kind >> 16 || last >> 24) {
                fact("record 0x41: bits above those read (kind word 0x%x, last word 0x%x)", kind, last);
            }
            if (w[at + 6] != 0xffffffffu || w[at + 7] != 0) {
                fact("record 0x41: its two closing words are not (0xffffffff, 0)");
            }
        } else if (tag == 0x42) {
            fact("record 0x42: word 0x%06x, the words around it %s (0, register, 1, 0, 0xffffffff, 0)", w[at + 2],
                 w[at + 1] == 0 && w[at + 4] == 1 && w[at + 5] == 0 && w[at + 6] == 0xffffffffu && w[at + 7] == 0
                     ? "are"
                     : "are NOT");
        } else if (tag == 0x43) {
            fingerprints::add(fingerprints::g_notes, bytes.data() + (at + 1) * 4, 16);
            if (w[at + 5] || w[at + 6] || w[at + 7]) {
                fact("record 0x43: its three closing words are not zero");
            }
        } else {
            fact("pair %d note: a record with tag 0x%x", pair, tag);
        }
    }
    fact("pair %d note: records in the order %s%s", pair, order.c_str(), at == w.size() ? "" : ", then words left over");
    fact("pair %d note: third byte of header word 3 %s the number of 0x41 records", pair,
         (w[3] >> 16 & 0xff) == reached ? "is" : "is NOT");
}

void program_of(int pair, const std::vector<std::uint8_t>& bytes) {
    using namespace whiwhi::weave;
    std::vector<std::uint32_t> words(bytes.size() / 4);
    std::memcpy(words.data(), bytes.data(), words.size() * 4);
    const WalkResult walk = walk_program(words.data(), words.size());
    if (!walk.reached_end) {
        fact("pair %d program: the walk does not reach an end of the program", pair);
        return;
    }
    const DecodedShader decoded = decode_shader(bytes.data(), (walk.end_word_index + 1) * 4, ShaderStage::kUnknown);
    if (!decoded.ok) {
        fact("pair %d program: the instruction reader refuses it", pair);
        return;
    }
    const ProgramShape shape = shape_of(decoded);
    const std::uint64_t targets = shape.export_targets;
    unsigned parameters = 0;
    for (unsigned bit = 32; bit < 64; ++bit) {
        parameters += targets >> bit & 1 ? 1 : 0;
    }
    fact("pair %d program: starts from scalar %s, vector %s", pair, register_set_text(shape.scalar_inputs).c_str(),
         register_set_text(shape.vector_inputs).c_str());
    fact("pair %d program: exports colours 0x%x, depth %s, positions 0x%x, %u parameter(s); %s interpolation, %s "
         "branches",
         pair, static_cast<unsigned>(targets & 0xff), targets >> 8 & 1 ? "yes" : "no",
         static_cast<unsigned>(targets >> 12 & 0xf), parameters, shape.interpolations ? "with" : "no",
         shape.branches ? "with" : "no");
}

void say();

void note(const Kept& kept) {
    AcquireSRWLockExclusive(&g_census_lock);
    ++g_calls;
    std::string pattern;
    for (std::size_t i = 0; i < kept.pieces.size(); ++i) {
        pattern += !kept.pieces[i] ? '-' : kept.code_aligned[i] ? 'C' : 'n';
    }
    fact("pairs: %s   (C code, n a note, - empty)", pattern.c_str());
    if (!kept.pieces.empty() && kept.pieces[0] && !kept.code_aligned[0]) {
        const std::vector<std::uint8_t>& state = *kept.pieces[0];
        ++g_state_sizes[state.size()];
        std::vector<Values>& words = g_state_words[state.size()];
        words.resize(state.size() / 4);
        for (std::size_t i = 0; i < words.size(); ++i) {
            std::uint32_t value = 0;
            std::memcpy(&value, state.data() + i * 4, 4);
            words[i].add(value);
        }
    }
    if (kept.pieces.size() > 1 && kept.pieces[1]) {
        unsigned long long hash = 1469598103934665603ull;
        for (const std::uint8_t byte : *kept.pieces[1]) {
            hash = (hash ^ byte) * 1099511628211ull;
        }
        auto& layout = g_layouts[hash];
        if (++layout.first == 1) {
            layout.second = kept.pieces[1];
        }
    }
    for (std::size_t i = 2; i < kept.pieces.size(); ++i) {
        if (!kept.pieces[i]) {
            continue;
        }
        if (kept.code_aligned[i]) {
            program_of(static_cast<int>(i), *kept.pieces[i]);
        } else {
            note_of(static_cast<int>(i), *kept.pieces[i]);
        }
    }
    const bool now = g_calls == 2048 || g_calls == 16384;
    if (now) {
        say();
    }
    ReleaseSRWLockExclusive(&g_census_lock);
}

void say() {
    logf("[first way census] after %llu pipeline(s) handed at device slot 57:\n", g_calls);
    for (const auto& [size, count] : g_state_sizes) {
        logf("[first way census]   the fixed-state piece (pair 0) has %zu bytes in %u of them\n", size, count);
    }
    for (const auto& [size, words] : g_state_words) {
        std::string same;
        unsigned same_count = 0;
        for (std::size_t i = 0; i < words.size(); ++i) {
            if (words[i].seen.size() == 1 && !words[i].more) {
                char text[40];
                std::snprintf(text, sizeof(text), " +0x%03zx=%08x", i * 4, words[i].seen.begin()->first);
                same += text;
                if (++same_count % 6 == 0) {
                    same += "\n[first way census]      ";
                }
            }
        }
        logf("[first way census]   size %zu: %u word(s) are the same in every pipeline:\n[first way census]      %s\n",
             size, same_count, same.c_str());
        for (std::size_t i = 0; i < words.size(); ++i) {
            if (words[i].seen.size() == 1 && !words[i].more) {
                continue;
            }
            std::vector<std::pair<unsigned, std::uint32_t>> order;
            for (const auto& [value, count] : words[i].seen) {
                order.emplace_back(count, value);
            }
            std::sort(order.rbegin(), order.rend());
            std::string text;
            for (std::size_t k = 0; k < order.size() && k < 12; ++k) {
                char one[40];
                std::snprintf(one, sizeof(one), " %08x (%u)", order[k].second, order[k].first);
                text += one;
            }
            logf("[first way census]   size %zu word +0x%03zx: %zu%s different value(s):%s%s\n", size, i * 4,
                 words[i].seen.size(), words[i].more ? " or more" : "", text.c_str(), order.size() > 12 ? " ..." : "");
        }
    }
    logf("[first way census]   %zu different input layout(s) (pair 1)\n", g_layouts.size());
    std::vector<std::pair<unsigned, unsigned long long>> layouts;
    for (const auto& [hash, layout] : g_layouts) {
        layouts.emplace_back(layout.first, hash);
    }
    std::sort(layouts.rbegin(), layouts.rend());
    for (std::size_t k = 0; k < layouts.size() && k < 6; ++k) {
        const Bytes& bytes = g_layouts[layouts[k].second].second;
        logf("[first way census]   input layout in %u pipeline(s), %zu bytes, as words:\n", layouts[k].first,
             bytes ? bytes->size() : 0);
        if (bytes) {
            for (std::size_t at = 0; at < bytes->size(); at += 32) {
                std::string line;
                for (std::size_t b = at; b < at + 32 && b + 4 <= bytes->size(); b += 4) {
                    std::uint32_t word = 0;
                    std::memcpy(&word, bytes->data() + b, 4);
                    char one[12];
                    std::snprintf(one, sizeof(one), " %08x", word);
                    line += one;
                }
                logf("[first way census]     +0x%03zx:%s\n", at, line.c_str());
            }
        }
    }
    std::vector<std::pair<std::string, unsigned>> facts(g_facts.begin(), g_facts.end());
    for (const auto& [text, count] : facts) {
        logf("[first way census]   %7u x %s\n", count, text.c_str());
    }
    if (g_facts_full) {
        logf("[first way census]   (more different facts than the 400 kept)\n");
    }
    const std::size_t notes = fingerprints::write(fingerprints::g_notes);
    logf("[first way census]   %zu different fingerprint(s) in the notes, written to the fingerprints folder\n", notes);
}
}  // namespace census

// Device slots 57 and 67: (description, identifier, out). The description starts with the root signature and goes
// on with (pointer, length) pairs (12 read for slot 57, 4 for slot 67, whose description is laid out differently
// after them - FINDINGS 2026-11-28).
HRESULT accept(int slot, const void* description, void** out, const void* caller) {
    static std::atomic<int> shown[2] = {};
    flow::note_order(slot);
    lighting_map::note(slot, caller);
    note_compiled_pairs(slot, caller, description);
    const int pairs = slot == 57 ? 12 : 4;
    const auto* base = static_cast<const std::uint8_t*>(description);
    if (!out || !base || !can_read(base, 8 + static_cast<std::size_t>(pairs) * 16)) {
        want(caller, "first way | device slot %d | not kept: the description cannot be read - not implemented", slot);
        AcquireSRWLockExclusive(&g_lock);
        ++g_not_kept[index_of(slot)];
        ReleaseSRWLockExclusive(&g_lock);
        return 0x80004001L;
    }
    auto kept = std::make_unique<Kept>();
    kept->slot = slot;
    std::memcpy(&kept->root_signature, base, sizeof(void*));
    if (kind_of(kept->root_signature) == kRootSignature) {
        w_addref(kept->root_signature);
    } else {
        kept->root_signature = nullptr;
    }
    const std::size_t described = can_read(base, 0x100) ? 0x100 : 8 + static_cast<std::size_t>(pairs) * 16;
    int read = 0, with_bytes = 0;
    AcquireSRWLockExclusive(&g_lock);
    kept->description = keep(base, described);
    for (; read < pairs; ++read) {
        std::uint64_t pointer = 0, length = 0;
        std::memcpy(&pointer, base + 8 + read * 16, 8);
        std::memcpy(&length, base + 16 + read * 16, 8);
        if (!pointer && !length) {
            kept->pieces.push_back(nullptr);
            kept->code_aligned.push_back(false);
            continue;
        }
        if (length > (16u << 20) || !can_read(reinterpret_cast<const void*>(pointer), length ? length : 1)) {
            break;  // not a (pointer, length): the description goes on in another form here
        }
        Bytes piece = keep(reinterpret_cast<const void*>(pointer), static_cast<std::size_t>(length));
        if (!piece) {
            break;
        }
        kept->bytes += piece->size();
        kept->pieces.push_back(std::move(piece));
        kept->code_aligned.push_back((pointer & 0xff) == 0 && (length & 3) == 0 && length != 0);
        ++with_bytes;
    }
    ReleaseSRWLockExclusive(&g_lock);
    if (slot == 57 && measuring()) {
        census::note(*kept);
    }
    if (slot == 57) {
        make_pc(*kept);
    }
    const std::size_t bytes = kept->bytes;
    const bool has_root = kept->root_signature != nullptr;
    const bool has_pc = kept->pc != nullptr;
    const std::string pc_reason = kept->pc_reason;
    Wrap* made = object_for(std::move(kept));
    *out = made;
    want(caller, "first way | device slot %d | accepted: finished code kept unchanged; %s", slot,
         has_pc ? "a PC pipeline made from it (draws still held)" : "no PC pipeline");
    if (few(shown[index_of(slot)], 4)) {
        logf("[first way] device slot %d (returns to %p): accepted - %d piece(s) with %zu bytes kept unchanged (%d "
             "pairs read, the first %zu bytes of the description), root signature %s; the object %p has %s%s\n",
             slot, caller, with_bytes, bytes, read, described,
             has_root ? "one of this library's, held" : "not one of this library's", static_cast<void*>(made),
             has_pc ? "a PC pipeline made from its pieces (draws with it are still held)"
                    : slot == 57 ? "no PC pipeline behind it: " : "no PC pipeline behind it",
             has_pc || slot != 57 ? "" : pc_reason.c_str());
    }
    return 0;
}

HRESULT __stdcall slot57(Wrap*, const void* description, const GUID*, void** out, void*, void*, void*, void*, void*) {
    return accept(57, description, out, _ReturnAddress());
}

HRESULT __stdcall slot67(Wrap*, const void* description, const GUID*, void** out, void*, void*, void*, void*, void*) {
    return accept(67, description, out, _ReturnAddress());
}

// Device slot 55: (the stored pipeline, a count, records of 0x14c bytes, identifier, out) - old map; not re-read.
HRESULT __stdcall slot55(Wrap*, void* stored, unsigned long long count, const void* records, const GUID*, void** out,
                         void*, void*, void*) {
    static std::atomic<int> shown{0}, refused{0};
    constexpr std::size_t kRecord = 0x14c;
    AcquireSRWLockShared(&g_lock);
    const auto found = g_kept.find(static_cast<const Wrap*>(stored));
    const int base_slot = found == g_kept.end() ? 0 : found->second->slot;
    ReleaseSRWLockShared(&g_lock);
    const std::size_t bytes = static_cast<std::size_t>(count) * kRecord;
    if (!out || !base_slot || count > 4096 || (count && !can_read(records, bytes))) {
        want(_ReturnAddress(), "first way | device slot 55 | not kept - not implemented");
        AcquireSRWLockExclusive(&g_lock);
        ++g_not_kept[2];
        ReleaseSRWLockExclusive(&g_lock);
        if (few(refused, 8)) {
            logf("[first way] device slot 55 (returns to %p): (stored %p, count %llu, records %p) - %s; answered not "
                 "implemented\n",
                 _ReturnAddress(), stored, count, records,
                 !base_slot ? "the stored pipeline is not one kept here" : "the records cannot be read");
        }
        return 0x80004001L;
    }
    auto kept = std::make_unique<Kept>();
    kept->slot = 55;
    kept->base = static_cast<Wrap*>(stored);
    w_addref(kept->base);
    kept->records = static_cast<unsigned>(count);
    AcquireSRWLockExclusive(&g_lock);
    kept->description = keep(records, bytes);
    ReleaseSRWLockExclusive(&g_lock);
    kept->bytes = bytes;
    if (kept->description) {
        make_variant(*kept);
    } else {
        kept->pc_reason = "its records could not be kept";
    }
    const bool has_pc = kept->pc != nullptr;
    const std::string pc_reason = kept->pc_reason;
    Wrap* made = object_for(std::move(kept));
    *out = made;
    want(_ReturnAddress(), "first way | device slot 55 | accepted: a variant kept with its records unchanged; %s",
         has_pc ? "a PC pipeline made for it" : "no PC pipeline");
    if (few(shown, 6)) {
        logf("[first way] device slot 55 (returns to %p): accepted - a variant of the kept pipeline %p (of slot %d) "
             "with %llu record(s) of 0x14c bytes kept unchanged; the object %p has %s%s\n",
             _ReturnAddress(), stored, base_slot, count, static_cast<void*>(made),
             has_pc ? "a PC pipeline: the stored one's with the records' settings" : "no PC pipeline behind it: ",
             has_pc ? "" : pc_reason.c_str());
    }
    return 0;
}

bool is_kept(const void* pipeline) {
    if (!on()) {
        return false;
    }
    AcquireSRWLockShared(&g_lock);
    const bool yes = g_kept.find(static_cast<const Wrap*>(pipeline)) != g_kept.end();
    ReleaseSRWLockShared(&g_lock);
    return yes;
}

// The PC pipeline behind a kept pipeline and what a draw with it needs; false with the reason when there is none.
bool pc_of(const Wrap* pipeline, Drawn& d, std::string& reason) {
    AcquireSRWLockShared(&g_lock);
    const auto found = g_kept.find(pipeline);
    if (found == g_kept.end()) {
        reason = "the kept pipeline is gone";
    } else if (!found->second->pc) {
        reason = found->second->pc_reason.empty() ? "no PC pipeline is made for this kind yet" : found->second->pc_reason;
    } else {
        d.pc = found->second->pc;
        d.own_root = found->second->pc_root;
        d.stored_root = found->second->stored_root;
        d.vertices = found->second->pc_vertices;
    }
    ReleaseSRWLockShared(&g_lock);
    return d.pc != nullptr;
}

void note_set(const Wrap* pipeline) {
    AcquireSRWLockExclusive(&g_lock);
    const auto found = g_kept.find(pipeline);
    if (found != g_kept.end()) {
        ++g_sets;
        if (found->second->sets++ == 0) {
            ++g_set_different;
        }
    }
    ReleaseSRWLockExclusive(&g_lock);
}

// The look at a kept pipeline the program really uses (measuring run, the first few different ones): what its
// pieces are, by shape. Of a code piece only what the weave's readers make of it is written (lengths, instruction
// formats and counts, the program's shape, how far the PC writer gets) - never its words. The small pieces beside
// the code, the description's first bytes and a variant's records are written as words: they are what has to be
// read next, and they are the program's descriptions, not its code.
struct Look {
    int slot = 0;
    unsigned records = 0;
    Bytes description;
    std::vector<Bytes> pieces;
    std::vector<bool> code_aligned;
};

void say_words(const char* indent, const std::uint8_t* bytes, std::size_t size, std::size_t limit) {
    const std::size_t shown = size < limit ? size : limit;
    for (std::size_t at = 0; at < shown; at += 32) {
        std::string line;
        for (std::size_t w = at; w < at + 32 && w + 4 <= shown; w += 4) {
            std::uint32_t word = 0;
            std::memcpy(&word, bytes + w, 4);
            char text[12];
            std::snprintf(text, sizeof(text), " %08x", word);
            line += text;
        }
        if (at + 32 > shown && (shown & 3)) {
            line += " (+" + std::to_string(shown & 3) + " byte(s))";
        }
        logf("[first way] %s+0x%03zx:%s\n", indent, at, line.c_str());
    }
    if (shown < size) {
        logf("[first way] %s(%zu more bytes not written)\n", indent, size - shown);
    }
}

// The memory steps, exports and interpolations of a program, and where each register it starts from is first
// read: facts of single instructions (what kind, which registers, which places) - not the code.
void look_at_steps(const whiwhi::weave::DecodedShader& decoded, const whiwhi::weave::ProgramShape& shape) {
    using namespace whiwhi::weave;
    std::map<unsigned, unsigned> attributes;
    for (std::size_t k = 0; k < decoded.instructions.size(); ++k) {
        const Instruction& ins = decoded.instructions[k];
        const AccessInfo a = access_of(ins);
        if (!a.found) {
            continue;
        }
        const char* name = a.name ? a.name : access_kind_name(a.kind);
        char offset[48] = "";
        switch (a.kind) {
        case AccessKind::kScalarLoad:
        case AccessKind::kScalarBufferLoad:
            if (!a.offset_register_is_null) {
                std::snprintf(offset, sizeof(offset), " + register code %u", a.offset_register);
            }
            logf("[first way]         step %zu, %s: %u word(s) into s%u.. from %s s%u.. at byte 0x%x%s\n", k, name,
                 a.words, a.first_destination,
                 a.kind == AccessKind::kScalarLoad ? "the address in" : "the buffer described in",
                 a.kind == AccessKind::kScalarLoad ? a.address_register : a.descriptor_register, a.immediate_offset,
                 offset);
            break;
        case AccessKind::kBufferLoad:
        case AccessKind::kTypedBufferLoad: {
            char index[40] = "", voffset[40] = "", soffset[40] = "", format[40] = "";
            if (a.idxen) {
                std::snprintf(index, sizeof(index), ", element number in v%u", a.index_register);
            }
            if (a.offen) {
                std::snprintf(voffset, sizeof(voffset), ", byte offset in v%u", a.voffset_register);
            }
            if (a.soffset_is_register) {
                std::snprintf(soffset, sizeof(soffset), ", plus s%u", a.soffset_register);
            } else if (!a.soffset_is_zero) {
                std::snprintf(soffset, sizeof(soffset), ", offset field 0x%x", a.soffset_field);
            }
            if (a.kind == AccessKind::kTypedBufferLoad) {
                std::snprintf(format, sizeof(format), ", format field %u", a.data_format);
            }
            logf("[first way]         step %zu, %s: %u component(s) into v%u.. from the buffer described in s%u.. at "
                 "byte 0x%x%s%s%s%s\n",
                 k, name, a.components, a.first_data_register, a.descriptor_register_buffer,
                 a.immediate_offset_buffer, index, voffset, soffset, format);
            break;
        }
        case AccessKind::kExport:
            logf("[first way]         step %zu, export to %s (target field %u), enable bits 0x%x%s%s\n", k,
                 export_target_class_name(a.target_class), a.target, a.enable_mask, a.compressed ? ", compressed" : "",
                 a.done ? ", the last one" : "");
            break;
        case AccessKind::kInterp:
            ++attributes[a.attr];
            break;
        default:
            break;
        }
    }
    for (const auto& [attribute, steps] : attributes) {
        logf("[first way]         attribute %u: %u interpolation step(s)\n", attribute, steps);
    }
    const auto first_read = [&](OperandKind kind, unsigned reg, const char* letter) {
        for (std::size_t k = 0; k < decoded.instructions.size(); ++k) {
            const Instruction& ins = decoded.instructions[k];
            bool reads = false;
            for (unsigned s = 0; s < ins.source_count && s < 3; ++s) {
                reads = reads || (ins.src[s].kind == kind && ins.src[s].index == reg);
            }
            const AccessInfo a = access_of(ins);
            const char* how = "as a source";
            if (!reads && a.found) {
                if (kind == OperandKind::kSgpr) {
                    if (a.kind == AccessKind::kScalarLoad && reg >= a.address_register && reg < a.address_register + 2) {
                        reads = true;
                        how = "as the address of a scalar load";
                    } else if (a.kind == AccessKind::kScalarBufferLoad && reg >= a.descriptor_register &&
                               reg < a.descriptor_register + 4) {
                        reads = true;
                        how = "as the description of a scalar buffer load";
                    } else if ((a.kind == AccessKind::kBufferLoad || a.kind == AccessKind::kTypedBufferLoad) &&
                               ((reg >= a.descriptor_register_buffer && reg < a.descriptor_register_buffer + 4) ||
                                (a.soffset_is_register && reg == a.soffset_register))) {
                        reads = true;
                        how = reg == a.soffset_register && a.soffset_is_register ? "as the offset of a buffer load"
                                                                                  : "as the description of a buffer load";
                    }
                } else if (a.kind == AccessKind::kBufferLoad || a.kind == AccessKind::kTypedBufferLoad) {
                    if (a.idxen && reg == a.index_register) {
                        reads = true;
                        how = "as the element number of a buffer load";
                    } else if (a.offen && reg == a.voffset_register) {
                        reads = true;
                        how = "as the byte offset of a buffer load";
                    }
                } else if (a.kind == AccessKind::kInterp && reg == a.vsrc && a.interp != InterpStep::kNone) {
                    reads = true;
                    how = "as the coordinate of an interpolation step";
                }
            }
            if (!reads) {
                continue;
            }
            char into[48] = "";
            if (ins.has_destination) {
                std::snprintf(into, sizeof(into), ", result into %s %u",
                              ins.dst.kind == OperandKind::kSgpr   ? "s"
                              : ins.dst.kind == OperandKind::kVgpr ? "v"
                                                                   : "special register",
                              ins.dst.index);
            }
            logf("[first way]         %s%u is first read at step %zu (%s %s) %s%s\n", letter, reg, k,
                 isa_format_name(ins.format), ins.name ? ins.name : "unnamed", how, into);
            return;
        }
        logf("[first way]         %s%u: its first read was not found among sources and memory steps\n", letter, reg);
    };
    for (unsigned reg = 0; reg < 102; ++reg) {
        if (shape.scalar_inputs[reg]) {
            first_read(OperandKind::kSgpr, reg, "s");
        }
    }
    for (unsigned reg = 0; reg < 256; ++reg) {
        if (shape.vector_inputs[reg]) {
            first_read(OperandKind::kVgpr, reg, "v");
        }
    }
}

void look_at_code(int pair, const std::vector<std::uint8_t>& bytes) {
    using namespace whiwhi::weave;
    std::vector<std::uint32_t> words(bytes.size() / 4);
    std::memcpy(words.data(), bytes.data(), words.size() * 4);
    std::vector<WalkStep> steps;
    const WalkResult walk = walk_program(words.data(), words.size(), &steps);
    std::map<std::string, unsigned> formats;
    for (const WalkStep& step : steps) {
        ++formats[walk_format_name(step.format)];
    }
    std::string format_text;
    for (const auto& [name, count] : formats) {
        format_text += " " + name + " " + std::to_string(count);
    }
    char how[160];
    if (walk.reached_end) {
        std::snprintf(how, sizeof(how), "reaches the end of the program at word %zu of %zu", walk.end_word_index,
                      words.size());
    } else if (walk.stopped_unknown) {
        std::snprintf(how, sizeof(how), "stops at word %zu of %zu on a word of no known format (top bits 0x%x)",
                      walk.stopped_word_index, words.size(), walk.stopped_top_bits);
    } else {
        std::snprintf(how, sizeof(how), "runs to the last of %zu words without an end of the program", words.size());
    }
    logf("[first way]     pair %d: code, %zu bytes: the walk reads %zu instruction(s) and %s; by format:%s\n", pair,
         bytes.size(), walk.instructions, how, format_text.c_str());
    if (!walk.reached_end) {
        return;
    }
    std::size_t after = 0, not_filler = 0;
    for (std::size_t i = walk.end_word_index + 1; i < words.size(); ++i) {
        ++after;
        not_filler += words[i] != 0xBF9F0000u ? 1 : 0;
    }
    logf("[first way]       after the end: %zu word(s), %zu of them not filler\n", after, not_filler);
    const DecodedShader decoded =
        decode_shader(bytes.data(), (walk.end_word_index + 1) * 4, ShaderStage::kUnknown);
    if (!decoded.ok) {
        logf("[first way]       the instruction reader: refused - %s\n", decoded.bad_reason.c_str());
        return;
    }
    const ProgramShape shape = shape_of(decoded);
    logf("[first way]       the program's shape: %zu instructions, %u branch(es) (%u backward); reads before "
         "writing: scalar %s, vector %s; %u scalar load(s), %u buffer load(s), %u image instruction(s), %u buffer "
         "instruction(s), %u other memory; %u interpolation(s) (highest attribute %u); %u export(s), targets "
         "0x%llx\n",
         shape.instructions, shape.branches, shape.backward_branches,
         register_set_text(shape.scalar_inputs).c_str(), register_set_text(shape.vector_inputs).c_str(),
         shape.scalar_loads, shape.buffer_loads, shape.image_instructions, shape.buffer_instructions,
         shape.other_memory, shape.interpolations, shape.highest_attribute, shape.exports,
         static_cast<unsigned long long>(shape.export_targets));
    std::map<std::string, unsigned> reached;
    for (const ResourceReference& r : shape.resources) {
        ++reached[std::string(resource_use_name(r.use)) + " through " + origin_text(r.origin)];
    }
    for (const auto& [text, count] : reached) {
        logf("[first way]         %u x %s\n", count, text.c_str());
    }
    look_at_steps(decoded, shape);
    for (const PcStage stage : {PcStage::kVertex, PcStage::kPixel}) {
        PcShaderInput input;
        input.stage = stage;
        input.program = &decoded;
        const PcShader written = write_pc_shader(input);
        logf("[first way]       the PC writer, as a %s shader with no tables and no signatures: %s%s (%zu bytes)\n",
             stage == PcStage::kVertex ? "vertex" : "pixel", written.ok ? "written" : "refused - ",
             written.ok ? "" : written.reason.c_str(), written.container.size());
    }
}

void look_at(const char* whose, const Look& look) {
    logf("[first way]   %s: kept from device slot %d, %zu pair(s)\n", whose, look.slot, look.pieces.size());
    if (look.slot == 55) {
        if (look.description) {
            logf("[first way]     its %u record(s) of 0x14c bytes, as words:\n", look.records);
            say_words("      ", look.description->data(), look.description->size(), 0x600);
        }
        return;
    }
    if (look.description) {
        logf("[first way]     the first %zu bytes of its description, as words:\n", look.description->size());
        say_words("      ", look.description->data(), look.description->size(), 0x100);
    }
    for (std::size_t i = 0; i < look.pieces.size(); ++i) {
        if (!look.pieces[i]) {
            logf("[first way]     pair %zu: empty\n", i);
        } else if (look.code_aligned[i]) {
            look_at_code(static_cast<int>(i), *look.pieces[i]);
        } else {
            logf("[first way]     pair %zu: a small piece, %zu bytes, as words:\n", i, look.pieces[i]->size());
            say_words("      ", look.pieces[i]->data(), look.pieces[i]->size(), 0x400);
        }
    }
}

Look look_of(const Kept& kept) {
    Look look;
    look.slot = kept.slot;
    look.records = kept.records;
    look.description = kept.description;
    look.pieces = kept.pieces;
    look.code_aligned = kept.code_aligned;
    return look;
}

// A draw or dispatch asked while a kept pipeline is set: held, counted, the first different ones said.
// A draw or dispatch asked with a kept pipeline set: `why_held` says why it is not passed on, nullptr that it is.
void note_held(const Wrap* pipeline, bool dispatch, const Wrap* list, const char* why_held) {
    AcquireSRWLockExclusive(&g_lock);
    const auto found = g_kept.find(pipeline);
    if (found == g_kept.end()) {
        ReleaseSRWLockExclusive(&g_lock);
        return;
    }
    Kept& kept = *found->second;
    if (!why_held) {
        ++g_drawn;
        ++kept.drawn;
    } else if (g_hold_reasons.size() < 200 || g_hold_reasons.find(why_held) != g_hold_reasons.end()) {
        ++g_hold_reasons[why_held];
    }
    const unsigned long long all = ++(dispatch ? g_held_dispatches : g_held_draws);
    const bool first = kept.held++ == 0;
    if (first) {
        kept.ordinal = ++g_held_different;
        ++g_held_by_slot[index_of(kept.slot)];
    }
    // The trail (measuring): for the first eight different kept pipelines, at their first draw and at their 256th,
    // what the program asked of the list before the draw, and the fixed state's own words about colour, depth and
    // culling beside what the bound targets show.
    const bool trailing = trail::on() && kept.ordinal <= 8 && (kept.held == 1 || kept.held == 256);
    char state_words[320] = {};
    if (trailing) {
        const auto stored = kept.slot == 55 && kept.base ? g_kept.find(kept.base) : found;
        const Bytes fixed = stored != g_kept.end() && !stored->second->pieces.empty() ? stored->second->pieces[0] : nullptr;
        if (fixed && fixed->size() >= 0x130 && fixed->size() % 4 == 0) {
            const auto word = [&fixed](std::size_t at) {
                unsigned value = 0;
                std::memcpy(&value, fixed->data() + at, 4);
                return value;
            };
            const std::size_t end = fixed->size();
            std::snprintf(state_words, sizeof(state_words),
                          "fixed state of %zu bytes: +0x70 colour format 0x%08x, +0x78 target mask 0x%08x, +0x9c "
                          "0x%08x, +0xb8 depth 0x%08x, +0xbc stencil 0x%08x, +0xd0 blend 0x%08x, +0x128 0x%08x, last "
                          "three words 0x%08x 0x%08x 0x%08x",
                          end, word(0x70), word(0x78), word(0x9c), word(0xb8), word(0xbc), word(0xd0), word(0x128),
                          word(end - 12), word(end - 8), word(end - 4));
        } else {
            std::snprintf(state_words, sizeof(state_words), "fixed state: %s",
                          fixed ? "of a size the places are not known for" : "not kept");
        }
    }
    const unsigned long long ordinal = kept.ordinal, held_now = kept.held;
    // Whether the stored pipeline (this one, or the one this is a variant of) has a PC pipeline, or why not.
    std::string pc_state;
    if (first) {
        const auto stored = kept.slot == 55 && kept.base ? g_kept.find(kept.base) : found;
        pc_state = stored == g_kept.end() ? "the stored pipeline is gone"
                   : kept.pc && kept.slot == 55 ? "a PC pipeline: the stored one's with the records' settings"
                   : kept.pc                    ? "a PC pipeline was made from the stored pieces"
                   : kept.pc_reason.empty()     ? "no PC pipeline is made for this kind yet"
                                                : "no PC pipeline: " + kept.pc_reason;
        if (stored != g_kept.end() && !stored->second->pc_sampler_note.empty()) {
            pc_state += " || its own sampler: " + stored->second->pc_sampler_note;
        }
    }
    const unsigned long long different = g_held_different;
    const int slot = kept.slot;
    const std::size_t bytes = kept.bytes;
    const unsigned records = kept.records;
    const std::size_t pieces = kept.pieces.size();
    const bool say = (all & (all - 1)) == 0;
    if (say) {
        whole_picture(dispatch ? "a dispatch with kept finished code" : "a draw with kept finished code");
    }
    const bool looking = first && different <= 4 && measuring();
    Look own, of_base;
    bool has_base = false;
    if (looking) {
        own = look_of(kept);
        const auto base = kept.base ? g_kept.find(kept.base) : g_kept.end();
        if (base != g_kept.end()) {
            of_base = look_of(*base->second);
            has_base = true;
        }
    }
    ReleaseSRWLockExclusive(&g_lock);
    if (trailing) {
        const unsigned long long target = list ? list->target_shows.load() : 0;
        const unsigned long long deep = list ? list->depth_shows.load() : 0;
        logf("[trail] kept pipeline %p (the %llu. different one drawn with; from slot %d%s), its %llu. %s on list %p: "
             "%s | bound on the list: %u render target(s), the first shows format %u, %llu x %llu; depth format %u, "
             "%llu x %llu | topology %s\n",
             static_cast<const void*>(pipeline), ordinal, slot, slot == 55 ? ", a variant" : ", drawn with directly",
             held_now, dispatch ? "dispatch" : "draw", static_cast<const void*>(list), state_words,
             list ? list->targets_bound.load() : 0u, static_cast<unsigned>(target & 0xffff), (target >> 16) & 0xffffff,
             target >> 40, static_cast<unsigned>(deep & 0xffff), (deep >> 16) & 0xffffff, deep >> 40,
             list && list->rectangles.load() ? "the rectangle list" : "a public one");
        trail::say("the draw above", 110);
    }
    if (looking) {
        logf("[first way] the look at kept pipeline %p, the %llu. different one the program draws with:\n",
             static_cast<const void*>(pipeline), different);
        look_at("the pipeline itself", own);
        if (has_base) {
            look_at("the stored pipeline it is a variant of", of_base);
        }
    }
    if (first && different <= 16) {
        logf("[first way] kept pipeline %p, the %llu. different one drawn with: %s\n", static_cast<const void*>(pipeline),
             different, pc_state.c_str());
        char what[160];
        if (slot == 55) {
            std::snprintf(what, sizeof(what), "a variant (%u record(s), %zu bytes) of kept finished code", records, bytes);
        } else {
            std::snprintf(what, sizeof(what), "finished code kept from slot %d (%zu pair(s), %zu bytes)", slot, pieces,
                          bytes);
        }
        logf("[first way] %s %s: its pipeline %p is %s%s%s (different kept pipelines used so far: %llu)\n",
             dispatch ? "a dispatch" : "a draw", why_held ? "HELD" : "PASSED ON to the PC list",
             static_cast<const void*>(pipeline), what, why_held ? " - " : "", why_held ? why_held : "", different);
    }
}

void forget(const Wrap* pipeline) {
    std::unique_ptr<Kept> gone;
    AcquireSRWLockExclusive(&g_lock);
    const auto found = g_kept.find(pipeline);
    if (found != g_kept.end()) {
        gone = std::move(found->second);
        g_kept.erase(found);
        ++g_let_go;
    }
    ReleaseSRWLockExclusive(&g_lock);
    if (gone) {
        if (gone->pc) {
            gone->pc->Release();
        }
        if (gone->pc_root) {
            gone->pc_root->Release();
        }
        if (gone->root_signature) {
            w_release(gone->root_signature);
        }
        if (gone->base) {
            w_release(gone->base);
        }
    }
}

}  // namespace first_way

// ---- handed back unchanged ---------------------------------------------------------------------------------------
//
// The program's own calculating shaders that the door cannot read yet (device slot 62: every container of the
// program's own goes to the PC device first, whose dxil-spirv reads it through its door; AGENTS.md rule 9). Rule 9
// withdrew the afternoon decision of 2026-11-30 that they "belong unchanged into the game logic"; until the door reads
// every one, a shader it cannot read yet is kept as the program handed it (copied: the program puts it together in a
// scratch area and frees that right after the call; read at image+0x247fe66), and the program gets back an object in
// the shape of the first way's kept objects: a pipeline with nothing behind it, GetDevice answered, its other own
// methods answered "not implemented" (no run has shown the program calling them on such an object). Nothing of it
// goes to the card. A list on which such a pipeline is set holds its draws, dispatches and indirect executions:
// nothing runs, and that is said and counted as held, never as done.
// Read in the program file (2026-11-30): its compute setter (fn 0x248c6b0) copies the 32 bytes at +0x10 and +0x20
// inside the pipeline object into the list at +0x544 and +0x554, with no check. In every object of this library they
// are zeros: the weave's own answer, not one measured on the Windows console.
namespace unchanged {
using Bytes = std::shared_ptr<const std::vector<std::uint8_t>>;
SRWLOCK g_lock = SRWLOCK_INIT;  // a leaf lock: nothing else is taken while it is held
std::unordered_map<const Wrap*, Bytes> g_objects;
// Equal containers are kept once: by a hash of their bytes, the copies still in use.
std::unordered_map<unsigned long long, std::vector<std::weak_ptr<const std::vector<std::uint8_t>>>> g_same;
unsigned long long g_handed = 0, g_let_go = 0, g_not_copied = 0;
std::atomic<unsigned long long> g_held_dispatches{0}, g_held_indirect{0}, g_held_draws{0};

// The object handed back for one container; `n` the number handed back so far.
Wrap* hand_back(const void* container, unsigned long long bytes, bool& copied, unsigned long long& n) {
    std::vector<std::uint8_t> copy;
    copied = false;
    if (container && bytes && bytes <= 0x1000000) {
        copy.resize(static_cast<std::size_t>(bytes));
        copied = first_way::copy_guarded(copy.data(), container, copy.size());
        if (!copied) {
            copy.clear();
        }
    }
    unsigned long long hash = 1469598103934665603ull;
    for (const std::uint8_t b : copy) {
        hash = (hash ^ b) * 1099511628211ull;
    }
    Wrap* made = wrap_object(nullptr, kPipeline, "pipeline state (a compute shader of the program's, handed back unchanged)",
                             2, {{7, reinterpret_cast<void*>(&w_get_device)}});
    made->handed_back = true;
    made->shader_print = hash;
    made->shader_bytes = bytes;
    AcquireSRWLockExclusive(&g_lock);
    std::vector<std::weak_ptr<const std::vector<std::uint8_t>>>& same = g_same[hash];
    same.erase(std::remove_if(same.begin(), same.end(), [](const auto& w) { return w.expired(); }), same.end());
    Bytes kept;
    for (const auto& w : same) {
        if (Bytes have = w.lock(); have && *have == copy) {
            kept = have;
            break;
        }
    }
    if (!kept) {
        kept = std::make_shared<const std::vector<std::uint8_t>>(std::move(copy));
        same.push_back(kept);
    }
    g_objects[made] = kept;
    n = ++g_handed;
    g_not_copied += copied ? 0 : 1;
    ReleaseSRWLockExclusive(&g_lock);
    return made;
}

void forget(const Wrap* pipeline) {
    AcquireSRWLockExclusive(&g_lock);
    if (g_objects.erase(pipeline)) {
        ++g_let_go;
    }
    ReleaseSRWLockExclusive(&g_lock);
}

// A draw, dispatch or indirect execution on a list with such a pipeline set: held, counted, said at the first and at
// every power of two.
void note_held(const char* what) {
    std::atomic<unsigned long long>& counter = std::strcmp(what, "a dispatch") == 0 ? g_held_dispatches
                                               : std::strcmp(what, "an indirect execution") == 0 ? g_held_indirect
                                                                                                 : g_held_draws;
    const unsigned long long n = ++counter;
    if ((n & (n - 1)) == 0) {
        logf("command list: %s with a calculating shader of the program's that the door cannot read yet (time %llu) "
             "- held: nothing run\n",
             what, n);
    }
}

}  // namespace unchanged

// ---- the frame's calculating jobs ----------------------------------------------------------------------------------
//
// ExCorvus, 2026-12-01: "i think that not all of the shaders are utilized for the frames". Which of the program's own
// calculating shaders its command lists run: each different shader is named once, by the door's fingerprint of its
// container and its size, with whether its job went to the graphics card or was held and the size of its first job
// (groups in x, y and z; an indirect execution's size lies in a buffer on the card), and again at every power of two
// of its jobs from 64 on. Up to 128 different shaders are named; the door's own notes on the PC (analysis-<process
// number>.txt) say what each one's code does, under the same fingerprint.
namespace frame_jobs {
SRWLOCK g_lock = SRWLOCK_INIT;  // a leaf lock
std::unordered_map<unsigned long long, unsigned long long> g_jobs;

void note(const Wrap* list, const Wrap* pipeline, bool ran, bool indirect, unsigned long long x, unsigned long long y,
          unsigned long long z) {
    if (!pipeline || !pipeline->shader_print) {
        return;
    }
    if (ran) {
        written_eye::note_job(list);
    }
    AcquireSRWLockExclusive(&g_lock);
    const unsigned long long n = ++g_jobs[pipeline->shader_print];
    const std::size_t different = g_jobs.size();
    ReleaseSRWLockExclusive(&g_lock);
    const char* const how = ran ? "ran on the graphics card" : "held (the door cannot read it yet)";
    if (n == 1 && different <= 128) {
        if (indirect) {
            logf("the frame's calculating jobs: shader %016llx (%llu bytes), %s; its first job an indirect execution "
                 "(its size lies in a buffer on the card); %zu different so far\n",
                 pipeline->shader_print, pipeline->shader_bytes, how, different);
        } else {
            logf("the frame's calculating jobs: shader %016llx (%llu bytes), %s; its first job %llu x %llu x %llu "
                 "groups; %zu different so far\n",
                 pipeline->shader_print, pipeline->shader_bytes, how, x, y, z, different);
        }
    } else if (n >= 64 && (n & (n - 1)) == 0) {
        logf("the frame's calculating jobs: shader %016llx (%llu bytes): %llu jobs so far, %s\n", pipeline->shader_print,
             pipeline->shader_bytes, n, how);
    }
}
}  // namespace frame_jobs

// List slot 25, SetPipelineState(pipeline state), in the part of the order shared with the public list. Kept
// track of because the PC library draws with whatever is set without checking that anything is.
void __stdcall w_list_set_pipeline(Wrap* self, void* state) {
    static std::atomic<int> shown{0}, refused{0};
    if (trail::on()) {
        trail::note("list %p slot 25, pipeline state %p (%s)", static_cast<void*>(self), state,
                    first_way::is_kept(state) ? "finished code the weave keeps"
                    : kind_of(state) == kPipeline ? "a PC pipeline" : "not one of this library");
    }
    if (first_way::is_kept(state)) {
        // Finished code the weave keeps. With a PC pipeline made from it, that one is set on the PC list; what the
        // draw still needs is checked at the draw (pipeline_ready). Without one, draws with it are held.
        first_way::Drawn drawn;
        std::string why;
        const bool has_pc = first_way::pc_of(static_cast<const Wrap*>(state), drawn, why);
        want(_ReturnAddress(), "8 recording | list slot 25, pipeline state | finished code kept by the weave - %s",
             has_pc ? "its PC pipeline set on the PC list" : "nothing set on the PC list");
        if (has_pc) {
            static_cast<ID3D12GraphicsCommandList*>(self->pc)->SetPipelineState(drawn.pc);
        }
        self->pipeline_set.store(has_pc);
        self->pipeline_pc.store(has_pc ? drawn.pc : nullptr);
        self->kept_pipeline.store(static_cast<const Wrap*>(state));
        self->unchanged_set.store(false);
        self->program_compute.store(nullptr);
        first_way::note_set(static_cast<const Wrap*>(state));
        return;
    }
    // The calculating shader of the program's set now, if it is one (named at its jobs: "the frame's calculating
    // jobs").
    self->program_compute.store(kind_of(state) == kPipeline && static_cast<const Wrap*>(state)->shader_print
                                    ? static_cast<const Wrap*>(state)
                                    : nullptr);
    if (kind_of(state) == kPipeline && static_cast<const Wrap*>(state)->handed_back) {
        // A compute shader of the program's handed back unchanged (see "handed back unchanged"): nothing stands
        // behind it, so nothing is set on the PC list, and what the list is asked to run while it is set is held.
        want(_ReturnAddress(), "8 recording | list slot 25, pipeline state | held: a compute shader of the program's "
                               "handed back unchanged - nothing set on the PC list");
        fsr_shader::heard_on_list(self, state, "FSR sets its pass");
        self->pipeline_set.store(false);
        self->pipeline_pc.store(nullptr);
        self->kept_pipeline.store(nullptr);
        self->unchanged_set.store(true);
        return;
    }
    self->unchanged_set.store(false);
    self->kept_pipeline.store(nullptr);
    want(_ReturnAddress(), "8 recording | list slot 25, pipeline state | %s",
         kind_of(state) == kPipeline ? "set on the PC list" : "not one this library made - not passed on");
    if (kind_of(state) != kPipeline) {
        self->pipeline_set.store(false);
        self->pipeline_pc.store(nullptr);
        if (few(refused)) {
            logf("command list slot 25: %p is not a pipeline state of this library - not passed on; draws on this "
                 "list are not carried out until one is set\n",
                 state);
        }
        return;
    }
    // Every pipeline state this library makes uses the program's own root signature (device slots 16 and 86), so
    // it is set on the PC list as it is named; the root arguments the program sets reach the same list.
    static_cast<ID3D12GraphicsCommandList*>(self->pc)->SetPipelineState(static_cast<ID3D12PipelineState*>(to_pc(state)));
    self->pipeline_set.store(true);
    self->pipeline_pc.store(to_pc(state));
    if (few(shown)) {
        logf("command list slot 25: a pipeline state set on the PC list\n");
    }
}

// List slot 20, IASetPrimitiveTopology(number), in the part of the order shared with the public list. The image
// also passes numbers the public list of topologies does not have (0x11 measured in a run; what it draws on the
// console is not known). Only a number the PC library has is passed on; for any other, draws on this list are
// held until a known one is set, because the PC library would draw them as something else.
bool public_topology(unsigned int number) {
    return (number >= 1 && number <= 6) || (number >= 10 && number <= 13) || (number >= 33 && number <= 64);
}

std::atomic<unsigned long long> g_draws_with_unknown_topology{0};

// The console's rectangle list (AMD's DI_PT_RECTLIST, measured 2026-11-27): three corners per rectangle, the fourth
// made by the graphics chip. The PC list draws it as a triangle list through the rectangle pipeline of the pipeline
// set (see "rectangles" below), which adds the fourth corner.
constexpr unsigned int kConsoleRectangleList = 0x11;
// The primitive topology type the program's rectangle pipelines are described with (measured 2026-11-28: the
// pipeline set for the rectangle draws names type 19 at device slot 86). The PC's public types are 0 to 4.
constexpr unsigned int kConsoleRectangleType = 19;

void __stdcall w_list_topology(Wrap* self, unsigned int number) {
    static SRWLOCK lock = SRWLOCK_INIT;
    static std::set<unsigned int> seen;
    trail::note("list %p slot 20, primitive topology 0x%x", static_cast<void*>(self), number);
    want(_ReturnAddress(), "8 recording | list slot 20, primitive topology 0x%x | %s", number,
         public_topology(number)            ? "passed on"
         : number == kConsoleRectangleList ? "the console's rectangle list: set as a triangle list, each "
                                              "rectangle completed by the rectangle pipeline at its draw"
                                            : "not one the PC list has - draws held while it is set");
    if (public_topology(number)) {
        static_cast<ID3D12GraphicsCommandList*>(self->pc)->IASetPrimitiveTopology(
            static_cast<D3D12_PRIMITIVE_TOPOLOGY>(number));
        self->topology_known.store(true);
        self->rectangles.store(false);
        return;
    }
    if (number == kConsoleRectangleList) {
        static_cast<ID3D12GraphicsCommandList*>(self->pc)->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        self->topology_known.store(true);
        self->rectangles.store(true);
        return;
    }
    self->topology_known.store(false);
    self->rectangles.store(false);
    AcquireSRWLockExclusive(&lock);
    const bool first = seen.insert(number).second;
    ReleaseSRWLockExclusive(&lock);
    if (first) {
        logf("command list slot 20: primitive topology number 0x%x is not one the PC library has - not passed on; "
             "draws are held while it is set (returns to %p)\n",
             number, _ReturnAddress());
    }
}

// Draws and dispatches asked while the list has no pipeline state: counted, said at the first and at every power
// of two, never passed on.
std::atomic<unsigned long long> g_draws_without_pipeline{0};

bool pipeline_ready(Wrap* self, const char* what, const void* from = nullptr) {
    if (self->unchanged_set.load()) {
        want(from, "8 drawing | %s | held: a compute shader of the program's handed back unchanged - nothing run", what);
        unchanged::note_held(what);
        const std::string asked = std::string("FSR asks to shine (") + what + ", held for now):";
        fsr_shader::heard_on_list(self, self->program_compute.load(), asked.c_str());
        return false;
    }
    if (const Wrap* kept = self->kept_pipeline.load()) {
        // A draw with finished code the weave keeps (the first way's drawing step). Passed on only when everything
        // the PC draw needs is there; otherwise held with the reason, counted, never shown as drawn.
        const bool dispatch = std::strcmp(what, "a dispatch") == 0;
        first_way::Drawn drawn;
        std::string why;
        if (dispatch) {
            why = "a dispatch with kept finished code (compute is not carried yet)";
        } else if (!first_way::pc_of(kept, drawn, why)) {
            why = "no PC pipeline: " + why;
        } else if (drawn.vertices && !self->vertex_buffers.load()) {
            why = "its vertices come from vertex buffers and none were answered on this list";
        } else {
            Wrap* const program_root = self->graphics_root_wrap.load();
            if (!program_root) {
                why = "no graphics root signature set on the list";
            } else if (program_root != drawn.stored_root &&
                       (!drawn.stored_root || program_root->layout_pc_blob.empty() ||
                        program_root->layout_pc_blob != drawn.stored_root->layout_pc_blob)) {
                why = "the root signature set on the list is laid out differently from the one the pipeline was "
                      "stored with";
            } else {
                // The PC root signature the PC pipeline was made with: its own (the program's plus the samplers its
                // code brings), or the program's. Setting one empties the arguments, so they are handed on again.
                void* const needed = drawn.own_root ? static_cast<void*>(drawn.own_root) : program_root->pc;
                if (self->graphics_root_pc.load() != needed) {
                    auto* list = static_cast<ID3D12GraphicsCommandList*>(self->pc);
                    list->SetGraphicsRootSignature(static_cast<ID3D12RootSignature*>(needed));
                    self->graphics_root_pc.store(needed);
                    hand_on_graphics_arguments(self);
                    set_sampler_heap_tables(self);
                    static std::atomic<unsigned long long> times{0};
                    const unsigned long long n = ++times;
                    if ((n & (n - 1)) == 0) {
                        logf("[first way] a draw: the pipeline's PC root signature %p set on the PC list in place of "
                             "%p and %zu remembered argument(s) handed on again (time %llu)\n",
                             needed, program_root->pc, self->graphics_arguments.size(), n);
                    }
                }
                if (self->pipeline_pc.load() != drawn.pc) {
                    static_cast<ID3D12GraphicsCommandList*>(self->pc)->SetPipelineState(drawn.pc);
                    self->pipeline_pc.store(drawn.pc);
                    self->pipeline_set.store(true);
                }
            }
        }
        if (why.empty() && !self->topology_known.load()) {
            why = "a primitive topology the PC list does not have";
        }
        want(from, "8 drawing | %s | %s%s", what,
             why.empty() ? "passed on: a PC pipeline made from the program's finished code" : "held: ", why.c_str());
        first_way::note_held(kept, dispatch, self, why.empty() ? nullptr : why.c_str());
        return why.empty();
    }
    want(from, "8 drawing | %s | %s", what,
         !self->pipeline_set.load()      ? "held: no pipeline state set"
         : !self->topology_known.load() ? "held: a primitive topology the PC list does not have"
                                        : "passed on");
    if (self->pipeline_set.load() && !self->topology_known.load()) {
        const unsigned long long nth = g_draws_with_unknown_topology.fetch_add(1) + 1;
        if ((nth & (nth - 1)) == 0) {
            logf("command list: %s asked while a primitive topology the PC library does not have is set (time "
                 "%llu) - NOT DRAWN\n",
                 what, nth);
        }
        return false;
    }
    if (self->pipeline_set.load()) {
        return true;
    }
    const unsigned long long nth = g_draws_without_pipeline.fetch_add(1) + 1;
    if ((nth & (nth - 1)) == 0) {
        logf("command list: %s asked with no pipeline state set (time %llu) - NOT DRAWN\n", what, nth);
    }
    return false;
}

// ---- rectangles ------------------------------------------------------------------------------------------------
//
// The console draws a rectangle list with an ordinary triangle pipeline: only the topology set at the draw says
// "rectangles", and the graphics chip adds each rectangle's fourth corner (measured: the program sets the triangle
// list, then the rectangle list, and draws; its pipeline describes triangles). The PC's drawing interface has no
// rectangle mode, so the weave gives the same answer in its own words (ExCorvus, 2026-11-28): the draw goes through
// a rectangle pipeline, the same pipeline with a geometry shader that adds the fourth corner
// (dxbc::rectangle_geometry_shader), and the program's pipeline is set back right after it. The rectangle pipeline
// is made from a copy of the stream the pipeline was made from (device slot 86), the first time it is needed.
namespace windows_check {
void stream(const std::vector<std::uint8_t>& copy, HRESULT vkd3d);
}
bool stream_subobject(unsigned type, std::size_t& payload_at, std::size_t& whole);

namespace rectangles {

struct Recipe {
    std::vector<std::uint8_t> stream;  // the PC stream, with its input layout pointing into this recipe
    std::vector<D3D12_INPUT_ELEMENT_DESC> layout;
    std::deque<std::string> names;
    std::shared_ptr<const void> keep;  // the translated vertex shader the stream points at
    const std::uint8_t* vertex = nullptr;
    std::size_t vertex_bytes = 0;
    std::size_t gs_at = 0;  // where the stream's geometry shader subobject's bytecode is (0: none)
};

struct Made {
    ID3D12PipelineState* state = nullptr;
    std::vector<std::uint8_t> shader;
    std::string reason;  // why there is none
};

SRWLOCK g_lock = SRWLOCK_INIT;
std::map<void*, std::shared_ptr<Recipe>> g_recipes;  // by the PC pipeline state
std::map<void*, std::shared_ptr<Made>> g_made;
std::map<void*, std::string> g_not_kept;  // pipelines made at slot 86 whose stream was not kept, and why
void not_kept(void* pc_state, std::string why) {
    AcquireSRWLockExclusive(&g_lock);
    if (g_not_kept.size() < 100000) {
        g_not_kept[pc_state] = std::move(why);
    }
    ReleaseSRWLockExclusive(&g_lock);
}
std::atomic<unsigned long long> g_draws{0}, g_held{0}, g_pipelines{0}, g_refused{0};

// At device slot 86, for a pipeline made: keeps the stream so that its rectangle pipeline can be made later.
// `vertex` is the translated vertex shader the stream points at.
void remember(void* pc_state, const std::vector<std::uint8_t>& stream, std::shared_ptr<const void> keep,
              const std::uint8_t* vertex, std::size_t vertex_bytes) {
    auto recipe = std::make_shared<Recipe>();
    recipe->stream = stream;
    recipe->keep = std::move(keep);
    recipe->vertex = vertex;
    recipe->vertex_bytes = vertex_bytes;
    for (std::size_t at = 0; at + 4 <= recipe->stream.size();) {
        unsigned type = 0;
        std::memcpy(&type, recipe->stream.data() + at, 4);
        std::size_t payload_at = 0, whole = 0;
        if (!stream_subobject(type, payload_at, whole) || at + whole > recipe->stream.size()) {
            return not_kept(pc_state, "its stream could not be walked");
        }
        std::uint8_t* payload = recipe->stream.data() + at + payload_at;
        if (type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_GS) {
            recipe->gs_at = at + payload_at;
        } else if (type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_INPUT_LAYOUT) {
            D3D12_INPUT_LAYOUT_DESC desc;
            std::memcpy(&desc, payload, sizeof(desc));
            if (desc.NumElements && (!desc.pInputElementDescs || desc.NumElements > 64 ||
                                     !can_read(desc.pInputElementDescs, desc.NumElements * sizeof(D3D12_INPUT_ELEMENT_DESC)))) {
                return not_kept(pc_state, "its input layout could not be read");
            }
            recipe->layout.assign(desc.pInputElementDescs, desc.pInputElementDescs + desc.NumElements);
            for (D3D12_INPUT_ELEMENT_DESC& e : recipe->layout) {
                if (!e.SemanticName || !can_read(e.SemanticName, 1)) {
                    return not_kept(pc_state, "a name in its input layout could not be read");
                }
                recipe->names.emplace_back(e.SemanticName);
                e.SemanticName = recipe->names.back().c_str();
            }
            desc.pInputElementDescs = recipe->layout.empty() ? nullptr : recipe->layout.data();
            std::memcpy(payload, &desc, sizeof(desc));
        } else if (type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_STREAM_OUTPUT ||
                   type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VIEW_INSTANCING) {
            // Pointers into the program's description that are not copied: such a pipeline gets no rectangle
            // pipeline (said at its first rectangle draw).
            const std::uint8_t zero[16] = {};
            if (std::memcmp(payload, zero, 16) != 0) {
                return not_kept(pc_state, "it names a stream output or view instancing");
            }
        }
        at += whole;
    }
    AcquireSRWLockExclusive(&g_lock);
    g_recipes[pc_state] = std::move(recipe);
    ReleaseSRWLockExclusive(&g_lock);
}

// The rectangle pipeline of `pc_state`, made on `list`'s device the first time it is asked for.
std::shared_ptr<Made> pipeline_for(void* pc_state, ID3D12GraphicsCommandList* list) {
    AcquireSRWLockExclusive(&g_lock);
    auto made = g_made.find(pc_state);
    if (made != g_made.end()) {
        auto found = made->second;
        ReleaseSRWLockExclusive(&g_lock);
        return found;
    }
    auto recipe_at = g_recipes.find(pc_state);
    std::shared_ptr<Recipe> recipe = recipe_at == g_recipes.end() ? nullptr : recipe_at->second;
    auto why = g_not_kept.find(pc_state);
    const std::string not_kept_reason = why == g_not_kept.end() ? std::string() : why->second;
    ReleaseSRWLockExclusive(&g_lock);

    auto result = std::make_shared<Made>();
    if (!recipe) {
        result->reason = not_kept_reason.empty()
                             ? "its pipeline was not made from a stream of vertex and pixel shaders here (device slot 86)"
                             : "its stream was not kept at device slot 86: " + not_kept_reason;
    } else {
        result->shader = whiwhi::weave::dxbc::rectangle_geometry_shader(recipe->vertex, recipe->vertex_bytes,
                                                                         &result->reason);
    }
    if (!result->shader.empty()) {
        std::vector<std::uint8_t> stream = recipe->stream;
        const D3D12_SHADER_BYTECODE gs{result->shader.data(), result->shader.size()};
        if (recipe->gs_at) {
            std::memcpy(stream.data() + recipe->gs_at, &gs, sizeof(gs));
        } else {
            const std::size_t at = stream.size();
            stream.resize(at + 8 + sizeof(gs), 0);
            const unsigned type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_GS;
            std::memcpy(stream.data() + at, &type, 4);
            std::memcpy(stream.data() + at + 8, &gs, sizeof(gs));
        }
        ID3D12Device2* device = nullptr;
        HRESULT hr = list->GetDevice(__uuidof(ID3D12Device2), reinterpret_cast<void**>(&device));
        if (hr == 0 && device) {
            const D3D12_PIPELINE_STATE_STREAM_DESC desc = {stream.size(), stream.data()};
            hr = device->CreatePipelineState(&desc, __uuidof(ID3D12PipelineState),
                                             reinterpret_cast<void**>(&result->state));
            windows_check::stream(stream, hr);
            device->Release();
        }
        if (hr != 0 || !result->state) {
            char text[96];
            std::snprintf(text, sizeof(text), "the PC device refused the rectangle pipeline (0x%08lx)",
                          static_cast<unsigned long>(hr));
            result->reason = text;
            result->state = nullptr;
        }
    }
    const unsigned long long n = result->state ? ++g_pipelines : ++g_refused;
    if (n <= 4 || (n & (n - 1)) == 0) {
        logf("rectangles: %s for pipeline %p%s%s (%zu-byte geometry shader); %llu made, %llu not so far\n",
             result->state ? "a rectangle pipeline made" : "no rectangle pipeline", pc_state,
             result->reason.empty() ? "" : ": ", result->reason.c_str(), result->shader.size(), g_pipelines.load(),
             g_refused.load());
    }
    AcquireSRWLockExclusive(&g_lock);
    auto [where, inserted] = g_made.emplace(pc_state, result);
    if (!inserted && result->state) {
        result->state->Release();  // another thread made it first
    }
    auto kept = where->second;
    ReleaseSRWLockExclusive(&g_lock);
    return kept;
}

} // namespace rectangles

// How a draw with a kept pipeline acts (measuring run with the first way on; nothing the program gets changes).
// Two things are noted for a few sampled draws: the corners the program hands over, read from its own vertex memory
// in the layout its pipeline names (position, colour, texture coordinate - plain vertex data, not descriptors), and
// the graphics card's own count of what the draw did (the PC's pipeline statistics: vertices in, primitives out of
// the geometry shader, primitives after clipping, pixel shader runs), read back some draws later.
namespace draw_measure {

constexpr unsigned kQueries = 40;
SRWLOCK g_lock = SRWLOCK_INIT;
ID3D12QueryHeap* g_heap = nullptr;
ID3D12Resource* g_readback = nullptr;
bool g_tried = false;
std::atomic<unsigned long long> g_draws{0};
std::atomic<unsigned> g_next{0}, g_reported{0};
struct Sampled {
    unsigned long long draw = 0;
    const void* pipeline = nullptr;
    bool rectangles = false;
    std::atomic<bool> ended{false};
};
Sampled g_sampled[kQueries];

bool on() {
    return measuring() && first_way::on();
}

bool sampled(unsigned long long n) {
    return n <= 8 || (n > 64 && n <= 72) || (n > 256 && n <= 264) || (n > 1024 && n <= 1032) || (n > 3000 && n <= 3008);
}

// The tables of sampled draws, looked at again when their list is closed and when it is submitted: whether a place
// that was empty when the draw was recorded is filled before the graphics card gets the list.
struct Table {
    unsigned long long draw;
    const Wrap* list;
    unsigned long long program;  // the table's first place, as the program sees it
    unsigned index;
    int looked;  // bit 0: at the close, bit 1: at the submission
};
std::vector<Table> g_tables;

void look_again(const Wrap* list, int stage) {
    if (!on()) {
        return;
    }
    std::vector<Table> now;
    AcquireSRWLockExclusive(&g_lock);
    for (std::size_t i = 0; i < g_tables.size();) {
        Table& t = g_tables[i];
        if (t.list == list && !(t.looked & stage)) {
            t.looked |= stage;
            now.push_back(t);
            if (t.looked == 3 || stage == 2) {
                g_tables.erase(g_tables.begin() + static_cast<std::ptrdiff_t>(i));
                continue;
            }
        }
        ++i;
    }
    ReleaseSRWLockExclusive(&g_lock);
    for (const Table& t : now) {
        logf("[draw measure] draw %llu, the same table (root parameter %u) when its list is %s: %s\n", t.draw, t.index,
             stage == 1 ? "closed" : "submitted", writers::table(t.program, 6).c_str());
    }
}

bool ensure(ID3D12GraphicsCommandList* list) {
    AcquireSRWLockExclusive(&g_lock);
    if (!g_tried) {
        g_tried = true;
        ID3D12Device* device = nullptr;
        HRESULT hr = list->GetDevice(__uuidof(ID3D12Device), reinterpret_cast<void**>(&device));
        if (hr == 0 && device) {
            D3D12_QUERY_HEAP_DESC heap{};
            heap.Type = D3D12_QUERY_HEAP_TYPE_PIPELINE_STATISTICS;
            heap.Count = kQueries;
            hr = device->CreateQueryHeap(&heap, __uuidof(ID3D12QueryHeap), reinterpret_cast<void**>(&g_heap));
            if (hr == 0 && g_heap) {
                D3D12_HEAP_PROPERTIES properties{};
                properties.Type = D3D12_HEAP_TYPE_READBACK;
                D3D12_RESOURCE_DESC desc{};
                desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
                desc.Width = kQueries * sizeof(D3D12_QUERY_DATA_PIPELINE_STATISTICS);
                desc.Height = 1;
                desc.DepthOrArraySize = 1;
                desc.MipLevels = 1;
                desc.SampleDesc.Count = 1;
                desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
                hr = device->CreateCommittedResource(&properties, D3D12_HEAP_FLAG_NONE, &desc,
                                                     D3D12_RESOURCE_STATE_COPY_DEST, nullptr, __uuidof(ID3D12Resource),
                                                     reinterpret_cast<void**>(&g_readback));
            }
            device->Release();
        }
        if (hr != 0 || !g_heap || !g_readback) {
            logf("[draw measure] the PC device gave no pipeline statistics (0x%08lx): the draws are not counted\n",
                 static_cast<unsigned long>(hr));
            if (g_heap) {
                g_heap->Release();
                g_heap = nullptr;
            }
        }
    }
    const bool ok = g_heap && g_readback;
    ReleaseSRWLockExclusive(&g_lock);
    return ok;
}

// The corners of the draw, from the first vertex view the program set on the list.
void corners(Wrap* self, unsigned long long n, unsigned count, unsigned start) {
    const unsigned stride = self->vertex_view_stride;
    const unsigned long long address = self->vertex_view_address + static_cast<unsigned long long>(start) * stride;
    if (!self->vertex_view_address || stride < 12 || count == 0 || count > 6 ||
        static_cast<unsigned long long>(start + count) * stride > self->vertex_view_bytes ||
        !can_read(reinterpret_cast<const void*>(address), static_cast<std::size_t>(count) * stride)) {
        logf("[draw measure] draw %llu: its corners cannot be read (view %u bytes at 0x%llx, stride %u; %u vertices from "
             "%u)\n",
             n, self->vertex_view_bytes, self->vertex_view_address, stride, count, start);
        return;
    }
    std::string text;
    for (unsigned i = 0; i < count; ++i) {
        const std::uint8_t* at = reinterpret_cast<const std::uint8_t*>(address) + i * stride;
        float position[3];
        std::memcpy(position, at, 12);
        char piece[200];
        int used = std::snprintf(piece, sizeof(piece), "%s(%g, %g, %g)", i ? "; " : "", position[0], position[1],
                                 position[2]);
        if (stride >= 16) {
            used += std::snprintf(piece + used, sizeof(piece) - used, " colour bytes %u %u %u %u", at[12], at[13], at[14],
                                  at[15]);
        }
        if (stride >= 24) {
            float uv[2];
            std::memcpy(uv, at + 16, 8);
            std::snprintf(piece + used, sizeof(piece) - used, " texture coordinate (%g, %g)", uv[0], uv[1]);
        }
        text += piece;
    }
    logf("[draw measure] draw %llu, the %u corner(s) the program hands over (stride %u; position, then what the "
         "pipeline's layout names after it): %s\n",
         n, count, stride, text.c_str());
}

void report(unsigned long long now) {
    // What the graphics card counted, for sampled draws at least 40 draws old (their lists were submitted long ago).
    AcquireSRWLockExclusive(&g_lock);
    const unsigned have = (std::min)(g_next.load(), kQueries);
    unsigned from = g_reported.load();
    unsigned to = from;
    while (to < have && g_sampled[to].ended.load() && g_sampled[to].draw + 40 <= now) {
        ++to;
    }
    if (to > from && g_readback) {
        const D3D12_RANGE range{from * sizeof(D3D12_QUERY_DATA_PIPELINE_STATISTICS),
                                to * sizeof(D3D12_QUERY_DATA_PIPELINE_STATISTICS)};
        void* mapped = nullptr;
        if (g_readback->Map(0, &range, &mapped) == 0 && mapped) {
            for (unsigned i = from; i < to; ++i) {
                D3D12_QUERY_DATA_PIPELINE_STATISTICS s;
                std::memcpy(&s, static_cast<const std::uint8_t*>(mapped) + i * sizeof(s), sizeof(s));
                logf("[draw measure] draw %llu (pipeline %p%s), counted by the graphics card: vertices in %llu, "
                     "primitives in %llu, vertex shader runs %llu, geometry shader runs %llu, primitives out of it "
                     "%llu, primitives into clipping %llu, primitives after clipping %llu, pixel shader runs %llu\n",
                     g_sampled[i].draw, g_sampled[i].pipeline, g_sampled[i].rectangles ? ", as a rectangle" : "",
                     s.IAVertices, s.IAPrimitives, s.VSInvocations, s.GSInvocations, s.GSPrimitives, s.CInvocations,
                     s.CPrimitives, s.PSInvocations);
            }
            const D3D12_RANGE nothing{0, 0};
            g_readback->Unmap(0, &nothing);
        }
        g_reported.store(to);
    }
    ReleaseSRWLockExclusive(&g_lock);
}

// Before a draw with a kept pipeline: counts it; for a sampled one notes its corners and starts the card's count.
// Returns the query's number, or -1.
int before(Wrap* self, unsigned count, unsigned start) {
    const unsigned long long n = ++g_draws;
    if (g_reported.load() < (std::min)(g_next.load(), kQueries) && (n & 7) == 0) {
        report(n);
    }
    if (!sampled(n)) {
        return -1;
    }
    corners(self, n, count, start);
    // Who wrote the heap places this draw's tables name (writers, above).
    const Wrap* const root = self->graphics_root_wrap.load();
    for (const Wrap::RootArgument& a : self->graphics_arguments) {
        if (a.kind != 0) {
            continue;
        }
        unsigned long long program = 0;
        unsigned type = 0;
        AcquireSRWLockShared(&g_heaps_lock);
        for (const HeapRange& r : g_heaps) {
            if (r.pc_gpu && r.title && a.handle >= r.pc_gpu && a.handle < r.pc_gpu + r.bytes) {
                program = r.title + (a.handle - r.pc_gpu);
                type = r.type;
                break;
            }
        }
        ReleaseSRWLockShared(&g_heaps_lock);
        const unsigned places = root && a.index < root->layout_places.size() ? root->layout_places[a.index] : 0;
        logf("[draw measure] draw %llu, the table at root parameter %u (%u place(s) by the program's root signature, in "
             "a heap of type %u): %s\n",
             n, a.index, places, type,
             program ? writers::table(program, 6).c_str() : "its handle is in no heap shaders see");
        if (program) {
            AcquireSRWLockExclusive(&g_lock);
            if (g_tables.size() < 256) {
                g_tables.push_back(Table{n, self, program, a.index, 0});
            }
            ReleaseSRWLockExclusive(&g_lock);
        }
    }
    auto* list = static_cast<ID3D12GraphicsCommandList*>(self->pc);
    if (!ensure(list)) {
        return -1;
    }
    const unsigned index = g_next.fetch_add(1);
    if (index >= kQueries) {
        return -1;
    }
    g_sampled[index].draw = n;
    g_sampled[index].pipeline = self->kept_pipeline.load();
    g_sampled[index].rectangles = self->rectangles.load();
    list->BeginQuery(g_heap, D3D12_QUERY_TYPE_PIPELINE_STATISTICS, index);
    return static_cast<int>(index);
}

void after(Wrap* self, int index) {
    auto* list = static_cast<ID3D12GraphicsCommandList*>(self->pc);
    list->EndQuery(g_heap, D3D12_QUERY_TYPE_PIPELINE_STATISTICS, static_cast<UINT>(index));
    list->ResolveQueryData(g_heap, D3D12_QUERY_TYPE_PIPELINE_STATISTICS, static_cast<UINT>(index), 1, g_readback,
                           index * sizeof(D3D12_QUERY_DATA_PIPELINE_STATISTICS));
    g_sampled[index].ended.store(true);
}

struct Scope {
    Wrap* self;
    int index;
    ~Scope() {
        if (index >= 0) {
            after(self, index);
        }
    }
};

}  // namespace draw_measure

// List slots 12, 13 and 14 (DrawInstanced, DrawIndexedInstanced, Dispatch; all arguments are plain numbers).
template <int Slot>
void __stdcall w_list_draw(Wrap* self, void* a1, void* a2, void* a3, void* a4, void* a5) {
    trail::note("list %p slot %d, %s: %llu %llu %llu %llu %llu", static_cast<void*>(self), Slot,
                Slot == 14 ? "a dispatch" : Slot == 13 ? "an indexed draw" : "a draw",
                reinterpret_cast<unsigned long long>(a1), reinterpret_cast<unsigned long long>(a2),
                reinterpret_cast<unsigned long long>(a3), reinterpret_cast<unsigned long long>(a4),
                reinterpret_cast<unsigned long long>(a5));
    const bool ready = pipeline_ready(self, Slot == 14 ? "a dispatch" : Slot == 13 ? "an indexed draw" : "a draw",
                                      _ReturnAddress());
    if (Slot == 14) {
        frame_jobs::note(self, self->program_compute.load(), ready, false, reinterpret_cast<unsigned long long>(a1),
                         reinterpret_cast<unsigned long long>(a2), reinterpret_cast<unsigned long long>(a3));
    } else {
        fold::draw(self, Slot, reinterpret_cast<unsigned long long>(a1), reinterpret_cast<unsigned long long>(a2),
                   reinterpret_cast<unsigned long long>(a3));
    }
    if (!ready) {
        if (measuring()) {
            ++(Slot == 14 ? rhythm::dispatches_held : rhythm::draws_held);
        }
        return;
    }
    if (measuring()) {
        ++(Slot == 14 ? rhythm::dispatches_done : rhythm::draws_done);
    }
    using Fn = void(__stdcall*)(void*, void*, void*, void*, void*, void*);
    draw_measure::Scope counted{self, -1};
    if (Slot == 12 && self->kept_pipeline.load() && draw_measure::on()) {
        counted.index = draw_measure::before(self, static_cast<unsigned>(reinterpret_cast<unsigned long long>(a1)),
                                             static_cast<unsigned>(reinterpret_cast<unsigned long long>(a3)));
    }
    if (Slot != 14 && self->rectangles.load()) {
        auto* list = static_cast<ID3D12GraphicsCommandList*>(self->pc);
        void* const program_pipeline = self->pipeline_pc.load();
        const auto made = rectangles::pipeline_for(program_pipeline, list);
        want(_ReturnAddress(), "8 drawing | rectangles | %s%s",
             made->state ? "drawn through the rectangle pipeline (the fourth corner added)" : "held: ",
             made->state ? "" : made->reason.c_str());
        if (!made->state) {
            ++rectangles::g_held;
            return;
        }
        list->SetPipelineState(made->state);
        reinterpret_cast<Fn>(reinterpret_cast<void***>(self->pc)[0][Slot])(self->pc, a1, a2, a3, a4, a5);
        list->SetPipelineState(static_cast<ID3D12PipelineState*>(program_pipeline));
        const unsigned long long n = ++rectangles::g_draws;
        look::report(self, n);
        if ((n & (n - 1)) == 0) {
            logf("rectangles: draw %llu (%s, %llu and %llu as numbers) through the rectangle pipeline\n", n,
                 Slot == 13 ? "indexed" : "plain", reinterpret_cast<unsigned long long>(a1),
                 reinterpret_cast<unsigned long long>(a2));
        }
        return;
    }
    reinterpret_cast<Fn>(reinterpret_cast<void***>(self->pc)[0][Slot])(self->pc, a1, a2, a3, a4, a5);
}

// Console list slot 80: a dispatch in the Windows console's form (groups across, down, deep; then the chip's own
// switches for how the work starts). Read in the installation's XboxBvhBuilder.dll (fn +0x1483d, FINDINGS 2026-12-02
// "slot 80 read"): with room in the list's own memory the library writes the same dispatch as a hardware record
// (0x4003cc00, the groups, the switches 0x8020); the weave keeps that room at zero, so the library sends it here.
// Until 2026-12-02 it was answered "not provided yet, not implemented" and the work never ran; in the starts of 02:21,
// 03:44 and 03:56 the device was lost right after it. Carried out as the program's other dispatches are (list slot
// 14, Dispatch): on the PC list with the calculating shader set before it, held like any other where that shader was
// handed back (ExCorvus: "build that yes"). The switches are written down, not carried: the PC list starts a dispatch
// its own way.
void __stdcall w_list_console_dispatch(Wrap* self, void* across, void* down, void* deep, void* switches, void* a5,
                                       void* a6) {
    static std::atomic<int> shown{0};
    const auto groups = [](void* v) {
        return reinterpret_cast<void*>(static_cast<unsigned long long>(
            static_cast<unsigned int>(reinterpret_cast<unsigned long long>(v))));
    };
    if (shown.fetch_add(1) < 8) {
        logf("command list slot 80: a dispatch in the Windows console's form, %u x %u x %u groups, the chip's switches "
             "0x%x (arguments 5 and 6: %p %p; returns to %p) - carried out as a dispatch on the PC list\n",
             static_cast<unsigned int>(reinterpret_cast<unsigned long long>(across)),
             static_cast<unsigned int>(reinterpret_cast<unsigned long long>(down)),
             static_cast<unsigned int>(reinterpret_cast<unsigned long long>(deep)),
             static_cast<unsigned int>(reinterpret_cast<unsigned long long>(switches)), a5, a6, _ReturnAddress());
    }
    w_list_draw<14>(self, groups(across), groups(down), groups(deep), nullptr, nullptr);
}

// Console list slot 48 (answered always since 2026-12-01, before only with the first way on; old map: the public
// IASetVertexBuffers, four slots lower in the public order): (first slot, count, views). Measured at the program's calls (run 2026-11-29
// 05:43): a view is the public 16-byte one - the address of the vertices in the program's memory, their size in
// bytes, the stride. The PC answer is the one buffer views already get (device slot 70): the memory at that address
// is opened on the PC device as it is, nothing copied, and the PC list is told the PC's address of the same bytes.
ID3D12Resource* view_buffer(Wrap* device, unsigned long long address, unsigned long long bytes,
                            unsigned long long& delta, HRESULT& hr);

// For the measuring note on a new part of the program's memory opened on the PC device (span_heap): which of the
// program's calls is running on this thread, and where that call returns to. Set at the four calls that can open
// such a part (device slots 133, 70 and 17, command list slot 48), in measuring runs only.
namespace span_asker {
struct Tag {
    const char* entry = nullptr;
    void* returns_to = nullptr;
};
thread_local Tag t_tag;
struct Scope {
    bool set = false;
    Scope(const char* entry, void* returns_to) {
        if (measuring() && !t_tag.entry) {
            t_tag = Tag{entry, returns_to};
            set = true;
        }
    }
    ~Scope() {
        if (set) {
            t_tag = Tag{};
        }
    }
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;
};
}  // namespace span_asker

void __stdcall w_list_vertex_buffers(Wrap* self, unsigned int first, unsigned int count, const void* views) {
    const span_asker::Scope asker("command list slot 48", _ReturnAddress());
    static std::atomic<int> refused{0};
    static std::atomic<unsigned long long> answered{0};
    struct View {
        unsigned long long address;
        unsigned bytes;
        unsigned stride;
    };
    D3D12_VERTEX_BUFFER_VIEW pc[32] = {};
    std::string why;
    View shown{};
    if (first >= 32 || count == 0 || count > 32 - first || !can_read(views, count * sizeof(View))) {
        why = "not a first slot, a count and views that can be read";
    }
    for (unsigned i = 0; why.empty() && i < count; ++i) {
        View v;
        std::memcpy(&v, static_cast<const std::uint8_t*>(views) + i * sizeof(View), sizeof(v));
        if (i == 0) {
            shown = v;
        }
        if (!v.address || !v.bytes) {
            continue;  // an empty view: nothing at this slot
        }
        unsigned long long delta = 0;
        HRESULT hr = 0;
        ID3D12Resource* buffer = g_device ? view_buffer(g_device, v.address, v.bytes, delta, hr) : nullptr;
        if (!buffer) {
            char text[160];
            std::snprintf(text, sizeof(text), "the memory of view %u (%u bytes at 0x%llx) could not be opened on the PC "
                                              "device (0x%08lx)",
                          i, v.bytes, v.address, static_cast<unsigned long>(hr));
            why = text;
            break;
        }
        pc[i].BufferLocation = buffer->GetGPUVirtualAddress() + delta;
        pc[i].SizeInBytes = v.bytes;
        pc[i].StrideInBytes = v.stride;
    }
    trail::note("list %p slot 48, vertex buffers: first %u, count %u, the first view %u bytes at 0x%llx, stride %u%s%s",
                static_cast<void*>(self), first, count, shown.bytes, shown.address, shown.stride,
                why.empty() ? "" : " - NOT passed on: ", why.c_str());
    want(_ReturnAddress(), "8 recording | list slot 48, vertex buffers | %s%s",
         why.empty() ? "the program's memory opened as it is, set on the PC list" : "not passed on: ", why.c_str());
    if (!why.empty()) {
        self->vertex_buffers.store(false);
        if (few(refused, 8)) {
            logf("command list slot 48: (first %u, count %u, views %p) - %s; not passed on, draws that need vertex "
                 "buffers are held\n",
                 first, count, views, why.c_str());
        }
        return;
    }
    static_cast<ID3D12GraphicsCommandList*>(self->pc)->IASetVertexBuffers(first, count, pc);
    self->vertex_buffers.store(true);
    if (first == 0) {
        self->vertex_view_address = shown.address;
        self->vertex_view_bytes = shown.bytes;
        self->vertex_view_stride = shown.stride;
    }
    const unsigned long long n = ++answered;
    if (n <= 3 || (n & (n - 1)) == 0) {
        logf("command list slot 48: vertex buffers set on the PC list (time %llu): first %u, count %u; the first view "
             "is %u bytes at 0x%llx of the program's memory, stride %u, opened as it is\n",
             n, first, count, shown.bytes, shown.address, shown.stride);
    }
}

// ---- command signatures and indirect execution ----------------------------------------------------------------
//
// Device slot 41, CreateCommandSignature(description, root signature, identifier, out); the description is the
// public one (measured at the image's five calls: stride, argument count, argument list, node mask). The image
// creates five: draw (stride 16), indexed draw (20), an argument type 105 (stride 12), dispatch (12) and mesh
// dispatch (12). Type 105 is not a type the PC library has, and what it draws is not known.
//
// A signature the PC device can make is a real PC signature. One with a type it does not have is kept here as
// its description only, with no PC object behind it: the image's start-up requires all five to exist, and a
// signature is a description, not work. The work is the execution, and that is where it is refused: executing
// such a signature draws nothing and says so (counted, first use logged with its arguments).
struct ConsoleSignature {
    unsigned stride = 0;
    std::vector<unsigned> types;
    std::atomic<unsigned long long> executions{0};
};
SRWLOCK g_signatures_lock = SRWLOCK_INIT;
std::map<const Wrap*, std::unique_ptr<ConsoleSignature>> g_console_signatures;

constexpr unsigned kLastPcIndirectType = 11;  // D3D12_INDIRECT_ARGUMENT_TYPE_INCREMENTING_CONSTANT

Wrap* wrap_object(void* pc, int kind_id, const char* kind, int forward_last, const std::map<int, void*>& overrides);
HRESULT __stdcall w_get_device(Wrap*, const GUID*, void** out, void*, void*, void*, void*, void*, void*);
Wrap* wrap_kind(void* pc, int kind);

HRESULT __stdcall w_device_slot41(Wrap* self, const D3D12_COMMAND_SIGNATURE_DESC* desc, void* root_signature,
                                  const GUID*, void** out, void*, void*, void*, void*) {
    if (!desc || !out) {
        return 0x80004003L;  // E_POINTER
    }
    *out = nullptr;
    unsigned unknown_type = 0;
    bool has_unknown = false;
    for (unsigned i = 0; desc->pArgumentDescs && i < desc->NumArgumentDescs; ++i) {
        const unsigned type = static_cast<unsigned>(desc->pArgumentDescs[i].Type);
        if (type > kLastPcIndirectType) {
            has_unknown = true;
            unknown_type = type;
        }
    }
    if (!has_unknown) {
        ID3D12CommandSignature* signature = nullptr;
        const HRESULT hr = static_cast<ID3D12Device*>(self->pc)->CreateCommandSignature(
            desc, static_cast<ID3D12RootSignature*>(to_pc(root_signature)), __uuidof(ID3D12CommandSignature),
            reinterpret_cast<void**>(&signature));
        if (hr != 0 || !signature) {
            logf("device slot 41: the PC device could not create the command signature (stride %u, %u arguments, "
                 "first type %u): 0x%lx\n",
                 desc->ByteStride, desc->NumArgumentDescs,
                 desc->NumArgumentDescs && desc->pArgumentDescs ? static_cast<unsigned>(desc->pArgumentDescs[0].Type) : 0u,
                 static_cast<unsigned long>(hr));
            return hr ? hr : static_cast<HRESULT>(0x80004005L);
        }
        *out = wrap_kind(signature, kCommandSignature);
        logf("device slot 41: a real PC command signature (stride %u, %u arguments, first type %u) was created and "
             "wrapped\n",
             desc->ByteStride, desc->NumArgumentDescs,
             desc->NumArgumentDescs && desc->pArgumentDescs ? static_cast<unsigned>(desc->pArgumentDescs[0].Type) : 0u);
        return 0;
    }
    auto kept = std::make_unique<ConsoleSignature>();
    kept->stride = desc->ByteStride;
    for (unsigned i = 0; i < desc->NumArgumentDescs; ++i) {
        kept->types.push_back(static_cast<unsigned>(desc->pArgumentDescs[i].Type));
    }
    // No PC object behind it: no slot is forwarded, and every one of its own methods says "not provided".
    Wrap* wrapped = wrap_object(nullptr, kCommandSignature, "command signature (description only)", 2,
                                {{7, reinterpret_cast<void*>(&w_get_device)}});
    AcquireSRWLockExclusive(&g_signatures_lock);
    g_console_signatures[wrapped] = std::move(kept);
    ReleaseSRWLockExclusive(&g_signatures_lock);
    *out = wrapped;
    logf("device slot 41: command signature with argument type %u (stride %u, %u arguments) - a type the PC device "
         "does not have. Kept as a description only: executing it draws nothing until the type is understood, and "
         "says so\n",
         unknown_type, desc->ByteStride, desc->NumArgumentDescs);
    return 0;
}

void forget_console_signature(const Wrap* signature) {
    AcquireSRWLockExclusive(&g_signatures_lock);
    g_console_signatures.erase(signature);
    ReleaseSRWLockExclusive(&g_signatures_lock);
}

// The distance to add to an offset the image names inside a buffer (see Wrap::placed_delta); 0 for anything
// that is not a buffer placed over the image's memory.
unsigned long long placed_delta_of(void* resource) {
    return is_wrap(resource) ? static_cast<Wrap*>(resource)->placed_delta : 0;
}

// List slot 15, CopyBufferRegion (destination, offset, source, offset, bytes): the public argument list, which
// the image's calls have (measured). Offsets are moved for buffers that start before the image's address.
void __stdcall w_list_copy_buffer(Wrap* self, void* destination, unsigned long long destination_offset,
                                  void* source, unsigned long long source_offset, unsigned long long bytes) {
    trail::note("list %p slot 15, buffer copy of %llu bytes", static_cast<void*>(self), bytes);
    if (!is_wrap(destination) || !is_wrap(source)) {
        logf("command list: buffer copy between %p and %p - not both objects of this library; nothing done\n",
             destination, source);
        return;
    }
    static_cast<ID3D12GraphicsCommandList*>(self->pc)->CopyBufferRegion(
        static_cast<ID3D12Resource*>(to_pc(destination)), destination_offset + placed_delta_of(destination),
        static_cast<ID3D12Resource*>(to_pc(source)), source_offset + placed_delta_of(source), bytes);
    fsr_shader::heard_content_copy(_ReturnAddress(), "a buffer copy", to_pc(destination), destination_offset,
                                   to_pc(source), source_offset, bytes);
}

// List slot 61: the arguments of ExecuteIndirect (signature, maximum count, argument buffer, offset, count
// buffer, offset), measured at two calls of the image (+0x248cdef, +0x9444x). The PC list has it at slot 59.
void __stdcall w_list_execute_indirect(Wrap* self, void* signature, unsigned int max_count, void* arguments,
                                       unsigned long long arguments_offset, void* count_buffer,
                                       unsigned long long count_offset) {
    trail::note("list %p slot 61, indirect execution: signature %p, at most %u", static_cast<void*>(self), signature,
                max_count);
    AcquireSRWLockShared(&g_signatures_lock);
    const auto found = g_console_signatures.find(static_cast<const Wrap*>(signature));
    ConsoleSignature* console = found == g_console_signatures.end() ? nullptr : found->second.get();
    const unsigned long long nth = console ? console->executions.fetch_add(1) : 0;
    const unsigned type = console && !console->types.empty() ? console->types[0] : 0;
    ReleaseSRWLockShared(&g_signatures_lock);
    if (console) {
        if (nth == 0 || (nth & (nth - 1)) == 0) {  // the first, then every power of two
            logf("command list: indirect execution with argument type %u asked (time %llu; maximum count %u, "
                 "argument buffer %p at offset %llu, count buffer %p) - NOT DRAWN, the type is not understood\n",
                 type, nth + 1, max_count, arguments, arguments_offset, count_buffer);
        }
        return;
    }
    if (kind_of(signature) != kCommandSignature || kind_of(arguments) != kResource ||
        (count_buffer && kind_of(count_buffer) != kResource)) {
        static std::atomic<int> refused{0};
        if (few(refused)) {
            logf("command list slot 61: (signature %p, argument buffer %p, count buffer %p) are not objects of this "
                 "library - not passed on\n",
                 signature, arguments, count_buffer);
        }
        return;
    }
    const bool ready = pipeline_ready(self, "an indirect execution", _ReturnAddress());
    frame_jobs::note(self, self->program_compute.load(), ready, true, 0, 0, 0);
    if (!ready) {
        return;
    }
    if (self->rectangles.load()) {
        // Not yet answered: the rectangle pipeline is set around plain and indexed draws only.
        want(_ReturnAddress(), "8 drawing | rectangles | held: an indirect execution while the rectangle list is set");
        ++rectangles::g_held;
        return;
    }
    static_cast<ID3D12GraphicsCommandList*>(self->pc)->ExecuteIndirect(
        static_cast<ID3D12CommandSignature*>(to_pc(signature)), max_count,
        static_cast<ID3D12Resource*>(to_pc(arguments)), arguments_offset + placed_delta_of(arguments),
        static_cast<ID3D12Resource*>(to_pc(count_buffer)), count_offset + placed_delta_of(count_buffer));
}

// Queue slot 18: (queue, address of a 64-bit number), result checked as a success code (measured, +0x24841a6;
// the image turns the number into a floating-point factor). Answered with the PC queue's timestamp frequency.
HRESULT __stdcall w_queue_timestamp_frequency(Wrap* self, unsigned long long* frequency) {
    if (!frequency) {
        return 0x80004003L;
    }
    const HRESULT hr = static_cast<ID3D12CommandQueue*>(self->pc)->GetTimestampFrequency(frequency);
    static std::once_flag once;
    std::call_once(once, [hr, frequency] {
        logf("queue slot 18: timestamp frequency asked - the PC queue answered 0x%lx, %llu ticks per second\n",
             static_cast<unsigned long>(hr), *frequency);
    });
    return hr;
}

// Command allocator slot 9 (console-only): measured at the image's call (+0x1884fe): (allocator, a function of
// the image, the image's rendering context); the result is not looked at. The function named (+0x555df10) takes
// a byte count and an alignment, cuts that much out of the context's frame memory and returns it: on the console
// the allocator gets its memory from the image through it.
// The commands themselves arrive as method calls and are recorded by the PC list in the PC device's own memory. What
// the allocator's memory is still asked for is the lists' upload memory (command list slot 148): the function and
// its context are kept on the allocator for it.
HRESULT __stdcall w_allocator_memory_function(Wrap* self, void* function, void* context) {
    self->memory_function.store(function);
    self->memory_context.store(context);
    static std::once_flag once;
    std::call_once(once, [function, context] {
        logf("command allocator slot 9: the image names its function %p (context %p) for the allocator's memory - "
             "kept on the allocator: the lists' upload memory (slot 148) is cut out of the program's memory through "
             "it\n",
             function, context);
    });
    return 0;
}

// Command list slot 148 (console-only): upload memory. Read in the installation's XboxBvhBuilder.dll, which calls it
// in four places (+0x114a2, +0x14af1, +0x1ce97, +0x20ec9): (list, a byte count, an alignment of 8 or 16); the result
// is a pointer, checked against 0 (the library has its own way for 0). The library writes its records through the
// pointer and then names the same number to the list as a graphics address (slot 43): on the Windows console the
// processor's pointer and the graphics card's address are one. The memory is the allocator's, and the console
// allocator's memory comes from the program, through the function it named on the allocator (slot 9). The function
// (read in the program file at +0x555df10) takes the byte count as its fourth argument, the alignment as its fifth
// (below 16 the power of two, from 16 on the bytes themselves) and its context as its seventh; it cuts the piece out
// of the context's frame memory (+0x4d9f450), holds the page it lies on and lets go of the one it handed out before.
// Its other arguments it does not read. So the answer is the program's own memory, cut by the program's own function,
// kept alive by the program's own frame.
// Command list slots 132 and 131 (console-only), measured at the program's one call of each (+0x2478b9e and
// +0x2478bbf), right after it makes its first frame list (device slot 73): slot 132 with (0x700000, 0, 0,
// 0xffffffffff00), slot 131 with (0xc3c0, 0x80020000, 0, 0xffffffffff00). The program does not look at what comes
// back. Read as the sizes it names for the list's own memory (not proven: only the program's side can be read). A PC
// list keeps its own memory and has no such call, and the weave keeps a list's own room at zero so that every command
// comes as a call; so nothing is handed on. The answer is "taken": what was named is kept on the list and written.
template <int Slot>
HRESULT __stdcall w_list_own_memory(Wrap* self, unsigned bytes, unsigned number, unsigned third,
                                    unsigned long long mask) {
    static std::atomic<int> shown{0};
    trail::note("list %p slot %d, the list's own memory: %u bytes, 0x%x, %u, mask 0x%llx", static_cast<void*>(self),
                Slot, bytes, number, third, mask);
    if (Slot == 132) {
        self->own_memory_132.store(bytes);
    } else {
        self->own_memory_131.store(bytes);
        self->own_memory_131_number.store(number);
    }
    if (few(shown)) {
        logf("command list slot %d: the program names the list's own memory (%u bytes, 0x%x, %u, mask 0x%llx; returns "
             "to %p) - taken and kept on the list; the PC list keeps its own memory, nothing is handed on\n",
             Slot, bytes, number, third, mask, _ReturnAddress());
    }
    return 0;
}

void* __stdcall w_list_upload_memory(Wrap* self, unsigned bytes, unsigned alignment) {
    static std::atomic<int> shown{0}, missing{0};
    Wrap* allocator = self->list_allocator.load();
    void* function = allocator ? allocator->memory_function.load() : nullptr;
    if (!function) {
        if (missing.fetch_add(1) < 6) {
            logf("command list slot 148: upload memory of %u bytes (alignment %u) asked of list %p, whose allocator %p "
                 "has no function of the program's named for its memory: not yet - answered 0\n",
                 bytes, alignment, static_cast<void*>(self), static_cast<void*>(allocator));
        }
        return nullptr;
    }
    unsigned long long aligned_as = alignment;
    if (alignment < 16) {
        aligned_as = 0;
        while (alignment > 1 && (1u << aligned_as) < alignment) {
            ++aligned_as;
        }
    }
    using Fn = void*(__fastcall*)(void*, void*, void*, unsigned long long, unsigned long long, void*, void*);
    void* memory = reinterpret_cast<Fn>(function)(nullptr, nullptr, nullptr, bytes, aligned_as, nullptr,
                                                  allocator->memory_context.load());
    if (shown.fetch_add(1) < 8 || (!memory && missing.fetch_add(1) < 6)) {
        logf("command list slot 148: upload memory of %u bytes (alignment %u) for list %p - cut by the program's own "
             "function %p out of its frame memory: %p\n",
             bytes, alignment, static_cast<void*>(self), function, memory);
    }
    return memory;
}

// Command list slot 139 (console-only): measured at the image's one call (+0x2474cce): (list, command allocator,
// 0, 0), a negative result stops the image. The image calls it when it hands a list to a thread for recording,
// after the list was closed at creation, and never calls the public Reset (slot 10): this is how a console list
// starts recording with an allocator. Answered with the PC list's Reset(allocator, no pipeline state). A third
// or fourth argument other than 0 has not been seen and is refused.
//
// Not done yet: the image never resets its allocators (their memory comes from its own frame memory, see slot 9
// above), while a PC allocator keeps growing until it is reset - and may only be reset when the device has
// finished the lists recorded with it. Until the weave resets PC allocators at the right moments, the PC
// device's command memory grows for as long as the image runs.
HRESULT __stdcall w_list_begin(Wrap* self, void* allocator, void* third, void* fourth) {
    static std::atomic<int> shown{0}, restarted{0};
    trail::note("list %p slot 139, starts recording", static_cast<void*>(self));
    if (third || fourth || kind_of(allocator) != kAllocator) {
        logf("command list slot 139: (allocator %p, %p, %p) - not the call that was measured; answered not "
             "implemented\n",
             allocator, third, fourth);
        return 0x80004001L;
    }
    auto* list = static_cast<ID3D12GraphicsCommandList*>(self->pc);
    if (self->recording.exchange(false)) {
        // The image starts the list again without having submitted what it recorded. A PC list has to be closed
        // before it can start again; what it had recorded is then never carried out, and that is said.
        const HRESULT closed = list->Close();
        if (few(restarted, 8)) {
            logf("command list slot 139: list %p is started again while still recording - closed on the PC first "
                 "(0x%lx); what it had recorded was not submitted and is not carried out\n",
                 static_cast<void*>(self), static_cast<unsigned long>(closed));
        }
    }
    const HRESULT hr = list->Reset(static_cast<ID3D12CommandAllocator*>(to_pc(allocator)), nullptr);
    if (hr == 0) {
        self->list_allocator.store(static_cast<Wrap*>(allocator));
        self->recording.store(true);
        self->compute_root.store(false);
        self->graphics_root.store(false);
        self->pipeline_set.store(false);
        self->sampler_heap_gpu.store(0);
        self->graphics_heap_parameter.store(UINT_MAX);
        self->compute_heap_parameter.store(UINT_MAX);
        self->pipeline_pc.store(nullptr);
        self->kept_pipeline.store(nullptr);
        self->unchanged_set.store(false);
        self->rectangles.store(false);
        self->graphics_root_wrap.store(nullptr);
        self->graphics_root_pc.store(nullptr);
        self->vertex_buffers.store(false);
        self->graphics_arguments.clear();
        self->look_target_count = 0;
        self->look_depth = 0;
        self->look_arguments.clear();
    }
    const int n = shown.fetch_add(1);
    if (hr != 0 || n < 3) {
        logf("command list slot 139: list %p starts recording with allocator %p - the PC list's Reset answered "
             "0x%lx\n",
             static_cast<void*>(self), allocator, static_cast<unsigned long>(hr));
    }
    return hr;
}

// List slot 9, Close (no arguments, result checked; in the part of the order shared with the public list).
HRESULT __stdcall w_list_close(Wrap* self) {
    trail::note("list %p slot 9, closed", static_cast<void*>(self));
    draw_measure::look_again(self, 1);
    const HRESULT hr = static_cast<ID3D12GraphicsCommandList*>(self->pc)->Close();
    if (hr == 0) {
        self->recording.store(false);
    } else {
        static std::atomic<int> refused{0};
        if (few(refused)) {
            logf("command list slot 9: the PC list's Close answered 0x%lx\n", static_cast<unsigned long>(hr));
        }
    }
    return hr;
}

// ---- fences ---------------------------------------------------------------------------------------------------
//
// Fence slot 12 (console-only), measured at the image's one call (+0x4fb0aec): called with the fence alone, and
// the result is used as the ADDRESS of a 64-bit number. The image then reads that number again and again without
// calling anything: it waits for a write to the address with the processor's monitor and wait instructions and
// sleeps between looks, until the number has reached the value it wants (all ones means the device is lost). So
// it is the fence's completed value, kept somewhere the image can watch, and it has to change by itself.
//
// The number lives in the fence's wrapper. It is brought up to date from the PC fence when the address is asked,
// and each time the PC device reaches a value the image asked the queue to signal (queue slot 16): the PC fence
// is asked to set an event at that value, and a thread-pool wait on the event copies the PC fence's completed
// value into the number. A fence signalled some other way is not followed; no such call has been seen.
//
// The console fence's other methods are not measured (it has at least 13, the public fence 11), so none of them
// is passed on by the public order.
SRWLOCK g_fence_refresh_lock = SRWLOCK_INIT;

void refresh_fence(Wrap* fence) {
    AcquireSRWLockExclusive(&g_fence_refresh_lock);
    const unsigned long long value = static_cast<ID3D12Fence*>(fence->pc)->GetCompletedValue();
    _InterlockedExchange64(&fence->live_value, static_cast<long long>(value));
    ReleaseSRWLockExclusive(&g_fence_refresh_lock);
}

struct FenceWatch {
    Wrap* fence;
    HANDLE event;
};

void CALLBACK fence_reached(PTP_CALLBACK_INSTANCE, void* context, PTP_WAIT wait, TP_WAIT_RESULT) {
    FenceWatch* watch = static_cast<FenceWatch*>(context);
    refresh_fence(watch->fence);
    CloseHandle(watch->event);
    CloseThreadpoolWait(wait);
    w_release(watch->fence);
    delete watch;
}

// The PC device was asked to signal `value` on the fence: bring the number up to date when it gets there.
void watch_fence(Wrap* fence, unsigned long long value) {
    const HANDLE event = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    FenceWatch* watch = new FenceWatch{fence, event};
    const PTP_WAIT wait = event ? CreateThreadpoolWait(&fence_reached, watch, nullptr) : nullptr;
    if (!wait) {
        logf("fence %p: no wait could be set up (error %lu); its number is only brought up to date when asked\n",
             static_cast<void*>(fence), GetLastError());
        if (event) {
            CloseHandle(event);
        }
        delete watch;
        return;
    }
    fence->refs.fetch_add(1);  // given back in fence_reached
    SetThreadpoolWait(wait, event, nullptr);
    const HRESULT hr = static_cast<ID3D12Fence*>(fence->pc)->SetEventOnCompletion(value, event);
    if (hr != 0) {
        logf("fence %p: the PC fence refused to set an event at value %llu (0x%lx)\n", static_cast<void*>(fence),
             value, static_cast<unsigned long>(hr));
        SetEvent(event);  // the wait then brings the number up to date once and cleans up
    }
}

// Fence slot 8: called with the fence alone, the result compared with all ones (device lost) and returned
// (measured, +0x4dad098) - the public GetCompletedValue, at the public slot.
long long __stdcall w_fence_completed_value(Wrap* self) {
    refresh_fence(self);
    return self->live_value;
}

long long* __stdcall w_fence_value_address(Wrap* self) {
    refresh_fence(self);
    static std::atomic<int> shown{0};
    if (few(shown, 3)) {
        logf("fence slot 12: fence %p asked for the address of its completed value - %p, holding %lld now\n",
             static_cast<void*>(self), static_cast<void*>(const_cast<long long*>(&self->live_value)),
             self->live_value);
    }
    return const_cast<long long*>(&self->live_value);
}

// Queue slot 16: (queue, fence, value), result checked (measured, +0x2482608) - the arguments of the public
// Signal, which the public queue has at slot 14.
HRESULT __stdcall w_queue_signal(Wrap* self, void* fence, unsigned long long value) {
    static std::atomic<int> shown{0};
    if (kind_of(fence) != kFence) {
        logf("queue slot 16: %p is not a fence of this library; answered invalid argument\n", fence);
        return 0x80070057L;  // E_INVALIDARG
    }
    Wrap* f = static_cast<Wrap*>(fence);
    const HRESULT hr =
        static_cast<ID3D12CommandQueue*>(self->pc)->Signal(static_cast<ID3D12Fence*>(f->pc), value);
    if (hr == 0) {
        watch_fence(f, value);
    }
    if (hr != 0 || few(shown, 3)) {
        logf("queue slot 16: fence %p to be signalled with %llu - the PC queue answered 0x%lx\n", fence, value,
             static_cast<unsigned long>(hr));
    }
    return hr;
}

// Queue slot 35 (console-only), measured at the image's call (+0x2482689): (queue, count, array of command
// lists, the frame token the frame clock handed out, a 32-bit 0); the result is not looked at. It is how the
// image submits lists: the public ExecuteCommandLists is never called.
//
// Answered with the PC queue's ExecuteCommandLists. Two differences from the console are handled here:
//  - The image never closes a list after recording (its one Close is at creation, and a list starts recording
//    again through slot 139), while the PC queue only takes closed lists and treats a recording one as a fatal
//    error of the whole device. So a list that is still recording is closed on the PC here, at submission.
//  - The frame token is not something a PC queue takes. It is shown in the log and not used.
// Before the program's lists, the textures the weave filled from the program's memory and whose bytes the program
// changed since are copied onto the card again (file_textures::before_execute, the follow).
// The last argument is 0 where the image submits its frame lists (+0x2482689) and 3 where its present function
// submits the lists its threads recorded, up to 256 at a time (+0x24821dd). What the number tells the console
// is not known; both calls are submissions and both are carried out the same way, and the number is shown in
// the log. Any other number is refused.
HRESULT __stdcall w_queue_submit(Wrap* self, unsigned int count, void* const* lists, unsigned long long token,
                                 unsigned int last) {
    rhythm::note_submit(count);
    static std::atomic<int> shown{0}, refused{0}, closed_shown{0}, shown3{0};
    bool ok = (last == 0 || last == 3) && count >= 1 && count <= 256 && can_read(lists, count * sizeof(void*));
    for (unsigned int i = 0; ok && i < count; ++i) {
        ok = kind_of(lists[i]) == kList;
    }
    if (!ok) {
        if (few(refused, 8)) {
            logf("queue slot 35: (count %u, lists %p, token %llu, last argument %u) is not the submission that was "
                 "measured - nothing submitted, answered not implemented\n",
                 count, static_cast<const void*>(lists), token, last);
        }
        return 0x80004001L;
    }
    std::vector<ID3D12CommandList*> pc(count);
    unsigned int closed_here = 0;
    for (unsigned int i = 0; i < count; ++i) {
        Wrap* list = static_cast<Wrap*>(lists[i]);
        pc[i] = static_cast<ID3D12CommandList*>(list->pc);
        draw_measure::look_again(list, 2);
        if (list->recording.exchange(false)) {
            const HRESULT hr = static_cast<ID3D12GraphicsCommandList*>(list->pc)->Close();
            if (hr != 0) {
                logf("queue slot 35: list %p was still recording and the PC list's Close answered 0x%lx - nothing "
                     "submitted\n",
                     lists[i], static_cast<unsigned long>(hr));
                return hr;
            }
            ++closed_here;
        }
    }
    file_textures::before_execute(static_cast<ID3D12CommandQueue*>(self->pc));
    static_cast<ID3D12CommandQueue*>(self->pc)->ExecuteCommandLists(count, pc.data());
    written_eye::after_execute(static_cast<ID3D12CommandQueue*>(self->pc), count, lists);
    if (few(shown, 3) || (closed_here && few(closed_shown, 6)) || (last == 3 && few(shown3, 3))) {
        logf("queue slot 35: %u command list(s) submitted to the PC queue (%u of them closed here first); frame "
             "token %llu and last argument %u not used\n",
             count, closed_here, token, last);
    }
    return 0;
}

// Wraps a PC object of the given kind. The number is the last method slot the kind shares with the PC interface
// (public d3d12.h order); the slots above it are the console's own and are answered "not implemented", each
// logged the first time, until they are written.
Wrap* wrap_kind(void* pc, int kind) {
    void* const get_device = reinterpret_cast<void*>(&w_get_device);
    switch (kind) {
    case kQueue:
        // The console queue's method order is not the public one. Measured: slot 18 is called with the queue
        // and the address of one 64-bit number and its result is checked as a success code (+0x24841a6) - the
        // shape of the public GetTimestampFrequency, which the public queue has at slot 16, where the public
        // slot 18 returns a 16-byte description. So no queue slot is forwarded by the public order: each one is
        // written out when the image's own call shows what it is, and says "not provided" with its arguments
        // until then.
        return wrap_object(pc, kQueue, "queue", 7,
                           {{7, get_device},
                            {16, reinterpret_cast<void*>(&w_queue_signal)},
                            {18, reinterpret_cast<void*>(&w_queue_timestamp_frequency)},
                            {31, reinterpret_cast<void*>(&w_queue_slot31)},
                            {32, reinterpret_cast<void*>(&w_presentx)},
                            {35, reinterpret_cast<void*>(&w_queue_submit)}});
    case kAllocator:
        return wrap_object(pc, kAllocator, "command allocator", 8,
                           {{7, get_device}, {9, reinterpret_cast<void*>(&w_allocator_memory_function)}});
    case kList:
        // Which method sits at which slot of the console's command list is only partly measured. Three calls of
        // the image agree with the public order: slot 9 (Close, no arguments, result checked), slot 15 (the five
        // arguments of CopyBufferRegion) and slot 26 (count and a 16-byte transition record, ResourceBarrier).
        // One does not: the image executes its command signatures through slot 61 with exactly the arguments of
        // ExecuteIndirect, which the public list has at slot 59. So slots 3..26 are forwarded by the public
        // order, slots 32 to 52 are answered as the public methods four lower where their arguments can be
        // checked (see "command-list methods above the part of the order that was measured directly"), slot 61
        // is ExecuteIndirect, and every other slot says "not provided" with its arguments until the image's own
        // calls show what it is.
        {
            Wrap* list = wrap_object(
                pc, kList, "command list", 26,
                {{7, get_device},
                 {9, reinterpret_cast<void*>(&w_list_close)},
                 {12, reinterpret_cast<void*>(&w_list_draw<12>)},
                 {13, reinterpret_cast<void*>(&w_list_draw<13>)},
                 {14, reinterpret_cast<void*>(&w_list_draw<14>)},
                 {15, reinterpret_cast<void*>(&w_list_copy_buffer)},
                 {16, reinterpret_cast<void*>(&w_list_copy_texture)},
                 {20, reinterpret_cast<void*>(&w_list_topology)},
                 {21, reinterpret_cast<void*>(&w_list_viewports)},
                 {22, reinterpret_cast<void*>(&w_list_scissors)},
                 {25, reinterpret_cast<void*>(&w_list_set_pipeline)},
                 {26, reinterpret_cast<void*>(&w_list_barrier)},
                 {32, reinterpret_cast<void*>(&w_list_set_heaps)},
                 {33, reinterpret_cast<void*>(&w_list_root_signature<0>)},
                 {34, reinterpret_cast<void*>(&w_list_root_signature<1>)},
                 {35, reinterpret_cast<void*>(&w_list_root_table<0>)},
                 {36, reinterpret_cast<void*>(&w_list_root_table<1>)},
                 {37, reinterpret_cast<void*>(&w_list_root_constant<0>)},
                 {38, reinterpret_cast<void*>(&w_list_root_constant<1>)},
                 {39, reinterpret_cast<void*>(&w_list_root_constants<0>)},
                 {40, reinterpret_cast<void*>(&w_list_root_constants<1>)},
                 {41, reinterpret_cast<void*>(&w_list_root_view<41>)},
                 {42, reinterpret_cast<void*>(&w_list_root_view<42>)},
                 {43, reinterpret_cast<void*>(&w_list_root_view<43>)},
                 {44, reinterpret_cast<void*>(&w_list_root_view<44>)},
                 {45, reinterpret_cast<void*>(&w_list_root_view<45>)},
                 {46, reinterpret_cast<void*>(&w_list_root_view<46>)},
                 {47, reinterpret_cast<void*>(&w_list_index_buffer)},
                 {48, reinterpret_cast<void*>(&w_list_vertex_buffers)},
                 {50, reinterpret_cast<void*>(&w_list_set_render_targets)},
                 {51, reinterpret_cast<void*>(&w_list_clear_depth)},
                 {52, reinterpret_cast<void*>(&w_list_clear_target)},
                 {53, reinterpret_cast<void*>(&w_list_clear_writable_uint)},
                 {61, reinterpret_cast<void*>(&w_list_execute_indirect)},
                 {80, reinterpret_cast<void*>(&w_list_console_dispatch)},
                 {131, reinterpret_cast<void*>(&w_list_own_memory<131>)},
                 {132, reinterpret_cast<void*>(&w_list_own_memory<132>)},
                 {139, reinterpret_cast<void*>(&w_list_begin)},
                 {148, reinterpret_cast<void*>(&w_list_upload_memory)}});
            list->recording.store(true);  // a PC list is recording when it is created
            return list;
        }
    case kHeap:
        return wrap_object(pc, kHeap, "descriptor heap", 10,
                           {{7, get_device},
                            {8, reinterpret_cast<void*>(&struct_return_thunk<8, 16>)},  // GetDesc
                            {9, reinterpret_cast<void*>(&w_heap_start<0>)},         // CPU handle of the start
                            {10, reinterpret_cast<void*>(&w_heap_start<1>)}});      // GPU handle of the start
    case kResource:
        return wrap_object(pc, kResource, "resource", 14,
                           {{7, get_device},
                            {8, reinterpret_cast<void*>(&w_resource_map)},
                            {9, reinterpret_cast<void*>(&w_resource_unmap)},
                            {10, reinterpret_cast<void*>(&w_resource_desc)},
                            {11, reinterpret_cast<void*>(&w_resource_gpu_address)}});
    case kMemoryHeap:
        return wrap_object(pc, kMemoryHeap, "heap", 8,
                           {{7, get_device}, {8, reinterpret_cast<void*>(&struct_return_thunk<8, 56>)}});  // GetDesc
    case kPipeline:
        return wrap_object(pc, kPipeline, "pipeline state", 8, {{7, get_device}});
    case kRootSignature:
        return wrap_object(pc, kRootSignature, "root signature", 7, {{7, get_device}});
    case kFence:
        return wrap_object(pc, kFence, "fence", 7,
                           {{7, get_device},
                            {8, reinterpret_cast<void*>(&w_fence_completed_value)},
                            {12, reinterpret_cast<void*>(&w_fence_value_address)}});
    case kQueryHeap:
        return wrap_object(pc, kQueryHeap, "query heap", 7, {{7, get_device}});
    default:
        return wrap_object(pc, kCommandSignature, "command signature", 7, {{7, get_device}});
    }
}

const GUID* pc_identifier(int kind) {
    switch (kind) {
    case kQueue: return &__uuidof(ID3D12CommandQueue);
    case kAllocator: return &__uuidof(ID3D12CommandAllocator);
    case kList: return &__uuidof(ID3D12GraphicsCommandList);
    case kHeap: return &__uuidof(ID3D12DescriptorHeap);
    case kResource: return &__uuidof(ID3D12Resource);
    case kMemoryHeap: return &__uuidof(ID3D12Heap);
    case kPipeline: return &__uuidof(ID3D12PipelineState);
    case kRootSignature: return &__uuidof(ID3D12RootSignature);
    case kFence: return &__uuidof(ID3D12Fence);
    case kQueryHeap: return &__uuidof(ID3D12QueryHeap);
    default: return &__uuidof(ID3D12CommandSignature);
    }
}

const char* kind_name(int kind) {
    switch (kind) {
    case kQueue: return "queue";
    case kAllocator: return "command allocator";
    case kList: return "command list";
    case kHeap: return "descriptor heap";
    case kResource: return "resource";
    case kMemoryHeap: return "heap";
    case kPipeline: return "pipeline state";
    case kRootSignature: return "root signature";
    case kFence: return "fence";
    case kQueryHeap: return "query heap";
    default: return "command signature";
    }
}

// A device method that creates an object and hands it back through an (identifier, place) pair of arguments:
// forwarded to the PC device, and the PC object that comes back is wrapped before the image sees it. When the
// image asks by a console identifier the PC device does not know, the object is created by the PC identifier of
// the same kind. IdArg and OutArg are the positions of the two arguments after the object itself.
template <int Slot, int IdArg, int OutArg, int Kind>
HRESULT __stdcall create_thunk(Wrap* self, void* a1, void* a2, void* a3, void* a4, void* a5, void* a6, void* a7,
                               void* a8) {
    void* a[9] = {nullptr, to_pc(a1), to_pc(a2), to_pc(a3), to_pc(a4), to_pc(a5), to_pc(a6), to_pc(a7), to_pc(a8)};
    using Fn = HRESULT(__stdcall*)(void*, void*, void*, void*, void*, void*, void*, void*, void*);
    const Fn fn = reinterpret_cast<Fn>(reinterpret_cast<void***>(self->pc)[0][Slot]);
    void** const out = static_cast<void**>(a[OutArg]);
    HRESULT hr = fn(self->pc, a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8]);
    if (hr == static_cast<HRESULT>(0x80004002L) && out) {  // the PC device does not know the identifier
        a[IdArg] = const_cast<GUID*>(pc_identifier(Kind));
        hr = fn(self->pc, a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8]);
    }
    static std::once_flag once;
    if (hr == 0 && out && *out) {
        *out = wrap_kind(*out, Kind);
        std::call_once(once, [] { logf("device slot %d: a real PC %s was created and wrapped\n", Slot, kind_name(Kind)); });
    } else if (hr != 0) {
        logf("device slot %d: the PC device could not create the %s (0x%lx)\n", Slot, kind_name(Kind),
             static_cast<unsigned long>(hr));
    }
    return hr;
}

// Device slots 10 and 11 create pipeline states from shader code. The image's shaders are console shaders, which
// the PC device cannot take; the weave's translator does not cover them yet (docs/SHADER-TRANSLATOR.md). Refused,
// so the image's own check decides what happens.
HRESULT __stdcall w_device_pipeline(Wrap*, void*, void*, void** out, void*, void*, void*, void*, void*) {
    if (out) {
        *out = nullptr;
    }
    static std::once_flag once;
    std::call_once(once, [] {
        logf("device slot 10/11: pipeline state creation asked - refused, the shader translator does not cover the "
             "game's shaders yet\n");
    });
    return 0x80004001L;  // E_NOTIMPL
}

// Device slot 62: (device, description, 0, 0, identifier, out), measured at the image's call (+0x247fe66,
// old map; not re-read) and at the call of the installation's XboxBvhBuilder.dll (2026-11-26). The
// description is the public compute pipeline description (0x38 bytes: root signature +0, shader +8/+0x10, node
// mask +0x18, cached state +0x20/+0x28, flags +0x30); the console call has two more arguments, both 0. A shader
// that is a plain PC container (a DXIL part, no console part) is what the PC device takes: the description goes
// to the PC device's CreateComputePipelineState with the root signature's PC object. A console shader is not
// covered yet (the translator is bound to the weave's layout) and stays answered "not implemented".
bool is_plain_pc_shader(const void* code, std::size_t size) {
    const auto* b = static_cast<const unsigned char*>(code);
    if (!b || size < 32 || std::memcmp(b, "DXBC", 4) != 0) {
        return false;
    }
    std::uint32_t count = 0;
    std::memcpy(&count, b + 28, 4);
    if (count == 0 || count > 64 || 32 + 4ull * count > size) {
        return false;
    }
    bool dxil = false;
    for (std::uint32_t i = 0; i < count; ++i) {
        std::uint32_t at = 0;
        std::memcpy(&at, b + 32 + 4 * i, 4);
        if (at + 8ull > size) {
            return false;
        }
        if (std::memcmp(b + at, "PRIV", 4) == 0) {
            return false;
        }
        dxil = dxil || std::memcmp(b + at, "DXIL", 4) == 0;
    }
    return dxil;
}

// What a console compute shader handed to slot 62 carries: its parts by name and size and, for a DXIL part, the
// program kind and version it states and whether LLVM bitcode follows. Each distinct list of part names is logged
// once, with the first shader's size and how many shaders so far had that list. Numbers only.
void log_console_shader_parts(const void* code, std::size_t size) {
    static SRWLOCK lock = SRWLOCK_INIT;
    static std::map<std::string, unsigned> seen;
    const auto* b = static_cast<const unsigned char*>(code);
    std::string names;
    std::string detail;
    char text[160];
    if (!b || size < 32 || std::memcmp(b, "DXBC", 4) != 0) {
        std::uint32_t head = 0;
        if (b && size >= 4) {
            std::memcpy(&head, b, 4);
        }
        std::snprintf(text, sizeof(text), "not a DXBC container (first word 0x%08x)", head);
        names = text;
    } else {
        std::uint32_t count = 0;
        std::memcpy(&count, b + 28, 4);
        for (std::uint32_t i = 0; i < count && i < 64 && 32 + 4ull * (i + 1) <= size; ++i) {
            std::uint32_t at = 0;
            std::uint32_t bytes = 0;
            std::memcpy(&at, b + 32 + 4 * i, 4);
            if (at + 8ull > size) {
                names += " (part outside the container)";
                break;
            }
            std::memcpy(&bytes, b + at + 4, 4);
            names += (names.empty() ? "" : ",") + std::string(reinterpret_cast<const char*>(b + at), 4);
            std::snprintf(text, sizeof(text), " %.4s %u", reinterpret_cast<const char*>(b + at), bytes);
            detail += text;
            if (std::memcmp(b + at, "DXIL", 4) == 0 && bytes >= 24 && at + 8ull + 24 <= size) {
                const unsigned char* p = b + at + 8;
                std::uint32_t version = 0;
                std::uint32_t offset = 0;
                std::memcpy(&version, p, 4);
                std::memcpy(&offset, p + 16, 4);
                const unsigned long long code_at = at + 8ull + 8 + offset;
                const bool bitcode = code_at + 4 <= size && b[code_at] == 'B' && b[code_at + 1] == 'C' &&
                                     b[code_at + 2] == 0xC0 && b[code_at + 3] == 0xDE;
                std::snprintf(text, sizeof(text), " (kind %u, version %u.%u, %s)", version >> 16, (version >> 4) & 0xf,
                              version & 0xf, bitcode ? "LLVM bitcode follows" : "no LLVM bitcode where stated");
                detail += text;
                std::uint32_t words = 0;
                std::uint32_t magic = 0;
                std::uint32_t dxil_version = 0;
                std::uint32_t code_bytes = 0;
                std::uint32_t first = 0;
                std::memcpy(&words, p + 4, 4);
                std::memcpy(&magic, p + 8, 4);
                std::memcpy(&dxil_version, p + 12, 4);
                std::memcpy(&code_bytes, p + 20, 4);
                if (code_at + 4 <= size) {
                    std::memcpy(&first, b + code_at, 4);
                }
                std::snprintf(text, sizeof(text),
                              " [header: %u words, magic 0x%08x, DXIL version 0x%x, code offset %u, code %u bytes, "
                              "first word there 0x%08x]",
                              words, magic, dxil_version, offset, code_bytes, first);
                detail += text;
            }
        }
    }
    static std::atomic<unsigned> described{0};
    if (described.fetch_add(1) < 3) {
        // The packed program inside the DXIL part (weave/shader_program.*, the same reader as for graphics shaders).
        using namespace whiwhi::weave;
        const PackedProgram program = read_packed_program(b, size);
        std::string line;
        for (const ProgramDirectoryEntry& e : program.entries) {
            std::snprintf(text, sizeof(text), " {kind 0x%x, %u bytes}", e.kind, e.size);
            line += text;
        }
        if (program.ok()) {
            const ModuleProgram module = find_module_program(program.bytes.data(), program.bytes.size());
            std::snprintf(text, sizeof(text), "; packed %u -> unpacked %u bytes; ", program.packed_bytes,
                          program.unpacked_bytes);
            line += text;
            if (module.found) {
                std::snprintf(text, sizeof(text),
                              "module: number at +0x%x, code %u bytes, program %u bytes, %u instructions",
                              module.header_place, module.code_bytes, module.program_bytes, module.instructions);
                line += text;
            } else {
                line += "module refused: " + module.reason;
            }
        } else {
            line += std::string("; packed program: ") + program_status_name(program.status) + " " + program.reason;
        }
        logf("device slot 62: the console compute shader of %llu bytes, directory%s\n",
             static_cast<unsigned long long>(size), line.c_str());
    }
    AcquireSRWLockExclusive(&lock);
    const unsigned n = ++seen[names];
    const std::size_t lists = seen.size();
    ReleaseSRWLockExclusive(&lock);
    if (n == 1 && lists <= 16) {
        logf("device slot 62: a console compute shader of %llu bytes carries the parts %s:%s\n",
             static_cast<unsigned long long>(size), names.c_str(), detail.c_str());
    } else if (n == 10 || n == 100 || n == 1000) {
        logf("device slot 62: %u console compute shaders so far carry the parts %s\n", n, names.c_str());
    }
}

// ---- a measurement: the flow of pipelines in and out ------------------------------------------------------
// ExCorvus, 2026-11-28: "it should be a flow of the shaders moving in and out", "measure please, yes pipelines and
// shaders"; and her reading, to be measured: the requests that fail "go into the shell part... and that tells the
// game all of them are the same one". For every pipeline request of slots 62 and 86: the second of the run it came
// in, its thread, how many requests were being answered at that moment, how long the answer took (and, for the
// whole run, the part spent writing PC shaders and the part inside the PC device), whether the same request came
// before (the bytes of its description, each shader in it named by its contents), its root signature, and the
// answer the program got back (the value returned, and whether an object came with it). Also how many pipelines the
// program lets go. Logged as it goes - one line per tenth of a second that had requests, and the whole picture at
// every power of two of requests - because a run that ends in a fault never reaches the report at the end. Numbers
// only; nothing of a shader is kept. Nothing is answered differently.
namespace flow {

unsigned long long hash(const void* data, std::size_t bytes, unsigned long long h = 1469598103934665603ull) {
    const auto* p = static_cast<const std::uint8_t*>(data);
    for (std::size_t i = 0; i < bytes; ++i) {
        h = (h ^ p[i]) * 1099511628211ull;
    }
    return h;
}

double run_seconds() {
    static const unsigned long long start = [] {
        FILETIME created{}, a{}, b{}, c{};
        GetProcessTimes(GetCurrentProcess(), &created, &a, &b, &c);
        return (static_cast<unsigned long long>(created.dwHighDateTime) << 32) | created.dwLowDateTime;
    }();
    FILETIME now{};
    GetSystemTimePreciseAsFileTime(&now);
    const unsigned long long t = (static_cast<unsigned long long>(now.dwHighDateTime) << 32) | now.dwLowDateTime;
    return t > start ? static_cast<double>(t - start) / 1e7 : 0.0;
}

double microseconds_since(const LARGE_INTEGER& start) {
    static const double per_us = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return static_cast<double>(f.QuadPart) / 1e6;
    }();
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return static_cast<double>(now.QuadPart - start.QuadPart) / per_us;
}

struct Request {
    unsigned long long asked = 0;
    std::set<std::string> answers;
};
struct Second {
    unsigned long long asked = 0, made = 0;
    std::set<DWORD> threads;
    long most_at_once = 0;
};
struct Answer {
    unsigned long long requests = 0;
    std::unordered_set<unsigned long long> different;
};
struct Slot {
    unsigned long long asked = 0, made = 0, repeats = 0, most_asked = 0;
    double us_all = 0, us_longest = 0;
    std::unordered_map<unsigned long long, Request> requests;
    std::set<void*> signatures_made, signatures_not;
    std::map<std::string, Answer> answers;
};
SRWLOCK lock = SRWLOCK_INIT;
Slot slots[2];  // 0: slot 62 (a compute pipeline), 1: slot 86 (a pipeline from a stream)
const char* const slot_names[2] = {"slot 62", "slot 86"};
std::set<DWORD> threads;
std::map<long, Second> seconds;
long open_second = -1;
unsigned long long total = 0;
std::atomic<long> at_once{0}, most_at_once{0};
std::atomic<unsigned long long> let_go{0}, translations{0}, translation_us{0}, device_us{0}, from_store{0};
// Which pipeline request follows which on the same thread (device slots 57, 62, 67, 86; 0 = the thread's first):
// whether the program asks slot 57/67 first and slot 86/62 after the refusal. Under `lock`.
std::map<std::pair<int, int>, unsigned long long> order;
thread_local int last_slot = 0;

void note_order(int slot) {
    if (!measuring()) {
        return;
    }
    AcquireSRWLockExclusive(&lock);
    ++order[{last_slot, slot}];
    ReleaseSRWLockExclusive(&lock);
    last_slot = slot;
}

struct Timer {
    LARGE_INTEGER start{};
    long at_once_then = 0;
    Timer() {
        QueryPerformanceCounter(&start);
        at_once_then = ++at_once;
        long most = most_at_once.load();
        while (at_once_then > most && !most_at_once.compare_exchange_weak(most, at_once_then)) {
        }
    }
};

// One line per tenth of a second that had requests (ExCorvus, 2026-11-28: whether the requests are paced by the
// progress reports the watchdog reads; the boot tool logs each report's own moment on the same time base).
std::string second_line(long tenth) {
    const Second& x = seconds[tenth];
    char text[160];
    std::snprintf(text, sizeof(text), "[pipeline flow] %ld.%ld s: %llu asked, %llu made, %zu thread(s), most at once "
                  "%ld\n", tenth / 10, tenth % 10, x.asked, x.made, x.threads.size(), x.most_at_once);
    return text;
}

std::string whole_picture(double at) {
    std::string out;
    char text[400];
    std::snprintf(text, sizeof(text), "[pipeline flow] after %llu requests, at %.1f s of the run: %zu thread(s) asked, "
                  "most at once %ld; pipelines the program let go: %llu; PC shaders written %llu, in %.2f s together, "
                  "taken from the shader store %llu times; inside the PC device %.2f s together\n",
                  total, at, threads.size(), most_at_once.load(), let_go.load(), translations.load(),
                  translation_us.load() / 1e6, from_store.load(), device_us.load() / 1e6);
    out += text;
    for (int i = 0; i < 2; ++i) {
        const Slot& s = slots[i];
        if (!s.asked) {
            continue;
        }
        std::size_t both = 0, more_answers = 0;
        for (void* signature : s.signatures_made) {
            both += s.signatures_not.count(signature);
        }
        for (const auto& r : s.requests) {
            more_answers += r.second.answers.size() > 1;
        }
        std::snprintf(text, sizeof(text), "[pipeline flow]   %s: %llu asked, %zu different requests, %llu repeats (the "
                      "most asked one %llu times), %llu made; answering took %.2f s together, the longest %.1f ms; "
                      "root signatures: %zu with a made pipeline, %zu with a refused one, %zu in both; %zu request(s) "
                      "got more than one answer\n",
                      slot_names[i], s.asked, s.requests.size(), s.repeats, s.most_asked, s.made, s.us_all / 1e6,
                      s.us_longest / 1e3, s.signatures_made.size(), s.signatures_not.size(), both, more_answers);
        out += text;
        for (const auto& a : s.answers) {
            std::snprintf(text, sizeof(text), "[pipeline flow]   %s, the program got back %s: %llu requests, %zu "
                          "different ones\n", slot_names[i], a.first.c_str(), a.second.requests,
                          a.second.different.size());
            out += text;
        }
    }
    std::string pairs;
    for (const auto& o : order) {
        char pair[96];
        if (o.first.first) {
            std::snprintf(pair, sizeof(pair), "%s%d then %d: %llu", pairs.empty() ? "" : "; ", o.first.first,
                          o.first.second, o.second);
        } else {
            std::snprintf(pair, sizeof(pair), "%sfirst on a thread %d: %llu", pairs.empty() ? "" : "; ",
                          o.first.second, o.second);
        }
        pairs += pair;
    }
    if (!pairs.empty()) {
        out += "[pipeline flow]   order on each thread (device slot asked, then the next one asked): " + pairs + "\n";
    }
    return out;
}

// `behind` is false for an object with nothing behind it (a compute shader handed back unchanged): it is an answer
// with an object, and it is not counted as made.
void done(int which, const Timer& t, unsigned long long key, void* signature, HRESULT hr, bool object,
          bool behind = true) {
    if (!measuring()) {
        return;
    }
    const double us = microseconds_since(t.start);
    --at_once;
    const double at = run_seconds();
    const long second = static_cast<long>(at * 10);  // in tenths
    const bool made = hr == 0 && object && behind;
    char answer[64];
    std::snprintf(answer, sizeof(answer), "0x%08lx with %s", static_cast<unsigned long>(hr),
                  !object ? "no object" : behind ? "an object" : "an object with nothing behind it");
    std::string closed, whole;
    AcquireSRWLockExclusive(&lock);
    Slot& slot = slots[which];
    ++slot.asked;
    ++total;
    slot.made += made;
    Request& request = slot.requests[key];
    slot.repeats += ++request.asked > 1;
    slot.most_asked = (std::max)(slot.most_asked, request.asked);
    request.answers.insert(answer);
    Answer& given = slot.answers[answer];
    ++given.requests;
    given.different.insert(key);
    (made ? slot.signatures_made : slot.signatures_not).insert(signature);
    slot.us_all += us;
    slot.us_longest = (std::max)(slot.us_longest, us);
    threads.insert(GetCurrentThreadId());
    ++order[{last_slot, which ? 86 : 62}];
    last_slot = which ? 86 : 62;
    if (second > open_second) {
        if (open_second >= 0) {
            closed = second_line(open_second);
        }
        open_second = second;
    }
    Second& now = seconds[second];
    ++now.asked;
    now.made += made;
    now.threads.insert(GetCurrentThreadId());
    now.most_at_once = (std::max)(now.most_at_once, t.at_once_then);
    if ((total & (total - 1)) == 0) {
        whole = whole_picture(at);
    }
    ReleaseSRWLockExclusive(&lock);
    if (!closed.empty()) {
        logf("%s", closed.c_str());
    }
    if (!whole.empty()) {
        logf("%s", whole.c_str());
    }
}

}  // namespace flow

void note_pipeline_let_go() {
    ++flow::let_go;
}

bool stream_subobject(unsigned type, std::size_t& payload_at, std::size_t& whole);  // defined below, at slot 86

// ---- does Windows accept what the weave hands on (a measurement, the "Windows accepts" game test) -------------
//
// WHIWHI_WINDOWS_CHECK=<file>: every root signature and pipeline the weave hands to the PC device (vkd3d) is also
// handed, as a copy, to Windows' own Direct3D 12 on the same machine, in a separate process (tools/windows_check,
// which loads d3d12.dll from System32 only), through a pipe in memory. The helper writes per request what vkd3d
// answered and what Windows answered. The program's answers do not change and do not wait: the copies are queued
// and sent by a thread of their own.
namespace windows_check {

const std::string& path() {
    static const std::string value = [] {
        char text[MAX_PATH] = {};
        const DWORD n = GetEnvironmentVariableA("WHIWHI_WINDOWS_CHECK", text, MAX_PATH);
        return n > 0 && n < MAX_PATH ? std::string(text) : std::string();
    }();
    return value;
}

bool on() {
    return !path().empty();
}

std::mutex lock;
std::condition_variable wake;
std::deque<std::string> queue;
std::size_t queued_bytes = 0;
unsigned long long dropped = 0;
HANDLE pipe = nullptr;
bool started = false, failed = false;

void sender() {
    for (;;) {
        std::string message;
        {
            std::unique_lock<std::mutex> hold(lock);
            wake.wait(hold, [] { return !queue.empty(); });
            message = std::move(queue.front());
            queue.pop_front();
            queued_bytes -= message.size();
        }
        DWORD written = 0;
        if (!WriteFile(pipe, message.data(), static_cast<DWORD>(message.size()), &written, nullptr)) {
            logf("windows check: the pipe to the helper closed (error %lu); no more copies are sent\n", GetLastError());
            return;
        }
    }
}

// Under `lock`.
bool start() {
    if (started) {
        return !failed;
    }
    started = true;
    failed = true;
    HMODULE self = nullptr;
    wchar_t helper[MAX_PATH] = {};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(&start), &self) ||
        !GetModuleFileNameW(self, helper, MAX_PATH)) {
        return false;
    }
    std::wstring file = helper;
    file = file.substr(0, file.find_last_of(L"\\/") + 1) + L"windows_check.exe";
    const std::wstring target(path().begin(), path().end());
    std::wstring command = L"\"" + file + L"\" \"" + target + L"\"";
    SECURITY_ATTRIBUTES inherit{sizeof(inherit), nullptr, TRUE};
    HANDLE read_end = nullptr;
    if (!CreatePipe(&read_end, &pipe, &inherit, 1 << 20)) {
        return false;
    }
    SetHandleInformation(pipe, HANDLE_FLAG_INHERIT, 0);
    SIZE_T size = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
    std::vector<std::uint8_t> list(size);
    auto* attributes = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(list.data());
    InitializeProcThreadAttributeList(attributes, 1, 0, &size);
    UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, &read_end, sizeof(read_end), nullptr,
                              nullptr);
    STARTUPINFOEXW info{};
    info.StartupInfo.cb = sizeof(info);
    info.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    info.StartupInfo.hStdInput = read_end;
    info.lpAttributeList = attributes;
    PROCESS_INFORMATION process{};
    const BOOL made = CreateProcessW(file.c_str(), &command[0], nullptr, nullptr, TRUE,
                                     CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT, nullptr, nullptr,
                                     &info.StartupInfo, &process);
    DeleteProcThreadAttributeList(attributes);
    CloseHandle(read_end);
    if (!made) {
        logf("windows check: the helper %ls could not be started (error %lu)\n", file.c_str(), GetLastError());
        return false;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    std::thread(sender).detach();
    logf("windows check: helper started (process %lu), results in %s\n", process.dwProcessId, path().c_str());
    failed = false;
    return true;
}

void put32(std::string& m, std::uint32_t v) {
    m.append(reinterpret_cast<const char*>(&v), 4);
}
void put64(std::string& m, std::uint64_t v) {
    m.append(reinterpret_cast<const char*>(&v), 8);
}

// One message: 'WCK1', kind, vkd3d's answer, payload size, payload.
void send(std::uint32_t kind, HRESULT vkd3d, const std::string& payload) {
    std::string m;
    put32(m, 0x314b4357u);
    put32(m, kind);
    put32(m, static_cast<std::uint32_t>(vkd3d));
    put32(m, static_cast<std::uint32_t>(payload.size()));
    m += payload;
    std::lock_guard<std::mutex> hold(lock);
    if (!start()) {
        return;
    }
    if (queued_bytes + m.size() > (512u << 20)) {
        if (++dropped == 1) {
            logf("windows check: the queue to the helper is full; copies are dropped (counted at the end)\n");
        }
        return;
    }
    queued_bytes += m.size();
    queue.push_back(std::move(m));
    wake.notify_one();
}

// Kind 1: a root signature of the program's own code, as the weave made it for the PC device; kind 5: one a
// library created, as given. Named by the PC object it became.
void root_signature(const void* pc_signature, const void* blob, std::size_t bytes, HRESULT vkd3d, bool program) {
    if (!on() || !blob || !bytes) {
        return;
    }
    std::string p;
    put64(p, reinterpret_cast<std::uint64_t>(pc_signature));
    p.append(static_cast<const char*>(blob), bytes);
    send(program ? 1 : 5, vkd3d, p);
}

// Kind 2: a compute pipeline as handed to the PC device.
void compute(const void* pc_signature, const void* code, std::size_t bytes, HRESULT vkd3d) {
    if (!on()) {
        return;
    }
    std::string p;
    put64(p, reinterpret_cast<std::uint64_t>(pc_signature));
    if (code && bytes) {
        p.append(static_cast<const char*>(code), bytes);
    }
    send(2, vkd3d, p);
}

// Kind 3: a pipeline stream as handed to the PC device: the stream's bytes and, for each pointer in it, a record
// (target 0 = the stream, k = record k-1; offset of the pointer there; type 0 = bytes, 1 = a root signature by its
// PC object; the bytes). Kind 4: a stream that was not sent, and why.
void stream(const std::vector<std::uint8_t>& copy, HRESULT vkd3d) {
    if (!on()) {
        return;
    }
    struct Record {
        std::uint32_t target, offset, type;
        std::string bytes;
    };
    std::vector<Record> records;
    std::string not_sent;
    std::size_t at = 0;
    while (at + 4 <= copy.size() && not_sent.empty()) {
        std::uint32_t type = 0;
        std::memcpy(&type, copy.data() + at, 4);
        std::size_t payload_at = 0, whole = 0;
        if (!stream_subobject(type, payload_at, whole) || at + whole > copy.size()) {
            not_sent = "a subobject the public list does not have";
            break;
        }
        const std::uint8_t* payload = copy.data() + at + payload_at;
        const auto offset = static_cast<std::uint32_t>(at + payload_at);
        switch (type) {
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_ROOT_SIGNATURE: {
            std::uint64_t id = 0;
            std::memcpy(&id, payload, 8);
            records.push_back({0, offset, 1, std::string(reinterpret_cast<const char*>(&id), 8)});
            break;
        }
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VS:
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS:
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DS:
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_HS:
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_GS:
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_CS:
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_AS:
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_MS:
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_CACHED_PSO: {
            D3D12_SHADER_BYTECODE code;  // the cached pipeline has the same {pointer, size} shape
            std::memcpy(&code, payload, sizeof(code));
            if (code.pShaderBytecode && code.BytecodeLength) {
                if (!can_read(code.pShaderBytecode, static_cast<std::size_t>(code.BytecodeLength))) {
                    not_sent = "a shader whose bytes cannot be read";
                    break;
                }
                records.push_back({0, offset, 0,
                                   std::string(static_cast<const char*>(code.pShaderBytecode),
                                               static_cast<std::size_t>(code.BytecodeLength))});
            }
            break;
        }
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_INPUT_LAYOUT: {
            D3D12_INPUT_LAYOUT_DESC layout;
            std::memcpy(&layout, payload, sizeof(layout));
            if (!layout.NumElements) {
                break;
            }
            const std::size_t bytes = layout.NumElements * sizeof(D3D12_INPUT_ELEMENT_DESC);
            if (!layout.pInputElementDescs || !can_read(layout.pInputElementDescs, bytes)) {
                not_sent = "an input layout that cannot be read";
                break;
            }
            records.push_back({0, offset, 0, std::string(reinterpret_cast<const char*>(layout.pInputElementDescs), bytes)});
            const auto parent = static_cast<std::uint32_t>(records.size());
            for (UINT i = 0; i < layout.NumElements; ++i) {
                const char* name = layout.pInputElementDescs[i].SemanticName;
                if (!name || !can_read(name, 1)) {
                    continue;
                }
                std::string text;
                for (std::size_t n = 0; n < 256 && can_read(name + n, 1) && name[n]; ++n) {
                    text += name[n];
                }
                text += '\0';
                records.push_back({parent, static_cast<std::uint32_t>(i * sizeof(D3D12_INPUT_ELEMENT_DESC)), 0, text});
            }
            break;
        }
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_STREAM_OUTPUT: {
            D3D12_STREAM_OUTPUT_DESC so;
            std::memcpy(&so, payload, sizeof(so));
            if (so.NumEntries || so.NumStrides) {
                not_sent = "a stream output (not copied by this check)";
            }
            break;
        }
        case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VIEW_INSTANCING: {
            D3D12_VIEW_INSTANCING_DESC views;
            std::memcpy(&views, payload, sizeof(views));
            if (views.ViewInstanceCount) {
                not_sent = "view instancing (not copied by this check)";
            }
            break;
        }
        default:
            break;
        }
        at += whole;
    }
    std::string p;
    if (!not_sent.empty()) {
        send(4, vkd3d, not_sent);
        return;
    }
    put32(p, static_cast<std::uint32_t>(copy.size()));
    p.append(reinterpret_cast<const char*>(copy.data()), copy.size());
    put32(p, static_cast<std::uint32_t>(records.size()));
    for (const Record& r : records) {
        put32(p, r.target);
        put32(p, r.offset);
        put32(p, r.type);
        put32(p, static_cast<std::uint32_t>(r.bytes.size()));
        p += r.bytes;
    }
    send(3, vkd3d, p);
}

}  // namespace windows_check

void note_compute_ray_census(const void* bytes, unsigned long long length);

// The game's own FSR's calculating shader (ExCorvus, 2026-12-02: "the shader has it's own function it solely hands to
// fsr, which is the denoiser i thought it was earlier"; "because the door is IN THE WAY! there is no real translat
// necessary between fsr, because the shader itself is a GIANT AI function-> potentially an AI in itself"; "2"). A
// compute pipeline the installation's upscaler (amd_fidelityfx_upscaler_xbox.dll) asks at device slot 62 is not handed
// to the door: the shader is kept exactly as FSR gave it and FSR gets back the object of the shaders handed back
// unchanged. On that object two of FSR's own questions are answered here instead of "not implemented": slot 6 (a name
// given to the object: kept and written once) and slot 11, where the shader hands FSR its function - its answer's form
// is not known yet, so for now it writes down what FSR hands over and what lies behind each argument, writes nothing
// back and answers "not yet" (E_PENDING). Seen in every start with the game's FSR: slot 62 (5980 bytes, parts SFI0 ISG1
// OSG1 PSV0 RTS0 HASH ACCC), slots 6 and 11 on its object, then its first dispatch.
namespace fsr_shader {

// Whether a call comes from the game's own FSR file: its address range, as Windows tells it once the file is loaded
// (K32GetModuleInformation), so that the program's own calls cost only two comparisons.
std::atomic<std::uintptr_t> g_fsr_begin{0}, g_fsr_end{0};

bool from_game_fsr(void* returns_to) {
    std::uintptr_t begin = g_fsr_begin.load(std::memory_order_relaxed);
    if (!begin) {
        const HMODULE m = GetModuleHandleA("amd_fidelityfx_upscaler_xbox.dll");
        MODULEINFO info{};
        if (!m || !K32GetModuleInformation(GetCurrentProcess(), m, &info, sizeof(info))) {
            return false;
        }
        begin = reinterpret_cast<std::uintptr_t>(info.lpBaseOfDll);
        g_fsr_end.store(begin + info.SizeOfImage, std::memory_order_relaxed);
        g_fsr_begin.store(begin, std::memory_order_relaxed);
    }
    const std::uintptr_t at = reinterpret_cast<std::uintptr_t>(returns_to);
    return at >= begin && at < g_fsr_end.load(std::memory_order_relaxed);
}

// A value as an object: one of the weave's wrappers, the BARE PC object behind one, or neither.
std::string as_object(const void* value) {
    if (reinterpret_cast<std::uintptr_t>(value) < 0x10000) {
        return {};
    }
    if (is_wrap(value)) {
        return std::string(" [a wrapper: ") + static_cast<const Wrap*>(value)->kind + "]";
    }
    const char* bare = nullptr;
    AcquireSRWLockShared(&g_wraps_lock);
    for (const void* w : g_wraps) {
        if (static_cast<const Wrap*>(w)->pc == value) {
            bare = static_cast<const Wrap*>(w)->kind;
            break;
        }
    }
    ReleaseSRWLockShared(&g_wraps_lock);
    if (bare) {
        return std::string(" [BARE: the PC object behind a wrapper: ") + bare + "]";
    }
    return {};
}

// A value and, when it is a place that can be read, the object the place holds after the call.
std::string described(const void* value) {
    std::string out = as_object(value);
    if (out.empty() && reinterpret_cast<std::uintptr_t>(value) >= 0x10000 && can_read(value, sizeof(void*))) {
        const void* held = nullptr;
        std::memcpy(&held, value, sizeof(held));
        const std::string inside = as_object(held);
        if (!inside.empty()) {
            out = " (a place holding" + inside + ")";
        }
    }
    return out;
}



std::string bytes_behind(const void* p) {
    if (reinterpret_cast<std::uintptr_t>(p) < 0x10000 || !can_read(p, 64)) {
        return "(nothing readable)";
    }
    std::string out;
    const unsigned char* b = static_cast<const unsigned char*>(p);
    char t[4];
    for (int i = 0; i < 64; ++i) {
        std::snprintf(t, sizeof(t), "%02x", b[i]);
        out += t;
        if (i % 8 == 7 && i != 63) {
            out += ' ';
        }
    }
    return out;
}

std::string where(const void* p) {
    HMODULE m = nullptr;
    char file[MAX_PATH] = {};
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           static_cast<const char*>(p), &m) &&
        GetModuleFileNameA(m, file, sizeof(file))) {
        const char* name = std::strrchr(file, '\\');
        char t[MAX_PATH + 32];
        std::snprintf(t, sizeof(t), " (in %s +0x%llx)", name ? name + 1 : file,
                      static_cast<unsigned long long>(reinterpret_cast<const char*>(p) - reinterpret_cast<const char*>(m)));
        return t;
    }
    return {};
}

// FSR's pass objects and the names FSR gave them (slot 6).
std::mutex g_lock;
std::unordered_map<const void*, std::string> g_names;

void keep(const Wrap* object) {
    std::lock_guard<std::mutex> hold(g_lock);
    g_names.emplace(object, std::string());
}

void let_go(const Wrap* object) {
    std::lock_guard<std::mutex> hold(g_lock);
    g_names.erase(object);
}

bool is_fsr(const void* object, std::string* name = nullptr) {
    std::lock_guard<std::mutex> hold(g_lock);
    const auto found = g_names.find(object);
    if (found == g_names.end()) {
        return false;
    }
    if (name) {
        *name = found->second.empty() ? std::string("(no name yet)") : found->second;
    }
    return true;
}

HRESULT __stdcall name_it(Wrap* self, const wchar_t* name) {
    static std::atomic<int> shown{0};
    if (!name || !can_read(name, sizeof(wchar_t))) {
        logf("[fsr shader] object %p, slot 6: no readable name was given - not yet\n", static_cast<void*>(self));
        return static_cast<HRESULT>(0x8000000AL);
    }
    std::string text;
    for (int i = 0; i < 120 && can_read(name + i, sizeof(wchar_t)) && name[i]; ++i) {
        text += name[i] < 0x80 ? static_cast<char>(name[i]) : '?';
    }
    {
        std::lock_guard<std::mutex> hold(g_lock);
        g_names[self] = text;
    }
    if (shown.fetch_add(1) < 32) {
        logf("[fsr shader] object %p, slot 6: named \"%s\" - kept\n", static_cast<void*>(self), text.c_str());
    }
    return 0;
}

// Slot 11, FSR's "ok?" to a pass (ExCorvus, 2026-12-02: "they are really basically in an "ok?" "ok!" "ok?" "ok!"
// conversation"; "it's the prescaled actual picture"; "build it"): answered "ok!" (S_OK). What FSR handed over - its
// own form, the picture - is left exactly as FSR filled it; nothing of the weave's is written into it.
HRESULT __stdcall slot11(Wrap* self, void* a1, void* a2, void* a3, void* a4, void* a5, void* a6) {
    static std::atomic<int> shown{0};
    if (shown.fetch_add(1) < 32) {
        std::string name;
        is_fsr(self, &name);
        logf("[fsr shader] %s, slot 11: FSR asks \"ok?\" (returns to %p%s; hands over %p %p %p%s %p %p %p) - "
             "answered \"ok!\", its form left as FSR filled it\n",
             name.c_str(), _ReturnAddress(), where(_ReturnAddress()).c_str(), a1, a2, a3, a4, where(a4).c_str(), a5, a6);
    }
    return 0;
}

// Every other question FSR asks a pass object: listened to and written down (which slot, from where, what is handed
// over and where each piece points - not what lies behind it), the first four times of each slot; answered "not yet".
template <int I>
HRESULT __stdcall listen(Wrap* self, void* a1, void* a2, void* a3, void* a4, void* a5, void* a6) {
    static std::atomic<int> shown{0};
    if (shown.fetch_add(1) < 4) {
        std::string name;
        is_fsr(self, &name);
        logf("[fsr shader] %s, slot %d (offset 0x%x): FSR asks (returns to %p%s); hands over %p%s %p%s %p%s %p%s %p %p - "
             "listened to, answered \"not yet\"\n",
             name.c_str(), I, I * 8, _ReturnAddress(), where(_ReturnAddress()).c_str(), a1, where(a1).c_str(), a2,
             where(a2).c_str(), a3, where(a3).c_str(), a4, where(a4).c_str(), a5, a6);
    }
    return static_cast<HRESULT>(0x8000000AL);
}

template <int... Is>
void fill_listeners(void** vt, std::integer_sequence<int, Is...>) {
    ((vt[Is + 3] = reinterpret_cast<void*>(&listen<Is + 3>)), ...);
}

// The map of FSR's passes (ExCorvus, 2026-12-02: "fsr's shaders are raytracing and when you read how they work you
// need to be careful. they are the key to all of this probably. these are probably hidden textures or something" /
// "Yes, build it"). Listening only; no answer changes and nothing of a pass's code is read:
//   * what each view FSR makes names (device slots 18 and 19, the public "a view to read" and "a view to write"):
//     the picture's size, format and the name FSR gave it (resource slot 6, the public SetName), kept by its place
//     in the heap;
//   * which table FSR sets at which root parameter of its list (list slot 35), and which constants (list slot 41);
//   * at each "asks to shine": the tables and constants set at that moment, and for each table the views FSR made
//     at its places, one after the other until a place FSR made no view at.
struct HeardView {
    int slot = 0;  // 18 a view to read, 19 a view to write
    unsigned view_format = 0, view_dimension = 0;
    bool of_nothing = true;
    unsigned long long width = 0;
    unsigned height = 0, depth = 0, mips = 0, format = 0, dimension = 0;
    const void* pc = nullptr;
};
struct HeardArgument {
    int kind = 0;  // 1 a table, 2 constants
    bool in_heap = false;
    unsigned long long value = 0;
};
std::mutex g_map_lock;
std::map<unsigned long long, HeardView> g_heard_views;                   // by the PC heap's own place (its handle)
std::map<const void*, std::string> g_heard_names;                         // a PC resource's name, as FSR gave it
std::map<const Wrap*, std::map<unsigned, HeardArgument>> g_heard_arguments;  // per list, by root parameter
std::atomic<int> g_views_said{0};

void heard_name(const void* pc_resource, const void* name) {
    if (!pc_resource || !name || !can_read(name, 2)) {
        return;
    }
    std::string text;
    const wchar_t* w = static_cast<const wchar_t*>(name);
    for (int i = 0; i < 63 && can_read(w + i, 2) && w[i]; ++i) {
        text.push_back(w[i] >= 32 && w[i] < 127 ? static_cast<char>(w[i]) : '?');
    }
    std::lock_guard<std::mutex> hold(g_map_lock);
    g_heard_names[pc_resource] = text;
}

void heard_view(int slot, void* returns_to, void* pc_resource, const void* description,
                unsigned long long pc_cpu_handle) {
    if (!from_game_fsr(returns_to) || !pc_cpu_handle) {
        return;
    }
    HeardView v;
    v.slot = slot;
    if (description && can_read(description, 8)) {
        std::memcpy(&v.view_format, description, 4);
        std::memcpy(&v.view_dimension, static_cast<const unsigned char*>(description) + 4, 4);
    }
    if (pc_resource) {
        const D3D12_RESOURCE_DESC d = static_cast<ID3D12Resource*>(pc_resource)->GetDesc();
        v.of_nothing = false;
        v.width = d.Width;
        v.height = d.Height;
        v.depth = d.DepthOrArraySize;
        v.mips = d.MipLevels;
        v.format = static_cast<unsigned>(d.Format);
        v.dimension = static_cast<unsigned>(d.Dimension);
        v.pc = pc_resource;
    }
    std::string name;
    {
        std::lock_guard<std::mutex> hold(g_map_lock);
        g_heard_views[pc_cpu_handle] = v;
        const auto found = g_heard_names.find(pc_resource);
        if (found != g_heard_names.end()) {
            name = found->second;
        }
    }
    if (g_views_said.fetch_add(1) < 96) {
        if (v.of_nothing) {
            logf("[fsr map] FSR makes a view to %s of nothing (view format %u, kind %u) at heap place 0x%llx\n",
                 slot == 19 ? "write" : "read", v.view_format, v.view_dimension, pc_cpu_handle);
        } else {
            logf("[fsr map] FSR makes a view to %s of \"%s\" (%llu x %u x %u, %u level(s), format %u; view format %u, "
                 "kind %u) at heap place 0x%llx\n",
                 slot == 19 ? "write" : "read", name.c_str(), v.width, v.height, v.depth, v.mips, v.format,
                 v.view_format, v.view_dimension, pc_cpu_handle);
        }
    }
}

void heard_table(const Wrap* list, unsigned parameter, unsigned long long handle, bool in_heap) {
    std::lock_guard<std::mutex> hold(g_map_lock);
    HeardArgument& a = g_heard_arguments[list][parameter];
    a.kind = 1;
    a.in_heap = in_heap;
    a.value = handle;
}

void heard_constants(const Wrap* list, unsigned parameter, unsigned long long address) {
    std::lock_guard<std::mutex> hold(g_map_lock);
    HeardArgument& a = g_heard_arguments[list][parameter];
    a.kind = 2;
    a.in_heap = false;
    a.value = address;
}

// A resource as the map names it: FSR's own name for it when it gave one, and its size.
std::string heard_thing(void* pc_resource) {
    if (!pc_resource) {
        return "nothing";
    }
    const D3D12_RESOURCE_DESC d = static_cast<ID3D12Resource*>(pc_resource)->GetDesc();
    std::string name;
    {
        std::lock_guard<std::mutex> hold(g_map_lock);
        const auto found = g_heard_names.find(pc_resource);
        if (found != g_heard_names.end()) {
            name = found->second;
        }
    }
    char text[192];
    if (d.Dimension == D3D12_RESOURCE_DIMENSION_BUFFER) {
        std::snprintf(text, sizeof(text), "\"%s\" (a buffer of %llu bytes)", name.c_str(), d.Width);
    } else {
        std::snprintf(text, sizeof(text), "\"%s\" (a picture of %llu x %u, format %u)", name.c_str(), d.Width, d.Height,
                      static_cast<unsigned>(d.Format));
    }
    return text;
}

// The game's FSR copies views from where it made them to the places a pass shines with (device slots 23 and 24):
// what was heard at each source place is now also known at its target place. Nothing is changed.
void heard_view_copy(void* returns_to, unsigned long long pc_to, unsigned long long pc_from, unsigned count,
                     unsigned type) {
    if (!from_game_fsr(returns_to) || !pc_to || !pc_from || !g_device || !g_device->pc) {
        return;
    }
    const unsigned step = static_cast<ID3D12Device*>(g_device->pc)
                              ->GetDescriptorHandleIncrementSize(static_cast<D3D12_DESCRIPTOR_HEAP_TYPE>(type));
    unsigned known = 0;
    {
        std::lock_guard<std::mutex> hold(g_map_lock);
        for (unsigned i = 0; i < count && i < 4096u; ++i) {
            const auto found = g_heard_views.find(pc_from + static_cast<unsigned long long>(i) * step);
            if (found != g_heard_views.end()) {
                g_heard_views[pc_to + static_cast<unsigned long long>(i) * step] = found->second;
                ++known;
            } else {
                g_heard_views.erase(pc_to + static_cast<unsigned long long>(i) * step);
            }
        }
    }
    static std::atomic<int> said{0};
    if (said.fetch_add(1) < 12) {
        logf("[fsr map] FSR copies %u view(s) (heap type %u) from heap place 0x%llx to 0x%llx: %u of them heard when "
             "FSR made them\n", count, type, pc_from, pc_to, known);
    }
}

// The game's FSR copies content into a picture or buffer on a command list (list slots 15 and 16): who gets it,
// from what, how much. Listened to only.
void heard_content_copy(void* returns_to, const char* how, void* pc_destination, unsigned long long destination_offset,
                        void* pc_source, unsigned long long source_offset, unsigned long long bytes) {
    static std::atomic<int> said{0};
    if (!from_game_fsr(returns_to) || said.fetch_add(1) >= 48) {
        return;
    }
    logf("[fsr map] FSR asks for %s into %s at %llu from %s at %llu, %llu byte(s) (0: the whole part named)\n", how,
         heard_thing(pc_destination).c_str(), destination_offset, heard_thing(pc_source).c_str(), source_offset, bytes);
}

// The game's FSR opens one of its buffers to write it itself (resource slot 8, the public Map).
void heard_open(void* returns_to, void* pc_resource, unsigned subresource) {
    static std::atomic<int> said{0};
    if (!from_game_fsr(returns_to) || said.fetch_add(1) >= 32) {
        return;
    }
    logf("[fsr map] FSR opens %s (part %u) to write it itself\n", heard_thing(pc_resource).c_str(), subresource);
}

// At a "shine": what is set on the list now. A table's places are walked through the heap it lies in (the PC's
// shader-visible start and the PC's own start of the same heap are the same places).
void say_at_shine(const Wrap* list, const std::string& pass) {
    static std::atomic<int> said{0};
    if (said.fetch_add(1) >= 64) {
        return;
    }
    std::map<unsigned, HeardArgument> arguments;
    {
        std::lock_guard<std::mutex> hold(g_map_lock);
        const auto found = g_heard_arguments.find(list);
        if (found != g_heard_arguments.end()) {
            arguments = found->second;
        }
    }
    if (arguments.empty()) {
        logf("[fsr map] %s shines with nothing FSR set on list %p heard\n", pass.c_str(), static_cast<const void*>(list));
        return;
    }
    for (const auto& [parameter, a] : arguments) {
        if (a.kind == 2) {
            logf("[fsr map] %s shines with constants at root parameter %u: address 0x%llx\n", pass.c_str(), parameter,
                 a.value);
            continue;
        }
        if (!a.in_heap) {
            logf("[fsr map] %s shines with a table at root parameter %u that lies in no heap shaders can see (0x%llx)\n",
                 pass.c_str(), parameter, a.value);
            continue;
        }
        unsigned long long cpu = 0, step = 0;
        AcquireSRWLockShared(&g_heaps_lock);
        for (const HeapRange& r : g_heaps) {
            if (r.pc_gpu && a.value >= r.pc_gpu && a.value < r.pc_gpu + r.bytes) {
                cpu = r.pc_cpu + (a.value - r.pc_gpu);
                step = g_device && g_device->pc
                           ? static_cast<ID3D12Device*>(g_device->pc)
                                 ->GetDescriptorHandleIncrementSize(static_cast<D3D12_DESCRIPTOR_HEAP_TYPE>(r.type))
                           : 0;
                break;
            }
        }
        ReleaseSRWLockShared(&g_heaps_lock);
        // A table has a place for every register and most stay empty: the walk goes over the empty ones, up to the
        // next table set on the same list (or 24 places).
        int limit = 24;
        for (const auto& [other_parameter, other] : arguments) {
            if (other.kind == 1 && other.in_heap && step && other.value > a.value &&
                (other.value - a.value) / step < static_cast<unsigned long long>(limit)) {
                limit = static_cast<int>((other.value - a.value) / step);
            }
        }
        std::string places;
        int count = 0;
        for (int k = 0; cpu && step && k < limit; ++k) {
            HeardView v;
            std::string name;
            {
                std::lock_guard<std::mutex> hold(g_map_lock);
                const auto found = g_heard_views.find(cpu + k * step);
                if (found == g_heard_views.end()) {
                    continue;
                }
                v = found->second;
                const auto named = g_heard_names.find(v.pc);
                if (named != g_heard_names.end()) {
                    name = named->second;
                }
            }
            char part[224];
            if (v.of_nothing) {
                std::snprintf(part, sizeof(part), " | place %d: to %s, of nothing", k, v.slot == 19 ? "write" : "read");
            } else {
                std::snprintf(part, sizeof(part), " | place %d: to %s \"%s\" %llu x %u, format %u (view format %u)", k,
                              v.slot == 19 ? "write" : "read", name.c_str(), v.width, v.height, v.format, v.view_format);
            }
            places += part;
            ++count;
        }
        logf("[fsr map] %s shines with a table at root parameter %u (heap place 0x%llx, %d place(s) looked at): %d view(s) "
             "heard%s\n",
             pass.c_str(), parameter, cpu, limit, count, places.empty() ? " - none" : places.c_str());
    }
}

// What FSR does with a pass on a command list: setting it, and asking it to shine (its work, held for now).
void heard_on_list(const Wrap* list, const void* pipeline, const char* what) {
    static std::atomic<int> shown{0};
    std::string name;
    if (!is_fsr(pipeline, &name)) {
        return;
    }
    if (shown.fetch_add(1) < 48) {
        logf("[fsr shader] list %p: %s %s\n", static_cast<const void*>(list), what, name.c_str());
    }
    if (std::strncmp(what, "FSR asks", 8) == 0) {
        say_at_shine(list, name);
    }
}

// The calls of the game's FSR that the weave hands on by the public order unchanged (forward_thunk; ExCorvus,
// 2026-12-02: "build it"): listened to, the first six of each kind and slot, at most 400 - which slot, from where,
// each argument as an object (a wrapper, a bare PC object, a place holding one after the call), and what came back.
void heard_forward(const Wrap* self, int slot, void* const* a, void* returns_to, HRESULT result) {
    if (slot == 6 && self->pc && std::strstr(self->kind ? self->kind : "", "resource")) {
        heard_name(self->pc, a[0]);  // the public SetName: the name FSR gives one of its pictures
    }
    static std::mutex lock;
    static std::map<std::pair<int, int>, int> seen;
    static int total = 0;
    {
        std::lock_guard<std::mutex> hold(lock);
        int& n = seen[{self->kind_id, slot}];
        if (n >= 6 || total >= 400) {
            return;
        }
        ++n;
        ++total;
    }
    std::string args;
    for (int i = 0; i < 6; ++i) {
        char t[40];
        std::snprintf(t, sizeof(t), "%s%p", i ? ", " : "", a[i]);
        args += t;
        args += described(a[i]);
    }
    logf("[fsr heard] %s %p, slot %d (offset 0x%x), handed on to the PC object as asked (returns to %p%s): %s - came "
         "back 0x%lx\n",
         self->kind, static_cast<const void*>(self), slot, slot * 8, returns_to, where(returns_to).c_str(), args.c_str(),
         static_cast<unsigned long>(result));
}

}  // namespace fsr_shader

void note_fsr_declared(const Wrap* object, const void* container, unsigned long long bytes);

HRESULT __stdcall w_device_slot62(Wrap* self, void* description, void* zero1, void* zero2, void* identifier,
                                  void** out) {
    if (out) {
        *out = nullptr;
    }
    if (!description || !out) {
        return 0x80070057L;
    }
    const flow::Timer timer;
    lighting_map::note(62, _ReturnAddress());
    D3D12_COMPUTE_PIPELINE_STATE_DESC pc{};
    std::memcpy(&pc, description, sizeof(pc));
    // The request by its contents: the shader's bytes, the root signature, and the rest of the description.
    void* const program_signature = pc.pRootSignature;
    unsigned long long key = 0;
    if (measuring()) {
        key = flow::hash(&pc.NodeMask, sizeof(pc) - offsetof(D3D12_COMPUTE_PIPELINE_STATE_DESC, NodeMask));
        key = flow::hash(&program_signature, sizeof(program_signature), key);
    }
    if (measuring() && pc.CS.pShaderBytecode && pc.CS.BytecodeLength <= 0x1000000 &&
        can_read(pc.CS.pShaderBytecode, static_cast<std::size_t>(pc.CS.BytecodeLength))) {
        key = flow::hash(pc.CS.pShaderBytecode, static_cast<std::size_t>(pc.CS.BytecodeLength), key);
    }
    code_place::count(62, is_plain_pc_shader(pc.CS.pShaderBytecode, pc.CS.BytecodeLength) ? "PC container"
                                                                                           : "console container",
                      pc.CS.pShaderBytecode);
    if (!is_plain_pc_shader(pc.CS.pShaderBytecode, pc.CS.BytecodeLength)) {
        // A calculating shader of the program's own: its container carries the GPU's own machine code. It goes to the
        // graphics card as the same shader in the card's own words (AGENTS.md rule 9): the container is handed
        // unchanged to the PC device, whose dxil-spirv reads the machine code through its door (vkd3d-xbox,
        // subprojects/dxil-spirv/bc/module_xbox_ir.cpp) and writes the PC shader. A shader the door cannot read yet
        // is handed back unchanged, as before; the door's own log line ("xbox door: ...") names what stopped it.
        log_console_shader_parts(pc.CS.pShaderBytecode, pc.CS.BytecodeLength);
        note_compute_ray_census(pc.CS.pShaderBytecode, pc.CS.BytecodeLength);
        const unsigned long long bytes = static_cast<unsigned long long>(pc.CS.BytecodeLength);
        if (fsr_shader::from_game_fsr(_ReturnAddress())) {
            bool copied = false;
            unsigned long long n = 0;
            Wrap* const kept = unchanged::hand_back(pc.CS.pShaderBytecode, bytes, copied, n);
            kept->kind = "pipeline state (the game's FSR's own shader, kept as FSR gave it)";
            fsr_shader::fill_listeners(kept->vt, std::make_integer_sequence<int, kVtableSlots - 3>{});
            note_fsr_declared(kept, pc.CS.pShaderBytecode, bytes);
            kept->vt[6] = reinterpret_cast<void*>(&fsr_shader::name_it);
            kept->vt[7] = reinterpret_cast<void*>(&w_get_device);
            kept->vt[11] = reinterpret_cast<void*>(&fsr_shader::slot11);
            fsr_shader::keep(kept);
            *out = kept;
            static std::atomic<int> said{0};
            if (said.fetch_add(1) < 8) {
                logf("[fsr shader] device slot 62 (returns to %p%s): the game's FSR's own calculating shader (%llu "
                     "bytes%s) - the door is not asked; kept as FSR gave it, object %p\n",
                     _ReturnAddress(), fsr_shader::where(_ReturnAddress()).c_str(), bytes,
                     copied ? "" : ", its bytes could not be copied", static_cast<void*>(kept));
            }
            flow::done(0, timer, key, program_signature, 0, true, false);
            return 0;
        }
        static std::once_flag once;
        void* const returns_to = _ReturnAddress();
        std::call_once(once, [&] {
            HMODULE caller = nullptr;
            char file[MAX_PATH] = "a place in no loaded library";
            unsigned long long offset = 0;
            if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                   static_cast<const char*>(returns_to), &caller) &&
                GetModuleFileNameA(caller, file, sizeof(file))) {
                offset = reinterpret_cast<unsigned long long>(returns_to) - reinterpret_cast<unsigned long long>(caller);
            }
            logf("device slot 62 (returns to %p = %s +0x%llx): the first calculating shader of the program's (%llu "
                 "bytes, arguments 3 and 4: %p %p) goes to the PC device through the door\n",
                 returns_to, file, offset, bytes, zero1, zero2);
        });
        D3D12_COMPUTE_PIPELINE_STATE_DESC through = pc;
        through.pRootSignature = static_cast<ID3D12RootSignature*>(to_pc(pc.pRootSignature));
        void* made = nullptr;
        LARGE_INTEGER inside;
        QueryPerformanceCounter(&inside);
        const HRESULT hr = static_cast<ID3D12Device*>(self->pc)->CreateComputePipelineState(
            &through, *pc_identifier(kPipeline), &made);
        flow::device_us += static_cast<unsigned long long>(flow::microseconds_since(inside));
        static std::atomic<unsigned long long> reached{0}, waiting{0};
        if (hr == 0 && made) {
            // The door's own fingerprint of the container (FNV-1a over its bytes), to name the frame's jobs with it.
            Wrap* const wrapped = wrap_kind(made, kPipeline);
            unsigned long long print = 1469598103934665603ull;
            for (unsigned long long i = 0; i < bytes; ++i) {
                print = (print ^ static_cast<const unsigned char*>(pc.CS.pShaderBytecode)[i]) * 1099511628211ull;
            }
            wrapped->shader_print = print;
            wrapped->shader_bytes = bytes;
            *out = wrapped;
            const unsigned long long n = ++reached;
            if (n <= 8 || (n & (n - 1)) == 0) {
                logf("device slot 62: a calculating shader of the program's (%llu bytes) reached the graphics card "
                     "through the door; %llu so far, %llu not yet\n",
                     bytes, n, waiting.load());
            }
            want(_ReturnAddress(), "7 pipelines | slot 62, a compute pipeline of the program's own shader | made "
                                   "through the door");
            flow::done(0, timer, key, program_signature, 0, true);
            return 0;
        }
        const unsigned long long w = ++waiting;
        want(_ReturnAddress(), "7 pipelines | slot 62, a compute pipeline of the program's own shader | not made yet "
                               "through the door: handed back unchanged");
        bool copied = false;
        unsigned long long n = 0;
        *out = unchanged::hand_back(pc.CS.pShaderBytecode, bytes, copied, n);
        if (w <= 8 || (w & (w - 1)) == 0) {
            logf("device slot 62: a calculating shader of the program's (%llu bytes%s) not made yet through the door "
                 "(the PC device answered 0x%lx; the door's line says why) - handed back unchanged; %llu not yet, "
                 "%llu reached the card\n",
                 bytes, copied ? "" : ", its bytes could not be copied", static_cast<unsigned long>(hr), w,
                 reached.load());
        }
        flow::done(0, timer, key, program_signature, 0, true, false);
        return 0;
    }
    pc.pRootSignature = static_cast<ID3D12RootSignature*>(to_pc(pc.pRootSignature));
    auto* device = static_cast<ID3D12Device*>(self->pc);
    {
        // Named before it is handed over, so that a failure inside the PC device still says which shader it was:
        // the size and the first 8 bytes of the container's checksum (bytes 4-11 of its header).
        unsigned long long checksum = 0;
        if (pc.CS.BytecodeLength >= 12) {
            std::memcpy(&checksum, static_cast<const unsigned char*>(pc.CS.pShaderBytecode) + 4, sizeof(checksum));
        }
        logf("device slot 62: handing a compute pipeline of a PC shader (%llu bytes, checksum %016llx) to the PC "
             "device\n",
             static_cast<unsigned long long>(pc.CS.BytecodeLength), checksum);
    }
    LARGE_INTEGER inside;
    QueryPerformanceCounter(&inside);
    HRESULT hr = device->CreateComputePipelineState(&pc, *static_cast<const GUID*>(identifier), out);
    if (hr == static_cast<HRESULT>(0x80004002L)) {
        hr = device->CreateComputePipelineState(&pc, *pc_identifier(kPipeline), out);
    }
    flow::device_us += static_cast<unsigned long long>(flow::microseconds_since(inside));
    windows_check::compute(pc.pRootSignature, pc.CS.pShaderBytecode, static_cast<std::size_t>(pc.CS.BytecodeLength), hr);
    if (hr == 0 && *out) {
        *out = wrap_kind(*out, kPipeline);
    }
    flow::done(0, timer, key, program_signature, hr, *out != nullptr);
    want(_ReturnAddress(), "7 pipelines | slot 62, a compute pipeline of a PC shader | %s",
         hr == 0 ? "made" : "not made: the PC device refused it");
    logf("device slot 62 (returns to %p): a compute pipeline of a PC shader (%llu bytes, arguments 3 and 4: %p %p) "
         "made by the PC device, 0x%lx\n",
         _ReturnAddress(), static_cast<unsigned long long>(pc.CS.BytecodeLength), zero1, zero2,
         static_cast<unsigned long>(hr));
    return hr;
}

// Device slot 86: (device, {stream size, stream}, identifier, out), the three arguments of the public
// CreatePipelineState (old map; not re-read). Slot 67 is not this call: from the image's
// call at image+0x24800db its first argument is not a {size, stream} pair (boot b172), so it stays not provided
// until its shape is read. The stream itself walks by the public
// subobject shapes (boots b170-b171); its shader stages hold the console's packed programs, which the PC device
// refuses. So the weave writes each one as a PC shader bound to the weave's layout (shader_pc.hpp), names the
// weave's one root signature instead of the game's, and hands the rest of the stream on unchanged.
template <typename T>
void stream_shape(std::size_t& payload_at, std::size_t& whole) {
    payload_at = (4 + alignof(T) - 1) / alignof(T) * alignof(T);
    whole = (payload_at + sizeof(T) + 7) / 8 * 8;
}

bool stream_subobject(unsigned type, std::size_t& payload_at, std::size_t& whole) {
    switch (type) {
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_ROOT_SIGNATURE: stream_shape<void*>(payload_at, whole); return true;
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VS:
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS:
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DS:
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_HS:
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_GS:
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_CS:
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_AS:
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_MS: stream_shape<D3D12_SHADER_BYTECODE>(payload_at, whole); return true;
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_STREAM_OUTPUT: stream_shape<D3D12_STREAM_OUTPUT_DESC>(payload_at, whole); return true;
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_BLEND: stream_shape<D3D12_BLEND_DESC>(payload_at, whole); return true;
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_SAMPLE_MASK:
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_IB_STRIP_CUT_VALUE:
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PRIMITIVE_TOPOLOGY:
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL_FORMAT:
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_NODE_MASK:
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_FLAGS: stream_shape<UINT>(payload_at, whole); return true;
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RASTERIZER: stream_shape<D3D12_RASTERIZER_DESC>(payload_at, whole); return true;
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL: stream_shape<D3D12_DEPTH_STENCIL_DESC>(payload_at, whole); return true;
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_INPUT_LAYOUT: stream_shape<D3D12_INPUT_LAYOUT_DESC>(payload_at, whole); return true;
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RENDER_TARGET_FORMATS: stream_shape<D3D12_RT_FORMAT_ARRAY>(payload_at, whole); return true;
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_SAMPLE_DESC: stream_shape<DXGI_SAMPLE_DESC>(payload_at, whole); return true;
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_CACHED_PSO: stream_shape<D3D12_CACHED_PIPELINE_STATE>(payload_at, whole); return true;
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL1: stream_shape<D3D12_DEPTH_STENCIL_DESC1>(payload_at, whole); return true;
    case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VIEW_INSTANCING: stream_shape<D3D12_VIEW_INSTANCING_DESC>(payload_at, whole); return true;
    default: return false;
    }
}

const whiwhi::weave::ShaderChunk* chunk_named(const whiwhi::weave::ShaderContainer& parts, const char* name) {
    for (const whiwhi::weave::ShaderChunk& chunk : parts.chunks) {
        if (std::strcmp(chunk.name, name) == 0) {
            return &chunk;
        }
    }
    return nullptr;
}

whiwhi::weave::Signature signature_of(const whiwhi::weave::ShaderContainer& parts, const std::uint8_t* container,
                                      std::uint32_t bytes, const char* name) {
    whiwhi::weave::Signature none;
    const whiwhi::weave::ShaderChunk* chunk = parts.ok() ? chunk_named(parts, name) : nullptr;
    if (!chunk) {
        none.reason = "the container has no such part";
        return none;
    }
    if (static_cast<std::uint64_t>(chunk->offset) + 8 + chunk->size > bytes) {
        none.reason = "the part does not fit in the container";
        return none;
    }
    return whiwhi::weave::read_signature(name, container + chunk->offset + 8, chunk->size);
}

// One console shader container written as a PC shader, or refused with a reason: the packed program is unpacked,
// its module found and decoded, and the module's tables, the container's signatures and its declared resources
// are handed to the pass (shader_pc.hpp).
whiwhi::weave::PcShader translate_shader_container(const std::uint8_t* container, std::uint32_t bytes,
                                                   whiwhi::weave::PcStage stage) {
    using namespace whiwhi::weave;
    PcShader refused;
    const PackedProgram program = read_packed_program(container, bytes);
    if (!program.ok()) {
        refused.reason = "the packed program: " + program.reason;
        return refused;
    }
    const std::vector<std::uint8_t>& block = program.bytes;
    const ModuleProgram found = find_module_program(block.data(), block.size());
    if (!found.found) {
        refused.reason = "the module: " + found.reason;
        return refused;
    }
    const DecodedShader decoded =
        decode_shader(block.data() + found.code_offset, found.program_bytes, ShaderStage::kUnknown);
    if (!decoded.ok) {
        refused.reason = "the decode: " + decoded.bad_reason;
        return refused;
    }
    compiled_match::note_translated(block.data() + found.code_offset, found.program_bytes);
    const ModuleTables tables = read_module_tables(block.data(), block.size(), found);
    const ShaderContainer parts = read_shader_container(container, bytes);
    const Signature in = signature_of(parts, container, bytes, "ISG1");
    const Signature out = signature_of(parts, container, bytes, "OSG1");
    DeclaredResources declared;
    const ShaderChunk* validation = parts.ok() ? chunk_named(parts, "PSV0") : nullptr;
    if (validation && static_cast<std::uint64_t>(validation->offset) + 8 + validation->size <= bytes) {
        declared = read_declared_resources(container + validation->offset + 8, validation->size);
    }
    PcShaderInput input;
    input.stage = stage;
    input.program = &decoded;
    input.tables = &tables;
    input.inputs = &in;
    input.outputs = &out;
    input.declared = &declared;
    return write_pc_shader(input);
}

// Shaders already written, kept in memory for the whole run: the game names the same containers in many pipeline
// requests, so each one is written once. Found by a hash of the bytes and the stage, taken only when the stored
// bytes match exactly. Refusals are kept as well.
// An entry loaded from the shader store has no copy of the program's bytes (they stay in the installation and in
// the program's memory only); it is matched by the bytes' length, the stage and a second hash of the bytes.
struct TranslatedEntry {
    std::vector<std::uint8_t> original;
    whiwhi::weave::PcStage stage;
    std::shared_ptr<const whiwhi::weave::PcShader> shader;
    std::uint32_t bytes = 0;
    unsigned long long check = 0;
};
SRWLOCK g_translated_lock = SRWLOCK_INIT;
std::unordered_multimap<unsigned long long, TranslatedEntry> g_translated;
std::atomic<unsigned long long> g_translated_made{0}, g_translated_reused{0};

unsigned long long translated_check(const std::uint8_t* container, std::uint32_t bytes) {
    unsigned long long check = 0xcbf29ce484222325ull ^ 0x9e3779b97f4a7c15ull;
    for (std::uint32_t i = 0; i < bytes; ++i) {
        check = (check ^ container[i]) * 0x100000001b3ull;
        check ^= check >> 29;
    }
    return check;
}

// ---- the shader store (ExCorvus, 2026-11-28: "we need to pretranslate shaders. it is the CURRENT PROBLEM") --
// The time the shaders take to be written falls on time the program's own clock already counts. So every PC shader
// this library writes (and every refusal, with its reason) is kept in a file on this PC, and the file is loaded
// before the program's entry thread starts: by this library itself when it starts (DllMain at the end of this file),
// so that both ways of starting have it (until 2026-11-30 only the boot tool asked for it, and the program file
// started by Windows itself wrote every shader again on its own clock). The file is
// named by the translator's own code (WHIWHI_TRANSLATOR_HASH, a hash of its source files, CMakeLists.txt) and by
// kStoreCaller below, so a change to the translator starts a new store and never takes shaders an older one wrote,
// while a change elsewhere in the weave (a log line, an answer) keeps it: such a run would otherwise translate
// everything again on the program's clock (ExCorvus, 2026-11-28: the time would taint the results). The second
// translator (the program's own compute shaders) gets a store of its own. What is kept: per shader the hash, length
// and stage of the program's bytes (not the
// bytes), the PC container written for it, its bindings, or the reason it was refused. It stays on this PC, in
// %LOCALAPPDATA%\whiwhi\shader-store; nothing of it belongs in the repository.
namespace store {

SRWLOCK lock = SRWLOCK_INIT;
std::FILE* file = nullptr;
std::string path;
bool tried = false;
constexpr std::uint32_t kRecord = 0x31535357u;  // "WSS1"

// How translated_shader below hands the program's shaders to the translator and what it keeps of the answer. Raise
// it whenever that changes: the translator's own hash does not see this file.
constexpr unsigned kStoreCaller = 1;

std::string translator_name() {
#ifdef WHIWHI_TRANSLATOR_HASH
    char text[64];
    std::snprintf(text, sizeof(text), "translator-%s-%u", WHIWHI_TRANSLATOR_HASH, kStoreCaller);
    return text;
#else
    return std::string();
#endif
}

std::string library_hash() {
    HMODULE self = nullptr;
    char name[MAX_PATH] = {};
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<const char*>(&library_hash), &self) ||
        !GetModuleFileNameA(self, name, sizeof(name))) {
        return std::string();
    }
    std::FILE* f = std::fopen(name, "rb");
    if (!f) {
        return std::string();
    }
    unsigned long long h = 1469598103934665603ull;
    std::vector<unsigned char> chunk(1 << 16);
    for (std::size_t n; (n = std::fread(chunk.data(), 1, chunk.size(), f)) > 0;) {
        for (std::size_t i = 0; i < n; ++i) {
            h = (h ^ chunk[i]) * 1099511628211ull;
        }
    }
    std::fclose(f);
    char text[24];
    std::snprintf(text, sizeof(text), "%016llx", h);
    return text;
}

// Called with the lock held exclusively.
bool open_path() {
    if (tried) {
        return !path.empty();
    }
    tried = true;
    char base[MAX_PATH] = {};
    const DWORD n = GetEnvironmentVariableA("LOCALAPPDATA", base, sizeof(base));
    std::string hash = translator_name();
    if (hash.empty()) {
        hash = library_hash();  // built without the translator's hash: one store per build of this library
    }
    if (n == 0 || n >= sizeof(base) || hash.empty()) {
        logf("[shader store] no place for it (LOCALAPPDATA or this library's file not readable) - not kept\n");
        return false;
    }
    std::string folder = std::string(base) + "\\whiwhi";
    CreateDirectoryA(folder.c_str(), nullptr);
    folder += "\\shader-store";
    CreateDirectoryA(folder.c_str(), nullptr);
    path = folder + "\\" + hash + ".bin";
    return true;
}

void put_u32(std::vector<std::uint8_t>& out, std::uint32_t v) {
    out.insert(out.end(), reinterpret_cast<const std::uint8_t*>(&v), reinterpret_cast<const std::uint8_t*>(&v) + 4);
}
void put_u64(std::vector<std::uint8_t>& out, unsigned long long v) {
    out.insert(out.end(), reinterpret_cast<const std::uint8_t*>(&v), reinterpret_cast<const std::uint8_t*>(&v) + 8);
}

void keep(unsigned long long key, unsigned long long check, std::uint32_t bytes, whiwhi::weave::PcStage stage,
          const whiwhi::weave::PcShader& shader) {
    std::vector<std::uint8_t> record;
    put_u32(record, kRecord);
    put_u64(record, key);
    put_u64(record, check);
    put_u32(record, bytes);
    put_u32(record, static_cast<std::uint32_t>(stage));
    put_u32(record, shader.ok ? 1u : 0u);
    put_u32(record, static_cast<std::uint32_t>(shader.reason.size()));
    record.insert(record.end(), shader.reason.begin(), shader.reason.end());
    put_u32(record, static_cast<std::uint32_t>(shader.container.size()));
    record.insert(record.end(), shader.container.begin(), shader.container.end());
    put_u32(record, static_cast<std::uint32_t>(shader.bindings.size()));
    for (const auto& b : shader.bindings) {
        const auto* p = reinterpret_cast<const std::uint8_t*>(&b);
        record.insert(record.end(), p, p + sizeof(b));
    }
    AcquireSRWLockExclusive(&lock);
    if (!file && open_path()) {
        file = std::fopen(path.c_str(), "ab");
    }
    if (file) {
        std::fwrite(record.data(), 1, record.size(), file);
        std::fflush(file);
    }
    ReleaseSRWLockExclusive(&lock);
}

}  // namespace store

std::shared_ptr<const whiwhi::weave::PcShader> translated_shader(const std::uint8_t* container, std::uint32_t bytes,
                                                                 whiwhi::weave::PcStage stage) {
    if (measuring()) {
        // The container's own fingerprint of its shader (the 'HASH' part: a flags word and 16 bytes).
        const whiwhi::weave::ShaderContainer parts = whiwhi::weave::read_shader_container(container, bytes);
        const whiwhi::weave::ShaderChunk* hash = parts.ok() ? chunk_named(parts, "HASH") : nullptr;
        if (hash && hash->size >= 20 && static_cast<std::uint64_t>(hash->offset) + 8 + 20 <= bytes) {
            fingerprints::add(fingerprints::g_containers, container + hash->offset + 12, 16);
        }
    }
    unsigned long long key = 1469598103934665603ull ^ static_cast<unsigned long long>(stage);
    for (std::uint32_t i = 0; i < bytes; ++i) {
        key = (key ^ container[i]) * 1099511628211ull;
    }
    unsigned long long check = 0;
    bool checked = false;
    const auto same = [&](const TranslatedEntry& entry) {
        if (entry.stage != stage) {
            return false;
        }
        if (entry.original.empty()) {
            if (entry.bytes != bytes) {
                return false;
            }
            if (!checked) {
                check = translated_check(container, bytes);
                checked = true;
            }
            return entry.check == check;
        }
        return entry.original.size() == bytes && std::memcmp(entry.original.data(), container, bytes) == 0;
    };
    AcquireSRWLockShared(&g_translated_lock);
    for (auto [at, end] = g_translated.equal_range(key); at != end; ++at) {
        if (same(at->second)) {
            auto shader = at->second.shader;
            const bool from_store = at->second.original.empty();
            ReleaseSRWLockShared(&g_translated_lock);
            ++g_translated_reused;
            if (from_store) {
                ++flow::from_store;
            }
            return shader;
        }
    }
    ReleaseSRWLockShared(&g_translated_lock);
    LARGE_INTEGER writing;
    QueryPerformanceCounter(&writing);
    auto made = std::make_shared<const whiwhi::weave::PcShader>(translate_shader_container(container, bytes, stage));
    flow::translation_us += static_cast<unsigned long long>(flow::microseconds_since(writing));
    ++flow::translations;
    AcquireSRWLockExclusive(&g_translated_lock);
    for (auto [at, end] = g_translated.equal_range(key); at != end; ++at) {
        if (same(at->second)) {  // another thread wrote it meanwhile
            made = at->second.shader;
            ReleaseSRWLockExclusive(&g_translated_lock);
            ++g_translated_reused;
            return made;
        }
    }
    g_translated.emplace(key, TranslatedEntry{std::vector<std::uint8_t>(container, container + bytes), stage, made,
                                              bytes, 0});
    ReleaseSRWLockExclusive(&g_translated_lock);
    ++g_translated_made;
    store::keep(key, checked ? check : translated_check(container, bytes), bytes, stage, *made);
    return made;
}

unsigned long long load_shader_store() {
    using whiwhi::weave::PcBinding;
    using whiwhi::weave::PcShader;
    using whiwhi::weave::PcStage;
    LARGE_INTEGER start;
    QueryPerformanceCounter(&start);
    std::vector<std::uint8_t> data;
    std::string path;
    // Each lock is let go of on every way out, also when memory runs out while the file is read or its records are
    // taken in: the program's own pipeline requests wait for the same locks later.
    AcquireSRWLockExclusive(&store::lock);
    try {
        if (store::open_path()) {
            path = store::path;
            if (std::FILE* f = std::fopen(path.c_str(), "rb")) {
                std::fseek(f, 0, SEEK_END);
                const long size = std::ftell(f);
                std::fseek(f, 0, SEEK_SET);
                if (size > 0) {
                    try {
                        data.resize(static_cast<std::size_t>(size));
                        data.resize(std::fread(data.data(), 1, data.size(), f));
                    } catch (...) {
                        std::fclose(f);
                        throw;
                    }
                }
                std::fclose(f);
            }
        }
    } catch (...) {
        ReleaseSRWLockExclusive(&store::lock);
        throw;
    }
    ReleaseSRWLockExclusive(&store::lock);
    if (path.empty()) {
        return 0;
    }
    std::size_t at = 0;
    const auto take = [&](void* out, std::size_t n) {
        if (at + n > data.size()) {
            return false;
        }
        std::memcpy(out, data.data() + at, n);
        at += n;
        return true;
    };
    unsigned long long loaded = 0, refusals = 0;
    bool broken = false;
    AcquireSRWLockExclusive(&g_translated_lock);
    try {
        while (at < data.size()) {
            std::uint32_t mark = 0, bytes = 0, stage = 0, ok = 0, length = 0, count = 0;
            unsigned long long key = 0, check = 0;
            auto shader = std::make_shared<PcShader>();
            if (!take(&mark, 4) || mark != store::kRecord || !take(&key, 8) || !take(&check, 8) ||
                !take(&bytes, 4) || !take(&stage, 4) || !take(&ok, 4) || !take(&length, 4) ||
                at + length > data.size()) {
                broken = true;
                break;
            }
            shader->ok = ok != 0;
            shader->reason.assign(reinterpret_cast<const char*>(data.data() + at), length);
            at += length;
            if (!take(&length, 4) || at + length > data.size()) {
                broken = true;
                break;
            }
            shader->container.assign(data.begin() + static_cast<std::ptrdiff_t>(at),
                                     data.begin() + static_cast<std::ptrdiff_t>(at + length));
            at += length;
            if (!take(&count, 4) || at + static_cast<std::size_t>(count) * sizeof(PcBinding) > data.size()) {
                broken = true;
                break;
            }
            shader->bindings.resize(count);
            for (std::uint32_t i = 0; i < count; ++i) {
                take(&shader->bindings[i], sizeof(PcBinding));
            }
            g_translated.emplace(key, TranslatedEntry{{}, static_cast<PcStage>(stage), shader, bytes, check});
            ++loaded;
            refusals += shader->ok ? 0 : 1;
        }
    } catch (...) {
        ReleaseSRWLockExclusive(&g_translated_lock);
        throw;
    }
    ReleaseSRWLockExclusive(&g_translated_lock);
    logf("[shader store] loaded %llu written shaders (%llu of them refusals, kept with their reason) from %s in "
         "%.2f s, before the program starts%s\n",
         loaded, refusals, path.c_str(), flow::microseconds_since(start) / 1e6,
         broken ? "; the file ends in a record that is not whole - read up to it" : "");
    return loaded;
}


// Why requests were not answered with a pipeline, counted per reason; each new reason is logged once.
SRWLOCK g_pipeline_refusals_lock = SRWLOCK_INIT;
std::map<std::string, unsigned long long> g_pipeline_refusals;

void note_pipeline_refusal(const std::string& reason) {
    AcquireSRWLockExclusive(&g_pipeline_refusals_lock);
    const bool first = ++g_pipeline_refusals[reason] == 1;
    const std::size_t reasons = g_pipeline_refusals.size();
    ReleaseSRWLockExclusive(&g_pipeline_refusals_lock);
    if (first && reasons <= 64) {
        logf("device slot 86: a new reason a pipeline was not made: %s\n", reason.c_str());
    }
}

void log_pipeline_refusals() {
    AcquireSRWLockShared(&g_pipeline_refusals_lock);
    std::vector<std::pair<unsigned long long, std::string>> sorted;
    for (const auto& item : g_pipeline_refusals) {
        sorted.emplace_back(item.second, item.first);
    }
    ReleaseSRWLockShared(&g_pipeline_refusals_lock);
    std::sort(sorted.rbegin(), sorted.rend());
    logf("device slot 86 (whole run): shader translations %llu written, %llu taken from memory; %zu reason(s) a "
         "pipeline was not made\n",
         g_translated_made.load(), g_translated_reused.load(), sorted.size());
    for (std::size_t i = 0; i < sorted.size() && i < 40; ++i) {
        logf("device slot 86 (whole run): %llu x  %s\n", sorted[i].first, sorted[i].second.c_str());
    }
}

// A count (ExCorvus, 2026-11-27: "the missing pipelines is the raytracing"): for every pipeline request of slot 86,
// whether one of its shaders holds the GPU's ray test against an acceleration structure, and a fingerprint of each
// shader, counted per answer (made, or the reason it was not made). The ray test is MIMG opcode 0xe6
// (image_bvh_intersect_ray) or 0xe7 (image_bvh64_intersect_ray) on this GPU generation (LLVM
// AMDGPU/MIMGInstructions.td, the gfx10 column of mimgopc). Numbers only; nothing of a shader is kept.
struct RayShader {
    bool known = false;
    bool ray = false;
};
struct RayAnswer {
    unsigned long long with_ray = 0, without = 0, unread = 0;
    std::unordered_set<unsigned long long> ray_shaders, other_shaders;
};
SRWLOCK g_ray_lock = SRWLOCK_INIT;
std::unordered_map<unsigned long long, RayShader> g_ray_shaders;
std::map<std::string, RayAnswer> g_ray_answers;
unsigned long long g_ray_requests = 0;

unsigned long long shader_fingerprint(const std::uint8_t* bytes, std::size_t size) {
    unsigned long long h = 1469598103934665603ull;  // FNV-1a
    for (std::size_t i = 0; i < size; ++i) {
        h = (h ^ bytes[i]) * 1099511628211ull;
    }
    return h ^ size;
}

RayShader read_ray_shader(const std::uint8_t* container, std::size_t size) {
    using namespace whiwhi::weave;
    RayShader result;
    const PackedProgram program = read_packed_program(container, size);
    if (!program.ok()) {
        return result;
    }
    const ModuleProgram module = find_module_program(program.bytes.data(), program.bytes.size());
    if (!module.found || module.code_offset + module.program_bytes > program.bytes.size()) {
        return result;
    }
    std::vector<std::uint32_t> words(module.program_bytes / 4);
    std::memcpy(words.data(), program.bytes.data() + module.code_offset, words.size() * 4);
    std::vector<WalkStep> steps;
    walk_program(words.data(), words.size(), &steps);
    result.known = true;
    for (const WalkStep& step : steps) {
        if (step.format == WalkFormat::kMimg && (step.opcode == 0xE6 || step.opcode == 0xE7)) {
            result.ray = true;
            break;
        }
    }
    return result;
}

void log_ray_census_locked() {
    logf("[ray census] after %llu pipeline requests of slot 86 (%zu different shaders read):\n", g_ray_requests,
         g_ray_shaders.size());
    for (const auto& item : g_ray_answers) {
        const RayAnswer& a = item.second;
        logf("[ray census]   %s: %llu with the ray test, %llu without, %llu not read; different shaders: %zu with the "
             "ray test, %zu without\n",
             item.first.c_str(), a.with_ray, a.without, a.unread, a.ray_shaders.size(), a.other_shaders.size());
    }
}

void note_ray_census(const std::vector<std::uint8_t>& stream, const std::string& answer) {
    if (!measuring()) {
        return;
    }
    std::vector<std::pair<const std::uint8_t*, std::size_t>> containers;
    for (std::size_t at = 0; at + 4 <= stream.size();) {
        unsigned type = 0;
        std::memcpy(&type, stream.data() + at, 4);
        std::size_t payload_at = 0, whole = 0;
        if (!stream_subobject(type, payload_at, whole) || at + whole > stream.size()) {
            break;
        }
        if (type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VS || type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS) {
            D3D12_SHADER_BYTECODE code;
            std::memcpy(&code, stream.data() + at + payload_at, sizeof(code));
            if (code.pShaderBytecode && code.BytecodeLength && code.BytecodeLength <= 0x1000000 &&
                can_read(code.pShaderBytecode, static_cast<std::size_t>(code.BytecodeLength))) {
                containers.emplace_back(static_cast<const std::uint8_t*>(code.pShaderBytecode),
                                        static_cast<std::size_t>(code.BytecodeLength));
            }
        }
        at += whole;
    }
    std::vector<std::pair<unsigned long long, RayShader>> read;
    for (const auto& c : containers) {
        const unsigned long long print = shader_fingerprint(c.first, c.second);
        AcquireSRWLockShared(&g_ray_lock);
        const auto found = g_ray_shaders.find(print);
        const bool have = found != g_ray_shaders.end();
        RayShader shader = have ? found->second : RayShader{};
        ReleaseSRWLockShared(&g_ray_lock);
        if (!have) {
            shader = read_ray_shader(c.first, c.second);
        }
        read.emplace_back(print, shader);
    }
    AcquireSRWLockExclusive(&g_ray_lock);
    RayAnswer& a = g_ray_answers[answer];
    bool ray = false, unread = false;
    for (const auto& r : read) {
        g_ray_shaders.emplace(r.first, r.second);
        unread = unread || !r.second.known;
        ray = ray || r.second.ray;
        (r.second.ray ? a.ray_shaders : a.other_shaders).insert(r.first);
    }
    if (ray) {
        ++a.with_ray;
    } else if (unread || read.empty()) {
        ++a.unread;
    } else {
        ++a.without;
    }
    const unsigned long long n = ++g_ray_requests;
    if (n >= 1024 && ((n & (n - 1)) == 0 || n % 8192 == 0)) {
        log_ray_census_locked();
    }
    ReleaseSRWLockExclusive(&g_ray_lock);
}

// The same count for the program's own compute shaders of slot 62 (ExCorvus, 2026-11-28: "the last ones are the
// raytracing ones"): each different shader read once for the ray test; logged at every power of two of the
// requests, with the process time. Numbers only.
void note_compute_ray_census(const void* bytes, unsigned long long length) {
    if (!measuring()) {
        return;
    }
    static std::mutex m;
    static std::unordered_map<unsigned long long, RayShader> shaders;
    static unsigned long long requests = 0, with_ray = 0, unread = 0;
    if (!bytes || !length || length > 0x1000000 || !can_read(bytes, static_cast<std::size_t>(length))) {
        return;
    }
    const auto* c = static_cast<const std::uint8_t*>(bytes);
    const unsigned long long print = shader_fingerprint(c, static_cast<std::size_t>(length));
    std::lock_guard<std::mutex> lock(m);
    static std::map<std::string, unsigned long long> why_unread;
    auto found = shaders.find(print);
    if (found == shaders.end()) {
        found = shaders.emplace(print, read_ray_shader(c, static_cast<std::size_t>(length))).first;
        if (!found->second.known) {
            // Why the reader stops on it: the packed program, or the module inside it.
            using namespace whiwhi::weave;
            const PackedProgram program = read_packed_program(c, static_cast<std::size_t>(length));
            std::string why;
            if (!program.ok()) {
                why = "the packed program: " + program.reason;
            } else {
                const ModuleProgram module = find_module_program(program.bytes.data(), program.bytes.size());
                why = module.found ? std::string("the module's program reaches past the unpacked bytes")
                                   : "the module: " + module.reason;
                if (!module.found && module.code_bytes >= 4 &&
                    module.code_offset + static_cast<std::uint64_t>(module.code_bytes) <= program.bytes.size()) {
                    // Where the walk stops (formats and numbers only): after the first end-of-program word, whether
                    // the rest walks on to more of them; on a word of no known format, its top bits and the step
                    // before it.
                    std::vector<std::uint32_t> words(module.code_bytes / 4);
                    std::memcpy(words.data(), program.bytes.data() + module.code_offset, words.size() * 4);
                    std::vector<WalkStep> steps;
                    const WalkResult walk = walk_program(words.data(), words.size(), &steps);
                    char part[200];
                    if (walk.reached_end) {
                        std::size_t at = walk.end_word_index + 1, ends = 0, filler_from = words.size();
                        bool unknown = false;
                        unsigned top = 0;
                        while (at < words.size()) {
                            bool all_filler = true;
                            for (std::size_t i = at; i < words.size(); ++i) {
                                all_filler = all_filler && words[i] == kModuleFillerWord;
                            }
                            if (all_filler) {
                                filler_from = at;
                                break;
                            }
                            const WalkResult more = walk_program(words.data() + at, words.size() - at);
                            if (!more.reached_end) {
                                unknown = more.stopped_unknown;
                                top = more.stopped_top_bits;
                                break;
                            }
                            ++ends;
                            at += more.end_word_index + 1;
                        }
                        std::snprintf(part, sizeof(part),
                                      " (first end at word %zu of %zu; after it %zu more end-of-program word(s) reached, "
                                      "%s)",
                                      walk.end_word_index, words.size(), ends,
                                      filler_from < words.size() || at >= words.size()
                                          ? "then only filler"
                                          : unknown ? "then a word of no known format" : "then the words run out");
                        why += part;
                        (void)top;
                    } else if (walk.stopped_unknown) {
                        const WalkStep* before = steps.empty() ? nullptr : &steps.back();
                        std::snprintf(part, sizeof(part), " (at word %zu of %zu, top bits 0x%x; the step before: %s %u)",
                                      walk.stopped_word_index, words.size(), walk.stopped_top_bits,
                                      before ? walk_format_name(before->format) : "none", before ? before->opcode : 0u);
                        why += part;
                    }
                }
            }
            const unsigned long long k = ++why_unread[why];
            if (k == 1 && why_unread.size() <= 16) {
                std::string kinds;
                char part[48];
                for (const ProgramDirectoryEntry& e : program.entries) {
                    std::snprintf(part, sizeof(part), " {kind 0x%x, %u bytes}", e.kind, e.size);
                    kinds += part;
                }
                logf("[ray census] compute, slot 62: a shader of %llu bytes not read - %s; its directory:%s\n", length,
                     why.c_str(), kinds.empty() ? " none" : kinds.c_str());
            }
        }
    }
    const unsigned long long n = ++requests;
    with_ray += found->second.ray ? 1 : 0;
    unread += found->second.known ? 0 : 1;
    if (n >= 8 && (n & (n - 1)) == 0) {
        std::size_t ray_shaders = 0, unread_shaders = 0;
        for (const auto& s : shaders) {
            ray_shaders += s.second.ray ? 1 : 0;
            unread_shaders += s.second.known ? 0 : 1;
        }
        logf("[ray census] compute, slot 62, %.1f s: after %llu requests of the program's own compute shaders: %llu "
             "with the ray test, %llu not read; different shaders %zu, %zu with the ray test, %zu not read\n",
             flow::run_seconds(), n, with_ray, unread, shaders.size(), ray_shaders, unread_shaders);
        for (const auto& item : why_unread) {
            logf("[ray census]   compute, not read: %llu x %s\n", item.second, item.first.c_str());
        }
    }
}

void log_ray_census() {
    AcquireSRWLockShared(&g_ray_lock);
    log_ray_census_locked();
    ReleaseSRWLockShared(&g_ray_lock);
}

// ---- a record of the game's root signatures next to its shader modules (a measurement) ---------------------
//
// WHIWHI_ROOT_SIGNATURE_RECORD=<file> writes, on the user's PC: every root signature the game makes (device slot
// 16), as the PC's own reader of root signatures reads the game's blob, and for each pipeline request, the
// shader modules' first table (which starting registers the console system fills, from which root parameter)
// and second table, next to the root signature the request names. Numbers and kinds only, nothing of the game's
// code. It answers whether the game's own root signatures say where each shader finds its data.
SRWLOCK g_rs_lock = SRWLOCK_INIT;
std::FILE* g_rs_file = nullptr;
std::map<const void*, unsigned> g_rs_ids;
std::set<std::pair<unsigned, unsigned long long>> g_rs_pairs;

std::FILE* rs_record() {
    static std::once_flag once;
    std::call_once(once, [] {
        char path[MAX_PATH] = {};
        if (GetEnvironmentVariableA("WHIWHI_ROOT_SIGNATURE_RECORD", path, sizeof(path)) > 0) {
            g_rs_file = std::fopen(path, "w");
            logf("root signature record: %s %s\n", path, g_rs_file ? "opened" : "could not be opened");
        }
    });
    return g_rs_file;
}

const char* range_type_name(D3D12_DESCRIPTOR_RANGE_TYPE type) {
    switch (type) {
    case D3D12_DESCRIPTOR_RANGE_TYPE_SRV: return "t";
    case D3D12_DESCRIPTOR_RANGE_TYPE_UAV: return "u";
    case D3D12_DESCRIPTOR_RANGE_TYPE_CBV: return "b";
    default: return "s";
    }
}

std::string describe_root_signature(const void* blob, std::size_t size) {
    using Create = HRESULT(WINAPI*)(const void*, SIZE_T, REFIID, void**);
    static const auto create = reinterpret_cast<Create>(
        GetProcAddress(LoadLibraryA("d3d12.dll"), "D3D12CreateVersionedRootSignatureDeserializer"));
    ID3D12VersionedRootSignatureDeserializer* reader = nullptr;
    if (!create || !blob || !can_read(blob, size) ||
        create(blob, size, __uuidof(ID3D12VersionedRootSignatureDeserializer), reinterpret_cast<void**>(&reader)) != 0 ||
        !reader) {
        return "(the PC reader does not read this blob)";
    }
    const D3D12_VERSIONED_ROOT_SIGNATURE_DESC* d = nullptr;
    std::string text;
    if (reader->GetRootSignatureDescAtVersion(D3D_ROOT_SIGNATURE_VERSION_1_1, &d) != 0 || !d) {
        reader->Release();
        return "(the PC reader does not give a version 1.1 description)";
    }
    const D3D12_ROOT_SIGNATURE_DESC1& r = d->Desc_1_1;
    char part[160];
    std::snprintf(part, sizeof(part), "flags 0x%x, %u parameter(s), %u fixed sampler(s):", r.Flags, r.NumParameters,
                  r.NumStaticSamplers);
    text += part;
    for (UINT p = 0; p < r.NumParameters; ++p) {
        const D3D12_ROOT_PARAMETER1& q = r.pParameters[p];
        switch (q.ParameterType) {
        case D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE:
            std::snprintf(part, sizeof(part), " | p%u table vis %u:", p, q.ShaderVisibility);
            text += part;
            for (UINT i = 0; i < q.DescriptorTable.NumDescriptorRanges; ++i) {
                const D3D12_DESCRIPTOR_RANGE1& g = q.DescriptorTable.pDescriptorRanges[i];
                std::snprintf(part, sizeof(part), " %s%u space %u x%d at %d", range_type_name(g.RangeType),
                              g.BaseShaderRegister, g.RegisterSpace,
                              g.NumDescriptors == UINT_MAX ? -1 : static_cast<int>(g.NumDescriptors),
                              g.OffsetInDescriptorsFromTableStart == D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND
                                  ? -1
                                  : static_cast<int>(g.OffsetInDescriptorsFromTableStart));
                text += part;
            }
            break;
        case D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS:
            std::snprintf(part, sizeof(part), " | p%u constants b%u space %u x%u vis %u", p, q.Constants.ShaderRegister,
                          q.Constants.RegisterSpace, q.Constants.Num32BitValues, q.ShaderVisibility);
            text += part;
            break;
        default:
            std::snprintf(part, sizeof(part), " | p%u root %s%u space %u vis %u", p,
                          q.ParameterType == D3D12_ROOT_PARAMETER_TYPE_CBV   ? "b"
                          : q.ParameterType == D3D12_ROOT_PARAMETER_TYPE_SRV ? "t"
                                                                             : "u",
                          q.Descriptor.ShaderRegister, q.Descriptor.RegisterSpace, q.ShaderVisibility);
            text += part;
            break;
        }
    }
    for (UINT s = 0; s < r.NumStaticSamplers; ++s) {
        std::snprintf(part, sizeof(part), " | fixed s%u space %u", r.pStaticSamplers[s].ShaderRegister,
                      r.pStaticSamplers[s].RegisterSpace);
        text += part;
    }
    reader->Release();
    return text;
}

// What a pass of the game's FSR declares about itself, in the public parts of its container - never its code (the
// 'ACCC' part is not opened): from 'PSV0' (the public layout) the thread-group size, the lane counts and the list of
// resources it reads and writes; from 'RTS0' its root signature, read by Windows' own reader. Written once a pass.
void note_fsr_declared(const Wrap* object, const void* container, unsigned long long bytes) {
    static std::atomic<int> said{0};
    if (said.fetch_add(1) >= 40 || !container || bytes < 32 || bytes > (1u << 24) ||
        !can_read(container, static_cast<std::size_t>(bytes))) {
        return;
    }
    const auto* data = static_cast<const std::uint8_t*>(container);
    const whiwhi::weave::ShaderContainer parts = whiwhi::weave::read_shader_container(data, static_cast<std::size_t>(bytes));
    if (!parts.ok()) {
        logf("[fsr map] object %p: its container's parts could not be read\n", static_cast<const void*>(object));
        return;
    }
    std::string text;
    char part[160];
    const whiwhi::weave::ShaderChunk* psv = chunk_named(parts, "PSV0");
    if (psv && static_cast<std::uint64_t>(psv->offset) + 8 + psv->size <= bytes && psv->size >= 8) {
        const std::uint8_t* payload = data + psv->offset + 8;
        std::uint32_t info = 0;
        std::memcpy(&info, payload, 4);
        if (info >= 24 && 4ull + info <= psv->size) {
            std::uint32_t lanes[2] = {};
            std::memcpy(lanes, payload + 4 + 16, 8);
            std::snprintf(part, sizeof(part), "lanes %u to %u", lanes[0], lanes[1]);
            text += part;
        }
        if (info >= 48 && 4ull + info <= psv->size) {
            std::uint32_t threads[3] = {};
            std::memcpy(threads, payload + 4 + 36, 12);
            std::snprintf(part, sizeof(part), ", thread group %u x %u x %u", threads[0], threads[1], threads[2]);
            text += part;
        }
        const whiwhi::weave::DeclaredResources declared = whiwhi::weave::read_declared_resources(payload, psv->size);
        if (!declared.found) {
            text += "; its resource list could not be read (" + declared.reason + ")";
        } else {
            unsigned samplers = 0, constants = 0, reads = 0, writes = 0;
            std::string each;
            for (const whiwhi::weave::DeclaredResource& r : declared.resources) {
                const char* kind = r.type == 1 ? "sampler" : r.type == 2 ? "constants"
                                   : r.type >= 3 && r.type <= 5 ? "read" : r.type >= 6 && r.type <= 9 ? "write" : "other";
                samplers += r.type == 1;
                constants += r.type == 2;
                reads += r.type >= 3 && r.type <= 5 ? r.upper - r.lower + 1 : 0;
                writes += r.type >= 6 && r.type <= 9 ? r.upper - r.lower + 1 : 0;
                if (each.size() < 700) {
                    std::snprintf(part, sizeof(part), " %s(type %u) space %u registers %u-%u;", kind, r.type, r.space,
                                  r.lower, r.upper);
                    each += part;
                }
            }
            std::snprintf(part, sizeof(part), "; declares %u to read, %u to write, %u constants, %u sampler(s):", reads,
                          writes, constants, samplers);
            text += part;
            text += each;
        }
    } else {
        text += "no 'PSV0' part";
    }
    logf("[fsr map] object %p (%llu bytes): %s\n", static_cast<const void*>(object), bytes, text.c_str());
    const whiwhi::weave::ShaderChunk* rts = chunk_named(parts, "RTS0");
    if (rts && static_cast<std::uint64_t>(rts->offset) + 8 + rts->size <= bytes) {
        logf("[fsr map] object %p, its own root signature: %s\n", static_cast<const void*>(object),
             describe_root_signature(data + rts->offset + 8, rts->size).c_str());
    }
}

bool shader_check_on();
void check_keep_signature(const void* object, const void* blob, std::size_t size);

HMODULE pc_d3d12();

// The PC root signature for one the program's own code creates (program_layout in shader_pc.hpp): the same
// parameters in the same order, with the same kinds, visibility and flags; what each parameter's shaders read is
// named by the parameter's number as register space. A descriptor table of N places gives its space one range
// of each kind (constant buffers, read-only and writable resources; or samplers) over places 0 to N - 1, from
// register 0, so that register k of space p is place k of the table whatever the shader holds there. The ranges
// have no end: on the console a table is the address the program sets, and its shaders read the place their own
// tables give, past the end of the root signature's ranges too (the shader table check, FINDINGS 2026-11-28: of
// 3,856 table resources, 2,255 sit at a place the named table's ranges do not have). Root constants, root buffers: register
// 0 of space p. The fixed samplers: register i of space 1024 (a calculating shader receives them as a table in s0:s1,
// which the door names in that space; the drawing pass refuses them). Returns an empty blob, with the reason, when the
// description cannot be read or written.
// shape gets one letter for each parameter (c root constants, b t u a root buffer, T a table of resources, S a
// table of samplers) and places each table's N.
thread_local std::string t_fixed_text;  // the fixed samplers of the description program_layout_signature read last

std::vector<std::uint8_t> program_layout_signature(const void* blob, std::size_t size, std::string& reason,
                                                   std::string& shape, std::vector<UINT>& places,
                                                   UINT& fixed_samplers, UINT& flags,
                                                   UINT& sampler_heap_parameter) {
    using Read = HRESULT(WINAPI*)(const void*, SIZE_T, REFIID, void**);
    using Write = HRESULT(WINAPI*)(const D3D12_VERSIONED_ROOT_SIGNATURE_DESC*, ID3DBlob**, ID3DBlob**);
    static const auto read =
        reinterpret_cast<Read>(GetProcAddress(pc_d3d12(), "D3D12CreateVersionedRootSignatureDeserializer"));
    static const auto write =
        reinterpret_cast<Write>(GetProcAddress(pc_d3d12(), "D3D12SerializeVersionedRootSignature"));
    std::vector<std::uint8_t> out;
    ID3D12VersionedRootSignatureDeserializer* reader = nullptr;
    if (!read || !write) {
        reason = "the PC library has no root signature reader or writer";
        return out;
    }
    if (!blob || !can_read(blob, size) ||
        read(blob, size, __uuidof(ID3D12VersionedRootSignatureDeserializer), reinterpret_cast<void**>(&reader)) != 0 ||
        !reader) {
        reason = "the PC library does not read the program's root signature";
        return out;
    }
    const D3D12_VERSIONED_ROOT_SIGNATURE_DESC* given = nullptr;
    if (reader->GetRootSignatureDescAtVersion(D3D_ROOT_SIGNATURE_VERSION_1_1, &given) != 0 || !given) {
        reader->Release();
        reason = "the PC library gives no version 1.1 description of it";
        return out;
    }
    const D3D12_ROOT_SIGNATURE_DESC1& r = given->Desc_1_1;
    fixed_samplers = r.NumStaticSamplers;
    t_fixed_text.clear();
    for (UINT s = 0; s < r.NumStaticSamplers && s < 16; ++s) {
        const D3D12_STATIC_SAMPLER_DESC& f = r.pStaticSamplers[s];
        char one[160];
        std::snprintf(one, sizeof(one),
                      "%s#%u: s%u space %u, filter 0x%x, address %u/%u/%u, bias %g, anisotropy %u, compare %u, border "
                      "%u, levels %g..%g",
                      s ? "; " : "", s, f.ShaderRegister, f.RegisterSpace, static_cast<unsigned>(f.Filter),
                      static_cast<unsigned>(f.AddressU), static_cast<unsigned>(f.AddressV),
                      static_cast<unsigned>(f.AddressW), f.MipLODBias, f.MaxAnisotropy,
                      static_cast<unsigned>(f.ComparisonFunc), static_cast<unsigned>(f.BorderColor), f.MinLOD, f.MaxLOD);
        t_fixed_text += one;
    }
    flags = static_cast<UINT>(r.Flags);
    std::vector<D3D12_ROOT_PARAMETER1> parameters(r.pParameters, r.pParameters + r.NumParameters);
    std::vector<std::vector<D3D12_DESCRIPTOR_RANGE1>> ranges(r.NumParameters);
    shape.assign(r.NumParameters, '?');
    places.assign(r.NumParameters, 0);
    for (UINT p = 0; p < r.NumParameters; ++p) {
        D3D12_ROOT_PARAMETER1& q = parameters[p];
        switch (q.ParameterType) {
        case D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE: {
            bool samplers = false;
            for (UINT i = 0; i < q.DescriptorTable.NumDescriptorRanges; ++i) {
                samplers = samplers || q.DescriptorTable.pDescriptorRanges[i].RangeType ==
                                           D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
            }
            const UINT count = UINT_MAX;
            shape[p] = samplers ? 'S' : 'T';
            places[p] = count;
            if (samplers) {
                ranges[p].push_back({D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, count, 0, p,
                                     D3D12_DESCRIPTOR_RANGE_FLAG_DESCRIPTORS_VOLATILE, 0});
            } else {
                const auto flags = static_cast<D3D12_DESCRIPTOR_RANGE_FLAGS>(
                    D3D12_DESCRIPTOR_RANGE_FLAG_DESCRIPTORS_VOLATILE | D3D12_DESCRIPTOR_RANGE_FLAG_DATA_VOLATILE);
                ranges[p].push_back({D3D12_DESCRIPTOR_RANGE_TYPE_CBV, count, 0, p, flags, 0});
                ranges[p].push_back({D3D12_DESCRIPTOR_RANGE_TYPE_SRV, count, 0, p, flags, 0});
                ranges[p].push_back({D3D12_DESCRIPTOR_RANGE_TYPE_UAV, count, 0, p, flags, 0});
            }
            q.DescriptorTable.NumDescriptorRanges = static_cast<UINT>(ranges[p].size());
            q.DescriptorTable.pDescriptorRanges = ranges[p].data();
            break;
        }
        case D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS:
            shape[p] = 'c';
            places[p] = q.Constants.Num32BitValues;
            q.Constants.ShaderRegister = 0;
            q.Constants.RegisterSpace = p;
            break;
        default:
            shape[p] = q.ParameterType == D3D12_ROOT_PARAMETER_TYPE_CBV   ? 'b'
                       : q.ParameterType == D3D12_ROOT_PARAMETER_TYPE_SRV ? 't'
                                                                          : 'u';
            q.Descriptor.ShaderRegister = 0;
            q.Descriptor.RegisterSpace = p;
            break;
        }
    }
    // Fixed sampler number s of the program's list: register s of space kFixedSamplerSpace, the space the door names
    // the console system's table of fixed samplers in (s0:s1 of a calculating shader; dxil-spirv bc/module_xbox_ir.cpp
    // fixed_sampler_table). Until 2026-12-01 the space after the last parameter.
    constexpr UINT kFixedSamplerSpace = 1024;
    std::vector<D3D12_STATIC_SAMPLER_DESC> fixed(r.pStaticSamplers, r.pStaticSamplers + r.NumStaticSamplers);
    for (UINT s = 0; s < r.NumStaticSamplers; ++s) {
        fixed[s].ShaderRegister = s;
        fixed[s].RegisterSpace = kFixedSamplerSpace;
    }
    // The sampler heap, indexed directly (FINDINGS 2026-11-28): when the description carries Windows' flag
    // SAMPLER_HEAP_DIRECTLY_INDEXED, the program's shaders take their samplers straight from the sampler heap set on
    // the list, by number (the shader's own tables: kind 6 at the register after the last parameter's; its
    // parameter byte is 0). The written shader names such a sampler as register n of space 0 of the sampler
    // registers, n its number in the heap. Its PC form, in the shader language the translator writes, is one more
    // parameter after the program's: a table of samplers over the whole heap from its start, which the weave sets
    // to the start of the sampler heap the list has (w_list_set_heaps, w_list_root_signature). The same work as
    // Windows' direct indexing, in the older language. Not added when parameter 0 is itself a table of samplers
    // (its sampler registers of space 0 are taken), or when the description has no parameters.
    std::vector<D3D12_DESCRIPTOR_RANGE1> heap_range;
    sampler_heap_parameter = UINT_MAX;
    if ((r.Flags & D3D12_ROOT_SIGNATURE_FLAG_SAMPLER_HEAP_DIRECTLY_INDEXED) && r.NumParameters > 0 && shape[0] != 'S') {
        heap_range.push_back({D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, UINT_MAX, 0, 0,
                              D3D12_DESCRIPTOR_RANGE_FLAG_DESCRIPTORS_VOLATILE, 0});
        D3D12_ROOT_PARAMETER1 q{};
        q.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        q.DescriptorTable.NumDescriptorRanges = 1;
        q.DescriptorTable.pDescriptorRanges = heap_range.data();
        q.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        sampler_heap_parameter = static_cast<UINT>(parameters.size());
        parameters.push_back(q);
    }
    D3D12_VERSIONED_ROOT_SIGNATURE_DESC renamed{};
    renamed.Version = D3D_ROOT_SIGNATURE_VERSION_1_1;
    renamed.Desc_1_1 = r;
    renamed.Desc_1_1.NumParameters = static_cast<UINT>(parameters.size());
    renamed.Desc_1_1.pParameters = parameters.data();
    renamed.Desc_1_1.pStaticSamplers = fixed.data();
    ID3DBlob* written = nullptr;
    ID3DBlob* error = nullptr;
    HRESULT hr = write(&renamed, &written, &error);
    if (hr != 0 && sampler_heap_parameter != UINT_MAX) {
        // Logged, then written as before without it: the shaders that take samplers from the heap are refused.
        static std::atomic<int> said{0};
        if (said.fetch_add(1) < 4) {
            logf("device slot 16: the root signature with the sampler heap's table is not written (0x%08lx): "
                 "written without it\n",
                 static_cast<unsigned long>(hr));
        }
        if (written) {
            written->Release();
            written = nullptr;
        }
        if (error) {
            error->Release();
            error = nullptr;
        }
        parameters.pop_back();
        sampler_heap_parameter = UINT_MAX;
        renamed.Desc_1_1.NumParameters = static_cast<UINT>(parameters.size());
        renamed.Desc_1_1.pParameters = parameters.data();
        hr = write(&renamed, &written, &error);
    }
    if (hr == 0 && written) {
        const auto* bytes = static_cast<const std::uint8_t*>(written->GetBufferPointer());
        out.assign(bytes, bytes + written->GetBufferSize());
    } else {
        char text[96];
        std::snprintf(text, sizeof(text), "the PC library does not write the renamed description (0x%08lx)",
                      static_cast<unsigned long>(hr));
        reason = text;
        if (error && error->GetBufferSize()) {
            reason += ": ";
            reason.append(static_cast<const char*>(error->GetBufferPointer()), error->GetBufferSize());
        }
    }
    if (written) {
        written->Release();
    }
    if (error) {
        error->Release();
    }
    reader->Release();
    return out;
}

// The program's own image, noted when the program asks for its device. D3D12XboxCreateDevice is called from the
// program's own code in both ways of starting: the boot tool places the image itself, and in the port Windows loads
// it as the process's own module. Either way the whole image is one allocation with its headers at the start, so
// the allocation that holds the caller is the image, and its header gives the size. console.cpp keeps the same
// knowledge (the hosted image's base), but in another library, which this one cannot reach. Noted once: a second
// device request is logged and changes nothing.
namespace program_image {
std::atomic<unsigned long long> g_base{0};
std::atomic<unsigned long long> g_end{0};

void note(const void* caller) {
    MEMORY_BASIC_INFORMATION info{};
    if (!caller || !VirtualQuery(caller, &info, sizeof(info)) || !info.AllocationBase) {
        logf("the program's image: the device was asked from %p, in no memory Windows knows - device slot 16 takes "
             "every root signature as a library's\n",
             caller);
        return;
    }
    const auto base = reinterpret_cast<unsigned long long>(info.AllocationBase);
    unsigned long long bytes = 0;
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (can_read(dos, sizeof(*dos)) && dos->e_magic == IMAGE_DOS_SIGNATURE && dos->e_lfanew > 0) {
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + static_cast<unsigned long long>(dos->e_lfanew));
        if (can_read(nt, sizeof(*nt)) && nt->Signature == IMAGE_NT_SIGNATURE &&
            nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC) {
            bytes = nt->OptionalHeader.SizeOfImage;
        }
    }
    if (!bytes) {
        logf("the program's image: the device was asked from %p, and the allocation there (from 0x%llx) starts with "
             "no image header - device slot 16 takes every root signature as a library's\n",
             caller, base);
        return;
    }
    unsigned long long none = 0;
    if (!g_base.compare_exchange_strong(none, base)) {
        logf("the program's image: the device was asked again, from %p; the image noted first (from 0x%llx) stays\n",
             caller, g_base.load());
        return;
    }
    g_end.store(base + bytes);
    const char* name = "none";
    char file[MAX_PATH] = {};
    HMODULE module = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           static_cast<const char*>(caller), &module) &&
        module && GetModuleFileNameA(module, file, sizeof(file)) > 0) {
        const char* slash = std::strrchr(file, '\\');
        name = slash ? slash + 1 : file;
    }
    logf("the program's image: 0x%llx to 0x%llx (%llu bytes); the device was asked from image+0x%llx; the file "
         "Windows knows there: %s\n",
         base, base + bytes, bytes, reinterpret_cast<unsigned long long>(caller) - base, name);
}

bool holds(const void* address) {
    const auto at = reinterpret_cast<unsigned long long>(address);
    const unsigned long long base = g_base.load();
    const unsigned long long end = g_end.load();
    return base != 0 && at >= base && at < end;
}
}  // namespace program_image

// Device slot 16, CreateRootSignature(node mask, blob, size, identifier, out). A root signature the program's own
// code creates (the call returns into the program's image, see program_image) is made in program_layout. One a
// library creates (the installation's builder, with PC shaders written to the public naming) is made as given.
// Recorded either way, from the blob as given.
HRESULT __stdcall w_device_slot16(Wrap* self, void* a1, void* a2, void* a3, void* a4, void* a5, void* a6, void* a7,
                                  void* a8) {
    const bool program = program_image::holds(_ReturnAddress());
    HRESULT hr = 0;
    if (program) {
        std::string reason, shape;
        std::vector<UINT> places;
        UINT fixed_samplers = 0, flags = 0, heap_parameter = UINT_MAX;
        std::vector<std::uint8_t> renamed =
            program_layout_signature(a2, reinterpret_cast<std::size_t>(a3), reason, shape, places, fixed_samplers, flags,
                                     heap_parameter);
        static std::atomic<int> said{0};
        if (renamed.empty()) {
            logf("device slot 16: the program's root signature (%zu bytes) is not made: %s\n",
                 reinterpret_cast<std::size_t>(a3), reason.c_str());
            return 0x80070057L;  // E_INVALIDARG
        }
        hr = create_thunk<16, 4, 5, kRootSignature>(self, a1, renamed.data(), reinterpret_cast<void*>(renamed.size()),
                                                    a4, a5, a6, a7, a8);
        void** const made = static_cast<void**>(a5);
        windows_check::root_signature(hr == 0 && made && *made ? to_pc(*made) : nullptr, renamed.data(), renamed.size(),
                                      hr, true);
        if (hr == 0 && made && is_wrap(*made)) {
            static_cast<Wrap*>(*made)->layout_shape = shape;
            static_cast<Wrap*>(*made)->layout_places = places;
            static_cast<Wrap*>(*made)->layout_fixed_samplers = fixed_samplers;
            static_cast<Wrap*>(*made)->layout_fixed_text = t_fixed_text;
            static_cast<Wrap*>(*made)->layout_pc_blob = renamed;
            static_cast<Wrap*>(*made)->layout_flags = flags;
            static_cast<Wrap*>(*made)->sampler_heap_parameter = heap_parameter;
        }
        if (few(said)) {
            logf("device slot 16: the program's root signature (%zu bytes) made with its parameters as register "
                 "spaces (%zu bytes), 0x%08lx\n",
                 reinterpret_cast<std::size_t>(a3), renamed.size(), static_cast<unsigned long>(hr));
        }
    } else {
        hr = create_thunk<16, 4, 5, kRootSignature>(self, a1, a2, a3, a4, a5, a6, a7, a8);
        void** const made = static_cast<void**>(a5);
        windows_check::root_signature(hr == 0 && made && *made ? to_pc(*made) : nullptr, a2,
                                      reinterpret_cast<std::size_t>(a3), hr, false);
    }
    void** const out = static_cast<void**>(a5);
    if (hr == 0 && out && *out && shader_check_on()) {
        check_keep_signature(*out, a2, reinterpret_cast<std::size_t>(a3));
    }
    if (hr == 0 && out && *out && rs_record()) {
        const std::string text = describe_root_signature(a2, reinterpret_cast<std::size_t>(a3));
        AcquireSRWLockExclusive(&g_rs_lock);
        const unsigned id = static_cast<unsigned>(g_rs_ids.size());
        g_rs_ids[*out] = id;
        std::fprintf(g_rs_file, "signature\t%u\t%zu bytes\t%s\n", id, reinterpret_cast<std::size_t>(a3), text.c_str());
        std::fflush(g_rs_file);
        ReleaseSRWLockExclusive(&g_rs_lock);
    }
    return hr;
}

void record_shader_against_signature(const void* signature, const std::uint8_t* container, std::uint32_t bytes,
                                     bool vertex) {
    using namespace whiwhi::weave;
    if (!rs_record()) {
        return;
    }
    unsigned long long key = 1469598103934665603ull;
    for (std::uint32_t i = 0; i < bytes; ++i) {
        key = (key ^ container[i]) * 1099511628211ull;
    }
    AcquireSRWLockExclusive(&g_rs_lock);
    const auto found = g_rs_ids.find(signature);
    const unsigned id = found == g_rs_ids.end() ? 0xFFFFFFFFu : found->second;
    const bool fresh = g_rs_pairs.size() < 4000 && g_rs_pairs.insert({id, key}).second;
    ReleaseSRWLockExclusive(&g_rs_lock);
    if (!fresh) {
        return;
    }
    std::string text;
    char part[160];
    const PackedProgram program = read_packed_program(container, bytes);
    const ModuleProgram module = program.ok() ? find_module_program(program.bytes.data(), program.bytes.size())
                                              : ModuleProgram{};
    if (!module.found) {
        text = " (the module was not found)";
    } else {
        const ModuleTables tables = read_module_tables(program.bytes.data(), program.bytes.size(), module);
        text += " layout:";
        for (const ModuleLayoutEntry& e : tables.layout) {
            std::snprintf(part, sizeof(part), " [kind %u reg %u count %u s%u root %u offs %u]", e.kind,
                          e.shader_register, e.count, e.scalar_register, e.fixed_index, e.offset_words);
            text += part;
        }
        text += " resources:";
        for (const ModuleResourceEntry& e : tables.resources) {
            std::snprintf(part, sizeof(part), " [class %u arrival %u reg %u words %u s%u root %u offs %u]",
                          e.resource_class, e.arrival, e.shader_register, e.descriptor_words, e.scalar_register,
                          e.fixed_index, e.offset_words);
            text += part;
        }
    }
    AcquireSRWLockExclusive(&g_rs_lock);
    std::fprintf(g_rs_file, "shader\t%016llx\t%s\tsignature %d\t%s\n", key, vertex ? "vertex" : "pixel",
                 static_cast<int>(id), text.c_str());
    std::fflush(g_rs_file);
    ReleaseSRWLockExclusive(&g_rs_lock);
}

// ---- a check of the shader tables against the root signatures (a measurement) -------------------------------
//
// WHIWHI_SHADER_CHECK=<file>: every shader a pipeline request names is read by the second, minimal reader
// (shader_check.*), and each claim shader_program.hpp makes about the raw words of its tables is checked against
// the root signature the request names, as the PC's own reader of root signatures reads it. The file gets one
// line for each claim with how often it held and how often not, and a few examples of each claim that did not.
// Nothing of the program's code or data is written: numbers only.
struct CheckSignature {
    unsigned id = 0;
    ID3D12VersionedRootSignatureDeserializer* reader = nullptr;
    const D3D12_ROOT_SIGNATURE_DESC1* desc = nullptr;
};
SRWLOCK g_check_lock = SRWLOCK_INIT;
std::string g_check_path;  // empty: the check is off
std::map<const void*, CheckSignature> g_check_signatures;
std::set<std::pair<unsigned, unsigned long long>> g_check_pairs;
std::map<std::string, std::pair<unsigned long long, unsigned long long>> g_check_counts;  // claim -> (held, not)
std::map<std::string, std::vector<std::string>> g_check_examples;
std::map<std::uint32_t, std::set<unsigned>> g_check_keys;  // PRIV key -> signatures named with it
std::map<std::string, unsigned long long> g_check_refusals;

bool shader_check_on() {
    static std::once_flag once;
    std::call_once(once, [] {
        char path[MAX_PATH] = {};
        if (GetEnvironmentVariableA("WHIWHI_SHADER_CHECK", path, sizeof(path)) > 0) {
            g_check_path = path;
            logf("shader table check: written to %s\n", path);
        }
    });
    return !g_check_path.empty();
}

void write_shader_check();

// Device slot 16 keeps the blob's description for the check (called only when the check is on).
void check_keep_signature(const void* object, const void* blob, std::size_t size) {
    using Create = HRESULT(WINAPI*)(const void*, SIZE_T, REFIID, void**);
    static const auto create = reinterpret_cast<Create>(
        GetProcAddress(LoadLibraryA("d3d12.dll"), "D3D12CreateVersionedRootSignatureDeserializer"));
    CheckSignature kept;
    if (!create || !blob || !can_read(blob, size) ||
        create(blob, size, __uuidof(ID3D12VersionedRootSignatureDeserializer), reinterpret_cast<void**>(&kept.reader)) !=
            0 ||
        !kept.reader) {
        return;
    }
    const D3D12_VERSIONED_ROOT_SIGNATURE_DESC* d = nullptr;
    if (kept.reader->GetRootSignatureDescAtVersion(D3D_ROOT_SIGNATURE_VERSION_1_1, &d) != 0 || !d) {
        kept.reader->Release();
        return;
    }
    kept.desc = &d->Desc_1_1;
    AcquireSRWLockExclusive(&g_check_lock);
    kept.id = static_cast<unsigned>(g_check_signatures.size());
    g_check_signatures[object] = kept;  // the reader is kept for the whole run: it owns the description
    ReleaseSRWLockExclusive(&g_check_lock);
}

// Under g_check_lock.
void check_claim(const std::string& claim, bool held, const std::string& example) {
    auto& count = g_check_counts[claim];
    (held ? count.first : count.second) += 1;
    if (!held) {
        auto& examples = g_check_examples[claim];
        if (examples.size() < 6) {
            examples.push_back(example);
        }
    }
}

D3D12_DESCRIPTOR_RANGE_TYPE class_range_type(unsigned resource_class) {
    switch (resource_class) {
    case 0: return D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    case 1: return D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
    case 2: return D3D12_DESCRIPTOR_RANGE_TYPE_CBV;
    default: return D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
    }
}

void check_shader_tables(const void* signature, const std::uint8_t* container, std::uint32_t bytes, bool vertex) {
    if (!shader_check_on()) {
        return;
    }
    unsigned long long key = 1469598103934665603ull;
    for (std::uint32_t i = 0; i < bytes; ++i) {
        key = (key ^ container[i]) * 1099511628211ull;
    }
    AcquireSRWLockShared(&g_check_lock);
    const auto found = g_check_signatures.find(signature);
    const bool known = found != g_check_signatures.end();
    const CheckSignature named = known ? found->second : CheckSignature{};
    ReleaseSRWLockShared(&g_check_lock);
    AcquireSRWLockExclusive(&g_check_lock);
    const bool fresh = g_check_pairs.insert({known ? named.id : 0xFFFFFFFFu, key}).second;
    ReleaseSRWLockExclusive(&g_check_lock);
    if (!fresh) {
        return;
    }
    const whiwhi::weave::check::TableRead read = whiwhi::weave::check::read_tables(container, bytes);
    AcquireSRWLockExclusive(&g_check_lock);
    if (!read.ok) {
        ++g_check_refusals[read.reason];
        ReleaseSRWLockExclusive(&g_check_lock);
        return;
    }
    ++g_check_refusals["(read)"];
    if (!known) {
        ++g_check_refusals["(read, but the request names no root signature the check kept)"];
        ReleaseSRWLockExclusive(&g_check_lock);
        return;
    }
    if (read.priv_found) {
        g_check_keys[read.priv_key].insert(named.id);
    } else {
        ++g_check_refusals["(read, the container has no PRIV part)"];
    }
    const D3D12_ROOT_SIGNATURE_DESC1& r = *named.desc;
    char where[96];
    std::snprintf(where, sizeof(where), "%s %016llx signature %u", vertex ? "vertex" : "pixel", key, named.id);
    char part[160];
    for (const auto& w : read.first) {
        const unsigned kind = w[0], count = w[2], reg = w[3], scalar = w[4] & 0xff, param = (w[4] >> 8) & 0xff;
        std::snprintf(part, sizeof(part), "%s: first [%x %x %x %x %x]", where, w[0], w[1], w[2], w[3], w[4]);
        if (kind == 4) {
            const bool fits = param < r.NumStaticSamplers;
            check_claim("first table kind 4: second byte of word 4 numbers a fixed sampler of the named signature", fits,
                        part);
            if (fits) {
                check_claim("first table kind 4: word 3 is that fixed sampler's register",
                            r.pStaticSamplers[param].ShaderRegister == reg, part);
            }
            continue;
        }
        if (kind == 5 || kind == 6) {
            if (param >= r.NumParameters) {
                const unsigned flag = kind == 5 ? D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED
                                                : D3D12_ROOT_SIGNATURE_FLAG_SAMPLER_HEAP_DIRECTLY_INDEXED;
                check_claim("first table kind 5/6 past the last parameter: the named signature indexes that heap "
                            "directly",
                            (r.Flags & flag) != 0, part);
                continue;
            }
        }
        const bool fits = param < r.NumParameters;
        check_claim("first table: second byte of word 4 numbers a parameter of the named signature", fits, part);
        if (!fits) {
            continue;
        }
        const D3D12_ROOT_PARAMETER1& q = r.pParameters[param];
        switch (kind) {
        case 0:
            check_claim("first table kind 0: the parameter is constants", q.ParameterType ==
                                                                              D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS,
                        part);
            if (q.ParameterType == D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS) {
                check_claim("first table kind 0: word 3 is the constants' register", q.Constants.ShaderRegister == reg,
                            part);
                check_claim("first table kind 0: word 2 is the number of constants", q.Constants.Num32BitValues == count,
                            part);
            }
            break;
        case 1: {
            const bool root = q.ParameterType == D3D12_ROOT_PARAMETER_TYPE_CBV ||
                              q.ParameterType == D3D12_ROOT_PARAMETER_TYPE_SRV ||
                              q.ParameterType == D3D12_ROOT_PARAMETER_TYPE_UAV;
            check_claim("first table kind 1: the parameter is a root descriptor", root, part);
            if (root) {
                check_claim("first table kind 1: word 3 is the root descriptor's register",
                            q.Descriptor.ShaderRegister == reg, part);
            }
            break;
        }
        case 3:
        case 5:
        case 6:
            check_claim("first table kind 3/5/6: the parameter is a descriptor table",
                        q.ParameterType == D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE, part);
            break;
        default:
            check_claim("first table: word 0 is one of the kinds 0, 1, 3, 4, 5, 6", false, part);
            break;
        }
        (void)scalar;
    }
    for (const auto& w : read.second) {
        const unsigned resource_class = w[0] & 0xff, arrival = (w[0] >> 8) & 0xff, offset = w[1], reg = w[2],
                       words = w[4] & 0xff, param = (w[4] >> 16) & 0xff;
        std::snprintf(part, sizeof(part), "%s: second [%x %x %x %x %x]", where, w[0], w[1], w[2], w[3], w[4]);
        if (arrival == 4) {
            const bool fits = param < r.NumStaticSamplers;
            check_claim("second table arrival 4: third byte of word 4 numbers a fixed sampler", fits, part);
            if (fits) {
                check_claim("second table arrival 4: word 2 is that fixed sampler's register",
                            r.pStaticSamplers[param].ShaderRegister == reg, part);
            }
            continue;
        }
        const bool fits = param < r.NumParameters;
        check_claim("second table: third byte of word 4 numbers a parameter of the named signature", fits, part);
        if (!fits) {
            continue;
        }
        const D3D12_ROOT_PARAMETER1& q = r.pParameters[param];
        if (arrival == 0) {
            const bool constants = q.ParameterType == D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
            check_claim("second table arrival 0: the parameter is constants", constants, part);
            if (constants) {
                check_claim("second table arrival 0: word 2 is the constants' register",
                            q.Constants.ShaderRegister == reg, part);
            }
        } else if (arrival == 1) {
            const bool root = q.ParameterType != D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE &&
                              q.ParameterType != D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
            check_claim("second table arrival 1: the parameter is a root descriptor", root, part);
            if (root) {
                check_claim("second table arrival 1: word 2 is the root descriptor's register",
                            q.Descriptor.ShaderRegister == reg, part);
            }
        } else if (arrival == 3) {
            const bool table = q.ParameterType == D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
            check_claim("second table arrival 3: the parameter is a descriptor table", table, part);
            if (!table) {
                continue;
            }
            // Which range of the named table holds this class and register, and at what position.
            int position = -1, at = 0;
            for (UINT i = 0; i < q.DescriptorTable.NumDescriptorRanges; ++i) {
                const D3D12_DESCRIPTOR_RANGE1& g = q.DescriptorTable.pDescriptorRanges[i];
                const int start = g.OffsetInDescriptorsFromTableStart == D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND
                                      ? at
                                      : static_cast<int>(g.OffsetInDescriptorsFromTableStart);
                const bool unbounded = g.NumDescriptors == UINT_MAX;
                if (g.RangeType == class_range_type(resource_class) && reg >= g.BaseShaderRegister &&
                    (unbounded || reg < g.BaseShaderRegister + g.NumDescriptors)) {
                    position = start + static_cast<int>(reg - g.BaseShaderRegister);
                    break;
                }
                at = start + (unbounded ? 0 : static_cast<int>(g.NumDescriptors));
            }
            check_claim("second table arrival 3: the named table has a range of this class holding word 2's register",
                        position >= 0, part);
            // The other way round: which range of the named table covers the resource's own place in the table
            // (word 1, counted as 32-byte records or as records of word 4's low byte), and is it of this class.
            for (const unsigned unit : {8u, words}) {
                if (unit == 0 || offset % unit != 0) {
                    continue;
                }
                const unsigned place = offset / unit;
                int covering = -1;
                at = 0;
                for (UINT i = 0; i < q.DescriptorTable.NumDescriptorRanges; ++i) {
                    const D3D12_DESCRIPTOR_RANGE1& g = q.DescriptorTable.pDescriptorRanges[i];
                    const int start = g.OffsetInDescriptorsFromTableStart == D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND
                                          ? at
                                          : static_cast<int>(g.OffsetInDescriptorsFromTableStart);
                    const bool unbounded = g.NumDescriptors == UINT_MAX;
                    if (static_cast<int>(place) >= start &&
                        (unbounded || static_cast<int>(place) < start + static_cast<int>(g.NumDescriptors))) {
                        covering = g.RangeType == class_range_type(resource_class) ? 1 : 0;
                        break;
                    }
                    at = start + (unbounded ? 0 : static_cast<int>(g.NumDescriptors));
                }
                check_claim(unit == 8u ? "second table arrival 3: at place word 1 / 8 the named table has a range of "
                                         "this class"
                                       : "second table arrival 3: at place word 1 / (low byte of word 4) the named "
                                         "table has a range of this class",
                            covering == 1, part);
            }
            if (position >= 0) {
                check_claim("second table arrival 3: word 1 is 8 words times the register's position in the table",
                            offset == 8u * static_cast<unsigned>(position), part);
                check_claim("second table arrival 3: word 1 is the low byte of word 4 times that position",
                            offset == words * static_cast<unsigned>(position), part);
            }
        } else {
            check_claim("second table: second byte of word 0 is one of the arrivals 0, 1, 3, 4", false, part);
        }
    }
    // The shader's own tables, on their own: does a resource in a table sit at a position of its own?
    std::set<std::pair<unsigned, unsigned>> positions;  // (parameter, word 1) of the table resources seen so far
    for (const auto& w : read.second) {
        if (((w[0] >> 8) & 0xff) != 3) {
            continue;
        }
        const unsigned offset = w[1], reg = w[2], words = w[4] & 0xff, param = (w[4] >> 16) & 0xff;
        std::snprintf(part, sizeof(part), "%s: second [%x %x %x %x %x]", where, w[0], w[1], w[2], w[3], w[4]);
        check_claim("own tables, arrival 3: word 1 is a whole multiple of the low byte of word 4",
                    words != 0 && offset % words == 0, part);
        check_claim("own tables, arrival 3: no two resources of one table share word 1",
                    positions.insert({param, offset}).second, part);
        bool matched = false;
        for (const auto& f : read.first) {
            if (f[0] == 3 && ((f[4] >> 8) & 0xff) == param && f[1] == offset && f[3] == reg) {
                matched = true;
                break;
            }
        }
        check_claim("own tables, arrival 3: the first table has a kind 3 entry with the same parameter, word 1 and "
                    "register",
                    matched, part);
    }
    const bool write_now = g_check_pairs.size() % 32 == 0;
    ReleaseSRWLockExclusive(&g_check_lock);
    if (write_now) {
        write_shader_check();  // the run may end at the image's own breakpoint, with no report at the end
    }
}

// Writes the whole check file again (each time, so that it is whole however the run ends).
void write_shader_check() {
    if (g_check_path.empty()) {
        return;
    }
    AcquireSRWLockExclusive(&g_check_lock);
    std::FILE* f = std::fopen(g_check_path.c_str(), "w");
    if (!f) {
        ReleaseSRWLockExclusive(&g_check_lock);
        return;
    }
    std::fprintf(f, "pairs of a shader and the root signature its request names: %zu; root signatures kept: %zu\n",
                 g_check_pairs.size(), g_check_signatures.size());
    for (const auto& item : g_check_refusals) {
        std::fprintf(f, "reading\t%llu\t%s\n", item.second, item.first.c_str());
    }
    for (const auto& item : g_check_counts) {
        std::fprintf(f, "claim\theld %llu\tnot %llu\t%s\n", item.second.first, item.second.second, item.first.c_str());
        for (const std::string& example : g_check_examples[item.first]) {
            std::fprintf(f, "  not:\t%s\n", example.c_str());
        }
    }
    unsigned keys_with_more = 0;
    for (const auto& item : g_check_keys) {
        keys_with_more += item.second.size() > 1 ? 1u : 0u;
    }
    std::fprintf(f, "PRIV keys: %zu; keys named with more than one root signature: %u\n", g_check_keys.size(),
                 keys_with_more);
    std::fclose(f);
    ReleaseSRWLockExclusive(&g_check_lock);
}

// Where the second part is (a measurement only, no answer changes): for a sampler the shader's own tables name in a
// root parameter that is a table of resources, what the root signature carries (its parameters' letters, the fixed
// samplers inside it) and what else the shader reads from that same table, at which words. Each different picture
// is logged once (up to 48), with its count at every power of two.
void note_sampler_place(const Wrap* w, const whiwhi::weave::PcShader& shader, const whiwhi::weave::PcBinding& b) {
    if (!measuring()) {
        return;
    }
    using whiwhi::weave::PcBindingKind;
    std::string key;
    char part[160];
    std::snprintf(part, sizeof(part), "root signature '%s', flags 0x%x, with %u fixed sampler(s); the sampler at table %u word %u "
                  "(register %u%s); the same table also gives:",
                  w->layout_shape.c_str(), w->layout_flags, w->layout_fixed_samplers, b.space, b.offset_words, b.shader_register,
                  b.unbounded ? ", a range with no end" : "");
    key = part;
    bool any = false;
    for (const whiwhi::weave::PcBinding& o : shader.bindings) {
        if (&o == &b || o.space != b.space) {
            continue;
        }
        std::snprintf(part, sizeof(part), " %s at word %u%s", whiwhi::weave::pc_binding_kind_name(o.kind),
                      o.offset_words, o.unbounded ? " (no end)" : "");
        key += part;
        any = true;
    }
    if (!any) {
        key += " nothing else";
    }
    static std::mutex m;
    static std::map<std::string, unsigned long long> seen;
    static unsigned long long total = 0;
    std::lock_guard<std::mutex> lock(m);
    const unsigned long long n = ++seen[key];
    ++total;
    if (n == 1 && seen.size() <= 48) {
        logf("[sampler place] new: %s\n", key.c_str());
    }
    if ((total & (total - 1)) == 0 && total >= 8) {
        logf("[sampler place] after %llu: %zu different pictures\n", total, seen.size());
        unsigned shown = 0;
        for (const auto& item : seen) {
            if (++shown > 24) {
                break;
            }
            logf("[sampler place]   %llu x %s\n", item.second, item.first.c_str());
        }
    }
}

// Whether everything a written shader reads is in the program's root signature where program_layout puts it:
// its parameter has the kind the shader's own tables give it, and a table place is one of the table's places.
// Empty when it is; else what is not.
std::string bindings_against_signature(const void* signature, const whiwhi::weave::PcShader& shader) {
    using whiwhi::weave::PcBindingKind;
    if (kind_of(const_cast<void*>(signature)) != kRootSignature) {
        return "the stream's root signature is not one this library made";
    }
    const Wrap* w = static_cast<const Wrap*>(signature);
    if (w->layout_shape.empty()) {
        return "the stream's root signature was not created by the program's own code";
    }
    char text[200];
    for (const whiwhi::weave::PcBinding& b : shader.bindings) {
        const std::uint32_t p = b.space;
        if (b.kind == PcBindingKind::kSampler && p == 0 && w->sampler_heap_parameter != UINT_MAX) {
            continue;  // the sampler heap, indexed directly: the table the weave added (program_layout_signature)
        }
        if (b.kind == PcBindingKind::kSampler && b.root_parameter == whiwhi::weave::kPcNoRootParameter &&
            p > w->layout_shape.size()) {
            continue;  // a sampler the program's code brings itself: in the pipeline's own PC root signature (first_way)
        }
        if (p >= w->layout_shape.size()) {
            std::snprintf(text, sizeof(text), "a %s named as root parameter %u, which the root signature does not have",
                          whiwhi::weave::pc_binding_kind_name(b.kind), p);
            return text;
        }
        const char s = w->layout_shape[p];
        bool ok = false;
        switch (b.kind) {
        case PcBindingKind::kConstantBuffer:
            ok = b.root_constants ? s == 'c' && b.values <= w->layout_places[p] : s == 'b' || s == 'T';
            break;
        case PcBindingKind::kRawBuffer: ok = s == 't' || s == 'T'; break;
        case PcBindingKind::kTexture: ok = s == 'T'; break;
        case PcBindingKind::kSampler: ok = s == 'S'; break;
        }
        if (!ok && b.kind == PcBindingKind::kSampler && s == 'T') {
            note_sampler_place(w, shader, b);
        }
        if (!ok) {
            std::snprintf(text, sizeof(text), "a %s named as root parameter %u, which is '%c' in the root signature",
                          whiwhi::weave::pc_binding_kind_name(b.kind), p, s);
            return text;
        }
        if ((s == 'T' || s == 'S') && b.shader_register >= w->layout_places[p]) {
            std::snprintf(text, sizeof(text), "a %s at place %u of table %u, which has %u places",
                          whiwhi::weave::pc_binding_kind_name(b.kind), b.shader_register, p, w->layout_places[p]);
            return text;
        }
    }
    return std::string();
}

// ---- the first way: a PC pipeline from the pieces handed at device slot 57 ----------------------------------------
//
// What the program hands over there (FINDINGS 2026-11-29, measured on its own requests): the root signature, a piece
// of fixed state (values of the graphics chip's registers, read with AMD's public register definitions), the input
// layout in public form, and for the pixel and the vertex stage the finished program with a note beside it (which
// resource reaches the program through which register: the same entries a shader container's module carries).
// The same work in the PC's language (ExCorvus, 2026-11-29: made when the program asks; the vertex fetch handed to
// the PC's input stage): each program is read by the weave's instruction reader and written as a PC shader by the
// same pass that writes the container shaders, the fixed state becomes the public blend, rasteriser and depth
// descriptions, and the PC device makes the pipeline with the root signature the weave made for the program's.
// Whatever cannot be read is said with its reason and counted, and the pipeline stays kept; nothing is guessed.
// Draws with a kept pipeline are held in every case until the drawing step is built.
//
// Read so far, and refused with a reason otherwise: pipelines of exactly a pixel and a vertex program; fixed-state
// pieces of the sizes whose places are known; no depth test and no stencil (where the depth format stands is not
// read yet); the one colour format measured against the target bound at the draw (code 10, plain numbers: public
// format 28); attributes that take the vertex parameter of their own number, not flat.
// Taken to be so: the primitive type is triangles (where finished code names it is not read; the program draws
// its rectangle lists with such pipelines), one sample per pixel, alpha-to-coverage off.
namespace first_way {
namespace {

SRWLOCK g_pc_lock = SRWLOCK_INIT;
unsigned long long g_pc_asked = 0, g_pc_made = 0, g_pc_shaders_written = 0, g_pc_shaders_reused = 0;
std::map<std::string, unsigned long long> g_pc_reasons;
using WrittenKey = std::tuple<const void*, const void*, const void*, unsigned, unsigned, unsigned>;
std::map<WrittenKey, std::shared_ptr<const whiwhi::weave::PcShader>> g_pc_written;

unsigned word_at(const std::vector<std::uint8_t>& bytes, std::size_t at) {
    unsigned value = 0;
    if (at + 4 <= bytes.size()) {
        std::memcpy(&value, bytes.data() + at, 4);
    }
    return value;
}

// What an input element's public format gives a shader: how many components, what kind of number (3 float, 1
// unsigned, 2 signed, as a signature names them), whether each component is a 32-bit word, and the graphics chip's
// own number for the same format (AMD's public BUF_FMT list for this chip generation), which a typed read names.
struct ElementFormat {
    unsigned format, components, type;
    bool words;
    unsigned chip;
};
constexpr ElementFormat kElementFormats[] = {
    {2, 4, 3, true, 0x4d},  {3, 4, 1, true, 0x4b},  {6, 3, 3, true, 0x4a},  {16, 2, 3, true, 0x40},
    {41, 1, 3, true, 0x16}, {42, 1, 1, true, 0x14}, {10, 4, 3, false, 0x47}, {11, 4, 3, false, 0x41},
    {12, 4, 1, false, 0x45}, {13, 4, 3, false, 0x42}, {14, 4, 2, false, 0x46}, {28, 4, 3, false, 0x38},
    {30, 4, 1, false, 0x3c}, {31, 4, 3, false, 0x39}, {32, 4, 2, false, 0x3d}, {34, 2, 3, false, 0x1d},
    {35, 2, 3, false, 0x17}, {37, 2, 3, false, 0x18}, {38, 2, 2, false, 0x1c}, {49, 2, 3, false, 0x0e},
};

const ElementFormat* element_format(unsigned format) {
    for (const ElementFormat& f : kElementFormats) {
        if (f.format == format) {
            return &f;
        }
    }
    return nullptr;
}

std::string text(const char* format, ...) {
    char buffer[240];
    va_list ap;
    va_start(ap, format);
    std::vsnprintf(buffer, sizeof(buffer), format, ap);
    va_end(ap);
    return buffer;
}

// The input layout piece: a header of 0x4c bytes (not read), the element count, then for each element its name's
// length, the name, and six numbers in the public order (semantic index, format, slot, byte offset, per-vertex or
// per-instance, step). Packed, no alignment. It has to end exactly where the piece ends.
struct Layout {
    std::vector<D3D12_INPUT_ELEMENT_DESC> elements;
    std::vector<std::string> names;
};

std::string read_layout(const std::vector<std::uint8_t>& piece, Layout& layout) {
    if (piece.size() < 0x50) {
        return "shorter than its header";
    }
    const unsigned count = word_at(piece, 0x4c);
    if (count > 32) {
        return "an element count past 32";
    }
    layout.names.reserve(count);
    std::size_t at = 0x50;
    for (unsigned i = 0; i < count; ++i) {
        const unsigned length = word_at(piece, at);
        if (at + 4 > piece.size() || length == 0 || length > 64 || at + 4 + length + 24 > piece.size() ||
            piece[at + 4 + length - 1] != 0) {
            return "an element that does not fit the form read";
        }
        layout.names.emplace_back(reinterpret_cast<const char*>(piece.data() + at + 4));
        at += 4 + length;
        D3D12_INPUT_ELEMENT_DESC e{};
        e.SemanticIndex = word_at(piece, at);
        e.Format = static_cast<DXGI_FORMAT>(word_at(piece, at + 4));
        e.InputSlot = word_at(piece, at + 8);
        e.AlignedByteOffset = word_at(piece, at + 12);
        e.InputSlotClass = static_cast<D3D12_INPUT_CLASSIFICATION>(word_at(piece, at + 16));
        e.InstanceDataStepRate = word_at(piece, at + 20);
        at += 24;
        if (e.InputSlot >= 16 || static_cast<unsigned>(e.InputSlotClass) > 1) {
            return "an element with a slot or a class past the public ones";
        }
        layout.elements.push_back(e);
    }
    if (at != piece.size()) {
        return "it does not end where its elements end";
    }
    for (std::size_t i = 0; i < layout.elements.size(); ++i) {
        layout.elements[i].SemanticName = layout.names[i].c_str();
    }
    return std::string();
}

// The note beside a program: a header {2, its size less 12, two words}, then records of eight words. Tag 0x41 is
// one resource (the words of a container module's second-table entry: class and how it arrives, its word offset
// inside the table, its shader register, a word not read, and descriptor size / scalar register / root parameter
// or fixed sampler number); 0x42 one declared resource; 0x43 the shader's fingerprint. The pass's two tables are
// filled from the 0x41 records. A sampler that arrives in a table is given the first table's kind 6, as the
// container's two tables pair such an entry (taken from that pairing; not compared shader by shader yet).
std::string read_note(const std::vector<std::uint8_t>& note, whiwhi::weave::ModuleTables& tables) {
    using namespace whiwhi::weave;
    if (note.size() < 16 || note.size() % 4 != 0 || (note.size() - 16) % 32 != 0 || word_at(note, 0) != 2 ||
        word_at(note, 4) != note.size() - 12) {
        return "not of the form read";
    }
    for (std::size_t at = 16; at < note.size(); at += 32) {
        const unsigned tag = word_at(note, at);
        if (tag == 0x42 || tag == 0x43) {
            continue;
        }
        if (tag != 0x41) {
            return text("a record of a kind not read (tag 0x%x)", tag);
        }
        ModuleResourceEntry r;
        r.first = word_at(note, at + 4);
        r.resource_class = static_cast<std::uint8_t>(r.first & 0xff);
        r.arrival = static_cast<std::uint8_t>((r.first >> 8) & 0xff);
        r.offset_words = word_at(note, at + 8);
        r.shader_register = word_at(note, at + 12);
        r.word3 = word_at(note, at + 16);
        r.last = word_at(note, at + 20);
        r.descriptor_words = static_cast<std::uint8_t>(r.last & 0xff);
        r.scalar_register = static_cast<std::uint8_t>((r.last >> 8) & 0xff);
        r.fixed_index = static_cast<std::uint8_t>((r.last >> 16) & 0xff);
        if (r.resource_class > 3 || (r.arrival != 0 && r.arrival != 1 && r.arrival != 3 && r.arrival != 4)) {
            return text("a resource of class %u arriving in way %u, which is not read", r.resource_class, r.arrival);
        }
        if (r.arrival == 0) {
            return "root constants (how many the note means is not read yet)";
        }
        ModuleLayoutEntry l;
        l.kind = r.arrival == 3 && r.resource_class == 1 ? 6u : r.arrival;
        l.offset_words = r.offset_words;
        l.shader_register = r.shader_register;
        l.last = r.last;
        l.scalar_register = r.scalar_register;
        l.fixed_index = r.fixed_index;
        tables.resources.push_back(r);
        tables.layout.push_back(l);
    }
    tables.found = true;
    tables.understood = true;
    return std::string();
}

std::string decode_piece(const std::vector<std::uint8_t>& code, whiwhi::weave::DecodedShader& decoded) {
    using namespace whiwhi::weave;
    std::vector<std::uint32_t> words(code.size() / 4);
    std::memcpy(words.data(), code.data(), words.size() * 4);
    const WalkResult walk = walk_program(words.data(), words.size(), nullptr);
    if (!walk.reached_end) {
        return "the walk does not reach the end of the program";
    }
    decoded = decode_shader(code.data(), (walk.end_word_index + 1) * 4, ShaderStage::kUnknown);
    return decoded.ok ? std::string() : "the instruction reader: " + decoded.bad_reason;
}

// The fixed-state piece (sizes 380 to 420 bytes: 368 bytes, one word for each interpolated attribute rounded up
// to a pair, three closing words). Places and fields by AMD's public register definitions.
struct Fixed {
    D3D12_BLEND_DESC blend{};
    D3D12_RASTERIZER_DESC raster{};
    D3D12_DEPTH_STENCIL_DESC depth{};
    unsigned targets = 0;
    DXGI_FORMAT formats[8] = {};
    unsigned attributes = 0;
    unsigned flat = 0;  // bit n: attribute n is flat-shaded
};

bool blend_factor(unsigned chip, bool alpha, D3D12_BLEND& out) {
    // AMD's BlendOp numbers for this chip generation -> the public D3D12_BLEND. An alpha factor that names a
    // colour means that colour's alpha.
    static const D3D12_BLEND colour[] = {
        D3D12_BLEND_ZERO, D3D12_BLEND_ONE, D3D12_BLEND_SRC_COLOR, D3D12_BLEND_INV_SRC_COLOR, D3D12_BLEND_SRC_ALPHA,
        D3D12_BLEND_INV_SRC_ALPHA, D3D12_BLEND_DEST_ALPHA, D3D12_BLEND_INV_DEST_ALPHA, D3D12_BLEND_DEST_COLOR,
        D3D12_BLEND_INV_DEST_COLOR, D3D12_BLEND_SRC_ALPHA_SAT};
    if (chip <= 10) {
        out = colour[chip];
    } else if (chip == 13) {
        out = D3D12_BLEND_BLEND_FACTOR;
    } else if (chip == 14) {
        out = D3D12_BLEND_INV_BLEND_FACTOR;
    } else if (chip >= 15 && chip <= 18) {
        out = static_cast<D3D12_BLEND>(D3D12_BLEND_SRC1_COLOR + (chip - 15));
    } else {
        return false;
    }
    if (alpha) {
        switch (out) {
        case D3D12_BLEND_SRC_COLOR: out = D3D12_BLEND_SRC_ALPHA; break;
        case D3D12_BLEND_INV_SRC_COLOR: out = D3D12_BLEND_INV_SRC_ALPHA; break;
        case D3D12_BLEND_DEST_COLOR: out = D3D12_BLEND_DEST_ALPHA; break;
        case D3D12_BLEND_INV_DEST_COLOR: out = D3D12_BLEND_INV_DEST_ALPHA; break;
        case D3D12_BLEND_SRC1_COLOR: out = D3D12_BLEND_SRC1_ALPHA; break;
        case D3D12_BLEND_INV_SRC1_COLOR: out = D3D12_BLEND_INV_SRC1_ALPHA; break;
        default: break;
        }
    }
    return true;
}

bool blend_function(unsigned chip, D3D12_BLEND_OP& out) {
    // AMD's CombFunc: destination plus source, source minus destination, minimum, maximum, destination minus source.
    static const D3D12_BLEND_OP ops[] = {D3D12_BLEND_OP_ADD, D3D12_BLEND_OP_SUBTRACT, D3D12_BLEND_OP_MIN,
                                         D3D12_BLEND_OP_MAX, D3D12_BLEND_OP_REV_SUBTRACT};
    if (chip > 4) {
        return false;
    }
    out = ops[chip];
    return true;
}

std::string read_fixed(const std::vector<std::uint8_t>& s, Fixed& f) {
    if (s.size() % 4 != 0 || s.size() < 380 || s.size() > 420) {
        return "of a size whose places are not known";
    }
    f.attributes = word_at(s, 0x5c) & 0x3f;  // SPI_PS_IN_CONTROL.NUM_INTERP
    if (s.size() != 380 + 8 * ((f.attributes + 1) / 2) || f.attributes > 10) {
        return "its size does not follow its attribute count";
    }
    for (unsigned n = 0; n < f.attributes; ++n) {
        const unsigned control = word_at(s, 0x170 + 4 * n);  // SPI_PS_INPUT_CNTL_n
        if ((control & 0x3f) != n) {
            return "an attribute that takes another vertex parameter than its own number";
        }
        if (control & 0x400) {
            f.flat |= 1u << n;  // FLAT_SHADE: taken from one vertex, not interpolated
        }
        if (control & ~0x43fu) {
            return "an attribute with settings not read";
        }
    }
    // Colour: CB_TARGET_MASK, CB_COLOR_CONTROL (plain writing: mode 1, copy), CB_BLENDn_CONTROL.
    if (word_at(s, 0x7c) != 0x00cc0010) {
        return text("a colour control other than plain writing (0x%08x)", word_at(s, 0x7c));
    }
    const unsigned mask = word_at(s, 0x78);
    f.blend.AlphaToCoverageEnable = FALSE;
    f.blend.IndependentBlendEnable = TRUE;
    for (unsigned t = 0; t < 8; ++t) {
        const unsigned c = word_at(s, 0xd0 + 4 * t);
        D3D12_RENDER_TARGET_BLEND_DESC& b = f.blend.RenderTarget[t];
        b.SrcBlend = b.SrcBlendAlpha = D3D12_BLEND_ONE;
        b.DestBlend = b.DestBlendAlpha = D3D12_BLEND_ZERO;
        b.BlendOp = b.BlendOpAlpha = D3D12_BLEND_OP_ADD;
        b.LogicOp = D3D12_LOGIC_OP_NOOP;
        b.RenderTargetWriteMask = static_cast<UINT8>((mask >> (4 * t)) & 0xf);
        if ((c >> 30 & 1) == 0) {
            continue;  // ENABLE off
        }
        b.BlendEnable = TRUE;
        const bool separate = (c >> 29 & 1) != 0;
        if (!blend_factor(c & 0x1f, false, b.SrcBlend) || !blend_factor((c >> 8) & 0x1f, false, b.DestBlend) ||
            !blend_function((c >> 5) & 7, b.BlendOp) ||
            !blend_factor(separate ? (c >> 16) & 0x1f : c & 0x1f, true, b.SrcBlendAlpha) ||
            !blend_factor(separate ? (c >> 24) & 0x1f : (c >> 8) & 0x1f, true, b.DestBlendAlpha) ||
            !blend_function(separate ? (c >> 21) & 7 : (c >> 5) & 7, b.BlendOpAlpha)) {
            return text("a blend setting with a factor or function not carried (0x%08x)", c);
        }
    }
    // Rasteriser: PA_SU_SC_MODE_CNTL at +0xa0 (cull front / back in bits 0 and 1, FACE in bit 2: set when
    // clockwise is the front, which agrees with the variants' own public records), PA_CL_CLIP_CNTL at +0x9c.
    const unsigned mode = word_at(s, 0xa0);
    if ((mode & ~0x7u) != 0x00201a40 || (mode & 3) == 3) {
        return text("a rasteriser setting other than the ones read (0x%08x)", mode);
    }
    f.raster.FillMode = D3D12_FILL_MODE_SOLID;
    f.raster.CullMode = (mode & 1) ? D3D12_CULL_MODE_FRONT : (mode & 2) ? D3D12_CULL_MODE_BACK : D3D12_CULL_MODE_NONE;
    f.raster.FrontCounterClockwise = (mode & 4) ? FALSE : TRUE;
    if (word_at(s, 0xac) != 0 || word_at(s, 0xb0) != 0 || word_at(s, 0xb4) != 0) {
        return "a depth bias (its three numbers are not read yet)";
    }
    const unsigned clip = word_at(s, 0x9c);
    if (clip != 0x00080000 && clip != 0x0c080000) {
        return text("a clip setting other than the ones read (0x%08x)", clip);
    }
    f.raster.DepthClipEnable = clip == 0x00080000 ? TRUE : FALSE;  // ZCLIP_NEAR_DISABLE | ZCLIP_FAR_DISABLE
    // Depth: DB_DEPTH_CONTROL.
    const unsigned depth = word_at(s, 0xb8);
    if (depth & 1) {
        return "stencil on (not carried yet)";
    }
    if (depth & 2) {
        return "depth test on (where the depth format stands is not read yet)";
    }
    if (depth & 8) {
        return "depth bounds on (not carried)";
    }
    f.depth.DepthEnable = FALSE;
    f.depth.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
    f.depth.DepthFunc = D3D12_COMPARISON_FUNC_ALWAYS;
    f.depth.StencilEnable = FALSE;
    f.depth.FrontFace.StencilFailOp = f.depth.FrontFace.StencilDepthFailOp = f.depth.FrontFace.StencilPassOp =
        D3D12_STENCIL_OP_KEEP;
    f.depth.FrontFace.StencilFunc = D3D12_COMPARISON_FUNC_ALWAYS;
    f.depth.BackFace = f.depth.FrontFace;
    // Colour targets: the closing words. The second holds the count in its top four bits and one five-bit format
    // code for each target from bit 8; the first is taken to hold the kind of number. Measured against the target
    // bound at the draw (2026-11-29): code 10 with a first word of 0 is public format 28. Nothing else is carried.
    const unsigned kinds = word_at(s, s.size() - 12), codes = word_at(s, s.size() - 8);
    f.targets = codes >> 28;
    if (f.targets > 4) {
        return "more than four colour targets (how the words go on is not read)";
    }
    for (unsigned t = 0; t < f.targets; ++t) {
        const unsigned code = (codes >> (8 + 5 * t)) & 0x1f;
        if (code != 10 || kinds != 0) {
            return text("a colour format not measured yet (code %u, first word 0x%x)", code, kinds);
        }
        f.formats[t] = DXGI_FORMAT_R8G8B8A8_UNORM;
    }
    return std::string();
}

template <typename T, D3D12_PIPELINE_STATE_SUBOBJECT_TYPE Type>
struct alignas(void*) Part {
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type = Type;
    T value{};
};

struct Stream {
    Part<ID3D12RootSignature*, D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_ROOT_SIGNATURE> root;
    Part<D3D12_SHADER_BYTECODE, D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VS> vertex;
    Part<D3D12_SHADER_BYTECODE, D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS> pixel;
    Part<D3D12_BLEND_DESC, D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_BLEND> blend;
    Part<UINT, D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_SAMPLE_MASK> sample_mask;
    Part<D3D12_RASTERIZER_DESC, D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RASTERIZER> raster;
    Part<D3D12_DEPTH_STENCIL_DESC, D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL> depth;
    Part<D3D12_INPUT_LAYOUT_DESC, D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_INPUT_LAYOUT> layout;
    Part<D3D12_PRIMITIVE_TOPOLOGY_TYPE, D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PRIMITIVE_TOPOLOGY> topology;
    Part<D3D12_RT_FORMAT_ARRAY, D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RENDER_TARGET_FORMATS> targets;
    Part<DXGI_SAMPLE_DESC, D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_SAMPLE_DESC> samples;
};

struct Written {
    std::shared_ptr<const whiwhi::weave::PcShader> vertex, pixel;
    Layout layout;
};

whiwhi::weave::SignatureElement element_of(const char* name, unsigned index, unsigned system_value, unsigned type,
                                           unsigned shader_register, unsigned mask) {
    whiwhi::weave::SignatureElement e;
    e.name = name;
    e.index = index;
    e.system_value = system_value;
    e.component_type = type;
    e.shader_register = shader_register;
    e.mask = static_cast<std::uint8_t>(mask);
    return e;
}

// The samplers finished programs put together themselves (measuring; Temp sampler_flow.md): how many different ones
// there are over all programs written, what wrote their four words, and for each pipeline with one, what its note
// says about fixed samplers against what its root signature object carries.
std::map<std::string, unsigned long long> g_code_sampler_programs, g_code_sampler_pipelines, g_fixed_against_root;

std::string code_sampler_text(const whiwhi::weave::PcCodeSampler& s) {
    std::string out;
    for (int i = 0; i < 4; ++i) {
        if (s.how[i] == 'w' || s.how[i] == 'l' || s.how[i] == 'h') {
            out += text("%s%c:%08x", i ? " " : "", s.how[i], s.words[i]);
        } else if (s.how[i] == 'o') {
            out += text("%so:%s %u", i ? " " : "",
                        whiwhi::weave::walk_format_name(static_cast<whiwhi::weave::WalkFormat>(s.other_format[i])),
                        static_cast<unsigned>(s.other_opcode[i]));
        } else {
            out += text("%s%c", i ? " " : "", s.how[i]);
        }
    }
    return out;
}

// The fixed-sampler records of a note: "number N at register R".
std::string fixed_records_text(const std::vector<std::uint8_t>& note) {
    std::string out;
    for (std::size_t at = 16; at + 32 <= note.size(); at += 32) {
        const unsigned first = word_at(note, at + 4);
        if (word_at(note, at) == 0x41 && (first & 0xff) == 1 && ((first >> 8) & 0xff) == 4) {
            out += text("%snumber %u at register %u", out.empty() ? "" : ", ", (word_at(note, at + 20) >> 16) & 0xff,
                        word_at(note, at + 12));
        }
    }
    return out.empty() ? "none" : out;
}

std::string note_code_samplers(const Kept& kept, const Written& written, const Wrap& root, bool fresh_vertex,
                               bool fresh_pixel) {
    static std::atomic<int> shown{0};
    std::string all;
    const struct {
        const whiwhi::weave::PcShader* shader;
        bool fresh;
        int note_pair;
        const char* stage;
    } sides[] = {{written.vertex.get(), fresh_vertex, 5, "vertex"}, {written.pixel.get(), fresh_pixel, 3, "pixel"}};
    for (const auto& side : sides) {
        if (!side.shader || side.shader->code_samplers.empty()) {
            continue;
        }
        const std::string records = fixed_records_text(*kept.pieces[side.note_pair]);
        std::string samplers;
        AcquireSRWLockExclusive(&g_pc_lock);
        for (const whiwhi::weave::PcCodeSampler& s : side.shader->code_samplers) {
            const std::string one = code_sampler_text(s);
            samplers += (samplers.empty() ? "[" : "; [") + one + "]";
            if (side.fresh && (g_code_sampler_programs.size() < 300 || g_code_sampler_programs.count(one))) {
                ++g_code_sampler_programs[one];
            }
            if (g_code_sampler_pipelines.size() < 300 || g_code_sampler_pipelines.count(one)) {
                ++g_code_sampler_pipelines[one];
            }
        }
        const std::string against = text("the %s program's note: fixed sampler record(s) %s; its root signature object: "
                                         "%u fixed sampler(s)",
                                         side.stage, records.c_str(), root.layout_fixed_samplers);
        if (g_fixed_against_root.size() < 200 || g_fixed_against_root.count(against)) {
            ++g_fixed_against_root[against];
        }
        ReleaseSRWLockExclusive(&g_pc_lock);
        const std::string one_side = text("%s program: %zu sample(s) with a sampler from no table, words ", side.stage,
                                          side.shader->code_samplers.size()) +
                                     samplers + "; note: " + records;
        all += (all.empty() ? "" : " | ") + one_side;
    }
    if (!all.empty()) {
        all += text(" | root signature object: %u fixed sampler(s)", root.layout_fixed_samplers) +
               (root.layout_fixed_text.empty() ? std::string() : " {" + root.layout_fixed_text + "}");
        if (shown.fetch_add(1) < 6) {
            logf("[first way] a pipeline whose program brings its own sampler: %s\n", all.c_str());
        }
    }
    return all;
}

// A sampler a program brings in its code: the graphics chip's four sampler words, read with AMD's public field
// definitions (gfx10_sq_ko_reg.h, SqImgSamp...; names in gfx9_plus_merged_enum.h) into the public description of a
// fixed sampler. Checked on the program's own data (FINDINGS 2026-11-29): the words one shader carries are, field
// for field, fixed sampler 2 of the one root signature object that has it.
// Carried: the three address modes, the filters, the largest anisotropy, the compare function, the level-of-detail
// range and bias, the three fixed border colours. Refused: min / max filtering, unnormalised coordinates, forced
// degamma, a second bias, a border colour from a register, and mixes the public filter cannot say.
// Left out, because the public description they are made from has nothing of the kind (they are the console
// driver's own tuning: the anisotropy threshold and bias, the performance numbers, the truncation and preclamp
// bits, the z filter): measured on that one sampler, whose public form has no such fields.
// Stated choice, as at device slot 61: compare function "never" means a sampler that does not compare.
std::string read_code_sampler(const std::uint32_t w[4], D3D12_STATIC_SAMPLER_DESC& out) {
    const auto address = [](unsigned chip, D3D12_TEXTURE_ADDRESS_MODE& mode) {
        switch (chip) {
        case 0: mode = D3D12_TEXTURE_ADDRESS_MODE_WRAP; return true;
        case 1: mode = D3D12_TEXTURE_ADDRESS_MODE_MIRROR; return true;
        case 2: mode = D3D12_TEXTURE_ADDRESS_MODE_CLAMP; return true;         // clamp to the last texel
        case 3: mode = D3D12_TEXTURE_ADDRESS_MODE_MIRROR_ONCE; return true;   // mirror once, then the last texel
        case 6: mode = D3D12_TEXTURE_ADDRESS_MODE_BORDER; return true;        // clamp to the border colour
        default: return false;
        }
    };
    if (!address(w[0] & 7, out.AddressU) || !address((w[0] >> 3) & 7, out.AddressV) ||
        !address((w[0] >> 6) & 7, out.AddressW)) {
        return text("an address mode with no public twin (word 0x%08x)", w[0]);
    }
    if ((w[0] >> 15 & 1) || (w[0] >> 20 & 1) || ((w[0] >> 29) & 3) != 0) {
        return text("unnormalised coordinates, forced degamma or min / max filtering (word 0x%08x)", w[0]);
    }
    const unsigned ratio = (w[0] >> 9) & 7;
    if (ratio > 4) {
        return "an anisotropy past 16";
    }
    const unsigned compare = (w[0] >> 12) & 7;
    const unsigned magnify = (w[2] >> 20) & 3, minify = (w[2] >> 22) & 3, mip = (w[2] >> 26) & 3;
    if (((w[2] >> 14) & 0x3f) != 0 || (w[2] >> 30 & 1)) {
        return text("a second bias or a blend setting (word 0x%08x)", w[2]);
    }
    unsigned filter = 0;
    if (magnify >= 2 && minify >= 2 && (mip == 1 || mip == 2)) {
        filter = mip == 2 ? 0x55 : 0x54;  // anisotropic; with point mips
    } else if (magnify < 2 && minify < 2 && (mip == 1 || mip == 2)) {
        filter = (minify ? 0x10u : 0u) | (magnify ? 0x4u : 0u) | (mip == 2 ? 0x1u : 0u);
    } else {
        return text("a mix of filters the public filter cannot say (magnify %u, minify %u, mip %u)", magnify, minify, mip);
    }
    if (compare != 0) {
        filter |= 0x80;  // a comparison sampler
    }
    out.Filter = static_cast<D3D12_FILTER>(filter);
    out.ComparisonFunc = static_cast<D3D12_COMPARISON_FUNC>(compare + 1);  // never, less, equal ... always
    out.MaxAnisotropy = 1u << ratio;
    out.MinLOD = static_cast<float>(w[1] & 0xfff) / 256.0f;
    out.MaxLOD = static_cast<float>((w[1] >> 12) & 0xfff) / 256.0f;
    const int bias = static_cast<int>((w[2] & 0x3fff) ^ 0x2000) - 0x2000;  // 14 bits, signed, 8 of them fraction
    out.MipLODBias = static_cast<float>(bias) / 256.0f;
    switch (w[3] >> 30) {
    case 0: out.BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK; break;
    case 1: out.BorderColor = D3D12_STATIC_BORDER_COLOR_OPAQUE_BLACK; break;
    case 2: out.BorderColor = D3D12_STATIC_BORDER_COLOR_OPAQUE_WHITE; break;
    default: return "a border colour taken from a register";
    }
    return std::string();
}

// The PC root signature of a pipeline whose programs bring samplers in their code: the program's own PC form
// (program_layout_signature) with those samplers added as fixed samplers. Made once for each (program root
// signature, set of samplers); the PC object of the program's root signature is held as long as its entry.
struct RootWithSamplers {
    ID3D12RootSignature* base = nullptr;
    ID3D12RootSignature* made = nullptr;
};
std::map<std::pair<const void*, std::string>, RootWithSamplers> g_roots_with_samplers;

ID3D12RootSignature* root_with_samplers(const Wrap& root, const std::vector<D3D12_STATIC_SAMPLER_DESC>& samplers,
                                        ID3D12Device* device, std::string& why) {
    const std::string key_bytes(reinterpret_cast<const char*>(samplers.data()),
                                samplers.size() * sizeof(D3D12_STATIC_SAMPLER_DESC));
    const std::pair<const void*, std::string> key{root.pc, key_bytes};
    AcquireSRWLockShared(&g_pc_lock);
    const auto found = g_roots_with_samplers.find(key);
    ID3D12RootSignature* have = found == g_roots_with_samplers.end() ? nullptr : found->second.made;
    if (have) {
        have->AddRef();
    }
    ReleaseSRWLockShared(&g_pc_lock);
    if (have) {
        return have;
    }
    using Read = HRESULT(WINAPI*)(const void*, SIZE_T, REFIID, void**);
    using Write = HRESULT(WINAPI*)(const D3D12_VERSIONED_ROOT_SIGNATURE_DESC*, ID3DBlob**, ID3DBlob**);
    static const auto read =
        reinterpret_cast<Read>(GetProcAddress(pc_d3d12(), "D3D12CreateVersionedRootSignatureDeserializer"));
    static const auto write =
        reinterpret_cast<Write>(GetProcAddress(pc_d3d12(), "D3D12SerializeVersionedRootSignature"));
    ID3D12VersionedRootSignatureDeserializer* reader = nullptr;
    const D3D12_VERSIONED_ROOT_SIGNATURE_DESC* given = nullptr;
    if (!read || !write || root.layout_pc_blob.empty() ||
        read(root.layout_pc_blob.data(), root.layout_pc_blob.size(), __uuidof(ID3D12VersionedRootSignatureDeserializer),
             reinterpret_cast<void**>(&reader)) != 0 ||
        !reader) {
        why = "the PC form of its root signature cannot be read again";
        return nullptr;
    }
    if (reader->GetRootSignatureDescAtVersion(D3D_ROOT_SIGNATURE_VERSION_1_1, &given) != 0 || !given) {
        reader->Release();
        why = "the PC form of its root signature cannot be read again";
        return nullptr;
    }
    D3D12_VERSIONED_ROOT_SIGNATURE_DESC with = *given;
    std::vector<D3D12_STATIC_SAMPLER_DESC> all(given->Desc_1_1.pStaticSamplers,
                                               given->Desc_1_1.pStaticSamplers + given->Desc_1_1.NumStaticSamplers);
    all.insert(all.end(), samplers.begin(), samplers.end());
    with.Desc_1_1.NumStaticSamplers = static_cast<UINT>(all.size());
    with.Desc_1_1.pStaticSamplers = all.data();
    ID3DBlob* blob = nullptr;
    ID3DBlob* error = nullptr;
    HRESULT hr = write(&with, &blob, &error);
    ID3D12RootSignature* made = nullptr;
    if (hr == 0 && blob) {
        hr = device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(),
                                         __uuidof(ID3D12RootSignature), reinterpret_cast<void**>(&made));
        windows_check::root_signature(made, blob->GetBufferPointer(), blob->GetBufferSize(), hr, true);
    }
    if (blob) {
        blob->Release();
    }
    if (error) {
        error->Release();
    }
    reader->Release();
    if (hr != 0 || !made) {
        why = text("the PC device refused its root signature with the samplers (0x%08lx)", static_cast<unsigned long>(hr));
        return nullptr;
    }
    AcquireSRWLockExclusive(&g_pc_lock);
    RootWithSamplers& entry = g_roots_with_samplers[key];
    if (entry.made) {
        made->Release();  // another thread made the same one meanwhile
        made = entry.made;
    } else {
        entry.base = static_cast<ID3D12RootSignature*>(root.pc);
        entry.base->AddRef();
        entry.made = made;
    }
    made->AddRef();
    ReleaseSRWLockExclusive(&g_pc_lock);
    return made;
}

// The reason there is no PC pipeline, or empty with kept.pc set.
std::string try_make(Kept& kept) {
    using namespace whiwhi::weave;
    // Which pieces there are: only a pipeline of exactly a pixel and a vertex program is read.
    std::string shape;
    for (std::size_t i = 0; i < kept.pieces.size(); ++i) {
        shape += !kept.pieces[i] ? '-' : kept.code_aligned[i] ? 'C' : 'n';
    }
    while (!shape.empty() && shape.back() == '-') {
        shape.pop_back();
    }
    if (shape != "nnCnCn") {
        return "pieces: " + shape + " (read so far: nnCnCn, a pixel and a vertex program)";
    }
    Wrap* const root = kept.root_signature;
    if (!root || root->layout_shape.empty() || !root->pc) {
        return "its root signature is not one the program's own code created here";
    }
    Fixed fixed;
    std::string why = read_fixed(*kept.pieces[0], fixed);
    if (!why.empty()) {
        return "fixed state: " + why;
    }
    auto written = std::make_shared<Written>();
    why = read_layout(*kept.pieces[1], written->layout);
    if (!why.empty()) {
        // The first few pieces of another form are written as words (a description of the program's, not its
        // code), so that the form can be read.
        static std::atomic<int> shown{0};
        if (measuring() && shown.fetch_add(1) < 3) {
            const std::vector<std::uint8_t>& piece = *kept.pieces[1];
            std::string words;
            for (std::size_t at = 0; at + 4 <= piece.size() && at < 0x140; at += 4) {
                words += text("%s%08x", at % 32 == 0 ? "\n[d3d12_xs] [first way]     " : " ", word_at(piece, at));
            }
            logf("[first way] an input layout piece of another form (%zu bytes; %s), as words:%s\n", piece.size(),
                 why.c_str(), words.c_str());
        }
        return "input layout: " + why;
    }
    // Where the samplers a program brings in its code are named: a sampler space of its own for each stage, past the
    // program's parameters (program_layout_signature gives its fixed samplers space 1024).
    const unsigned vertex_space = static_cast<unsigned>(root->layout_shape.size()) + 1, pixel_space = vertex_space + 1;

    // The vertex program: its inputs are the layout's elements (fetched by the PC's input stage) and the vertex
    // number; its outputs the position and one register for each parameter it exports.
    PcVertexFetch fetch;
    fetch.table_register = 0;
    fetch.first_vertex_register = 2;
    Signature vertex_in, vertex_out, pixel_in, pixel_out;
    vertex_in.found = vertex_out.found = pixel_in.found = pixel_out.found = true;
    for (std::size_t i = 0; i < written->layout.elements.size(); ++i) {
        const D3D12_INPUT_ELEMENT_DESC& e = written->layout.elements[i];
        const ElementFormat* format = element_format(static_cast<unsigned>(e.Format));
        if (!format) {
            return text("input layout: an element of public format %u, which is not carried yet",
                        static_cast<unsigned>(e.Format));
        }
        vertex_in.elements.push_back(element_of(written->layout.names[i].c_str(), e.SemanticIndex, 0, format->type,
                                                static_cast<unsigned>(i), (1u << format->components) - 1u));
        PcVertexFetchElement f;
        f.buffer = e.InputSlot;
        f.byte_offset = e.AlignedByteOffset;
        f.components = format->components;
        f.words = format->words;
        f.input_register = static_cast<unsigned>(i);
        fetch.elements.push_back(f);
    }
    const unsigned vertex_id_register = static_cast<unsigned>(written->layout.elements.size());
    vertex_in.elements.push_back(element_of("SV_VertexID", 0, 6, 1, vertex_id_register, 1));

    const WrittenKey vertex_key{kept.pieces[4].get(), kept.pieces[5].get(), kept.pieces[1].get(), vertex_space, 0, 1};
    const WrittenKey pixel_key{kept.pieces[2].get(), kept.pieces[3].get(), nullptr, pixel_space,
                               fixed.attributes | fixed.flat << 8, fixed.targets};
    AcquireSRWLockShared(&g_pc_lock);
    const auto have_vertex = g_pc_written.find(vertex_key);
    const auto have_pixel = g_pc_written.find(pixel_key);
    if (have_vertex != g_pc_written.end()) {
        written->vertex = have_vertex->second;
    }
    if (have_pixel != g_pc_written.end()) {
        written->pixel = have_pixel->second;
    }
    ReleaseSRWLockShared(&g_pc_lock);
    unsigned fresh = 0;
    const bool fresh_vertex = !written->vertex, fresh_pixel = !written->pixel;

    if (!written->vertex) {
        PcShader refused;
        DecodedShader decoded;
        ModuleTables tables;
        why = decode_piece(*kept.pieces[4], decoded);
        if (why.empty()) {
            why = read_note(*kept.pieces[5], tables);
            if (!why.empty()) {
                why = "its note: " + why;
            }
        }
        if (why.empty()) {
            // One output register for each parameter the program exports (targets 32 and up), after the position.
            const ProgramShape program = shape_of(decoded);
            unsigned parameters = 0;
            for (unsigned k = 0; k < 32; ++k) {
                if (program.export_targets >> (32 + k) & 1) {
                    parameters = k + 1;
                }
            }
            vertex_out.elements.push_back(element_of("SV_Position", 0, 1, 3, 0, 0xf));
            for (unsigned k = 0; k < parameters; ++k) {
                vertex_out.elements.push_back(element_of("TEXCOORD", k, 0, 3, 1 + k, 0xf));
            }
            PcShaderInput input;
            input.stage = PcStage::kVertex;
            input.program = &decoded;
            input.tables = &tables;
            input.inputs = &vertex_in;
            input.outputs = &vertex_out;
            input.fetch = &fetch;
            input.code_sampler_space = vertex_space;
            written->vertex = std::make_shared<const PcShader>(write_pc_shader(input));
        } else {
            refused.reason = why;
            written->vertex = std::make_shared<const PcShader>(std::move(refused));
        }
        ++fresh;
    }
    if (!written->pixel) {
        PcShader refused;
        DecodedShader decoded;
        ModuleTables tables;
        why = decode_piece(*kept.pieces[2], decoded);
        if (why.empty()) {
            why = read_note(*kept.pieces[3], tables);
            if (!why.empty()) {
                why = "its note: " + why;
            }
        }
        if (why.empty()) {
            // Attribute n is the vertex program's parameter n (the fixed state says so for every attribute).
            pixel_in.elements.push_back(element_of("SV_Position", 0, 1, 3, 0, 0xf));
            for (unsigned k = 0; k < fixed.attributes; ++k) {
                pixel_in.elements.push_back(element_of("TEXCOORD", k, 0, 3, 1 + k, 0xf));
            }
            for (unsigned t = 0; t < fixed.targets; ++t) {
                pixel_out.elements.push_back(element_of("SV_Target", t, 64, 3, t, 0xf));
            }
            PcShaderInput input;
            input.stage = PcStage::kPixel;
            input.program = &decoded;
            input.tables = &tables;
            input.inputs = &pixel_in;
            input.outputs = &pixel_out;
            input.code_sampler_space = pixel_space;
            input.flat_attributes = fixed.flat;
            written->pixel = std::make_shared<const PcShader>(write_pc_shader(input));
        } else {
            refused.reason = why;
            written->pixel = std::make_shared<const PcShader>(std::move(refused));
        }
        ++fresh;
    }
    AcquireSRWLockExclusive(&g_pc_lock);
    g_pc_written.emplace(vertex_key, written->vertex);
    g_pc_written.emplace(pixel_key, written->pixel);
    g_pc_shaders_written += fresh;
    g_pc_shaders_reused += 2 - fresh;
    ReleaseSRWLockExclusive(&g_pc_lock);
    if (measuring()) {
        kept.pc_sampler_note = note_code_samplers(kept, *written, *root, fresh_vertex, fresh_pixel);
    }
    if (!written->vertex->ok) {
        return "vertex program: " + written->vertex->reason;
    }
    if (!written->pixel->ok) {
        return "pixel program: " + written->pixel->reason;
    }
    // A typed read is converted by the chip's format the instruction names: it has to be the layout's.
    for (const PcFetched& read : written->vertex->fetched) {
        if (!read.typed || read.input_register >= written->layout.elements.size()) {
            continue;
        }
        const unsigned format = static_cast<unsigned>(written->layout.elements[read.input_register].Format);
        const ElementFormat* known = element_format(format);
        if (!known || known->chip != read.data_format) {
            return text("vertex program: a typed read with the chip's format %u of an element whose public format is %u",
                        read.data_format, format);
        }
    }
    why = bindings_against_signature(root, *written->vertex);
    if (why.empty()) {
        why = bindings_against_signature(root, *written->pixel);
    }
    if (!why.empty()) {
        return "against the root signature: " + why;
    }

    if (!g_device) {
        return "no PC device";
    }
    ID3D12Device2* device = nullptr;
    HRESULT hr = static_cast<IUnknown*>(g_device->pc)->QueryInterface(__uuidof(ID3D12Device2),
                                                                       reinterpret_cast<void**>(&device));
    if (hr != 0 || !device) {
        return "no PC device";
    }
    // The samplers the two programs bring in their code, as fixed samplers of the pipeline's own PC root signature.
    std::vector<D3D12_STATIC_SAMPLER_DESC> samplers;
    const struct {
        const PcShader* shader;
        unsigned space;
        D3D12_SHADER_VISIBILITY sees;
    } sides[] = {{written->vertex.get(), vertex_space, D3D12_SHADER_VISIBILITY_VERTEX},
                 {written->pixel.get(), pixel_space, D3D12_SHADER_VISIBILITY_PIXEL}};
    for (const auto& side : sides) {
        std::set<std::int32_t> placed;
        for (const PcCodeSampler& s : side.shader->code_samplers) {
            if (s.pc_register < 0 || !placed.insert(s.pc_register).second) {
                continue;
            }
            D3D12_STATIC_SAMPLER_DESC desc{};
            why = read_code_sampler(s.words, desc);
            if (!why.empty()) {
                device->Release();
                return "a sampler its program brings in its code: " + why;
            }
            desc.ShaderRegister = static_cast<UINT>(s.pc_register);
            desc.RegisterSpace = side.space;
            desc.ShaderVisibility = side.sees;
            samplers.push_back(desc);
        }
    }
    ID3D12RootSignature* own_root = nullptr;
    if (!samplers.empty()) {
        own_root = root_with_samplers(*root, samplers, device, why);
        if (!own_root) {
            device->Release();
            return why;
        }
    }

    Stream stream;
    stream.root.value = own_root ? own_root : static_cast<ID3D12RootSignature*>(root->pc);
    stream.vertex.value = {written->vertex->container.data(), written->vertex->container.size()};
    stream.pixel.value = {written->pixel->container.data(), written->pixel->container.size()};
    stream.blend.value = fixed.blend;
    stream.sample_mask.value = 0xffffffffu;
    stream.raster.value = fixed.raster;
    stream.depth.value = fixed.depth;
    stream.layout.value = {written->layout.elements.empty() ? nullptr : written->layout.elements.data(),
                           static_cast<UINT>(written->layout.elements.size())};
    stream.topology.value = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    stream.targets.value.NumRenderTargets = fixed.targets;
    for (unsigned t = 0; t < fixed.targets; ++t) {
        stream.targets.value.RTFormats[t] = fixed.formats[t];
    }
    stream.samples.value = {1, 0};
    std::vector<std::uint8_t> copy(sizeof(stream));
    std::memcpy(copy.data(), &stream, sizeof(stream));

    const D3D12_PIPELINE_STATE_STREAM_DESC description = {copy.size(), copy.data()};
    ID3D12PipelineState* state = nullptr;
    LARGE_INTEGER inside;
    QueryPerformanceCounter(&inside);
    hr = device->CreatePipelineState(&description, __uuidof(ID3D12PipelineState), reinterpret_cast<void**>(&state));
    flow::device_us += static_cast<unsigned long long>(flow::microseconds_since(inside));
    windows_check::stream(copy, hr);
    device->Release();
    if (hr != 0 || !state) {
        if (own_root) {
            own_root->Release();
        }
        return text("the PC device refused the pipeline (0x%08lx)", static_cast<unsigned long>(hr));
    }
    kept.pc = state;
    kept.pc_root = own_root;
    kept.pc_stream = std::move(copy);
    kept.pc_shaders = written;
    kept.stored_root = root;
    kept.pc_vertices = !written->layout.elements.empty();
    // For the rectangle draws: the stream kept so that the rectangle form of this pipeline can be made.
    rectangles::remember(state, kept.pc_stream, written, written->vertex->container.data(),
                         written->vertex->container.size());
    return std::string();
}

// The settings a slot 55 record carries, checked to be the public structure's before they are handed to the PC
// device (old map, not re-read: a kind word, then the public D3D12 structure).
bool public_rasteriser(const D3D12_RASTERIZER_DESC& r) {
    return (r.FillMode == 2 || r.FillMode == 3) && r.CullMode >= 1 && r.CullMode <= 3 &&
           static_cast<unsigned>(r.FrontCounterClockwise) <= 1 && static_cast<unsigned>(r.DepthClipEnable) <= 1 &&
           static_cast<unsigned>(r.MultisampleEnable) <= 1 && static_cast<unsigned>(r.AntialiasedLineEnable) <= 1 &&
           r.ForcedSampleCount <= 16 && static_cast<unsigned>(r.ConservativeRaster) <= 1;
}

bool public_blend(const D3D12_BLEND_DESC& b) {
    if (static_cast<unsigned>(b.AlphaToCoverageEnable) > 1 || static_cast<unsigned>(b.IndependentBlendEnable) > 1) {
        return false;
    }
    for (const D3D12_RENDER_TARGET_BLEND_DESC& t : b.RenderTarget) {
        const auto factor = [](unsigned f) { return f >= 1 && f <= 19; };
        const auto operation = [](unsigned o) { return o >= 1 && o <= 5; };
        if (static_cast<unsigned>(t.BlendEnable) > 1 || static_cast<unsigned>(t.LogicOpEnable) > 1 ||
            !factor(t.SrcBlend) || !factor(t.DestBlend) || !operation(t.BlendOp) || !factor(t.SrcBlendAlpha) ||
            !factor(t.DestBlendAlpha) || !operation(t.BlendOpAlpha) || static_cast<unsigned>(t.LogicOp) > 15 ||
            t.RenderTargetWriteMask > 0xf) {
            return false;
        }
    }
    return true;
}

std::string try_variant(Kept& kept) {
    constexpr std::size_t kRecord = 0x14c;
    // The stored pipeline's own PC pieces.
    std::vector<std::uint8_t> copy;
    std::shared_ptr<const void> shaders;
    ID3D12RootSignature* own_root = nullptr;
    Wrap* stored_root = nullptr;
    bool vertices = false;
    AcquireSRWLockShared(&g_lock);
    const auto base = g_kept.find(kept.base);
    if (base != g_kept.end() && base->second->pc) {
        copy = base->second->pc_stream;
        shaders = base->second->pc_shaders;
        own_root = base->second->pc_root;
        stored_root = base->second->stored_root;
        vertices = base->second->pc_vertices;
        if (own_root) {
            own_root->AddRef();
        }
    }
    ReleaseSRWLockShared(&g_lock);
    if (copy.size() != sizeof(Stream)) {
        return "its stored pipeline has no PC pipeline";
    }
    const auto fail = [&own_root](std::string why) {
        if (own_root) {
            own_root->Release();
        }
        return why;
    };
    Stream stream;
    std::memcpy(static_cast<void*>(&stream), copy.data(), sizeof(stream));
    const std::vector<std::uint8_t>& records = *kept.description;
    for (unsigned r = 0; r < kept.records; ++r) {
        const std::uint8_t* record = records.data() + r * kRecord;
        unsigned kind = 0;
        std::memcpy(&kind, record, 4);
        if (kind == 1) {
            D3D12_RASTERIZER_DESC raster;
            std::memcpy(&raster, record + 4, sizeof(raster));
            if (!public_rasteriser(raster)) {
                return fail("a rasteriser record whose values are not the public structure's");
            }
            stream.raster.value = raster;
        } else if (kind == 2) {
            D3D12_BLEND_DESC blend;
            std::memcpy(&blend, record + 4, sizeof(blend));
            if (!public_blend(blend)) {
                return fail("a blend record whose values are not the public structure's");
            }
            stream.blend.value = blend;
        } else {
            return fail(text("a record of kind %u, which is not read", kind));
        }
    }
    std::memcpy(copy.data(), &stream, sizeof(stream));
    ID3D12Device2* device = nullptr;
    HRESULT hr = static_cast<IUnknown*>(g_device->pc)->QueryInterface(__uuidof(ID3D12Device2),
                                                                       reinterpret_cast<void**>(&device));
    if (hr != 0 || !device) {
        return fail("no PC device");
    }
    const D3D12_PIPELINE_STATE_STREAM_DESC description = {copy.size(), copy.data()};
    ID3D12PipelineState* state = nullptr;
    LARGE_INTEGER inside;
    QueryPerformanceCounter(&inside);
    hr = device->CreatePipelineState(&description, __uuidof(ID3D12PipelineState), reinterpret_cast<void**>(&state));
    flow::device_us += static_cast<unsigned long long>(flow::microseconds_since(inside));
    windows_check::stream(copy, hr);
    device->Release();
    if (hr != 0 || !state) {
        return fail(text("the PC device refused the variant (0x%08lx)", static_cast<unsigned long>(hr)));
    }
    kept.pc = state;
    kept.pc_root = own_root;
    kept.pc_stream = std::move(copy);
    kept.pc_shaders = shaders;
    kept.stored_root = stored_root;
    kept.pc_vertices = vertices;
    rectangles::remember(state, kept.pc_stream, shaders, static_cast<const std::uint8_t*>(stream.vertex.value.pShaderBytecode),
                         stream.vertex.value.BytecodeLength);
    return std::string();
}

}  // namespace

// Device slot 55 with the first way on: the PC pipeline of a variant - the stored pipeline's own stream with the
// records' settings in place of its own, made when the program asks.
void make_variant(Kept& kept) {
    std::string reason = try_variant(kept);
    kept.pc_reason = reason;
    AcquireSRWLockExclusive(&g_lock);
    if (reason.empty()) {
        ++g_variants_made;
    } else if (g_variant_reasons.size() < 100 || g_variant_reasons.find(reason) != g_variant_reasons.end()) {
        ++g_variant_reasons[reason];
    }
    ReleaseSRWLockExclusive(&g_lock);
}

void pc_picture(const char* why) {
    AcquireSRWLockShared(&g_pc_lock);
    std::vector<std::pair<unsigned long long, std::string>> reasons;
    for (const auto& r : g_pc_reasons) {
        reasons.emplace_back(r.second, r.first);
    }
    const unsigned long long asked = g_pc_asked, made = g_pc_made, written = g_pc_shaders_written,
                             reused = g_pc_shaders_reused;
    ReleaseSRWLockShared(&g_pc_lock);
    std::sort(reasons.begin(), reasons.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    logf("[first way] %s: PC pipelines from finished code - asked %llu, made %llu, kept without one %llu (%zu "
         "different reasons); programs written or refused %llu, taken again %llu\n",
         why, asked, made, asked - made, reasons.size(), written, reused);
    for (std::size_t i = 0; i < reasons.size() && i < 40; ++i) {
        logf("[first way]   %llu x %s\n", reasons[i].first, reasons[i].second.c_str());
    }
    if (!measuring()) {
        return;
    }
    // The samplers programs put together themselves (Temp sampler_flow.md).
    const auto sorted = [](const std::map<std::string, unsigned long long>& from) {
        std::vector<std::pair<unsigned long long, std::string>> out;
        for (const auto& item : from) {
            out.emplace_back(item.second, item.first);
        }
        std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
        return out;
    };
    AcquireSRWLockShared(&g_pc_lock);
    const auto by_program = sorted(g_code_sampler_programs);
    const auto by_pipeline_map = g_code_sampler_pipelines;
    const auto against = sorted(g_fixed_against_root);
    ReleaseSRWLockShared(&g_pc_lock);
    logf("[first way] %s: samplers that programs put together themselves - %zu different (by what wrote each of the "
         "four words: w a one-word constant, l / h the halves of a two-word constant, o another instruction, s "
         "several, i the starting value)\n",
         why, by_program.size());
    for (std::size_t i = 0; i < by_program.size() && i < 40; ++i) {
        const auto pipelines = by_pipeline_map.find(by_program[i].second);
        logf("[first way]   %llu program(s), %llu pipeline(s): %s\n", by_program[i].first,
             pipelines == by_pipeline_map.end() ? 0ull : pipelines->second, by_program[i].second.c_str());
    }
    for (std::size_t i = 0; i < against.size() && i < 30; ++i) {
        logf("[first way]   %llu pipeline side(s): %s\n", against[i].first, against[i].second.c_str());
    }
}

// Device slot 67 in the port: a compute pipeline from finished code (the first "no" of every start, AGENTS.md rule
// 12; ExCorvus, 2026-12-02: "yes, that is a good idea"). The description is the root signature and four pieces:
// two small ones, the code, and the note beside it. The weave reads the code and the note with the readers it
// has (decode_piece, read_note) and says who asked, when, and what it could read. The door, which writes the
// card's shader, has no entry for finished pieces yet, so no pipeline is made and the answer is "not yet"
// (E_PENDING) - never "not implemented". The caller then takes the second road (device slot 62) as before.
// Nothing is kept and nothing is answered as made.
HRESULT __stdcall slot67_not_yet(Wrap*, const void* description, const GUID*, void** out, void*, void*, void*, void*,
                                 void*) {
    constexpr HRESULT kNotYet = static_cast<HRESULT>(0x8000000AL);  // E_PENDING
    static std::atomic<unsigned long long> asked{0}, by_fsr{0}, code_read{0}, note_read{0}, both_read{0};
    static std::atomic<int> shown_program{0}, shown_fsr{0};
    static SRWLOCK lock = SRWLOCK_INIT;
    static std::map<std::string, unsigned long long> reasons;
    void* const caller = _ReturnAddress();
    const bool fsr = fsr_shader::from_game_fsr(caller);
    if (out && can_read(out, sizeof(void*))) {
        *out = nullptr;
    }
    const unsigned long long n = asked.fetch_add(1) + 1;
    if (fsr) {
        by_fsr.fetch_add(1);
    }
    const auto* base = static_cast<const std::uint8_t*>(description);
    std::string code_why = "the description cannot be read", note_why = code_why;
    std::uint64_t lengths[4] = {};
    if (base && can_read(base, 8 + 4 * 16)) {
        std::vector<std::uint8_t> piece[4];
        bool readable = true;
        for (int i = 0; i < 4; ++i) {
            std::uint64_t pointer = 0;
            std::memcpy(&pointer, base + 8 + i * 16, 8);
            std::memcpy(&lengths[i], base + 16 + i * 16, 8);
            if (!pointer || !lengths[i] || lengths[i] > (16u << 20) ||
                !can_read(reinterpret_cast<const void*>(pointer), lengths[i])) {
                readable = readable && i < 2;  // the two small pieces may be missing; the code and the note not
                lengths[i] = pointer && lengths[i] <= (16u << 20) ? lengths[i] : 0;
                continue;
            }
            piece[i].resize(static_cast<std::size_t>(lengths[i]));
            if (!copy_guarded(piece[i].data(), reinterpret_cast<const void*>(pointer), piece[i].size())) {
                piece[i].clear();
                readable = readable && i < 2;
            }
        }
        if (!readable || piece[2].empty() || piece[3].empty()) {
            code_why = note_why = "the code or the note is not a piece that can be read";
        } else {
            whiwhi::weave::DecodedShader decoded;
            whiwhi::weave::ModuleTables tables;
            code_why = decode_piece(piece[2], decoded);
            note_why = read_note(piece[3], tables);
        }
    }
    if (code_why.empty()) {
        code_read.fetch_add(1);
    }
    if (note_why.empty()) {
        note_read.fetch_add(1);
    }
    if (code_why.empty() && note_why.empty()) {
        both_read.fetch_add(1);
    }
    AcquireSRWLockExclusive(&lock);
    if (!code_why.empty() && reasons.size() < 64) {
        ++reasons["code: " + code_why];
    }
    if (!note_why.empty() && reasons.size() < 64) {
        ++reasons["note: " + note_why];
    }
    ReleaseSRWLockExclusive(&lock);
    if (few(fsr ? shown_fsr : shown_program, 6)) {
        logf("device slot 67, %.1f s: %s asks for a compute pipeline from finished code (returns to %p%s; pieces of "
             "%llu, %llu, %llu and %llu bytes) - code %s%s, note %s%s; the door has no entry for finished pieces yet: "
             "answered \"not yet\"\n",
             flow::run_seconds(), fsr ? "the game's FSR" : "the program", caller, fsr_shader::where(caller).c_str(),
             static_cast<unsigned long long>(lengths[0]), static_cast<unsigned long long>(lengths[1]),
             static_cast<unsigned long long>(lengths[2]), static_cast<unsigned long long>(lengths[3]),
             code_why.empty() ? "read to its end" : "not read: ", code_why.c_str(),
             note_why.empty() ? "read" : "not read: ", note_why.c_str());
    }
    if ((n & (n - 1)) == 0 && n >= 8) {
        std::string why;
        AcquireSRWLockShared(&lock);
        for (const auto& [reason, count] : reasons) {
            why += text(" | %llu x %s", count, reason.c_str());
        }
        ReleaseSRWLockShared(&lock);
        logf("device slot 67, %.1f s: asked %llu time(s) so far (%llu by the game's FSR); code read to its end in "
             "%llu, note read in %llu, both in %llu; every one answered \"not yet\"%s\n",
             flow::run_seconds(), n, by_fsr.load(), code_read.load(), note_read.load(), both_read.load(), why.c_str());
    }
    return kNotYet;
}

void make_pc(Kept& kept) {
    std::string reason = try_make(kept);
    kept.pc_reason = reason;
    AcquireSRWLockExclusive(&g_pc_lock);
    const unsigned long long asked = ++g_pc_asked;
    if (reason.empty()) {
        ++g_pc_made;
    } else {
        if (g_pc_reasons.size() >= 400 && g_pc_reasons.find(reason) == g_pc_reasons.end()) {
            reason = "more kinds of reason than are kept";
        }
        ++g_pc_reasons[reason];
    }
    ReleaseSRWLockExclusive(&g_pc_lock);
    if ((asked & (asked - 1)) == 0 && asked >= 256) {
        pc_picture("so far");
    }
}

}  // namespace first_way

HRESULT __stdcall w_device_stream_pipeline(Wrap* self, const void* desc, const GUID* riid, void** out, void*, void*,
                                           void*, void*, void*) {
    using whiwhi::weave::PcStage;
    static std::atomic<unsigned long long> asked{0}, made{0}, refused{0};
    const unsigned long long n = ++asked;
    const flow::Timer timer;
    lighting_map::note(86, _ReturnAddress());
    // Where in the stream each shader is named (its pointer and length), so that the request is keyed by the
    // shader's contents rather than by where the program keeps it.
    std::vector<std::pair<std::size_t, unsigned long long>> shader_named_at;
    if (out) {
        *out = nullptr;
    }
    unsigned long long size = 0;
    const std::uint8_t* stream = nullptr;
    if (desc && can_read(desc, 16)) {
        std::memcpy(&size, desc, 8);
        std::memcpy(&stream, static_cast<const std::uint8_t*>(desc) + 8, 8);
    }
    std::string types;
    std::string reason;
    HRESULT hr = 0x80070057L;  // E_INVALIDARG
    std::vector<std::uint8_t> copy;
    std::vector<std::size_t> signature_at;
    void* game_signature = nullptr;
    unsigned topology_type = 0xFFFFFFFFu;  // none named
    void* const returns_to = _ReturnAddress();
    std::vector<std::shared_ptr<const whiwhi::weave::PcShader>> shaders;
    std::shared_ptr<const whiwhi::weave::PcShader> vertex_shader;
    if (!out || !stream || size < 8 || size > 0x10000 || !can_read(stream, static_cast<std::size_t>(size))) {
        reason = "the stream or the result place cannot be read";
    } else {
        copy.assign(stream, stream + static_cast<std::size_t>(size));
        for (std::size_t at = 0; at < copy.size() && reason.empty();) {
            unsigned type = 0;
            std::memcpy(&type, copy.data() + at, 4);
            types += (types.empty() ? "" : " ") + std::to_string(type);
            std::size_t payload_at = 0, whole = 0;
            if (!stream_subobject(type, payload_at, whole) || at + whole > copy.size()) {
                reason = "a subobject type the public list does not have, or one past the end";
                break;
            }
            std::uint8_t* payload = copy.data() + at + payload_at;
            switch (type) {
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_ROOT_SIGNATURE:
                signature_at.push_back(at + payload_at);
                std::memcpy(&game_signature, payload, 8);
                break;
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VS:
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS: {
                D3D12_SHADER_BYTECODE code;
                std::memcpy(&code, payload, sizeof(code));
                if (!code.pShaderBytecode && !code.BytecodeLength) {
                    break;
                }
                const bool vertex = type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VS;
                if (!code.pShaderBytecode || code.BytecodeLength > 0x1000000 ||
                    !can_read(code.pShaderBytecode, static_cast<std::size_t>(code.BytecodeLength))) {
                    reason = std::string(vertex ? "vertex" : "pixel") + " shader: its bytes cannot be read";
                    break;
                }
                code_place::count(86, vertex ? "vertex container" : "pixel container", code.pShaderBytecode);
                if (measuring()) {
                    shader_named_at.emplace_back(
                        at + payload_at, flow::hash(code.pShaderBytecode, static_cast<std::size_t>(code.BytecodeLength)));
                }
                record_shader_against_signature(game_signature, static_cast<const std::uint8_t*>(code.pShaderBytecode),
                                                static_cast<std::uint32_t>(code.BytecodeLength), vertex);
                check_shader_tables(game_signature, static_cast<const std::uint8_t*>(code.pShaderBytecode),
                                    static_cast<std::uint32_t>(code.BytecodeLength), vertex);
                auto shader = translated_shader(static_cast<const std::uint8_t*>(code.pShaderBytecode),
                                                static_cast<std::uint32_t>(code.BytecodeLength),
                                                vertex ? PcStage::kVertex : PcStage::kPixel);
                if (!shader->ok) {
                    reason = std::string(vertex ? "vertex" : "pixel") + " shader: " + shader->reason;
                    break;
                }
                const D3D12_SHADER_BYTECODE pc_code{shader->container.data(), shader->container.size()};
                std::memcpy(payload, &pc_code, sizeof(pc_code));
                if (vertex) {
                    vertex_shader = shader;
                }
                shaders.push_back(std::move(shader));
                break;
            }
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DS:
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_HS:
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_GS:
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_CS:
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_AS:
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_MS: {
                D3D12_SHADER_BYTECODE code;
                std::memcpy(&code, payload, sizeof(code));
                if (code.pShaderBytecode || code.BytecodeLength) {
                    reason = "a shader of stage " + std::to_string(type) + " (the pass writes vertex and pixel only)";
                }
                break;
            }
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PRIMITIVE_TOPOLOGY:
                std::memcpy(&topology_type, payload, 4);
                // Type 19 is the console's: measured 2026-11-28, the pipeline the program draws its rectangle
                // list with (topology 0x11) is described with it. The GPU draws rectangles as triangles, so the PC
                // is asked for a triangle pipeline (the PC's public types are 0 to 4).
                if (topology_type == kConsoleRectangleType) {
                    const unsigned triangle = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
                    std::memcpy(payload, &triangle, 4);
                }
                break;
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_CACHED_PSO: {
                D3D12_CACHED_PIPELINE_STATE cached;
                std::memcpy(&cached, payload, sizeof(cached));
                if (cached.pCachedBlob || cached.CachedBlobSizeInBytes) {
                    reason = "the stream names a cached pipeline (the console's)";
                }
                break;
            }
            default:
                break;
            }
            at += whole;
        }
        if (reason.empty() && shaders.empty()) {
            reason = "the stream names no vertex or pixel shader";
        }
        if (reason.empty() && signature_at.empty()) {
            reason = "the stream names no root signature";
        }
        // A primitive topology type the public list (0 to 4) does not have: measured, not answered differently.
        if (topology_type != 0xFFFFFFFFu && topology_type > 4) {
            static SRWLOCK lock = SRWLOCK_INIT;
            static std::set<std::string> seen;
            static std::map<unsigned, unsigned long long> counts;
            char key[160];
            std::snprintf(key, sizeof(key), "type %u, subobject types %s, returns to %p", topology_type,
                          types.c_str(), returns_to);
            AcquireSRWLockExclusive(&lock);
            const unsigned long long nth = ++counts[topology_type];
            const bool first = seen.size() < 32 && seen.insert(key).second;
            ReleaseSRWLockExclusive(&lock);
            if (first || (nth & (nth - 1)) == 0) {
                logf("device slot 86: a pipeline description names primitive topology %s (%llu so far with type "
                     "%u)\n",
                     key, nth, topology_type);
            }
        }
        for (const auto& shader : shaders) {
            if (reason.empty()) {
                reason = bindings_against_signature(game_signature, *shader);
            }
        }
    }
    if (reason.empty()) {
        ID3D12Device2* device = nullptr;
        hr = static_cast<IUnknown*>(self->pc)->QueryInterface(__uuidof(ID3D12Device2),
                                                             reinterpret_cast<void**>(&device));
        // The program's own root signature, made in program_layout at device slot 16, as the stream names it.
        void* const signature = kind_of(game_signature) == kRootSignature ? to_pc(game_signature) : nullptr;
        if (hr == 0 && device && signature) {
            for (const std::size_t at : signature_at) {
                void* pointer = signature;
                std::memcpy(copy.data() + at, &pointer, 8);
            }
            const D3D12_PIPELINE_STATE_STREAM_DESC pc_desc = {copy.size(), copy.data()};
            ID3D12PipelineState* state = nullptr;
            LARGE_INTEGER inside;
            QueryPerformanceCounter(&inside);
            hr = device->CreatePipelineState(&pc_desc, __uuidof(ID3D12PipelineState),
                                             reinterpret_cast<void**>(&state));
            flow::device_us += static_cast<unsigned long long>(flow::microseconds_since(inside));
            windows_check::stream(copy, hr);
            if (hr == 0 && state) {
                *out = wrap_kind(state, kPipeline);
                // A triangle pipeline can be drawn with the console's rectangle list: its stream is kept for the
                // rectangle pipeline (see "rectangles").
                if ((topology_type != D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE && topology_type != kConsoleRectangleType) ||
                    !vertex_shader) {
                    rectangles::not_kept(state, "its primitive topology type is " + std::to_string(topology_type) +
                                                    (vertex_shader ? "" : ", and it has no vertex shader"));
                } else {
                    rectangles::remember(state, copy,
                                         std::make_shared<const std::vector<std::shared_ptr<const whiwhi::weave::PcShader>>>(shaders),
                                         vertex_shader->container.data(),
                                         vertex_shader->container.size());
                }
            } else {
                char text[64];
                std::snprintf(text, sizeof(text), "the PC device refused the pipeline (0x%08lx)",
                              static_cast<unsigned long>(hr));
                reason = text;
            }
        } else {
            char text[64];
            std::snprintf(text, sizeof(text), "no PC device (0x%08lx)", static_cast<unsigned long>(hr));
            reason = signature ? text : "the stream's root signature is not one this library made";
        }
        if (device) {
            device->Release();
        }
    }
    if (!reason.empty()) {
        note_pipeline_refusal(reason);
        if (hr == 0) {
            hr = 0x80004001L;  // E_NOTIMPL
        }
    }
    want(returns_to, "7 pipelines | slot 86, a pipeline from a stream | %s%s", hr == 0 ? "made" : "not made: ",
         reason.c_str());
    if (stream && size > 0 && size <= 0x10000 && can_read(stream, static_cast<std::size_t>(size))) {
        note_ray_census(std::vector<std::uint8_t>(stream, stream + static_cast<std::size_t>(size)),
                        hr == 0 ? std::string("made") : "not made: " + reason);
    }
    if (measuring()) {
        // The request by its contents: the stream as the program gave it, each shader named by its bytes.
        unsigned long long key = 1469598103934665603ull;
        if (!copy.empty()) {
            std::vector<std::uint8_t> keyed(stream, stream + static_cast<std::size_t>(size));
            for (const auto& [at, contents] : shader_named_at) {
                if (at + 16 <= keyed.size()) {
                    std::memset(keyed.data() + at, 0, 16);
                    std::memcpy(keyed.data() + at, &contents, sizeof(contents));
                }
            }
            key = flow::hash(keyed.data(), keyed.size());
        }
        flow::done(1, timer, key, game_signature, hr, out && *out);
    }
    const unsigned long long count = hr == 0 ? ++made : ++refused;
    if (n <= 8 || (count & (count - 1)) == 0) {
        logf("device slot 86 #%llu: %llu bytes, subobject types %s, %zu shader(s) written -> 0x%08lx%s%s; %llu "
             "made, %llu not so far (returns to %p)\n",
             n, size, types.c_str(), shaders.size(), static_cast<unsigned long>(hr), reason.empty() ? "" : ": ",
             reason.c_str(), made.load(), refused.load(), _ReturnAddress());
    }
    (void)riid;
    return hr;
}

// A measurement: which kind of memory a heap's address lies in - what Windows reports for the page (private,
// mapped) and which of the memory library's regions hold it. Whether Windows can report writes to that memory
// depends on it.
void log_heap_memory_kind(unsigned long long address, unsigned long long bytes) {
    MEMORY_BASIC_INFORMATION info{};
    const bool known = VirtualQuery(reinterpret_cast<void*>(address), &info, sizeof(info)) != 0;
    std::string held;
    using Regions = unsigned long long (*)(WhiwhiXmemRegion*, unsigned long long);
    if (const auto regions = reinterpret_cast<Regions>(xmem_function("whiwhi_xmem_regions"))) {
        std::vector<WhiwhiXmemRegion> list(static_cast<std::size_t>(regions(nullptr, 0)) + 256);
        const unsigned long long count = regions(list.data(), list.size());
        for (unsigned long long i = 0; i < count && i < list.size(); ++i) {
            const auto base = reinterpret_cast<unsigned long long>(list[i].base);
            if (address >= base && address + bytes <= base + list[i].bytes) {
                char item[160];
                std::snprintf(item, sizeof(item), " [kind %lu, 0x%llx bytes from 0x%llx, type 0x%lx, attributes 0x%llx]",
                              list[i].kind, list[i].bytes, base, list[i].type, list[i].attributes);
                held += item;
            }
        }
    }
    logf("device slot 14: the heap's address 0x%llx is Windows memory type 0x%lx (private 0x20000, mapped 0x40000), "
         "state 0x%lx, protect 0x%lx; held by the memory library in%s\n",
         address, known ? info.Type : 0ul, known ? info.State : 0ul, known ? info.Protect : 0ul,
         held.empty() ? " no region" : held.c_str());
}

// Device slot 14, CreateDescriptorHeap(description, identifier, out). The description is the public 16-byte one
// (type, count, flags, node mask; measured at the image's call). See "descriptor heaps" above for the address
// the image sees. Heap type 4 exists only on the console and is refused.
HRESULT __stdcall w_device_slot14(Wrap* self, const D3D12_DESCRIPTOR_HEAP_DESC* desc, const GUID*, void** out, void*,
                                  void*, void*, void*, void*) {
    if (!desc || !out) {
        return 0x80004003L;  // E_POINTER
    }
    *out = nullptr;
    if (static_cast<unsigned>(desc->Type) > 3u) {
        logf("device slot 14: descriptor heap type %u is not one a PC device has; answered not implemented\n",
             static_cast<unsigned>(desc->Type));
        return 0x80004001L;  // E_NOTIMPL
    }
    ID3D12Device* device = static_cast<ID3D12Device*>(self->pc);
    ID3D12DescriptorHeap* heap = nullptr;
    // Heaps shaders see only: those the GPU reads. The others keep vkd3d's own bookkeeping beside their slots
    // (planar metadata), which the program's request for exactly the slots' size has no room for.
    const bool one_memory = heap_memory::g_on && static_cast<unsigned>(desc->Type) <= 1u &&
                            (desc->Flags & D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE) != 0;
    heap_memory::t_given = nullptr;
    heap_memory::t_given_bytes = 0;
    const HRESULT hr = device->CreateDescriptorHeap(desc, __uuidof(ID3D12DescriptorHeap), reinterpret_cast<void**>(&heap));
    if (hr != 0 || !heap) {
        logf("device slot 14: the PC device could not create the descriptor heap (type %u, %u descriptors, flags "
             "0x%x): 0x%lx\n",
             static_cast<unsigned>(desc->Type), desc->NumDescriptors, static_cast<unsigned>(desc->Flags),
             static_cast<unsigned long>(hr));
        return hr ? hr : static_cast<HRESULT>(0x80004005L);
    }
    HeapRange range{};
    const unsigned step = device->GetDescriptorHandleIncrementSize(desc->Type);
    range.type = static_cast<unsigned>(desc->Type);
    range.bytes = static_cast<unsigned long long>(desc->NumDescriptors) * step;
    range.pc_cpu = heap->GetCPUDescriptorHandleForHeapStart().ptr;
    if (desc->Flags & D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE) {
        range.pc_gpu = heap->GetGPUDescriptorHandleForHeapStart().ptr;
    }
    Wrap* wrapped = wrap_kind(heap, kHeap);
    range.wrap = wrapped;
    if (one_memory && heap_memory::t_given) {
        // The heap is the memory the memory library gave inside the creating call; the PC library hands it back
        // and gives it to the memory library again itself (heap_memory::release), so the wrap holds no address.
        range.title = reinterpret_cast<unsigned long long>(heap_memory::t_given);
        if ((range.pc_cpu & ~0x3Full) != range.title) {
            logf("device slot 14: heap type %u: the memory library gave 0x%llx but the PC heap starts at 0x%llx\n",
                 static_cast<unsigned>(desc->Type), range.title, range.pc_cpu);
        }
    } else if (one_memory) {
        logf("device slot 14: heap type %u was not made on the memory library's memory (the graphics library asked "
             "for none) - held twice\n",
             static_cast<unsigned>(desc->Type));
    }
    if (range.title) {
        // already the heap's own memory
    } else if (const auto allocate =
            reinterpret_cast<void* (*)(unsigned long long, unsigned long long)>(xmem_function("XMemAlloc"))) {
        void* at = allocate(range.bytes, kDescriptorHeapAttributes);
        if (!at) {
            logf("device slot 14: the memory library had no %llu bytes for the heap's address; answered out of "
                 "memory\n",
                 range.bytes);
            w_release(wrapped);
            return 0x8007000EL;  // E_OUTOFMEMORY
        }
        range.title = reinterpret_cast<unsigned long long>(at);
        wrapped->title_address = range.title;
        wrapped->title_bytes = range.bytes;
    }
    AcquireSRWLockExclusive(&g_heaps_lock);
    g_heaps.push_back(range);
    ReleaseSRWLockExclusive(&g_heaps_lock);
    want(_ReturnAddress(), "4 device | slot 14, descriptor heap type %u, %u descriptors, flags 0x%x | made: the PC "
                           "heap and the program's memory for it, %u bytes a descriptor",
         static_cast<unsigned>(desc->Type), desc->NumDescriptors, static_cast<unsigned>(desc->Flags), step);
    static std::atomic<int> shown{0};
    if (shown.fetch_add(1) < 8) {
        logf("device slot 14: descriptor heap type %u, %u descriptors of %u bytes, flags 0x%x - the image sees it at "
             "0x%llx (from the memory library), the PC heap is at 0x%llx\n",
             static_cast<unsigned>(desc->Type), desc->NumDescriptors, step, static_cast<unsigned>(desc->Flags),
             range.title, range.pc_cpu);
        log_heap_memory_kind(range.title, range.bytes);
    }
    *out = wrapped;
    return 0;
}

// Device slot 49 (console-only), read at the program's one call of it (+0x2478698, in fn 0x2478440, right after the
// device is made): two numbers, 0x11f and 1, and the program does not look at what comes back. It is made only when
// the program presents a second plane of its own size (the byte at 0xa9438f4, in its display record: seen only as a
// Series S, which presents a 1920 x 1080 plane and a 3840 x 2160 plane, with HDR and without) and the system's
// version, asked of the runtime, is 10.0.26100.9628 or newer. Just before the call the program sets a byte of its own (0x765a6d9); with it set, its
// per-frame function (fn 0x162ddb0) no longer asks its own list of names (fn 0x25f3a60) and writes "no" each frame.
// By its shape and by the names in Microsoft's open topic index this is the device's "set a driver hint"
// (ID3D12Device::SetDriverHintX; D3D12XBOX_DRIVER_HINT: "hints passed to the driver to enable specific functions"):
// a hint and its value. The index gives no numbers, so the name is a match by shape, not proven. The console's
// driver is not on a PC: the hint is given to the weave. It is taken, which for a hint means kept: the device's
// hints are remembered here and written. What the console's driver does with hint 0x11f is not known; that function
// is not built, and the log says so.
namespace driver_hints {
std::mutex lock;
std::map<unsigned, unsigned> given;  // hint -> value, as the program gave them
}  // namespace driver_hints

HRESULT __stdcall w_device_driver_hint(Wrap* self, unsigned hint, unsigned value) {
    static std::atomic<int> shown{0};
    {
        std::lock_guard<std::mutex> hold(driver_hints::lock);
        driver_hints::given[hint] = value;
    }
    if (few(shown)) {
        logf("device slot 49: the program gives the driver a hint (hint 0x%x, value %u; returns to %p; by its shape "
             "the console's \"set a driver hint\") - taken and kept on device %p; the function the console's driver "
             "switches on with this hint is not known and not built yet\n",
             hint, value, _ReturnAddress(), static_cast<void*>(self));
    }
    return 0;
}

// Device slot 48 is a second queue-creating call the console device has (on the PC device that slot is another
// method). The image calls it four times with a 16-byte description, the command-queue interface identifier and
// a place for the result. The description's first two numbers are a queue type and a priority as in the public
// D3D12_COMMAND_QUEUE_DESC (all four calls pass type 2, a compute queue); what its third and fourth numbers ask
// of the console is not known. Answer: a real PC queue of that type and priority. The two unknown numbers are
// logged and not applied.
HRESULT __stdcall w_device_slot48(Wrap* self, const unsigned int* desc, void* riid, void** pp, void*, void*, void*,
                                  void*, void*) {
    (void)riid;
    if (!desc || !pp) {
        return 0x80004003L;  // E_POINTER
    }
    *pp = nullptr;
    if (desc[0] > 3u) {
        logf("device slot 48: queue type %u is not one a PC queue has; answered not implemented\n", desc[0]);
        return 0x80004001L;  // E_NOTIMPL
    }
    D3D12_COMMAND_QUEUE_DESC pc_desc{};
    pc_desc.Type = static_cast<D3D12_COMMAND_LIST_TYPE>(desc[0]);
    pc_desc.Priority = static_cast<INT>(desc[1]);
    pc_desc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
    pc_desc.NodeMask = 0;
    using Fn = HRESULT(__stdcall*)(void*, const D3D12_COMMAND_QUEUE_DESC*, const GUID*, void**);
    void** pc_vt = reinterpret_cast<void***>(self->pc)[0];
    void* pc_queue = nullptr;
    const HRESULT hr = reinterpret_cast<Fn>(pc_vt[8])(self->pc, &pc_desc, &__uuidof(ID3D12CommandQueue), &pc_queue);
    if (hr != 0 || !pc_queue) {
        logf("device slot 48: PC queue of type %u could not be created (0x%lx)\n", desc[0],
             static_cast<unsigned long>(hr));
        return hr != 0 ? hr : 0x80004005L;
    }
    *pp = wrap_kind(pc_queue, kQueue);
    logf("device slot 48: description {%u, %u, %u, %u} -> a PC queue of type %u, priority %u, wrapped (the third "
         "and fourth numbers are not understood and not applied)\n",
         desc[0], desc[1], desc[2], desc[3], desc[0], desc[1]);
    return 0;
}

// Device slot 73 is the console's command-list creation (measured at its first call: the device, a 16-byte
// description, the allocator, a fourth argument that was 0, a console list identifier, a place for the result;
// the image then calls two console-only list methods and Close). The description's first number is the list
// type as in the public D3D12_COMMAND_LIST_TYPE (0 for the first list, 2 for the lists made with compute
// allocators); what its other three numbers ask of the console is not known. Answer: a real PC command list of
// that type on that allocator, created open as the PC call does. The fourth argument is taken as the initial
// pipeline state when it is a pipeline state of ours; any other non-zero value is logged and not applied.
HRESULT __stdcall w_device_slot73(Wrap* self, const unsigned int* desc, void* allocator, void* fourth,
                                  const GUID* riid, void** out, void*, void*, void*) {
    (void)riid;
    if (!desc || !out) {
        return 0x80004003L;  // E_POINTER
    }
    *out = nullptr;
    if (desc[0] > 3u) {
        logf("device slot 73: list type %u is not one a PC list has; answered not implemented\n", desc[0]);
        return 0x80004001L;  // E_NOTIMPL
    }
    void* initial_state = nullptr;
    if (fourth) {
        if (to_pc(fourth) != fourth) {
            initial_state = to_pc(fourth);
        } else {
            logf("device slot 73: fourth argument 0x%llx is not understood and not applied\n",
                 static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(fourth)));
        }
    }
    using Fn = HRESULT(__stdcall*)(void*, unsigned int, int, void*, void*, const GUID*, void**);
    void** pc_vt = reinterpret_cast<void***>(self->pc)[0];
    void* pc_list = nullptr;
    const HRESULT hr = reinterpret_cast<Fn>(pc_vt[12])(self->pc, 0, static_cast<int>(desc[0]), to_pc(allocator),
                                                       initial_state, &__uuidof(ID3D12GraphicsCommandList), &pc_list);
    if (hr != 0 || !pc_list) {
        logf("device slot 73: PC command list of type %u could not be created (0x%lx)\n", desc[0],
             static_cast<unsigned long>(hr));
        return hr != 0 ? hr : 0x80004005L;
    }
    *out = wrap_kind(pc_list, kList);
    if (kind_of(allocator) == kAllocator) {
        static_cast<Wrap*>(*out)->list_allocator.store(static_cast<Wrap*>(allocator));
    }
    static std::atomic<int> shown{0};
    if (shown.fetch_add(1) < 6) {
        logf("device slot 73: description {%u, %u, %u, %u} -> a PC command list of type %u, wrapped (the other three "
             "numbers are not understood and not applied)\n",
             desc[0], desc[1], desc[2], desc[3], desc[0]);
    }
    return 0;
}

// ---- the frame clock: device slots 78 (SetFrameIntervalX), 79 (ScheduleFrameEventX), 80 (WaitFrameEventX) ----
//
// The argument order is read off the image's calls and agrees with the public names of these methods:
//   78 (output, interval length in microseconds, period in intervals, flags)
//   79 (event type, offset into the interval in microseconds, fence, flags)
//   80 (event type, timeout in milliseconds, fence, flags, place for a 64-bit frame token)
// The frames begin at the screen's refreshes, as Windows gives them (ExCorvus, 2026-12-01: "attach it to windows
// framerate"). On the Windows console the frame interval the program sets is counted in its screen's refreshes. On
// the PC the screen's refreshes are Windows': a thread of the weave's waits for each refresh of the screen the
// program's picture goes to (IDXGIOutput::WaitForVBlank on Windows' output of the main screen, which the program's
// window covers) and counts them, and every n-th refresh begins a frame, n being the program's interval in whole
// refreshes at Windows' refresh rate for that screen (the nearest, at least one: 33,333 microseconds at 60 Hz is two).
// An event of type t comes offset[t] microseconds after the refresh that began its frame, and the token of frame k is
// k + 1. The weave's part is only the counting. Should the screen give no refresh (Windows answers a failure, or
// returns at once), the next one is counted on Windows' refresh period; should no frame begin for four frames while
// the program waits, the wait begins the next one itself; each is said in the log. Until 2026-12-01 the clock was a
// timer of the weave's own: frame k at origin + k * interval + offset[t]. That stays only for the case that Windows
// gives no output for the screen, and the log says so.
//
// Choices that are ours, not measured console behaviour (each logged when first used):
//   - a wait hands out the newest event that has already passed and was not handed out yet, else it sleeps
//     until the next one;
//   - flag bit 2 (the image passes it together with a zero timeout and treats a failure as fatal) answers at
//     once with the next frame not handed out yet - the first rule without its sleep - or with the current frame
//     when the program has fallen behind the clock. So no token is handed out twice, and the frame handed out may
//     not have begun yet: that is the weave's own choice (what the console answers here is not public). Changed
//     2026-11-30 (ExCorvus: "we need to apply the clock"): with the current frame's token three rounds of the
//     program got the same token, and it showed three pictures in each frame. Measured in the frame ledger: a round
//     asks event 0 with flag 2, the statistics of the token four rounds back, hands its lists over, waits for
//     event 2 of the token it got two rounds earlier, then presents - so the program's own wait holds it to one
//     round per frame;
//   - a token passed in with an event type other than 0 names the frame to wait for: token t is waited for until
//     frame t has come (changed 2026-11-27 after the frame ledger: with t - 1 every such wait had long passed and the
//     program ran its frame loop about 900 times a second instead of at the interval it set);
//   - a wait that runs out of time answers the Windows "wait timed out" failure.
constexpr unsigned kFrameEventTypes = 4;
constexpr unsigned kFramesKept = 256;

struct FrameClock {
    SRWLOCK lock = SRWLOCK_INIT;
    long long frequency = 0;
    long long origin = 0;
    unsigned interval_us = 0;  // 0 until the image sets it
    unsigned period = 0;
    unsigned offset_us[kFrameEventTypes] = {};
    bool scheduled[kFrameEventTypes] = {};
    unsigned long long handed_out[kFrameEventTypes] = {};  // frame number + 1 of the last event handed out
    // The screen's beat (all times in microseconds on this clock):
    bool beat = false;                    // the frames begin at the screen's refreshes
    long long refresh_us = 0;             // Windows' refresh period of that screen; 0 until known
    long long beat_started_us = 0;
    unsigned since_frame = 0;             // refreshes since the last frame began
    unsigned long long frames_begun = 0;  // frame k began at begun_at[k % kFramesKept]
    long long begun_at[kFramesKept] = {};
};
FrameClock g_clock;
CONDITION_VARIABLE g_frame_begun = CONDITION_VARIABLE_INIT;

long long clock_now_us() {
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return (now.QuadPart - g_clock.origin) * 1000000ll / g_clock.frequency;
}

void sleep_until_us(long long target_us) {
    for (;;) {
        const long long left = target_us - clock_now_us();
        if (left <= 0) {
            return;
        }
        if (left > 2000) {
            Sleep(static_cast<DWORD>((left - 1000) / 1000));
        } else {
            SwitchToThread();
        }
    }
}

// ---- the screen's beat ----------------------------------------------------------------------------------------

constexpr unsigned kFirstRefresh = 0xFFFFFFFFu;  // since_frame before the beat's first refresh: it begins frame 0

// The program's interval in whole refreshes of the screen: the nearest, at least one.
unsigned refreshes_per_frame(unsigned interval_us, long long refresh_us) {
    if (refresh_us <= 0) {
        return 1;
    }
    const long long n = (static_cast<long long>(interval_us) + refresh_us / 2) / refresh_us;
    return n < 1 ? 1u : static_cast<unsigned>(n);
}

// With the clock's lock held: a frame begins at `at`.
void begin_frame_locked(long long at) {
    const unsigned long long k = g_clock.frames_begun++;
    g_clock.begun_at[k % kFramesKept] = at;
    WakeAllConditionVariable(&g_frame_begun);
}

unsigned long long g_frames_kept_by_waits = 0;  // frames a wait began because the screen gave none (clock's lock)

// The swap chain's report of the presents that were shown, read at every refresh (defined with the presenter).
void poll_shown_frames();

// The beat's thread: waits for each refresh of the screen as Windows gives it, counts it, and begins the frames.
DWORD WINAPI screen_beat(void* argument) {
    IDXGIOutput* const output = static_cast<IDXGIOutput*>(argument);
    using Describe = HRESULT(WINAPI*)(HANDLE, PCWSTR);
    const auto describe =
        reinterpret_cast<Describe>(GetProcAddress(GetModuleHandleA("kernel32.dll"), "SetThreadDescription"));
    if (describe) {
        describe(GetCurrentThread(), L"whiwhi: the screen's beat");
    }
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
    long long last = -1;
    unsigned long long not_given = 0, kept_seen = 0;
    std::vector<long long> lengths;  // only while Windows has given no refresh rate for the screen
    for (;;) {
        const HRESULT hr = output->WaitForVBlank();
        long long now = clock_now_us();
        AcquireSRWLockShared(&g_clock.lock);
        const long long refresh = g_clock.refresh_us;
        ReleaseSRWLockShared(&g_clock.lock);
        unsigned passed = 1;
        if (refresh > 0 && last >= 0 && (hr != 0 || now - last < refresh / 4)) {
            if (not_given++ < 4) {
                logf("the screen's beat: the screen gave no refresh (Windows answered 0x%08lx after %lld microseconds) "
                     "- the next one is counted on Windows' refresh period, %lld microseconds\n",
                     static_cast<unsigned long>(hr), now - last, refresh);
            }
            sleep_until_us(last + refresh);
            now = clock_now_us();
        } else if (refresh > 0 && last >= 0) {
            // A beat that woke late still counts every refresh that passed.
            const long long n = (now - last + refresh / 2) / refresh;
            passed = n < 1 ? 1u : static_cast<unsigned>(n);
        } else if (refresh == 0 && hr == 0 && last >= 0) {
            lengths.push_back(now - last);
            if (lengths.size() == 9) {
                std::sort(lengths.begin(), lengths.end());
                AcquireSRWLockExclusive(&g_clock.lock);
                g_clock.refresh_us = lengths[4];
                ReleaseSRWLockExclusive(&g_clock.lock);
                logf("the screen's beat: Windows gave no refresh rate for the screen; its refreshes come every %lld "
                     "microseconds (the middle of nine)\n",
                     lengths[4]);
            }
        } else if (hr != 0 && refresh <= 0) {
            // Neither a refresh nor a refresh rate from Windows: ask again after a moment.
            if (not_given++ < 4) {
                logf("the screen's beat: the screen gave no refresh (Windows answered 0x%08lx) and Windows gave no "
                     "refresh rate for it - asked again in 4 ms\n",
                     static_cast<unsigned long>(hr));
            }
            Sleep(4);
            continue;
        }
        last = now;
        poll_shown_frames();
        AcquireSRWLockExclusive(&g_clock.lock);
        if (g_frames_kept_by_waits != kept_seen) {
            // A wait began a frame while the screen gave none: count on from that frame.
            kept_seen = g_frames_kept_by_waits;
            g_clock.since_frame = 0;
        } else if (g_clock.refresh_us > 0) {
            if (g_clock.since_frame == kFirstRefresh) {
                g_clock.since_frame = 0;
                begin_frame_locked(now);
            } else {
                const unsigned n = refreshes_per_frame(g_clock.interval_us, g_clock.refresh_us);
                g_clock.since_frame += passed;
                while (g_clock.since_frame >= n) {
                    g_clock.since_frame -= n;
                    begin_frame_locked(now);
                }
            }
        }
        ReleaseSRWLockExclusive(&g_clock.lock);
    }
}

// The times Windows measured for each frame the program presented, kept for the frame statistics (device slot 81).
// For a frame token: when its picture was handed to the swap chain (QueryPerformanceCounter at the present), and -
// when the PC library reports it - when that present was shown (the swap chain's own frame statistics, also in
// QueryPerformanceCounter ticks). A time that was not measured stays 0 and is not handed out.
struct FrameTime {
    unsigned long long token = 0;
    unsigned long long present_count = 0;
    unsigned long long presented_qpc = 0;
    unsigned long long shown_qpc = 0;
};
constexpr int kFrameTimes = 64;
SRWLOCK g_frame_times_lock = SRWLOCK_INIT;
FrameTime g_frame_times[kFrameTimes];
unsigned g_frame_times_next = 0;

void note_frame_presented(unsigned long long token, unsigned long long present_count, unsigned long long qpc) {
    AcquireSRWLockExclusive(&g_frame_times_lock);
    FrameTime& t = g_frame_times[g_frame_times_next++ % kFrameTimes];
    t = FrameTime{token, present_count, qpc, 0};
    ReleaseSRWLockExclusive(&g_frame_times_lock);
}

// The swap chain names only its newest shown present; that present's frame gets the time.
void note_frame_shown(unsigned long long shown_count, unsigned long long shown_qpc) {
    if (shown_count == 0 || shown_qpc == 0) {
        return;
    }
    AcquireSRWLockExclusive(&g_frame_times_lock);
    for (FrameTime& t : g_frame_times) {
        if (t.present_count == shown_count && t.shown_qpc == 0) {
            t.shown_qpc = shown_qpc;
        }
    }
    ReleaseSRWLockExclusive(&g_frame_times_lock);
}

bool frame_time_of(unsigned long long token, FrameTime& out) {
    bool found = false;
    AcquireSRWLockShared(&g_frame_times_lock);
    for (const FrameTime& t : g_frame_times) {
        if (t.token == token && t.presented_qpc != 0) {
            out = t;
            found = true;
        }
    }
    ReleaseSRWLockShared(&g_frame_times_lock);
    return found;
}

// The frame ledger: a measurement only. Every frame call (slots 78 to 81) is written as one line - time on the
// frame clock, thread, where in the program the call returns to, the values going in and coming out, and how long
// the weave held the call - so the program's frame numbers can be set beside the weave's. Answers do not change.
// The first kFrameLedgerLines calls are written.
constexpr int kFrameLedgerLines = 1500;

// The frame pacer's last seconds (ExCorvus, 2026-11-28: "or it is the frampacer itself, that has more logic running
// than only pacing frames"): the ledger's lines are also kept in a ring in memory, with the process time, and the
// last 10 s of them are written at the end of the run (whiwhi_d3d12_report_image_writes) - so the second before a
// fault is there even after the first kFrameLedgerLines.
constexpr int kFrameRing = 4096;
struct FrameRingLine {
    double seconds = -1;
    char text[200] = {};
};
SRWLOCK g_frame_ring_lock = SRWLOCK_INIT;
FrameRingLine g_frame_ring[kFrameRing];
unsigned long long g_frame_ring_next = 0;

void report_last_frames() {
    AcquireSRWLockShared(&g_frame_ring_lock);
    const unsigned long long n = g_frame_ring_next;
    const unsigned long long first = n > kFrameRing ? n - kFrameRing : 0;
    const double last = n ? g_frame_ring[(n - 1) % kFrameRing].seconds : 0;
    unsigned long long shown = 0;
    for (unsigned long long i = first; i < n; ++i) {
        const FrameRingLine& l = g_frame_ring[i % kFrameRing];
        if (l.seconds >= last - 10.0) {
            ++shown;
        }
    }
    logf("[frames, the last 10 s] %llu frame calls in all, the newest at %.3f s of the process; the last %llu:\n", n, last,
         shown);
    for (unsigned long long i = first; i < n; ++i) {
        const FrameRingLine& l = g_frame_ring[i % kFrameRing];
        if (l.seconds >= last - 10.0) {
            logf("[frames, the last 10 s] %.3f s %s\n", l.seconds, l.text);
        }
    }
    ReleaseSRWLockShared(&g_frame_ring_lock);
}

void frame_ledger(const char* what, void* returns_to, unsigned a, unsigned b, unsigned c, unsigned long long in,
                  unsigned long long out, long long held_us) {
    if (!measuring()) {
        return;
    }
    const long long at = g_clock.frequency ? clock_now_us() : -1;
    {
        AcquireSRWLockExclusive(&g_frame_ring_lock);
        FrameRingLine& l = g_frame_ring[g_frame_ring_next++ % kFrameRing];
        l.seconds = flow::run_seconds();
        std::snprintf(l.text, sizeof(l.text), "frame clock %lld us, thread %lu, %s, returns to %p, %u %u 0x%x, in 0x%llx, "
                      "out 0x%llx, held %lld us", at, GetCurrentThreadId(), what, returns_to, a, b, c, in, out, held_us);
        ReleaseSRWLockExclusive(&g_frame_ring_lock);
    }
    static std::atomic<int> lines{0};
    if (lines.fetch_add(1) >= kFrameLedgerLines) {
        return;
    }
    logf("[frames] %lld us, thread %lu, %s, returns to %p, %u %u 0x%x, in 0x%llx, out 0x%llx, held %lld us\n", at,
         GetCurrentThreadId(), what, returns_to, a, b, c, in, out, held_us);
}

// Starts the screen's beat on Windows' output of the screen the program's picture goes to: the output the program
// names, else the main screen's, with Windows' refresh rate for that screen.
void start_screen_beat(Wrap* device, void* named_output, unsigned interval_us) {
    IDXGIOutput* output = dxgi_way_back::windows_output_of(named_output);
    if (!output && device && device->pc) {
        output = dxgi_way_back::windows_main_output(static_cast<ID3D12Device*>(device->pc));
    }
    if (!output) {
        logf("the screen's beat: Windows gave no output for the screen - the frame clock runs on Windows' timer at the "
             "program's interval alone\n");
        return;
    }
    DXGI_OUTPUT_DESC desc{};
    output->GetDesc(&desc);
    DEVMODEW mode{};
    mode.dmSize = sizeof(mode);
    unsigned hz = 0;
    long long refresh = 0;
    if (EnumDisplaySettingsW(desc.DeviceName, ENUM_CURRENT_SETTINGS, &mode) && mode.dmDisplayFrequency > 1) {
        hz = mode.dmDisplayFrequency;
        refresh = (1000000ll + hz / 2) / hz;
    }
    AcquireSRWLockExclusive(&g_clock.lock);
    g_clock.refresh_us = refresh;
    g_clock.beat_started_us = clock_now_us();
    g_clock.since_frame = kFirstRefresh;
    g_clock.beat = true;
    ReleaseSRWLockExclusive(&g_clock.lock);
    const HANDLE thread = CreateThread(nullptr, 0, &screen_beat, output, 0, nullptr);
    if (!thread) {
        const unsigned long error = GetLastError();
        AcquireSRWLockExclusive(&g_clock.lock);
        g_clock.beat = false;
        ReleaseSRWLockExclusive(&g_clock.lock);
        output->Release();
        logf("the screen's beat: its thread could not be started (Windows' error %lu) - the frame clock runs on "
             "Windows' timer at the program's interval alone\n",
             error);
        return;
    }
    CloseHandle(thread);
    if (hz) {
        logf("the screen's beat: the frames begin at the refreshes of %ls as Windows gives them; Windows' refresh rate "
             "for it is %u Hz (%lld microseconds), so the program's interval of %u microseconds is %u refresh(es)\n",
             desc.DeviceName, hz, refresh, interval_us, refreshes_per_frame(interval_us, refresh));
    } else {
        logf("the screen's beat: the frames begin at the refreshes of %ls as Windows gives them; Windows gave no "
             "refresh rate for it, so the first refreshes say how long one is\n",
             desc.DeviceName);
    }
}

HRESULT __stdcall w_set_frame_interval(Wrap* self, void* output, void* length_us, void* period, void* flags, void*,
                                       void*, void*, void*) {
    const unsigned length = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(length_us));
    if (length == 0) {
        logf("SetFrameIntervalX: an interval of 0 microseconds was asked - refused\n");
        return 0x80070057L;  // E_INVALIDARG
    }
    AcquireSRWLockExclusive(&g_clock.lock);
    const bool first = g_clock.interval_us == 0;
    if (first) {
        LARGE_INTEGER f, now;
        QueryPerformanceFrequency(&f);
        QueryPerformanceCounter(&now);
        g_clock.frequency = f.QuadPart;
        g_clock.origin = now.QuadPart;
    } else if (!g_clock.beat && g_clock.interval_us != length) {
        // On Windows' timer alone: keep the frame numbers growing across a change of interval, restart the clock at
        // the current frame. (On the screen's beat the new interval counts from the next refresh on.)
        const unsigned long long frame = static_cast<unsigned long long>(clock_now_us()) / g_clock.interval_us;
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        g_clock.origin = now.QuadPart - static_cast<long long>(frame) * length * g_clock.frequency / 1000000ll;
    }
    g_clock.interval_us = length;
    g_clock.period = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(period));
    const bool beat = g_clock.beat;
    ReleaseSRWLockExclusive(&g_clock.lock);
    logf("SetFrameIntervalX: output 0x%llx, interval %u microseconds, period %u, flags 0x%x - %s\n",
         static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(output)), length,
         static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(period)),
         static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(flags)),
         first ? "the frames are counted in the screen's refreshes" : beat ? "counted on the screen's beat"
                                                                         : "the frame clock runs at this interval");
    if (first) {
        start_screen_beat(self, output, length);
    }
    frame_ledger("interval", _ReturnAddress(), length, static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(period)),
                 static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(flags)),
                 static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(output)), 0, 0);
    return 0;
}

HRESULT __stdcall w_schedule_frame_event(Wrap*, void* type_arg, void* offset_arg, void* fence, void* flags, void*,
                                         void*, void*, void*) {
    const unsigned type = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(type_arg));
    const unsigned offset = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(offset_arg));
    if (type >= kFrameEventTypes) {
        logf("ScheduleFrameEventX: event type %u is not one the image was seen to use - refused\n", type);
        return 0x80070057L;
    }
    AcquireSRWLockExclusive(&g_clock.lock);
    g_clock.offset_us[type] = offset;
    g_clock.scheduled[type] = true;
    ReleaseSRWLockExclusive(&g_clock.lock);
    logf("ScheduleFrameEventX: event type %u at %u microseconds into the interval, fence 0x%llx, flags 0x%x\n",
         type, offset, static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(fence)),
         static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(flags)));
    frame_ledger("schedule", _ReturnAddress(), type, offset, static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(flags)),
                 static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(fence)), 0, 0);
    return 0;
}

// Device slot 81 (GetFrameStatisticsX in Microsoft's public samples: frame token, a set of statistics types, a
// place for the count, the statistics). What the program does with the answer (measured, fn 0x24826a0): it asks for
// the frame 4 passes back with the types 0x11100 and room for 6 records 0x38 bytes apart; it takes the answer only when
// the call returns 0 and the count is not 0; of each record it reads the type (dword +0), a byte at +8 that must be 0
// and a time at +0x18; type 0x1000 becomes stage 9 and type 0x10000 stage 10 of its frame record, which keeps its other
// stages in QueryPerformanceCounter ticks. By the order of Microsoft's public type list (inferred, the numbers are not
// public) 0x1000 is the present and 0x10000 the display. So: a 0x1000 record with the time the frame was handed to the
// swap chain, a 0x10000 record only when the swap chain reported that present as shown (its report is read at every
// refresh of the screen's beat, so each present shown gets its time). Type 0x100 is not answered.
// A frame with no measured time: no records, S_FALSE ("not available yet" in the public samples).
HRESULT __stdcall w_device_slot81(Wrap*, void* token_arg, void* types_arg, unsigned* count, void* stats, void*,
                                  void*, void*, void*) {
    void* const returns_to = _ReturnAddress();
    const unsigned long long token = static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(token_arg));
    const unsigned types = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(types_arg));
    constexpr unsigned kPresent = 0x1000, kDisplay = 0x10000;
    constexpr std::size_t kRecordBytes = 0x38;
    if (!count || !stats) {
        return 0x80070057L;  // E_INVALIDARG
    }
    const unsigned room = *count;
    FrameTime t{};
    unsigned written = 0;
    if (frame_time_of(token, t)) {
        auto* records = static_cast<unsigned char*>(stats);
        auto put = [&](unsigned type, unsigned long long time) {
            if (written >= room || !(types & type) || time == 0) {
                return;
            }
            unsigned char* r = records + written * kRecordBytes;
            std::memset(r, 0, kRecordBytes);
            std::memcpy(r, &type, sizeof(type));
            std::memcpy(r + 0x18, &time, sizeof(time));
            ++written;
        };
        put(kPresent, t.presented_qpc);
        put(kDisplay, t.shown_qpc);
    }
    *count = written;
    static std::once_flag once;
    std::call_once(once, [returns_to, types, room] {
        logf("device slot 81 (frame statistics, returns to %p): types 0x%x, room for %u - answered with the times "
             "Windows measured (present, and display when the swap chain reported it)\n", returns_to, types, room);
    });
    frame_ledger("statistics", returns_to, types, room, written, token, t.shown_qpc ? 2 : (written ? 1 : 0), 0);
    return written ? 0 : 1;  // S_OK, or S_FALSE: nothing measured for this frame yet
}

HRESULT __stdcall w_wait_frame_event(Wrap*, void* type_arg, void* timeout_arg, void* fence, void* flags_arg,
                                     unsigned long long* token, void*, void*, void*) {
    const unsigned type = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(type_arg));
    const unsigned timeout_ms = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(timeout_arg));
    const unsigned flags = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(flags_arg));
    void* const returns_to = _ReturnAddress();
    static std::atomic<int> shown{0};
    const bool show = shown.fetch_add(1) < 6;
    if (type >= kFrameEventTypes || !token) {
        logf("WaitFrameEventX: event type %u, token place 0x%llx - refused\n", type,
             static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(token)));
        return 0x80070057L;
    }
    AcquireSRWLockExclusive(&g_clock.lock);
    const unsigned interval = g_clock.interval_us;
    const unsigned offset = g_clock.offset_us[type];
    if (interval == 0) {
        ReleaseSRWLockExclusive(&g_clock.lock);
        logf("WaitFrameEventX: called before SetFrameIntervalX - refused\n");
        return 0x887A0001L;  // DXGI_ERROR_INVALID_CALL
    }
    const long long now = clock_now_us();
    const bool beat = g_clock.beat;
    // The newest frame begun: on the screen's beat the frames it began; on Windows' timer alone the intervals passed.
    const unsigned long long current = beat ? (g_clock.frames_begun ? g_clock.frames_begun - 1 : 0)
                                            : static_cast<unsigned long long>(now) / interval;
    const auto begun_at = [](unsigned long long k) { return g_clock.begun_at[k % kFramesKept]; };
    const unsigned long long token_in = *token;
    unsigned long long frame;  // the frame whose event is handed out
    if (flags & 2u) {
        frame = (std::max)(current, g_clock.handed_out[type]);
        g_clock.handed_out[type] = frame + 1;
    } else if (type != 0 && token_in != 0 && token_in <= current + 64) {
        // The token the program holds came from the frame start it asked for (frame k, token k + 1); its wait
        // for another event of that token returns when that frame has actually come on the clock, not at once.
        frame = token_in;
    } else {
        // The newest event that has passed and was not handed out yet, else the next one.
        unsigned long long passed;
        if (beat) {
            passed = g_clock.frames_begun == 0 || current == 0 || begun_at(current) + offset <= now ? current
                                                                                                : current - 1;
        } else {
            passed = now >= static_cast<long long>(offset) ? static_cast<unsigned long long>(now - offset) / interval
                                                           : 0;
        }
        frame = passed + 1 > g_clock.handed_out[type] ? passed : g_clock.handed_out[type];
    }
    const long long deadline =
        timeout_ms == 0xFFFFFFFFu ? LLONG_MAX : now + static_cast<long long>(timeout_ms) * 1000ll;
    bool timed_out = false, kept = false;
    long long when = now;
    if (flags & 2u) {
        when = now;  // answered at once
    } else if (beat) {
        // The frame begins at the refresh the screen's beat counts it on.
        while (g_clock.frames_begun <= frame) {
            const long long length =
                g_clock.refresh_us > 0
                    ? static_cast<long long>(refreshes_per_frame(interval, g_clock.refresh_us)) * g_clock.refresh_us
                    : static_cast<long long>(interval);
            const long long last_begun =
                g_clock.frames_begun ? begun_at(g_clock.frames_begun - 1) : g_clock.beat_started_us;
            const long long t = clock_now_us();
            if (t >= deadline) {
                timed_out = true;
                break;
            }
            if (t - last_begun >= 4 * length) {
                // Four frames without a refresh from the screen: this wait begins the next frame itself.
                ++g_frames_kept_by_waits;
                g_clock.since_frame = 0;
                begin_frame_locked(t);
                kept = true;
                continue;
            }
            const long long until = (std::min)(deadline, last_begun + 4 * length);
            SleepConditionVariableSRW(&g_frame_begun, &g_clock.lock,
                                      static_cast<DWORD>((std::max)(1ll, (until - t + 999) / 1000)), 0);
        }
        if (!timed_out) {
            when = begun_at(frame) + offset;
        }
    } else {
        when = static_cast<long long>(frame) * interval + offset;
    }
    const unsigned long long kept_count = g_frames_kept_by_waits;
    ReleaseSRWLockExclusive(&g_clock.lock);

    if (kept) {
        static std::atomic<int> said{0};
        if (few(said, 4)) {
            logf("WaitFrameEventX: no refresh came from the screen for four frames - the wait began the next frame "
                 "itself (%llu so far)\n",
                 kept_count);
        }
    }
    if (show) {
        logf("WaitFrameEventX: event type %u, timeout %u ms, fence 0x%llx, flags 0x%x, token in 0x%llx -> frame "
             "%llu, %lld microseconds from the call%s\n",
             type, timeout_ms, static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(fence)), flags,
             token_in, frame, when - now, beat ? " (on the screen's beat)" : "");
    }
    if (!timed_out && !(flags & 2u) && when > deadline) {
        sleep_until_us(deadline);
        timed_out = true;
    }
    if (timed_out) {
        rhythm::note_wait(clock_now_us() - now);
        static std::once_flag once;
        std::call_once(once, [] {
            logf("WaitFrameEventX: a wait ran out of time; answered the Windows wait-timed-out failure (what "
                 "the console answers here is not known)\n");
        });
        return 0x80070102L;  // HRESULT_FROM_WIN32(WAIT_TIMEOUT)
    }
    if (!(flags & 2u)) {
        sleep_until_us(when);
        rhythm::note_wait(clock_now_us() - now);
    } else {
        rhythm::note_wait(0);
    }
    AcquireSRWLockExclusive(&g_clock.lock);
    if (frame + 1 > g_clock.handed_out[type]) {
        g_clock.handed_out[type] = frame + 1;
    }
    ReleaseSRWLockExclusive(&g_clock.lock);
    *token = frame + 1;
    frame_ledger("wait", returns_to, type, timeout_ms, flags, token_in, frame + 1, clock_now_us() - now);
    return 0;
}

// ---- device slot 74: the image registers its page pool with the graphics device ---------------------------
//
// Arguments read off the call: (pool address, pool size in 64 KiB pages, a place for a result the image never
// reads again). The PC work is to make that memory readable by the GPU where it lies: the PC device opens the
// pool's own memory as a heap (ID3D12Device13::OpenExistingHeapFromAddress1; vkd3d-proton does this with a Vulkan
// host-memory import, nothing is copied). The heap is kept here; nothing is written to the third argument because
// what the console writes there is not known.
void* g_pool_address = nullptr;
unsigned long long g_pool_bytes = 0;
ID3D12Heap* g_pool_heap = nullptr;

HRESULT __stdcall w_device_slot74(Wrap* self, void* pool_address, void* pages, void* result_place, void*, void*,
                                  void*, void*, void*) {
    const unsigned long long bytes = static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(pages)) << 16;
    logf("device slot 74: the image registers its page pool, address 0x%llx, %llu pages (%llu MiB), result place "
         "0x%llx\n",
         static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(pool_address)),
         static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(pages)), bytes >> 20,
         static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(result_place)));
    if (!pool_address || !bytes) {
        return 0x80070057L;
    }
    ID3D12Device13* device13 = nullptr;
    HRESULT hr = static_cast<IUnknown*>(self->pc)->QueryInterface(__uuidof(ID3D12Device13),
                                                                   reinterpret_cast<void**>(&device13));
    if (hr != 0 || !device13) {
        logf("device slot 74: the PC device has no ID3D12Device13 (0x%lx) - the pool cannot be opened as a heap\n",
             static_cast<unsigned long>(hr));
        return hr ? hr : 0x80004002L;
    }
    ID3D12Heap* heap = nullptr;
    hr = device13->OpenExistingHeapFromAddress1(pool_address, bytes, __uuidof(ID3D12Heap),
                                                reinterpret_cast<void**>(&heap));
    device13->Release();
    if (hr != 0 || !heap) {
        logf("device slot 74: opening the pool's memory as a heap failed (0x%lx) - answered that failure\n",
             static_cast<unsigned long>(hr));
        return hr ? hr : 0x80004005L;
    }
    if (g_pool_heap) {
        g_pool_heap->Release();
    }
    g_pool_heap = heap;
    g_pool_address = pool_address;
    g_pool_bytes = bytes;
    logf("device slot 74: the pool's own memory is open as a heap on the PC device (no copy)\n");
    return 0;
}

// ---- device slot 133: a resource placed at an address of the image's own memory ------------------------------
//
// Arguments read off the call (and the public name CreatePlacedResourceX fits them): (address, public
// D3D12_RESOURCE_DESC, a state number, clear value, identifier, place for the result). The one call measured
// passes a buffer description, state 0xffffffff, no clear value and the public ID3D12Resource identifier.
//
// The PC answer for a buffer: the memory at that address is opened as a heap on the PC device (a Vulkan
// host-memory import, nothing copied) and a PC buffer is placed in it, so the GPU reads and writes the image's
// own memory. The opened spans are kept until the process ends. Textures are refused: the console lays texture
// memory out its own way and the weave has no answer for that yet.
struct OpenedSpan {
    unsigned long long base;
    unsigned long long bytes;
    ID3D12Heap* heap;
    // One PC buffer over the whole span, made the first time the PC's address of bytes in it is needed
    // (pc_address_of), and that buffer's address on the PC.
    ID3D12Resource* whole = nullptr;
    unsigned long long whole_address = 0;
};
SRWLOCK g_spans_lock = SRWLOCK_INIT;
std::vector<OpenedSpan> g_spans;

ID3D12Device13* pc_device13(Wrap* device) {
    static ID3D12Device13* cached = nullptr;
    static std::once_flag once;
    std::call_once(once, [device] {
        static_cast<IUnknown*>(device->pc)->QueryInterface(__uuidof(ID3D12Device13),
                                                           reinterpret_cast<void**>(&cached));
    });
    return cached;
}

// A measuring note: a new part of the program's memory is about to be opened on the PC device (span_heap opens one
// whenever no part it keeps holds the whole range, so its pages may already lie in another part). Raw facts only: the
// range, the thread (in hexadecimal, as vkd3d writes it, so that the fork's lines about the same take-over can be
// matched), which of the program's calls asked (span_asker) or else the first return address on this thread's stack
// that lies in the program's image, Windows' own words for the first page, and whether the program's page record names
// that page. Every part whose first page Windows does not call committed is noted (up to 32), and the first 8 others.
void note_new_part(unsigned long long address, unsigned long long bytes, unsigned long long base,
                   unsigned long long span_bytes) {
    MEMORY_BASIC_INFORMATION info{};
    const bool known = VirtualQuery(reinterpret_cast<const void*>(address), &info, sizeof(info)) == sizeof(info);
    static std::atomic<int> committed_parts{0}, other_parts{0};
    if (known && info.State == MEM_COMMIT ? committed_parts.fetch_add(1) >= 8 : other_parts.fetch_add(1) >= 32) {
        return;
    }
    const unsigned long long image = program_image::g_base.load();
    char asker[200];
    const span_asker::Tag tag = span_asker::t_tag;
    if (tag.entry) {
        if (program_image::holds(tag.returns_to)) {
            std::snprintf(asker, sizeof(asker), "asked in %s, which returns to image+0x%llx", tag.entry,
                          reinterpret_cast<unsigned long long>(tag.returns_to) - image);
        } else {
            std::snprintf(asker, sizeof(asker), "asked in %s, which returns to %p (not in the program's image)",
                          tag.entry, tag.returns_to);
        }
    } else {
        std::snprintf(asker, sizeof(asker),
                      "no call of the program noted on this thread, and no frame in the program's image");
        void* frames[16] = {};
        const USHORT count = RtlCaptureStackBackTrace(0, 16, frames, nullptr);
        for (USHORT i = 0; i < count; ++i) {
            if (program_image::holds(frames[i])) {
                std::snprintf(asker, sizeof(asker),
                              "no call of the program noted on this thread; the first frame in the program's image "
                              "returns to image+0x%llx",
                              reinterpret_cast<unsigned long long>(frames[i]) - image);
                break;
            }
        }
    }
    unsigned int pool_page = 0;
    char record[64];
    if (whiwhi_d3d12_view_page(address, &pool_page)) {
        std::snprintf(record, sizeof(record), "yes (pool page %u)", pool_page);
    } else {
        std::snprintf(record, sizeof(record), "no");
    }
    char windows[160];
    if (known) {
        std::snprintf(windows, sizeof(windows), "state 0x%lx, type 0x%lx, protect 0x%lx, allocation from %p",
                      info.State, info.Type, info.Protect, info.AllocationBase);
    } else {
        std::snprintf(windows, sizeof(windows), "nothing (VirtualQuery answered no)");
    }
    logf("[spans] a new part of the program's memory is opened on the PC device: %llu bytes at 0x%llx (as a part "
         "from 0x%llx, %llu bytes), thread 0x%lx; %s; Windows says of its first page: %s; the page record names its "
         "first page: %s\n",
         bytes, address, base, span_bytes, GetCurrentThreadId(), asker, windows, record);
}

// The page record as the answer for bytes named in the view for the graphics side only (defined with the record,
// at queue slot 31 below). place() marks the pages as lying under something placed through the record unless
// `marking` is false; then mark() does it once the thing really lies there (a texture, after the fork has made it).
namespace view_on_card {
unsigned long long address(unsigned long long address, unsigned long long bytes);
}

namespace record_road {
enum class Road { kNone, kOnPool, kRefused };
Road place(unsigned long long address, unsigned long long bytes, unsigned long long& pool_address, const char*& why,
           bool marking = true);
void mark(unsigned long long address, unsigned long long bytes);
void say(unsigned long long address, unsigned long long bytes, unsigned long long pool_address, Road road,
         const char* why);
}  // namespace record_road

// A heap over the image's memory that covers [address, address + bytes), and where in it the address lies. Bytes
// named in the view for the graphics side only are the pool's own bytes that the page record names (record_road):
// they are answered with the pool heap, and no other memory is opened for them.
ID3D12Heap* span_heap(Wrap* device, unsigned long long address, unsigned long long bytes,
                      unsigned long long& offset, HRESULT& hr) {
    hr = 0;
    {
        unsigned long long pool_address = 0;
        const char* why = nullptr;
        const record_road::Road road = record_road::place(address, bytes, pool_address, why);
        record_road::say(address, bytes, pool_address, road, why);
        if (road == record_road::Road::kRefused) {
            hr = 0x80070057L;  // E_INVALIDARG
            return nullptr;
        }
        if (road == record_road::Road::kOnPool) {
            offset = pool_address - reinterpret_cast<std::uintptr_t>(g_pool_address);
            return g_pool_heap;
        }
    }
    AcquireSRWLockExclusive(&g_spans_lock);
    for (const OpenedSpan& span : g_spans) {
        if (address >= span.base && address + bytes <= span.base + span.bytes) {
            offset = address - span.base;
            ReleaseSRWLockExclusive(&g_spans_lock);
            return span.heap;
        }
    }
    ReleaseSRWLockExclusive(&g_spans_lock);
    if (g_pool_heap && address >= reinterpret_cast<std::uintptr_t>(g_pool_address) &&
        address + bytes <= reinterpret_cast<std::uintptr_t>(g_pool_address) + g_pool_bytes) {
        offset = address - reinterpret_cast<std::uintptr_t>(g_pool_address);
        return g_pool_heap;
    }
    ID3D12Device13* device13 = pc_device13(device);
    if (!device13) {
        hr = 0x80004002L;
        return nullptr;
    }
    unsigned long long base = address & ~0xFFFFull;
    unsigned long long span_bytes = ((address + bytes + 0xFFFFull) & ~0xFFFFull) - base;
    // The program's own private memory passes as one (ExCorvus, 2026-12-02: "yes, we need to make it pass as one").
    // Until then each address not inside an opened part opened a part of its own from that address (a buffer named by
    // its address alone up to 256 MiB, list slots 41 to 46), and as the program's frames went on through its
    // write-combined region, part after part overlapped the last: the driver refused them (vr -1000072003) and in the
    // end the device was lost (port starts 2026-12-01 22:13, 2026-12-02 00:08 and 01:28). Now the first time a part of
    // the program's private committed memory is met, the whole stretch of it is opened at once - every region of the
    // same allocation, committed and readable, that joins the one the address lies in - and every address in it is
    // found inside afterwards. On the Windows console the graphics side sees the program's memory as one; there are no
    // windows. The program file's own memory, the page pool and the bytes behind the page record are not touched.
    bool whole = false;
    {
        MEMORY_BASIC_INFORMATION info{};
        const auto usable = [](const MEMORY_BASIC_INFORMATION& m, const void* allocation) {
            return m.AllocationBase == allocation && m.State == MEM_COMMIT && m.Type == MEM_PRIVATE &&
                   !(m.Protect & (PAGE_NOACCESS | PAGE_GUARD));
        };
        if (VirtualQuery(reinterpret_cast<const void*>(address), &info, sizeof(info)) == sizeof(info) &&
            usable(info, info.AllocationBase)) {
            const void* const allocation = info.AllocationBase;
            unsigned long long start = reinterpret_cast<unsigned long long>(info.BaseAddress);
            unsigned long long end = start + info.RegionSize;
            MEMORY_BASIC_INFORMATION joining{};
            while (start > reinterpret_cast<unsigned long long>(allocation) &&
                   VirtualQuery(reinterpret_cast<const void*>(start - 1), &joining, sizeof(joining)) == sizeof(joining) &&
                   usable(joining, allocation)) {
                start = reinterpret_cast<unsigned long long>(joining.BaseAddress);
            }
            while (VirtualQuery(reinterpret_cast<const void*>(end), &joining, sizeof(joining)) == sizeof(joining) &&
                   usable(joining, allocation)) {
                end = reinterpret_cast<unsigned long long>(joining.BaseAddress) + joining.RegionSize;
            }
            // In the 64 KiB steps a heap takes, inside the committed stretch.
            const unsigned long long whole_base = (start + 0xFFFFull) & ~0xFFFFull;
            const unsigned long long whole_end = end & ~0xFFFFull;
            if (whole_base < whole_end && whole_base <= base && base + span_bytes <= whole_end) {
                base = whole_base;
                span_bytes = whole_end - whole_base;
                whole = true;
            }
        }
    }
    if (measuring()) {
        note_new_part(address, bytes, base, span_bytes);
    }
    ID3D12Heap* heap = nullptr;
    hr = device13->OpenExistingHeapFromAddress1(reinterpret_cast<void*>(base), span_bytes, __uuidof(ID3D12Heap),
                                                reinterpret_cast<void**>(&heap));
    if (whole) {
        static std::atomic<int> said{0};
        if (said.fetch_add(1) < 24 || hr != 0) {
            logf("[spans] the program's memory passes as one: the whole stretch of %llu bytes from 0x%llx opened at once "
                 "(asked for %llu bytes at 0x%llx) - %s (0x%lx)\n",
                 span_bytes, base, bytes, address, hr == 0 && heap ? "taken by the PC device" : "NOT taken by the PC device",
                 static_cast<unsigned long>(hr));
        }
    }
    if (hr != 0 || !heap) {
        hr = hr ? hr : 0x80004005L;
        return nullptr;
    }
    AcquireSRWLockExclusive(&g_spans_lock);
    g_spans.push_back(OpenedSpan{base, span_bytes, heap});
    ReleaseSRWLockExclusive(&g_spans_lock);
    offset = address - base;
    return heap;
}

// For the measuring notes: what kind of memory an address the program names lies in, as the weave knows it.
const char* address_kind(unsigned long long address, unsigned long long bytes) {
    bool opened = false;
    AcquireSRWLockShared(&g_spans_lock);
    for (const OpenedSpan& span : g_spans) {
        if (address >= span.base && address + bytes <= span.base + span.bytes) {
            opened = true;
            break;
        }
    }
    ReleaseSRWLockShared(&g_spans_lock);
    if (opened) {
        return "in the program's memory, a part already open on the PC device";
    }
    if (g_pool_heap && address >= reinterpret_cast<std::uintptr_t>(g_pool_address) &&
        address + bytes <= reinterpret_cast<std::uintptr_t>(g_pool_address) + g_pool_bytes) {
        return "in the program's page pool, open on the PC device";
    }
    unsigned int pool_page = 0;
    if (whiwhi_d3d12_view_page(address, &pool_page)) {
        return "in the view for the graphics side only, at a page the page record names";
    }
    MEMORY_BASIC_INFORMATION info{};
    if (VirtualQuery(reinterpret_cast<const void*>(address), &info, sizeof(info)) == sizeof(info)) {
        if (info.State == MEM_COMMIT && !(info.Protect & (PAGE_NOACCESS | PAGE_GUARD))) {
            return "in the program's own readable memory, a part NOT open on the PC device";
        }
        if (info.State == MEM_RESERVE) {
            return "in a reserved range with no memory behind it (no page record for it)";
        }
    }
    return "at an address that is no memory of this process";
}

// The PC's address of bytes that lie in the program's memory. On the Windows console a buffer placed at an address
// of the program's memory has that address for the graphics side too, and that is what the program is told
// (resource slot 11) and what it names in the calls it makes later. A PC device has addresses of its own, so the
// same bytes are named to it by its address for them: the memory is opened on the PC device as it is (nothing
// copied), one PC buffer lies over each opened span, and the address is that buffer's plus the distance. 0 when
// the memory cannot be opened.
unsigned long long pc_address_of(Wrap* device, unsigned long long address, unsigned long long bytes, HRESULT& hr) {
    // The PC card's own address the weave answered (resource slot 11): it is the PC's already.
    if (bytes && card_addresses::within(address) >= bytes) {
        hr = 0;
        return address;
    }
    // In the view for the graphics side only: its place in the view on the card (view_on_card, queue slot 31).
    if (const unsigned long long on_card = view_on_card::address(address, bytes)) {
        hr = 0;
        return on_card;
    }
    unsigned long long offset = 0;
    ID3D12Heap* heap = span_heap(device, address, bytes, offset, hr);
    if (!heap) {
        return 0;
    }
    if (heap == g_pool_heap) {
        unsigned long long delta = 0;
        ID3D12Resource* buffer = view_buffer(device, address, bytes, delta, hr);
        return buffer ? buffer->GetGPUVirtualAddress() + delta : 0;
    }
    unsigned long long result = 0;
    AcquireSRWLockExclusive(&g_spans_lock);
    for (OpenedSpan& span : g_spans) {
        if (span.heap != heap) {
            continue;
        }
        if (!span.whole) {
            D3D12_RESOURCE_DESC desc{};
            desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
            desc.Width = span.bytes;
            desc.Height = 1;
            desc.DepthOrArraySize = 1;
            desc.MipLevels = 1;
            desc.SampleDesc.Count = 1;
            desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
            desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_CROSS_ADAPTER;  // the PC library asks for it in an opened heap
            hr = static_cast<ID3D12Device*>(device->pc)->CreatePlacedResource(heap, 0, &desc, D3D12_RESOURCE_STATE_COMMON,
                                                                              nullptr, __uuidof(ID3D12Resource),
                                                                              reinterpret_cast<void**>(&span.whole));
            if (hr != 0 || !span.whole) {
                span.whole = nullptr;
                hr = hr ? hr : 0x80004005L;
                break;
            }
            span.whole_address = span.whole->GetGPUVirtualAddress();
        }
        result = span.whole_address + (address - span.base);
        break;
    }
    ReleaseSRWLockExclusive(&g_spans_lock);
    return result;
}

// Device slot 17, the public CreateConstantBufferView (description {where the constants are, how many bytes},
// place). Measured 2026-11-29 (FINDINGS): the program makes about three a frame; the address it names is its own
// for the bytes (see pc_address_of), and the size is not a multiple of 256, which the Windows console's library
// takes and the public rule does not. Handed on unchanged, the call left its place empty, and every shader read
// constants of nothing. So the PC is named its own address for the same bytes, and the size is asked of it as the
// next multiple of 256, the form Windows' D3D12 takes (ExCorvus, 2026-11-29, after the run with the size taken as
// given inside vkd3d-xbox hung: the other way). Stated choice: the PC's view covers up to 255 bytes more than the
// program named; a shader reads what it reads. An address that is no memory of the
// program's goes on unchanged (the PC's own address, as resource slot 11 answers for a resource not placed on the
// program's memory); one in the view for the graphics side only names the pool's own bytes that the page record
// names (record_road; no run has shown constants there yet).
void __stdcall w_device_slot17(Wrap* self, const D3D12_CONSTANT_BUFFER_VIEW_DESC* description,
                               unsigned long long destination) {
    const span_asker::Scope asker("device slot 17", _ReturnAddress());
    static std::atomic<unsigned long long> made{0}, unchanged{0}, refused{0};
    D3D12_CONSTANT_BUFFER_VIEW_DESC pc{};
    const D3D12_CONSTANT_BUFFER_VIEW_DESC* given = nullptr;
    char why[200] = {};
    bool translated = false;
    if (description) {
        if (!can_read(description, sizeof(pc))) {
            std::snprintf(why, sizeof(why), "its description cannot be read");
        } else {
            pc = *description;
            given = &pc;
            const unsigned long long bytes = pc.SizeInBytes ? pc.SizeInBytes : 1;
            unsigned int pool_page = 0;
            MEMORY_BASIC_INFORMATION info{};
            if (!pc.BufferLocation) {
                // no constants: the public "null" view
            } else {
                // In the view for the graphics side only (the page record names its first page: the bytes are the
                // pool's own that the record names, record_road), or in memory Windows calls committed: the PC is
                // named its own address for the same bytes. The size as Windows' D3D12 takes it: the next multiple of
                // 256. The whole rounded range has to be found, or the view is not made.
                const bool in_view = whiwhi_d3d12_view_page(pc.BufferLocation, &pool_page) != 0;
                if (in_view || (VirtualQuery(reinterpret_cast<const void*>(pc.BufferLocation), &info, sizeof(info)) ==
                                    sizeof(info) &&
                                info.State == MEM_COMMIT)) {
                    const unsigned long long rounded = (bytes + 255ull) & ~255ull;
                    HRESULT hr = 0;
                    const unsigned long long at =
                        rounded <= 0xffffff00ull ? pc_address_of(self, pc.BufferLocation, rounded, hr) : 0;
                    if (!at && in_view) {
                        std::snprintf(why, sizeof(why), "its constants (%u bytes, asked of the PC as %llu, at 0x%llx) lie "
                                                        "in the view for the graphics side only and were not found on "
                                                        "the program's page pool through the page record (0x%08lx)",
                                      pc.SizeInBytes, rounded, pc.BufferLocation, static_cast<unsigned long>(hr));
                    } else if (!at) {
                        std::snprintf(why, sizeof(why), "the memory of its constants (%u bytes, asked of the PC as %llu, "
                                                        "at 0x%llx) could not be opened on the PC device (0x%08lx)",
                                      pc.SizeInBytes, rounded, pc.BufferLocation, static_cast<unsigned long>(hr));
                    } else {
                        pc.BufferLocation = at;
                        pc.SizeInBytes = static_cast<UINT>(rounded);
                        translated = true;
                    }
                }
            }
        }
    }
    want(_ReturnAddress(), "4 device | slot 17, a constant-buffer view | handle %s; %s%s",
         handle_place(destination).c_str(),
         why[0] ? "not made: " : translated ? "made on the PC's address of the same bytes" : "handed on as given", why);
    if (why[0]) {
        const unsigned long long n = ++refused;
        if (n <= 4 || (n & (n - 1)) == 0) {
            logf("device slot 17: a constant-buffer view NOT made (time %llu): %s; its place is left as it is\n", n, why);
        }
        if (writers::on()) {
            writers::note_unanswered(destination, 17);
        }
        return;
    }
    const D3D12_CPU_DESCRIPTOR_HANDLE at{static_cast<SIZE_T>(handle_to_pc(destination, false))};
    static_cast<ID3D12Device*>(self->pc)->CreateConstantBufferView(given, at);
    if (look::on()) {
        look::Seen seen;
        seen.source = "constants named at device slot 17";
        if (description && description->BufferLocation) {
            seen.kind = 3;
            seen.address = description->BufferLocation;
            seen.bytes = description->SizeInBytes;
        } else {
            seen.kind = 4;
        }
        look::note(at.ptr, seen);
    }
    if (writers::on() && description) {
        char told[160];
        std::snprintf(told, sizeof(told), "constants of %u bytes at the program's 0x%llx%s", description->SizeInBytes,
                      static_cast<unsigned long long>(description->BufferLocation),
                      translated ? "" : " (handed on as given)");
        writers::tell(17, told, translated ? description->BufferLocation : 0, description->SizeInBytes);
    }
    speak_slots(destination, 1, 17);
    if (writers::on()) {
        constants_measure::note(description, destination);
    }
    const unsigned long long n = translated ? ++made : ++unchanged;
    if (n <= 2 || (n & (n - 1)) == 0) {
        logf("device slot 17: a constant-buffer view %s (time %llu): %u bytes, written at %s\n",
             translated ? "made on the PC's address of the same bytes of the program's memory" : "handed on as given",
             n, pc.SizeInBytes, handle_place(destination).c_str());
    }
}

Wrap* wrap_kind(void* pc, int kind);
unsigned public_resource_flags(unsigned flags, const char* where);

// The image writes console tiling numbers (0x100 and up; 0x105 for a volume) where the public description has
// its texture layout. A PC device chooses the layout of its own textures, so such a number is replaced by the
// public "unknown" (0); each new number is logged once.
D3D12_TEXTURE_LAYOUT public_texture_layout(unsigned layout, const char* where) {
    if (layout < 0x100) {
        return static_cast<D3D12_TEXTURE_LAYOUT>(layout);
    }
    static std::mutex lock;
    static std::set<unsigned> seen;
    bool first = false;
    {
        std::lock_guard<std::mutex> guard(lock);
        first = seen.insert(layout).second;
    }
    if (first) {
        logf("%s: texture layout number 0x%x is a console tiling number; the PC texture gets the PC device's own "
             "layout\n",
             where, layout);
    }
    return D3D12_TEXTURE_LAYOUT_UNKNOWN;
}

ID3D12Device13* pc_device13(Wrap* self);

// A texture placed at an address of the image's memory (device slot 133 with a texture description).
// Measured in the image's texture creation (+0x193de10): for a texture that is drawn into, or that comes without
// starting data, the image sets aside memory of its own (of the size device slot 25 or 108 told it) and asks for
// the texture AT that address. The fourth argument is the public initial-layout number of the newer resource
// calls (6 = shader resource was seen; 0xffffffff = undefined).
// A PC graphics device cannot draw into, or sample, a texture lying in ordinary memory in a layout the program
// chooses: its textures are in its own memory, in its own layout. So the answer is a real PC texture of the same
// description (a committed one), remembered as standing at that address. The pixels are in the PC device's
// memory. The bytes at the image's address are NOT the texture's pixels and nothing copies between the two here;
// code of the image that read or wrote those bytes directly would not see or change the picture.
// Dropped from the description: the console layout number and the console-only flag bits.
void* xg_function(const char* name);  // a function of the weave's texture layout library, defined further down

// Bytes per pixel of a texture that can lie in plain rows: the texture layout library's own number, the one that
// told the program its rows (whiwhi_xg_bits_per_pixel), so the two cannot differ. 0 for the formats whose rows are
// not plain colour rows: block formats (rows of blocks), depth formats (the fork makes them as depth targets, not in
// rows), and the numbers from 116 on (the console's own depth formats and ones not measured). 0 also, for now, for
// the 12-byte formats (5 to 8): whether the driver takes them in rows has not been asked yet.
unsigned row_texture_pixel_bytes(DXGI_FORMAT f) {
    const unsigned n = static_cast<unsigned>(f);
    const bool blocks = (n >= 70 && n <= 84) || (n >= 94 && n <= 99);
    const bool depth = (n >= 19 && n <= 22) || n == 40 || (n >= 44 && n <= 47) || n == 55;
    if (blocks || depth || n >= 116 || (n >= 5 && n <= 8)) {
        return 0;
    }
    using Bits = unsigned (*)(unsigned);
    static const auto bits = reinterpret_cast<Bits>(xg_function("whiwhi_xg_bits_per_pixel"));
    if (!bits) {
        static std::atomic<bool> said{false};
        if (!said.exchange(true)) {
            logf("device slot 133: the texture layout library gives no bits per pixel (whiwhi_xg_bits_per_pixel) - no "
                 "placed texture can lie in the program's memory\n");
        }
        return 0;
    }
    const unsigned b = bits(n);
    return b % 8 == 0 ? b / 8 : 0;
}

// A texture the program reads or writes in rows lies IN the program's memory, as on the console (ExCorvus,
// 2026-11-28: the video's layers, written by the program frame after frame). The program lays out such a texture
// as the texture layout library told it: row after row, nothing between the rows (xg_xs.cpp, the untiled layout).
// Measured on this PC's driver (a probe, 2026-11-28): a one-channel texture in rows can be read straight from
// memory the driver imports, with exactly those rows. So the PC texture is made on the program's memory at that
// address by the fork (vkd3d_xbox_texture_on_memory), which asks the driver how it lays out the rows and refuses
// the texture when they are not the program's rows. Only for a two-dimensional texture of one level and one slice,
// not drawn into, that starts on a 4 KiB boundary; any other texture is answered as before, and the placement says
// why (once for each reason and format).
// An address whose pages the page record maps onto the pool (queue slot 31, record_road) has no memory of its own:
// the bytes there are the pool's. Such a texture is made by the fork on the pool heap's own memory, at the pool pages
// the record names (vkd3d_xbox_texture_on_heap): one memory, and the empty address range is not offered to the driver.
// When the record names only some of its pages, or pages that do not follow each other, that is said and the texture
// is a PC texture of its own, as before.
// The lens (defined after the texture proof, further down): in a measuring run with the texture proof on, every
// picture the weave has in rows is also shown to the helper's window. It only looks.
namespace lens {
bool on();
void in_memory(unsigned long long address, unsigned width, unsigned height, unsigned format, unsigned element_bytes,
               unsigned row_bytes);
void placed(unsigned long long address, unsigned long long width, unsigned height, unsigned slices, unsigned format,
            bool both_marks);
void rows(const char* who, unsigned width, unsigned height, unsigned format, unsigned element_bytes, unsigned row_bytes,
          const void* bytes, std::size_t count, unsigned long long address);
}  // namespace lens

// Textures the program placed at an address of its own (device slot 133), by that address. On the Windows console a
// view is an address and a description: a view the program asks for by address (device slot 70) of such a texture
// shows what was pushed into that texture. Here the PC texture made for the address is that texture, so the view
// names it (file_textures::answer). Several textures can be placed at one address at once (measured: the port start
// of 2026-11-30 03:59, one 8 MiB place described three ways); every live one is kept, the newest last. Textures only,
// not buffers. An entry leaves the list when its wrapper goes (w_release), before the PC texture is let go.
namespace placed_textures {
SRWLOCK g_lock = SRWLOCK_INIT;  // a leaf lock: nothing else is taken while it is held
std::multimap<unsigned long long, Wrap*> g_by_address;

void note(Wrap* texture) {
    texture->placed_texture = true;
    AcquireSRWLockExclusive(&g_lock);
    g_by_address.emplace(texture->title_address, texture);
    ReleaseSRWLockExclusive(&g_lock);
}

void forget(Wrap* texture) {
    AcquireSRWLockExclusive(&g_lock);
    const auto range = g_by_address.equal_range(texture->title_address);
    for (auto it = range.first; it != range.second; ++it) {
        if (it->second == texture) {
            g_by_address.erase(it);
            break;
        }
    }
    ReleaseSRWLockExclusive(&g_lock);
}

// The PC textures placed at exactly this address, the newest first, each with one reference the caller gives back.
// in_rows, when given, gets for each of them whether it lies in the program's memory in rows (made by the fork on
// that memory: over_image_memory is set for a texture only on that road, texture_in_program_memory); pool_at, when
// given, the pool's own address it was made on (0 when it was not made on the pool's pages).
std::vector<ID3D12Resource*> at(unsigned long long address, std::vector<bool>* in_rows = nullptr,
                                std::vector<unsigned long long>* pool_at = nullptr) {
    std::vector<ID3D12Resource*> found;
    AcquireSRWLockShared(&g_lock);
    const auto range = g_by_address.equal_range(address);
    for (auto it = range.second; it != range.first;) {
        --it;
        auto* const pc = static_cast<ID3D12Resource*>(it->second->pc);
        pc->AddRef();
        found.push_back(pc);
        if (in_rows) {
            in_rows->push_back(it->second->over_image_memory);
        }
        if (pool_at) {
            pool_at->push_back(it->second->pool_bytes_at);
        }
    }
    ReleaseSRWLockShared(&g_lock);
    return found;
}

bool any_at(unsigned long long address) {
    AcquireSRWLockShared(&g_lock);
    const bool found = g_by_address.find(address) != g_by_address.end();
    ReleaseSRWLockShared(&g_lock);
    return found;
}

// The newest texture the program placed at exactly this address, in words ("" when none).
std::string describe_at(unsigned long long address) {
    std::string text;
    AcquireSRWLockShared(&g_lock);
    const auto range = g_by_address.equal_range(address);
    if (range.first != range.second) {
        auto it = range.second;
        --it;
        const D3D12_RESOURCE_DESC d = static_cast<ID3D12Resource*>(it->second->pc)->GetDesc();
        char t[160];
        std::snprintf(t, sizeof(t), "%llu x %u, format %u%s", static_cast<unsigned long long>(d.Width), d.Height,
                      static_cast<unsigned>(d.Format),
                      it->second->pool_bytes_at ? ", made on the pool's pages" : "");
        text = t;
    }
    ReleaseSRWLockShared(&g_lock);
    return text;
}
}  // namespace placed_textures

// The textures that lie in the program's memory (address, bytes), for the measuring run's picture count.
std::mutex g_in_memory_lock;
std::vector<std::pair<unsigned long long, unsigned long long>> g_in_memory;

// Whether this is the first time `what` is said for this format (each reason, and each format that lies in the
// program's memory, is written once with the texture's description).
bool first_for_format(const std::string& what, unsigned format) {
    static std::mutex lock;
    static std::set<std::pair<std::string, unsigned>> seen;
    std::lock_guard<std::mutex> hold(lock);
    return seen.emplace(what, format).second;
}

// What the memory at a texture's address is, when the PC device refused to take it over: what Windows answers for
// the first piece of the range (and whether the range goes on past that piece), and which of the memory library's
// regions holds the address, as the program asked for it. Only read; nothing is changed.
std::string memory_at(unsigned long long address, unsigned long long bytes) {
    std::string text;
    char item[240];
    MEMORY_BASIC_INFORMATION info{};
    if (VirtualQuery(reinterpret_cast<void*>(address), &info, sizeof(info))) {
        const auto base = reinterpret_cast<unsigned long long>(info.BaseAddress);
        const unsigned long long end = base + info.RegionSize;
        std::snprintf(item, sizeof(item),
                      "Windows: state 0x%lx, type 0x%lx, protect 0x%lx (when made 0x%lx), 0x%llx bytes from 0x%llx%s",
                      info.State, info.Type, info.Protect, info.AllocationProtect,
                      static_cast<unsigned long long>(info.RegionSize), base,
                      end < address + bytes ? " - the texture goes on past this piece" : "");
        text = item;
    } else {
        text = "Windows knows no memory there";
    }
    using Regions = unsigned long long (*)(WhiwhiXmemRegion*, unsigned long long);
    if (const auto regions = reinterpret_cast<Regions>(xmem_function("whiwhi_xmem_regions"))) {
        std::vector<WhiwhiXmemRegion> list(static_cast<std::size_t>(regions(nullptr, 0)) + 256);
        const unsigned long long count = regions(list.data(), list.size());
        bool found = false;
        for (unsigned long long i = 0; i < count && i < list.size(); ++i) {
            const auto base = reinterpret_cast<unsigned long long>(list[i].base);
            if (address >= base && address < base + list[i].bytes) {
                std::snprintf(item, sizeof(item),
                              "; the memory library's region kind %lu, 0x%llx bytes from 0x%llx, type 0x%lx, protect "
                              "0x%lx, attributes 0x%llx, %llu pages mapped",
                              list[i].kind, list[i].bytes, base, list[i].type, list[i].protect, list[i].attributes,
                              list[i].mapped_pages);
                text += item;
                found = true;
                break;
            }
        }
        if (!found) {
            text += "; in none of the memory library's regions";
        }
    }
    return text;
}

void not_in_program_memory(unsigned long long address, const D3D12_RESOURCE_DESC1& d, const char* why) {
    if (first_for_format(why, static_cast<unsigned>(d.Format))) {
        logf("device slot 133: the texture at 0x%llx (dimension %d, %llu x %u x %u, %u mips, format %d, %u samples, "
             "flags 0x%x) does not lie in the program's memory: %s - a PC texture of its own instead\n",
             address, static_cast<int>(d.Dimension), static_cast<unsigned long long>(d.Width), d.Height,
             static_cast<unsigned>(d.DepthOrArraySize), static_cast<unsigned>(d.MipLevels), static_cast<int>(d.Format),
             d.SampleDesc.Count, static_cast<unsigned>(d.Flags), why);
    }
}

HRESULT texture_in_program_memory(Wrap* self, ID3D12Device13* device, unsigned long long address,
                                  const D3D12_RESOURCE_DESC1& pc_desc, unsigned layout, const D3D12_CLEAR_VALUE* clear,
                                  void** out, bool show) {
    const unsigned drawn = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET | D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL |
                           D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    if (pc_desc.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || pc_desc.MipLevels != 1 ||
        pc_desc.DepthOrArraySize != 1 || pc_desc.SampleDesc.Count != 1) {
        not_in_program_memory(address, pc_desc, "it is not a two-dimensional texture of one level, one slice and one sample");
        return S_FALSE;
    }
    if (static_cast<unsigned>(pc_desc.Flags) & drawn) {
        not_in_program_memory(address, pc_desc, "it is drawn into (a render target, a depth target or writable)");
        return S_FALSE;
    }
    const unsigned pixel = row_texture_pixel_bytes(pc_desc.Format);
    if (!pixel) {
        not_in_program_memory(address, pc_desc, "its format has no plain colour rows here");
        return S_FALSE;
    }
    // How long a row may be is the driver's answer: the fork asks it how it lays out the rows and refuses the texture
    // when they are not the program's rows.
    const unsigned long long bytes = pc_desc.Width * pixel * pc_desc.Height;
    // The public way (the memory opened as a heap, a row-major texture placed in it) is refused by the PC library:
    // such memory holds buffers only (FINDINGS 2026-11-28). The fork offers it: vkd3d_xbox_texture_on_memory.
    using OnMemory = HRESULT(__stdcall*)(ID3D12Device*, const D3D12_RESOURCE_DESC1*, void*, D3D12_RESOURCE_STATES,
                                         REFIID, void**);
    static const auto on_memory = [] {
        const HMODULE core = GetModuleHandleA("d3d12core.dll");
        return core ? reinterpret_cast<OnMemory>(GetProcAddress(core, "vkd3d_xbox_texture_on_memory")) : nullptr;
    }();
    if (!on_memory) {
        not_in_program_memory(address, pc_desc, "the graphics library has no texture on memory");
        return S_FALSE;
    }
    if (address & 0xFFFull) {
        not_in_program_memory(address, pc_desc, "it does not start on a 4 KiB boundary");
        return S_FALSE;
    }
    (void)clear;
    D3D12_RESOURCE_DESC1 rows = pc_desc;
    rows.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    rows.Flags = static_cast<D3D12_RESOURCE_FLAGS>(static_cast<unsigned>(rows.Flags) |
                                                   D3D12_RESOURCE_FLAG_ALLOW_CROSS_ADAPTER);
    // The slot's fourth argument is a layout number of the newer calls; the fork's call takes the older state.
    const D3D12_RESOURCE_STATES state = layout == D3D12_BARRIER_LAYOUT_SHADER_RESOURCE
                                            ? D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE
                                        : layout == D3D12_BARRIER_LAYOUT_GENERIC_READ ? D3D12_RESOURCE_STATE_GENERIC_READ
                                        : layout == D3D12_BARRIER_LAYOUT_UNORDERED_ACCESS
                                            ? D3D12_RESOURCE_STATE_UNORDERED_ACCESS
                                            : D3D12_RESOURCE_STATE_COMMON;
    // The page record first: an address whose pages it maps onto the pool is the pool's bytes. The pages are marked as
    // lying under the texture only once the fork has made it there.
    unsigned long long pool_address = 0;
    const char* why = nullptr;
    const record_road::Road road = record_road::place(address, bytes, pool_address, why, false);
    if (road == record_road::Road::kRefused) {
        if (first_for_format(why, static_cast<unsigned>(rows.Format))) {
            logf("device slot 133: the texture at 0x%llx (%llu x %u, format %d), at an address the page record maps onto "
                 "the pool, is not placed on those pool pages: %s - a PC texture of its own instead (said once for this "
                 "reason and format)\n",
                 address, static_cast<unsigned long long>(rows.Width), rows.Height, static_cast<int>(rows.Format), why);
        }
        return S_FALSE;
    }
    if (road == record_road::Road::kOnPool) {
        using OnHeap = HRESULT(__stdcall*)(ID3D12Device*, const D3D12_RESOURCE_DESC1*, ID3D12Heap*, UINT64,
                                           D3D12_RESOURCE_STATES, REFIID, void**);
        static const auto on_heap = [] {
            const HMODULE core = GetModuleHandleA("d3d12core.dll");
            return core ? reinterpret_cast<OnHeap>(GetProcAddress(core, "vkd3d_xbox_texture_on_heap")) : nullptr;
        }();
        const unsigned long long pool_offset = pool_address - reinterpret_cast<std::uintptr_t>(g_pool_address);
        if (on_heap) {
            ID3D12Resource* on_pool = nullptr;
            const HRESULT made = on_heap(static_cast<ID3D12Device*>(self->pc), &rows, g_pool_heap, pool_offset, state,
                                         __uuidof(ID3D12Resource), reinterpret_cast<void**>(&on_pool));
            if (made != 0 || !on_pool) {
                // Not the old road: the driver would only be offered the empty address range again.
                static std::atomic<int> told{0};
                if (told.fetch_add(1) < 8 || first_for_format("not made on the pool's pages", static_cast<unsigned>(rows.Format))) {
                    logf("device slot 133: the fork did not make the texture at 0x%llx (%llu x %u, format %d) on the "
                         "pool's own pages at 0x%llx (pool page %llu): 0x%lx - a PC texture of its own instead\n",
                         address, static_cast<unsigned long long>(rows.Width), rows.Height, static_cast<int>(rows.Format),
                         pool_address, pool_offset >> 16, static_cast<unsigned long>(made));
                }
                return S_FALSE;
            }
            record_road::mark(address, bytes);
            Wrap* wrapped = wrap_kind(on_pool, kResource);
            wrapped->title_address = address;
            wrapped->title_bytes = bytes;
            wrapped->over_image_memory = true;
            wrapped->pool_bytes_at = pool_address;
            placed_textures::note(wrapped);
            *out = wrapped;
            if (measuring()) {
                std::lock_guard<std::mutex> hold(g_in_memory_lock);
                g_in_memory.emplace_back(pool_address, bytes);
            }
            if (lens::on()) {
                lens::in_memory(pool_address, static_cast<unsigned>(rows.Width), rows.Height,
                                static_cast<unsigned>(rows.Format), pixel, static_cast<unsigned>(rows.Width * pixel));
            }
            static std::atomic<int> told{0};
            if (show || told.fetch_add(1) < 8 || first_for_format("lies on the pool's pages", static_cast<unsigned>(rows.Format))) {
                logf("device slot 133: the texture at 0x%llx (%llu x %u, format %d), at an address the page record maps "
                     "onto the pool, lies on the pool's own pages at 0x%llx (pool page %llu, %llu bytes into it): made "
                     "there in rows of %llu bytes - one memory, nothing copied\n",
                     address, static_cast<unsigned long long>(rows.Width), rows.Height, static_cast<int>(rows.Format),
                     pool_address, pool_offset >> 16, pool_offset & 0xFFFFull,
                     static_cast<unsigned long long>(rows.Width * pixel));
            }
            return 0;
        }
        static std::atomic<bool> said{false};
        if (!said.exchange(true)) {
            logf("device slot 133: the graphics library has no texture on a heap (an older d3d12core.dll); a texture at "
                 "an address the page record maps onto the pool is answered as before\n");
        }
    }
    ID3D12Resource* resource = nullptr;
    HRESULT hr = on_memory(static_cast<ID3D12Device*>(self->pc), &rows, reinterpret_cast<void*>(address), state,
                           __uuidof(ID3D12Resource), reinterpret_cast<void**>(&resource));
    (void)device;
    if (hr != 0 || !resource) {
        // A refusal where the page record names none of the texture's pages is said up to 32 times: whether the record
        // names them later than the texture is placed is what those lines show.
        static std::atomic<int> told{0};
        const int n = told.fetch_add(1);
        if (n < 4 || first_for_format("refused in rows", static_cast<unsigned>(rows.Format)) ||
            (road == record_road::Road::kNone && n < 32)) {
            logf("device slot 133: the PC device refused the texture in rows at 0x%llx (%llu x %u, format %d, initial "
                 "layout 0x%x): 0x%lx - a PC texture of its own instead\n",
                 address, static_cast<unsigned long long>(rows.Width), rows.Height, static_cast<int>(rows.Format),
                 layout, static_cast<unsigned long>(hr));
            logf("device slot 133:   the memory it was refused for: %s%s\n", memory_at(address, bytes).c_str(),
                 road == record_road::Road::kNone
                     ? "; the page record names none of its 64 KiB pages"
                     : "; the page record maps its pages onto the pool, but the graphics library has no texture on a heap");
        }
        return S_FALSE;
    }
    Wrap* wrapped = wrap_kind(resource, kResource);
    wrapped->title_address = address;
    wrapped->title_bytes = bytes;
    wrapped->over_image_memory = true;
    placed_textures::note(wrapped);
    *out = wrapped;
    if (measuring()) {
        std::lock_guard<std::mutex> hold(g_in_memory_lock);
        g_in_memory.emplace_back(address, bytes);
    }
    if (lens::on()) {
        lens::in_memory(address, static_cast<unsigned>(rows.Width), rows.Height, static_cast<unsigned>(rows.Format), pixel,
                        static_cast<unsigned>(rows.Width * pixel));
    }
    static std::atomic<int> told{0};
    if (show || told.fetch_add(1) < 8 || first_for_format("lies in the program's memory", static_cast<unsigned>(rows.Format))) {
        logf("device slot 133: the texture at 0x%llx (%llu x %u, format %d) lies in the program's memory, in rows of "
             "%llu bytes, as on the console - what the program writes there is the texture\n",
             address, static_cast<unsigned long long>(rows.Width), rows.Height, static_cast<int>(rows.Format),
             static_cast<unsigned long long>(rows.Width * pixel));
    }
    return 0;
}

unsigned element_bytes(unsigned format);
namespace file_textures {
bool typeless_format(unsigned format);
bool depth_format(unsigned format);
}

// Every plain format of a texture's size that the PC device has for textures (ExCorvus, 2026-12-01: "build it"). The
// Windows console lets a view read a texture in any format of the same size: the program draws its picture of the game
// as 32-bit whole numbers and reads it as colours of light (format 67 on format 42). Windows' library allows a view
// in another format only when that format was named when the texture was made. Typeless, depth and block formats are
// not in such a list (they keep their own rules); a format the PC device does not have for textures is left out. Kept
// per format; with no device, only what is kept is told.
std::mutex g_same_size_lock;
std::map<unsigned, std::vector<DXGI_FORMAT>> g_same_size;

unsigned cast_bytes(unsigned format) {
    if (format == 85 || format == 86 || format == 115) {
        return 2;  // the 16-bit packed colour formats
    }
    return element_bytes(format);
}

std::vector<DXGI_FORMAT> same_size_formats(ID3D12Device* device, unsigned format) {
    std::lock_guard<std::mutex> hold(g_same_size_lock);
    const auto known = g_same_size.find(format);
    if (known != g_same_size.end()) {
        return known->second;
    }
    if (!device) {
        return {};
    }
    std::vector<DXGI_FORMAT> list;
    const unsigned bytes = cast_bytes(format);
    if (bytes && !file_textures::depth_format(format)) {
        for (unsigned f = 1; f <= 132; ++f) {
            if (cast_bytes(f) != bytes || file_textures::typeless_format(f) || file_textures::depth_format(f)) {
                continue;
            }
            D3D12_FEATURE_DATA_FORMAT_SUPPORT support{};
            support.Format = static_cast<DXGI_FORMAT>(f);
            if (SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &support, sizeof(support))) &&
                (support.Support1 & (D3D12_FORMAT_SUPPORT1_TEXTURE2D | D3D12_FORMAT_SUPPORT1_TEXTURE3D))) {
                list.push_back(static_cast<DXGI_FORMAT>(f));
            }
        }
    }
    g_same_size[format] = list;
    if (g_same_size.size() <= 24) {
        std::string named;
        for (DXGI_FORMAT f : list) {
            named += (named.empty() ? "" : " ") + std::to_string(static_cast<unsigned>(f));
        }
        logf("device slot 133: a texture of format %u the PC device makes for the program may be read in %zu format(s) "
             "of its size: %s\n",
             format, list.size(), named.empty() ? "(none besides its own rules)" : named.c_str());
    }
    return list;
}

HRESULT placed_texture(Wrap* self, unsigned long long address, const D3D12_RESOURCE_DESC* desc, unsigned layout,
                       const D3D12_CLEAR_VALUE* clear, void** out, bool show) {
    ID3D12Device13* device = pc_device13(self);
    if (!device) {
        logf("device slot 133: the PC device has no CreateCommittedResource3; a texture at 0x%llx is answered not "
             "implemented\n",
             address);
        return 0x80004001L;
    }
    D3D12_RESOURCE_DESC1 pc_desc{};
    std::memcpy(&pc_desc, desc, sizeof(D3D12_RESOURCE_DESC));
    pc_desc.Alignment = 0;
    pc_desc.Layout = public_texture_layout(static_cast<unsigned>(desc->Layout), "device slot 133");
    pc_desc.Flags = static_cast<D3D12_RESOURCE_FLAGS>(
        public_resource_flags(static_cast<unsigned>(desc->Flags), "device slot 133"));
    // A texture marked both 'depth target' and 'writable by compute' (the program's shadow target: 768 x 768, six
    // slices, 16-bit depth). The Windows console makes one; a PC does not: Direct3D 12 refuses the pair (the PC
    // library at its flag check, 0x80070057), and the graphics driver, asked directly on 2026-11-29, lists no
    // depth format that compute can write. So the texture is made as a depth target, the other mark is left off
    // and remembered on the object, and the states are passed on as the program names them (the PC library turns
    // 'writable by compute' into the same general layout at creation and at every state change). What the program
    // does with the mark shows at the views it asks for: a writable view of such a texture is answered at device
    // slot 19.
    const unsigned depth_and_writable = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL | D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    const bool wanted_writable = (static_cast<unsigned>(pc_desc.Flags) & depth_and_writable) == depth_and_writable;
    if (wanted_writable) {
        pc_desc.Flags = static_cast<D3D12_RESOURCE_FLAGS>(static_cast<unsigned>(pc_desc.Flags) &
                                                          ~static_cast<unsigned>(D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS));
    }
    // A description in one of AMD's block modes lies in the Windows console's arrangement (the texture library lays it
    // so since 2026-11-30, and the archives hold it so), not in the rows this road reads.
    const unsigned console_layout = static_cast<unsigned>(desc->Layout);
    const bool arranged = console_layout > 0x100 && console_layout < 0x120;
    if (arranged) {
        not_in_program_memory(address, pc_desc, "its bytes lie in the Windows console's arrangement, not in rows");
    } else if (texture_in_program_memory(self, device, address, pc_desc, layout, clear, out, show) == 0) {
        return 0;
    }
    D3D12_HEAP_PROPERTIES heap{};
    heap.Type = D3D12_HEAP_TYPE_DEFAULT;
    heap.CreationNodeMask = 1;
    heap.VisibleNodeMask = 1;
    // Every plain format of its size may read it, as on the Windows console (same_size_formats); a depth texture keeps
    // its own rule (its read formats).
    const bool depth = (static_cast<unsigned>(pc_desc.Flags) & D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL) != 0;
    const std::vector<DXGI_FORMAT> castable =
        depth ? std::vector<DXGI_FORMAT>{} : same_size_formats(device, static_cast<unsigned>(pc_desc.Format));
    ID3D12Resource* resource = nullptr;
    const HRESULT hr = device->CreateCommittedResource3(
        &heap, D3D12_HEAP_FLAG_NONE, &pc_desc, static_cast<D3D12_BARRIER_LAYOUT>(layout), clear, nullptr,
        static_cast<UINT32>(castable.size()), castable.empty() ? nullptr : castable.data(), __uuidof(ID3D12Resource),
        reinterpret_cast<void**>(&resource));
    if (hr != 0 || !resource) {
        logf("device slot 133: the PC device refused a texture for 0x%llx (dimension %d, %llu x %u x %u, mips %u, "
             "format %d, samples %u, flags 0x%x, initial layout 0x%x, clear value format %d, %zu other format(s) "
             "named that may read it): 0x%lx\n",
             address, static_cast<int>(desc->Dimension), static_cast<unsigned long long>(desc->Width), desc->Height,
             static_cast<unsigned>(desc->DepthOrArraySize), static_cast<unsigned>(desc->MipLevels),
             static_cast<int>(desc->Format), desc->SampleDesc.Count, static_cast<unsigned>(pc_desc.Flags), layout,
             clear ? static_cast<int>(clear->Format) : -1, castable.size(), static_cast<unsigned long>(hr));
        return hr ? hr : 0x80004005L;
    }
    Wrap* wrapped = wrap_kind(resource, kResource);
    wrapped->title_address = address;
    wrapped->wanted_writable = wanted_writable;
    wrapped->console_layout = console_layout;
    placed_textures::note(wrapped);
    *out = wrapped;
    written_eye::watch(resource, address, pc_desc, layout);
    if (lens::on()) {
        lens::placed(address, desc->Width, desc->Height, static_cast<unsigned>(desc->DepthOrArraySize),
                     static_cast<unsigned>(desc->Format), wanted_writable);
    }
    if (wanted_writable) {
        static std::atomic<int> told{0};
        if (told.fetch_add(1) < 8) {
            logf("device slot 133: the texture at 0x%llx (%llu x %u x %u, format %d) is marked 'depth target' and "
                 "'writable by compute'; a PC has no such texture, so it is made as a depth target and the other mark "
                 "is remembered (first state 0x%x passed on as named)\n",
                 address, static_cast<unsigned long long>(desc->Width), desc->Height,
                 static_cast<unsigned>(desc->DepthOrArraySize), static_cast<int>(desc->Format), layout);
        }
    }
    if (show) {
        logf("device slot 133: a real PC texture stands for the one the image placed at 0x%llx; its pixels are in "
             "the PC device's memory, not at that address\n",
             address);
    }
    return 0;
}

HRESULT __stdcall w_device_slot133(Wrap* self, void* address_arg, const D3D12_RESOURCE_DESC* desc, void* state_arg,
                                   const D3D12_CLEAR_VALUE* clear, const GUID* riid, void** out, void*, void*) {
    const span_asker::Scope asker("device slot 133", _ReturnAddress());
    const unsigned long long address = reinterpret_cast<std::uintptr_t>(address_arg);
    const unsigned state = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(state_arg));
    static std::atomic<int> shown{0};
    const bool show = shown.fetch_add(1) < 8;
    if (out) {
        *out = nullptr;
    }
    if (!desc || !out || !address) {
        logf("device slot 133: address 0x%llx, description 0x%llx, result place 0x%llx - refused\n", address,
             static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(desc)),
             static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(out)));
        return 0x80070057L;
    }
    if (show) {
        logf("device slot 133: a resource at the image's address 0x%llx: dimension %d, width %llu, height %u, "
             "depth %u, mips %u, format %d, flags 0x%x, state 0x%x, clear value 0x%llx, identifier {%08lx-...}\n",
             address, static_cast<int>(desc->Dimension), static_cast<unsigned long long>(desc->Width), desc->Height,
             static_cast<unsigned>(desc->DepthOrArraySize), static_cast<unsigned>(desc->MipLevels),
             static_cast<int>(desc->Format), static_cast<unsigned>(desc->Flags), state,
             static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(clear)),
             riid ? static_cast<unsigned long>(riid->Data1) : 0ul);
    }
    if (desc->Dimension != D3D12_RESOURCE_DIMENSION_BUFFER) {
        return placed_texture(self, address, desc, state, clear, out, show);
    }
    D3D12_RESOURCE_DESC pc_desc = *desc;
    pc_desc.Flags = static_cast<D3D12_RESOURCE_FLAGS>(
        public_resource_flags(static_cast<unsigned>(desc->Flags), "device slot 133"));
    // The PC library marks a heap opened over existing memory as a cross-adapter heap and asks for the matching
    // flag on every resource placed in it.
    pc_desc.Flags = static_cast<D3D12_RESOURCE_FLAGS>(static_cast<unsigned>(pc_desc.Flags) |
                                                      D3D12_RESOURCE_FLAG_ALLOW_CROSS_ADAPTER);
    unsigned long long offset = 0;
    HRESULT hr = 0;
    ID3D12Heap* heap = span_heap(self, address, desc->Width, offset, hr);
    // A PC device places a resource only at a multiple of 64 KiB inside a heap; the image places buffers at any
    // address (measured: a 16-byte buffer at an address ending in 0x6fc0). So the PC buffer starts at the
    // boundary below and is longer by the distance to it.
    const unsigned long long delta = offset & 0xFFFFull;
    offset -= delta;
    pc_desc.Width = desc->Width + delta;
    pc_desc.Alignment = 0;
    if (!heap) {
        logf("device slot 133: the memory at 0x%llx (%llu bytes) could not be opened as a heap on the PC device "
             "(0x%lx) - answered that failure\n",
             address, static_cast<unsigned long long>(desc->Width), static_cast<unsigned long>(hr));
        return hr;
    }
    // The number 0xffffffff is the public "undefined layout" value of the newer resource calls (see slot 127); a
    // buffer has no layout, and a PC buffer made with this older call starts in the common state.
    const D3D12_RESOURCE_STATES pc_state =
        state == 0xFFFFFFFFu ? D3D12_RESOURCE_STATE_COMMON : static_cast<D3D12_RESOURCE_STATES>(state);
    ID3D12Resource* resource = nullptr;
    hr = static_cast<ID3D12Device*>(self->pc)->CreatePlacedResource(heap, offset, &pc_desc, pc_state, clear,
                                                                    __uuidof(ID3D12Resource),
                                                                    reinterpret_cast<void**>(&resource));
    if (hr != 0 || !resource) {
        logf("device slot 133: the PC device refused the buffer placed at 0x%llx (0x%lx): width %llu, alignment "
             "0x%llx, format %d, layout %d, flags 0x%x (as given 0x%x), state 0x%x, offset 0x%llx in the opened "
             "memory\n",
             address, static_cast<unsigned long>(hr), static_cast<unsigned long long>(desc->Width),
             static_cast<unsigned long long>(desc->Alignment), static_cast<int>(desc->Format),
             static_cast<int>(desc->Layout), static_cast<unsigned>(pc_desc.Flags),
             static_cast<unsigned>(desc->Flags), state, offset);
        return hr ? hr : 0x80004005L;
    }
    Wrap* wrapped = wrap_kind(resource, kResource);
    wrapped->title_address = address;
    wrapped->title_bytes = desc->Width;
    wrapped->over_image_memory = true;
    wrapped->placed_delta = delta;
    *out = wrapped;
    if (show) {
        logf("device slot 133: a PC buffer of %llu bytes now lies over the image's memory at 0x%llx (no copy; it "
             "starts 0x%llx bytes earlier, on a 64 KiB boundary)\n",
             static_cast<unsigned long long>(desc->Width), address, delta);
    }
    return 0;
}

// ---- device slot 70: a shader view of the image's own memory ------------------------------------------------
//
// Slot 70 is (device, block A, block B, destination). That shape, that block A's type code 1 at +0x00 is a buffer
// with its size in bytes at +0x10, that block B's first 0x28 bytes are the public D3D12_SHADER_RESOURCE_VIEW_DESC and
// that +0x28 is the resource's GPU address came from the old map and from their use in runs (FINDINGS 2026-11-26; the
// compiler measured the public description's own layout there, not that block B is it); not read again, and no
// script in measure/ repeats them. Measured since: every view is asked from one place in the program (the call
// returns to image+0x4ecc821; FINDINGS 2026-11-29 "file textures answered on the PC's card", 2026-11-30 "who asks
// for the two small pieces"), and the program takes GetDesc's answer as the texture's description for a view
// (fn 0x501f530, through fn 0x4ecc800; FINDINGS 2026-11-30 "a texture the program places lies in its memory"). On
// the console the view names its memory by address, not by a resource object.
//
// The PC answer for a buffer: the memory at that address is opened on the PC device as it is (as for slot 133,
// nothing copied), a PC buffer is placed over it, and the view is made on that buffer with the image's own public
// description. A PC buffer starts on a 64 KiB boundary, so the first element is counted from that boundary. The
// PC buffers made here are kept until the process ends, one per address and size. Texture views are not answered
// yet: the console lays texture memory out its own way.
struct ViewBuffer {
    unsigned long long address;
    unsigned long long bytes;
    ID3D12Resource* resource;
    unsigned long long delta;
};
SRWLOCK g_view_buffers_lock = SRWLOCK_INIT;
std::vector<ViewBuffer> g_view_buffers;

// Bytes per element of a buffer view in the public DXGI numbering; 0 where it is not a plain element format.
unsigned element_bytes(unsigned format) {
    if (format >= 2 && format <= 4) return 16;
    if (format >= 6 && format <= 8) return 12;
    if (format >= 9 && format <= 22) return 8;
    if (format >= 23 && format <= 47) return 4;
    if (format >= 48 && format <= 59) return 2;
    if (format >= 60 && format <= 65) return 1;
    if (format == 67) return 4;                  // three 9-bit numbers and a shared exponent in one word
    if (format >= 87 && format <= 93) return 4;  // the blue-first 8-bit and 10-bit forms
    return 0;
}

ID3D12Resource* view_buffer(Wrap* device, unsigned long long address, unsigned long long bytes,
                            unsigned long long& delta, HRESULT& hr) {
    hr = 0;
    {
        // Bytes in a buffer whose card address the weave answered itself (resource slot 11): that buffer is the PC
        // buffer, and the distance into it is the distance. Asked first, for every caller: the index and vertex
        // buffers (list slots 47, 48), the buffer views (device slot 70) and pc_address_of.
        unsigned long long into = 0;
        if (const Wrap* owner = card_addresses::owner_of(address, bytes, into)) {
            delta = into;
            return static_cast<ID3D12Resource*>(owner->pc);
        }
    }
    {
        // Bytes named in the view for the graphics side only are kept by the pool's own address for them, so that a
        // buffer made here lies on the pool pages the record names now, not on the ones it named for an earlier view.
        unsigned long long pool_address = 0;
        const char* why = nullptr;
        const record_road::Road road = record_road::place(address, bytes, pool_address, why);
        record_road::say(address, bytes, pool_address, road, why);
        if (road == record_road::Road::kRefused) {
            hr = 0x80070057L;  // E_INVALIDARG
            return nullptr;
        }
        if (road == record_road::Road::kOnPool) {
            address = pool_address;
        }
    }
    AcquireSRWLockShared(&g_view_buffers_lock);
    for (const ViewBuffer& b : g_view_buffers) {
        if (b.address == address && b.bytes == bytes) {
            delta = b.delta;
            ReleaseSRWLockShared(&g_view_buffers_lock);
            return b.resource;
        }
    }
    ReleaseSRWLockShared(&g_view_buffers_lock);
    unsigned long long offset = 0;
    ID3D12Heap* heap = span_heap(device, address, bytes, offset, hr);
    if (!heap) {
        return nullptr;
    }
    delta = offset & 0xFFFFull;
    offset -= delta;
    D3D12_RESOURCE_DESC desc{};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = bytes + delta;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_CROSS_ADAPTER;  // the PC library asks for it in an opened heap
    ID3D12Resource* resource = nullptr;
    hr = static_cast<ID3D12Device*>(device->pc)->CreatePlacedResource(heap, offset, &desc,
                                                                      D3D12_RESOURCE_STATE_COMMON, nullptr,
                                                                      __uuidof(ID3D12Resource),
                                                                      reinterpret_cast<void**>(&resource));
    if (hr != 0 || !resource) {
        hr = hr ? hr : 0x80004005L;
        return nullptr;
    }
    AcquireSRWLockExclusive(&g_view_buffers_lock);
    g_view_buffers.push_back(ViewBuffer{address, bytes, resource, delta});
    ReleaseSRWLockExclusive(&g_view_buffers_lock);
    return resource;
}

// The texture arrangement proof (measuring run with WHIWHI_TEXTURE_PROOF=<file>; docs/BUILD-AND-RUN.md). Nearly all
// archive textures carry layout number 0x105 (FINDINGS.md 2026-11-28), and AMD's public address library numbers its
// arrangements so that 0x105 would be 0x100 plus its mode 5. To prove or refute that, a few such textures (two-
// dimensional, one slice, block-compressed, 256 to 2048 pixels) are noted when their view is asked for; a thread of
// its own waits until the program has filled them and sends their bytes, as they lie, through a pipe to the helper
// texture_proof.exe, which asks AMD's library and shows the result. Memory to memory: nothing is written to disk
// here, and the program is answered exactly as without the proof.
namespace texture_proof {

const std::string& path() {
    static const std::string value = [] {
        char text[MAX_PATH] = {};
        const DWORD n = GetEnvironmentVariableA("WHIWHI_TEXTURE_PROOF", text, MAX_PATH);
        return n > 0 && n < MAX_PATH ? std::string(text) : std::string();
    }();
    return value;
}

struct Candidate {
    unsigned long long address = 0;
    unsigned width = 0, height = 0, levels = 0, format = 0, mode = 0;
    int tries = 0;
    bool done = false;
};

std::mutex lock;
std::vector<Candidate> candidates;
HANDLE pipe = nullptr;
bool watching = false;
// Two threads send to the helper (the proof's watcher and the lens), never a thread of the program: one lock around
// each whole message, and one place that starts the helper.
std::mutex pipe_lock;
bool helper_asked = false, helper_there = false;
bool start_helper();
bool ensure_helper() {
    std::lock_guard<std::mutex> hold(pipe_lock);
    if (!helper_asked) {
        helper_asked = true;
        helper_there = start_helper();
    }
    return helper_there;
}

bool block_compressed(unsigned format, unsigned& block_bytes, bool& decoded) {
    decoded = format >= 70 && format <= 84;
    block_bytes = ((format >= 70 && format <= 72) || (format >= 79 && format <= 81)) ? 8 : 16;
    return decoded || (format >= 94 && format <= 99);
}

bool start_helper() {
    HMODULE self = nullptr;
    wchar_t helper[MAX_PATH] = {};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(&start_helper), &self) ||
        !GetModuleFileNameW(self, helper, MAX_PATH)) {
        return false;
    }
    std::wstring file = helper;
    file = file.substr(0, file.find_last_of(L"\\/") + 1) + L"texture_proof.exe";
    // The helper's numbers go to the file the measuring run names; without one (the lens's eye on what the program's
    // shaders write, in the port), beside the weave's other notes on this PC.
    std::string numbers = path();
    if (numbers.empty()) {
        char base[MAX_PATH] = {};
        const DWORD n = GetEnvironmentVariableA("LOCALAPPDATA", base, MAX_PATH);
        if (n && n < MAX_PATH) {
            numbers = std::string(base) + "\\whiwhi\\lens-numbers-" + std::to_string(GetCurrentProcessId()) + ".txt";
        }
    }
    const std::wstring target(numbers.begin(), numbers.end());
    std::wstring command = L"\"" + file + L"\" \"" + target + L"\"";
    SECURITY_ATTRIBUTES inherit{sizeof(inherit), nullptr, TRUE};
    HANDLE read_end = nullptr;
    if (!CreatePipe(&read_end, &pipe, &inherit, 1 << 20)) {
        return false;
    }
    SetHandleInformation(pipe, HANDLE_FLAG_INHERIT, 0);
    SIZE_T size = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
    std::vector<std::uint8_t> list(size);
    auto* attributes = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(list.data());
    InitializeProcThreadAttributeList(attributes, 1, 0, &size);
    UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, &read_end, sizeof(read_end), nullptr,
                              nullptr);
    STARTUPINFOEXW info{};
    info.StartupInfo.cb = sizeof(info);
    info.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    info.StartupInfo.hStdInput = read_end;
    info.lpAttributeList = attributes;
    PROCESS_INFORMATION process{};
    const BOOL made = CreateProcessW(file.c_str(), &command[0], nullptr, nullptr, TRUE,
                                     CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT, nullptr, nullptr,
                                     &info.StartupInfo, &process);
    DeleteProcThreadAttributeList(attributes);
    CloseHandle(read_end);
    if (!made) {
        logf("[texture proof] the helper %ls could not be started (error %lu)\n", file.c_str(), GetLastError());
        return false;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    logf("[texture proof] helper started (process %lu), numbers in %s\n", process.dwProcessId, numbers.c_str());
    return true;
}

bool guarded_copy(void* to, const void* from, std::size_t bytes) {
    __try {
        std::memcpy(to, from, bytes);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
    return true;
}

// How many bytes from `address` on are committed and readable, up to `want`.
std::size_t readable(unsigned long long address, std::size_t want) {
    std::size_t have = 0;
    while (have < want) {
        MEMORY_BASIC_INFORMATION info{};
        if (!VirtualQuery(reinterpret_cast<const void*>(address + have), &info, sizeof(info)) ||
            info.State != MEM_COMMIT || (info.Protect & (PAGE_NOACCESS | PAGE_GUARD)) || !info.Protect) {
            break;
        }
        const auto end = reinterpret_cast<unsigned long long>(info.BaseAddress) + info.RegionSize;
        have = static_cast<std::size_t>(end - address);
    }
    return have < want ? have : want;
}

// The bytes behind `address` by the program's own page record (queue slot 31; old map, not re-read): the
// address lies in the view the CPU never has memory in, each of its 64 KiB pages shows the pool page the program
// named, and the pool is one committed range (device slot 74). Reads page after page until a page the record does
// not name; `named` counts the pages it names, `in_a_row` says whether their pool pages follow each other.
std::size_t through_page_record(unsigned long long address, std::size_t want, std::vector<std::uint8_t>& bytes,
                                unsigned& named, bool& in_a_row) {
    named = 0;
    in_a_row = true;
    bytes.clear();
    const auto pool = reinterpret_cast<std::uintptr_t>(g_pool_address);
    if (!pool) {
        return 0;
    }
    bytes.resize(want);
    std::size_t have = 0;
    unsigned before = 0;
    while (have < want) {
        const unsigned long long at = address + have;
        unsigned pool_page = 0;
        if (!whiwhi_d3d12_view_page(at, &pool_page)) {
            break;
        }
        const std::size_t in_page = static_cast<std::size_t>(at & 0xFFFF);
        const std::size_t take = (std::min)(want - have, static_cast<std::size_t>(0x10000) - in_page);
        const unsigned long long offset = (static_cast<unsigned long long>(pool_page) << 16) + in_page;
        if (offset + take > g_pool_bytes ||
            !guarded_copy(bytes.data() + have, reinterpret_cast<const void*>(pool + offset), take)) {
            break;
        }
        in_a_row = in_a_row && (!named || pool_page == before + 1);
        before = pool_page;
        ++named;
        have += take;
    }
    bytes.resize(have);
    return have;
}

void watcher() {
    if (!ensure_helper()) {
        return;
    }
    unsigned sent = 0;
    // The first looks come at once and close together: in run 2026-11-29 00:16 the views of these textures were
    // asked for less than a second before the run ended, and a first look after half a second came too late.
    for (int round = 0; round < 600; ++round) {  // about two minutes at most
        if (round) {
            Sleep(round < 150 ? 20 : 250);
        }
        std::vector<Candidate> now;
        {
            std::lock_guard<std::mutex> hold(lock);
            now = candidates;
        }
        for (std::size_t i = 0; i < now.size(); ++i) {
            Candidate& c = now[i];
            if (c.done) {
                continue;
            }
            unsigned block_bytes = 0;
            bool decoded = false;
            block_compressed(c.format, block_bytes, decoded);
            const std::size_t level0 = static_cast<std::size_t>((c.width + 3) / 4) * ((c.height + 3) / 4) * block_bytes;
            // The whole texture with its smaller levels is somewhat larger than its largest level; twice that and a
            // margin is asked for, the helper says when it was not enough.
            const std::size_t want = level0 * 2 + (256u << 10);
            // First by the program's page record; only when the record names nothing for the address, at the address
            // itself (run 2026-11-29 00:22: reserved there, no memory).
            std::vector<std::uint8_t> bytes;
            unsigned named = 0;
            bool in_a_row = true;
            std::size_t have = through_page_record(c.address, want, bytes, named, in_a_row);
            const bool by_record = named > 0;
            bool read = by_record && have >= level0;
            if (!by_record) {
                have = readable(c.address, want);
                bytes.assign(have, 0);
                read = have >= level0 && guarded_copy(bytes.data(), reinterpret_cast<const void*>(c.address), have);
            }
            std::size_t not_zero = 0;
            if (read) {
                for (std::uint8_t b : bytes) {
                    not_zero += b != 0;
                }
            }
            if (!read || not_zero < level0 / 8) {
                if (++c.tries == 1) {
                    // What Windows says about the address, as given (state 0x1000 committed, 0x2000 reserved,
                    // 0x10000 free).
                    MEMORY_BASIC_INFORMATION info{};
                    const SIZE_T asked = VirtualQuery(reinterpret_cast<const void*>(c.address), &info, sizeof(info));
                    logf("[texture proof] candidate %zu (%u x %u, format %u) at the first look: %s (%zu of %zu bytes "
                         "not zero); Windows about its address: %s, state 0x%lx, protection 0x%lx, type 0x%lx, region "
                         "of 0x%llx bytes, %s a 64 KiB boundary\n",
                         i + 1, c.width, c.height, c.format, read ? "nearly all zero" : "its memory cannot be read",
                         not_zero, have, asked ? "known" : "not known", info.State, info.Protect, info.Type,
                         static_cast<unsigned long long>(info.RegionSize), (c.address & 0xFFFF) ? "not on" : "on");
                    logf("[texture proof] candidate %zu: the program's page record names %u page(s) from its address "
                         "on (%zu bytes of the %zu looked for%s)\n",
                         i + 1, named, by_record ? have : static_cast<std::size_t>(0), want,
                         named > 1 ? (in_a_row ? ", their pool pages follow each other" : ", their pool pages do not "
                                                                                          "follow each other")
                                   : "");
                }
                if (c.tries >= 230) {
                    c.done = true;
                    logf("[texture proof] candidate %zu (%u x %u, format %u): %s after 20 s - not sent\n", i + 1,
                         c.width, c.height, c.format, read ? "still nearly all zero" : "its memory cannot be read");
                }
            } else {
                struct {
                    std::uint32_t magic, width, height, levels, format, layout_number, slices, bytes;
                    std::uint64_t address;
                } header = {0x31505457u, c.width, c.height, c.levels, c.format, c.mode, 1,
                            static_cast<std::uint32_t>(bytes.size()), c.address};
                DWORD written = 0;
                bool gone = false;
                {
                    std::lock_guard<std::mutex> one_message(pipe_lock);
                    gone = !WriteFile(pipe, &header, sizeof(header), &written, nullptr) ||
                           !WriteFile(pipe, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr);
                }
                if (gone) {
                    logf("[texture proof] the pipe to the helper closed (error %lu)\n", GetLastError());
                    return;
                }
                c.done = true;
                ++sent;
                logf("[texture proof] texture %u sent: %u x %u, %u level(s), format %u, layout number 0x%x; %zu bytes "
                     "as they lie, %zu not zero; read %s\n",
                     sent, c.width, c.height, c.levels, c.format, c.mode, bytes.size(), not_zero,
                     by_record ? (in_a_row ? "by the program's page record (pool pages follow each other)"
                                           : "by the program's page record (pool pages do not follow each other)")
                               : "at the address itself");
            }
            std::lock_guard<std::mutex> hold(lock);
            candidates[i].tries = c.tries;
            candidates[i].done = c.done;
        }
    }
}

// From device slot 70, measuring run.
void note(unsigned type, unsigned long long width, unsigned height, unsigned depth, unsigned levels, unsigned format,
          unsigned mode, unsigned long long address) {
    if (path().empty() || type != 3 || depth != 1 || mode != 0x105 || !address || (address & 0xFFF) || width < 256 ||
        width > 2048 || height < 256 || height > 2048 || !levels || levels > 16) {
        return;
    }
    unsigned block_bytes = 0;
    bool decoded = false;
    if (!block_compressed(format, block_bytes, decoded)) {
        return;
    }
    std::lock_guard<std::mutex> hold(lock);
    unsigned not_decoded = 0;
    for (const Candidate& c : candidates) {
        if (c.width == width && c.height == height && c.format == format) {
            return;  // one of each kind
        }
        bool d = false;
        unsigned b = 0;
        block_compressed(c.format, b, d);
        not_decoded += !d;
    }
    if (candidates.size() >= 4 || (!decoded && not_decoded >= 1)) {
        return;
    }
    Candidate c;
    c.address = address;
    c.width = static_cast<unsigned>(width);
    c.height = height;
    c.levels = levels;
    c.format = format;
    c.mode = mode;
    candidates.push_back(c);
    if (!watching) {
        watching = true;
        std::thread(watcher).detach();
    }
}

}  // namespace texture_proof

// The lens (ExCorvus, 2026-11-29: "what this texture proof is only a decoder - i think it reveals what these idiots
// lie about"). In a measuring run with the texture proof on (WHIWHI_MEASURE=1 and WHIWHI_TEXTURE_PROOF=<file>), every
// picture the weave has in rows is also sent to the proof's helper window and shown as a tile with a line saying what
// it is: an archive texture after AMD's rule, a texture the program made itself, the bytes the program writes into a
// texture that lies in its own memory. What a thing looks like tells what it is, whatever its description says; what
// is on the screen only the person in front of it can say.
// It only looks. A copy of rows the weave already has, taken after the PC texture was made from them (never the
// rows themselves), limited in number and size before it is taken; program memory is read only after Windows said
// it can be read (a failed read would be written into the log as a fault). One thread of its own sends; no thread
// of the program waits for the helper. Nothing reaches the graphics card, no answer of the weave changes, nothing
// of the program is written to disk.
namespace lens {

bool on() {
    static const bool value = measuring() && !texture_proof::path().empty();
    return value;
}

struct Item {
    std::string who;
    unsigned width = 0, height = 0, format = 0, element_bytes = 0, row_bytes = 0;
    unsigned long long address = 0;
    std::vector<std::uint8_t> bytes;
};

struct Watched {
    unsigned long long address = 0, width = 0;
    unsigned height = 0, slices = 1, format = 0, element_bytes = 0, row_bytes = 0;
    bool in_memory = false;  // the texture itself lies there (rows); else: the card holds it, the address is only named
    bool both_marks = false;
    std::uint64_t print = 0;
    int looks = 0, sent = 0;
};

std::mutex g_lock;
std::deque<Item> g_items;
std::size_t g_waiting = 0;
std::vector<Watched> g_watched;
bool g_running = false;
std::atomic<bool> g_gone{false};
std::atomic<unsigned long long> g_taken{0}, g_sent{0}, g_left_out{0};

const std::size_t kMostWaiting = 96u << 20, kMostOne = 24u << 20;
const unsigned long long kMostPictures = 400;

bool send(const Item& item) {
    if (!texture_proof::ensure_helper()) {
        return false;
    }
    struct {
        std::uint32_t magic, width, height, format, row_bytes, caption_bytes, element_bytes, bytes;
        std::uint64_t address;
    } header = {0x314C5457u,  // 'WTL1'
                item.width,
                item.height,
                item.format,
                item.row_bytes,
                static_cast<std::uint32_t>(item.who.size()),
                item.element_bytes,
                static_cast<std::uint32_t>(item.who.size() + item.bytes.size()),
                item.address};
    DWORD written = 0;
    std::lock_guard<std::mutex> one_message(texture_proof::pipe_lock);
    return WriteFile(texture_proof::pipe, &header, sizeof(header), &written, nullptr) &&
           WriteFile(texture_proof::pipe, item.who.data(), static_cast<DWORD>(item.who.size()), &written, nullptr) &&
           WriteFile(texture_proof::pipe, item.bytes.data(), static_cast<DWORD>(item.bytes.size()), &written, nullptr);
}

// Once a second: the textures the lens was told about. One that lies in the program's memory is read (after Windows
// said it can be) and sent when its bytes are not what was sent before, three times at most. For one the card holds,
// what is at the address the program chose is said once in the log, and shown when there are bytes.
void look(std::vector<Item>& out) {
    std::vector<Watched> now;
    {
        std::lock_guard<std::mutex> hold(g_lock);
        now = g_watched;
    }
    for (std::size_t i = 0; i < now.size(); ++i) {
        Watched& w = now[i];
        if (w.sent >= 3 || (!w.in_memory && w.looks >= 1) || !w.height) {
            continue;
        }
        // The first slice in rows; nothing to read when the weave does not know the format's element size.
        const std::size_t want = !w.element_bytes || !w.row_bytes
                                     ? 0
                                     : static_cast<std::size_t>(w.height - 1) * w.row_bytes +
                                           static_cast<std::size_t>(w.width) * w.element_bytes;
        ++w.looks;
        unsigned pool_page = 0;
        const bool by_record = whiwhi_d3d12_view_page(w.address, &pool_page);
        const std::size_t have = !want || by_record || want > kMostOne ? 0 : texture_proof::readable(w.address, want);
        if (!w.in_memory) {
            MEMORY_BASIC_INFORMATION info{};
            const SIZE_T asked = VirtualQuery(reinterpret_cast<const void*>(w.address), &info, sizeof(info));
            logf("[lens] %.1f s: the address 0x%llx the image chose for a texture the card holds (%llu x %u x %u, format "
                 "%u%s): Windows about it: %s, state 0x%lx, protection 0x%lx; the image's page record %s; %s\n",
                 flow::run_seconds(), w.address, w.width, w.height, w.slices, w.format,
                 w.both_marks ? ", marked depth target and writable" : "", asked ? "known" : "not known", info.State,
                 info.Protect, by_record ? "names a pool page there" : "names nothing there",
                 want && have == want ? "its first slice can be read there as bytes" : "no bytes to read there");
        }
        if (want && have == want) {
            Item item;
            item.bytes.resize(want);
            if (texture_proof::guarded_copy(item.bytes.data(), reinterpret_cast<const void*>(w.address), want)) {
                std::uint64_t print = 1469598103934665603ull;
                for (std::uint8_t b : item.bytes) {
                    print = (print ^ b) * 1099511628211ull;
                }
                if (!w.sent || print != w.print) {
                    char who[200];
                    if (w.in_memory) {
                        std::snprintf(who, sizeof(who), "the image writes here, in its own memory (look %d, %.1f s)", w.looks,
                                      flow::run_seconds());
                    } else {
                        std::snprintf(who, sizeof(who), "bytes at the address of a texture the card holds%s, as they lie",
                                      w.both_marks ? " (depth + writable)" : "");
                    }
                    item.who = who;
                    item.width = static_cast<unsigned>(w.width);
                    item.height = w.height;
                    item.format = w.format;
                    item.element_bytes = w.element_bytes;
                    item.row_bytes = w.row_bytes;
                    item.address = w.address;
                    out.push_back(std::move(item));
                    w.print = print;
                    ++w.sent;
                }
            }
        }
        std::lock_guard<std::mutex> hold(g_lock);
        g_watched[i].looks = w.looks;
        g_watched[i].sent = w.sent;
        g_watched[i].print = w.print;
    }
}

void sender() {
    for (unsigned round = 0;; ++round) {
        Sleep(100);
        std::vector<Item> items;
        if (round % 10 == 5) {
            look(items);
        }
        {
            std::lock_guard<std::mutex> hold(g_lock);
            while (!g_items.empty()) {
                items.push_back(std::move(g_items.front()));
                g_items.pop_front();
            }
            g_waiting = 0;
        }
        for (const Item& item : items) {
            if (!send(item)) {
                g_gone = true;
                logf("[lens] the helper's window is gone; %llu picture(s) were sent, the lens stops looking\n", g_sent.load());
                return;
            }
            const unsigned long long sent = ++g_sent;
            if (sent >= 16 && (sent & (sent - 1)) == 0) {
                logf("[lens] %.1f s: %llu picture(s) sent to the helper's window so far, %llu left out (too many or too "
                     "large)\n",
                     flow::run_seconds(), sent, g_left_out.load());
            }
        }
    }
}

void start_locked() {
    if (!g_running) {
        g_running = true;
        std::thread(sender).detach();
    }
}

void rows(const char* who, unsigned width, unsigned height, unsigned format, unsigned element_bytes, unsigned row_bytes,
          const void* bytes, std::size_t count, unsigned long long address) {
    if (!on() || g_gone || !bytes || !count) {
        return;
    }
    std::lock_guard<std::mutex> hold(g_lock);
    if (count > kMostOne || g_waiting + count > kMostWaiting || g_taken >= kMostPictures) {
        ++g_left_out;
        return;
    }
    ++g_taken;
    Item item;
    item.who = who;
    item.width = width;
    item.height = height;
    item.format = format;
    item.element_bytes = element_bytes;
    item.row_bytes = row_bytes;
    item.address = address;
    item.bytes.assign(static_cast<const std::uint8_t*>(bytes), static_cast<const std::uint8_t*>(bytes) + count);
    g_waiting += count;
    g_items.push_back(std::move(item));
    start_locked();
}

void watch(const Watched& w) {
    if (!on() || g_gone) {
        return;
    }
    std::lock_guard<std::mutex> hold(g_lock);
    if (g_watched.size() >= 96) {
        return;
    }
    for (const Watched& known : g_watched) {
        if (known.address == w.address && known.width == w.width && known.height == w.height &&
            known.slices == w.slices && known.format == w.format) {
            return;
        }
    }
    g_watched.push_back(w);
    start_locked();
}

void in_memory(unsigned long long address, unsigned width, unsigned height, unsigned format, unsigned element_bytes,
               unsigned row_bytes) {
    Watched w;
    w.address = address;
    w.width = width;
    w.height = height;
    w.format = format;
    w.element_bytes = element_bytes;
    w.row_bytes = row_bytes;
    w.in_memory = true;
    watch(w);
}

void placed(unsigned long long address, unsigned long long width, unsigned height, unsigned slices, unsigned format,
            bool both_marks) {
    Watched w;
    w.address = address;
    w.width = width;
    w.height = height;
    w.slices = slices;
    w.format = format;
    w.element_bytes = row_texture_pixel_bytes(static_cast<DXGI_FORMAT>(format));
    w.row_bytes = static_cast<unsigned>(width) * w.element_bytes;
    w.both_marks = both_marks;
    watch(w);
}

}  // namespace lens

void* xg_function(const char* name);  // a function of the weave's texture layout library, defined further down

// The answer for a view of a texture the image keeps in its own memory in the console's arrangement (device slot
// 70 with a texture description; ExCorvus, 2026-11-29: "let's weave it as it expects"). Measured (FINDINGS
// 2026-11-29, "the first textures"): the address the image names lies in its graphics-only view, the bytes are in
// its page pool where its own page record (queue slot 31) says, and they are arranged by the layout number in the
// description - 0x100 + the swizzle mode of AMD's public address library. On the console the graphics chip reads
// them where they lie. A PC graphics card takes a texture in rows, so the same answer in the PC's language is:
// the bytes found by the page record, each level put into rows by AMD's rule (whiwhi_addr.dll, built on the PC by
// scripts\setup_addrlib.ps1), a PC texture of the same description filled with those rows, and the view the image
// described written at the descriptor it named. For two-dimensional textures in any of AMD's block modes: 0x105 was
// proven by the picture (2026-11-29); since 2026-11-30 the other modes take the same rule, among them 0x10a, the
// textures the program streams in 64 KiB tiles; since 2026-12-01 stacks of them (a cube's six faces are six slices)
// and volumes too, each slice or each layer of a volume's depth by the same rule (the address library's own check
// holds for both). Everything else is refused by its name and counted, and stays unanswered as before.
// What is not the same as on the console: the texture's bytes exist a second time, in rows, on the PC's card; what
// the image writes into them later is copied there again, once a second (the follow, since 2026-12-01).
// Nothing is let go in this first form; pages the image takes away under a texture made here are counted.
namespace file_textures {

bool on() {
    static const bool value = [] {
        char text[8] = {};
        return !(GetEnvironmentVariableA("WHIWHI_FILE_TEXTURES", text, sizeof(text)) > 0 && text[0] == '0');
    }();
    return value;
}

struct Made {
    ID3D12Resource* pc = nullptr;
    unsigned long long bytes = 0;
};

std::mutex g_lock;  // one texture is made at a time
std::map<std::string, Made> g_made;
std::map<std::string, unsigned long long> g_reasons;
unsigned long long g_asked = 0, g_answered = 0, g_taken_again = 0, g_row_bytes = 0;
unsigned long long g_own_answered = 0, g_own_made = 0, g_own_zero = 0;  // textures the image made itself
unsigned long long g_volumes_answered = 0, g_stacks_answered = 0;       // views of archive volumes, stacks and cubes
unsigned long long g_null_views = 0;                                     // views of no texture: Windows' null view
// Views by address of a texture the program placed there (placed_textures): named, not fitting, and asked at an
// address that also lies behind a page record (answered from the page record as before).
unsigned long long g_placed_named = 0, g_placed_not_fitting = 0, g_placed_on_page = 0;
long long g_read_ticks = 0, g_rows_ticks = 0, g_card_ticks = 0;
std::mutex g_pages_lock;  // a leaf lock: nothing else is taken while it is held
std::unordered_set<unsigned long long> g_pages_under;
std::atomic<unsigned long long> g_pages_taken_away{0}, g_pages_shown_again{0};

WhiwhiAddrLayoutFn g_layout = nullptr;
WhiwhiAddrRowsFn g_rows = nullptr;

bool address_library() {
    static const bool there = [] {
        HMODULE self = nullptr;
        wchar_t file[MAX_PATH] = {};
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                reinterpret_cast<LPCWSTR>(&address_library), &self) ||
            !GetModuleFileNameW(self, file, MAX_PATH)) {
            return false;
        }
        std::wstring path = file;
        path = path.substr(0, path.find_last_of(L"\\/") + 1) + L"whiwhi_addr.dll";
        const HMODULE library = LoadLibraryExW(path.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        if (!library) {
            return false;
        }
        g_layout = reinterpret_cast<WhiwhiAddrLayoutFn>(GetProcAddress(library, "whiwhi_addr_layout"));
        g_rows = reinterpret_cast<WhiwhiAddrRowsFn>(GetProcAddress(library, "whiwhi_addr_rows"));
        return g_layout && g_rows;
    }();
    return there;
}

// The format family a texture is made in, so that the view may name any member of it (the image's description
// and its view do not always name the same one, e.g. the plain and the sRGB form).
unsigned family_of(unsigned format) {
    if (format >= 70 && format <= 84) {
        return 70 + ((format - 70) / 3) * 3;
    }
    if (format >= 94 && format <= 99) {
        return 94 + ((format - 94) / 3) * 3;
    }
    if (format >= 27 && format <= 32) {
        return 27;
    }
    if (format == 87 || format == 90 || format == 91) {
        return 90;
    }
    return format;
}

long long ticks() {
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    return now.QuadPart;
}

double seconds(long long t) {
    static const double per = [] {
        LARGE_INTEGER f{};
        QueryPerformanceFrequency(&f);
        return 1.0 / static_cast<double>(f.QuadPart);
    }();
    return static_cast<double>(t) * per;
}

// The weave's own way to the PC's graphics card for filling a texture: a queue, one list, a fence. Each filling
// is waited for before the call returns, so a draw of the image can only come after it.
struct Card {
    ID3D12CommandQueue* queue = nullptr;
    ID3D12CommandAllocator* allocator = nullptr;
    ID3D12GraphicsCommandList* list = nullptr;
    ID3D12Fence* fence = nullptr;
    HANDLE reached = nullptr;
    unsigned long long value = 0;
    bool tried = false, ready = false;
};
Card g_card;

bool card_ready(ID3D12Device* device) {
    Card& c = g_card;
    if (c.tried) {
        return c.ready;
    }
    c.tried = true;
    D3D12_COMMAND_QUEUE_DESC description{};
    description.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    HRESULT hr = device->CreateCommandQueue(&description, IID_PPV_ARGS(&c.queue));
    if (hr == 0) {
        hr = device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&c.allocator));
    }
    if (hr == 0) {
        hr = device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, c.allocator, nullptr, IID_PPV_ARGS(&c.list));
    }
    if (hr == 0) {
        c.list->Close();
        hr = device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&c.fence));
    }
    c.reached = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    c.ready = hr == 0 && c.reached;
    if (!c.ready) {
        logf("[file textures] the PC device made no queue and list for filling textures (0x%lx)\n",
             static_cast<unsigned long>(hr));
    }
    return c.ready;
}

void page_taken_away(unsigned long long view_page) {
    std::lock_guard<std::mutex> hold(g_pages_lock);
    if (g_pages_under.count(view_page)) {
        ++g_pages_taken_away;
    }
}

void page_shown(unsigned long long view_page) {
    std::lock_guard<std::mutex> hold(g_pages_lock);
    if (g_pages_under.count(view_page)) {
        ++g_pages_shown_again;
    }
}

void picture(const char* why) {  // g_lock held
    logf("[file textures] %s: %llu texture view(s) asked, %llu answered (%llu PC texture(s) made, %llu taken again), "
         "%llu bytes in rows on the PC's card; finding the bytes %.3f s, putting them into rows %.3f s, the PC's card "
         "%.3f s; pages the image took away under a texture made here %llu, pages shown anew under one %llu; of the "
         "answered, %llu were views of textures the image made itself (%llu PC texture(s), %llu of them all zero when "
         "asked); %llu named the texture the program placed at their address (%llu at such an address did not fit "
         "it; %llu at such an address that also lies behind a page record, answered from the page record); %llu were "
         "views of volumes from the archives and %llu of stacks or cubes from the archives; %llu named no texture "
         "(Windows' null view)\n",
         why, g_asked, g_answered, static_cast<unsigned long long>(g_made.size()), g_taken_again, g_row_bytes,
         seconds(g_read_ticks), seconds(g_rows_ticks), seconds(g_card_ticks), g_pages_taken_away.load(),
         g_pages_shown_again.load(), g_own_answered, g_own_made, g_own_zero, g_placed_named, g_placed_not_fitting,
         g_placed_on_page, g_volumes_answered, g_stacks_answered, g_null_views);
    for (const auto& reason : g_reasons) {
        logf("[file textures]   not answered, %llu time(s): %s\n", reason.second, reason.first.c_str());
    }
}

bool refuse(const char* format, ...) {  // g_lock held
    char text[300];
    va_list arguments;
    va_start(arguments, format);
    std::vsnprintf(text, sizeof(text), format, arguments);
    va_end(arguments);
    if (++g_reasons[text] == 1 && g_reasons.size() <= 64) {
        logf("[file textures] a view not answered: %s\n", text);
    }
    return false;
}

// A PC texture of this description, filled with these rows over the weave's own queue; the filling is waited for.
// Null with the PC device's answer in `hr` when it was not made. g_lock held.
ID3D12Resource* filled(ID3D12Device* device, const D3D12_RESOURCE_DESC& texture, const std::vector<std::uint8_t>& rows,
                       const D3D12_PLACED_SUBRESOURCE_FOOTPRINT* places, unsigned count, HRESULT& hr) {
    const long long start = ticks();
    hr = 0;
    if (!card_ready(device)) {
        hr = static_cast<HRESULT>(0x80004005L);
        return nullptr;
    }
    D3D12_HEAP_PROPERTIES card_memory{};
    card_memory.Type = D3D12_HEAP_TYPE_DEFAULT;
    ID3D12Resource* pc = nullptr;
    hr = device->CreateCommittedResource(&card_memory, D3D12_HEAP_FLAG_NONE, &texture, D3D12_RESOURCE_STATE_COPY_DEST,
                                         nullptr, IID_PPV_ARGS(&pc));
    ID3D12Resource* carrier = nullptr;
    if (hr == 0) {
        D3D12_HEAP_PROPERTIES carrier_memory{};
        carrier_memory.Type = D3D12_HEAP_TYPE_UPLOAD;
        D3D12_RESOURCE_DESC buffer{};
        buffer.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        buffer.Width = rows.size();
        buffer.Height = 1;
        buffer.DepthOrArraySize = 1;
        buffer.MipLevels = 1;
        buffer.SampleDesc.Count = 1;
        buffer.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        hr = device->CreateCommittedResource(&carrier_memory, D3D12_HEAP_FLAG_NONE, &buffer,
                                             D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&carrier));
    }
    void* mapped = nullptr;
    if (hr == 0) {
        const D3D12_RANGE none{0, 0};
        hr = carrier->Map(0, &none, &mapped);
    }
    Card& c = g_card;
    if (hr == 0) {
        std::memcpy(mapped, rows.data(), rows.size());
        carrier->Unmap(0, nullptr);
        hr = c.allocator->Reset();
    }
    if (hr == 0) {
        hr = c.list->Reset(c.allocator, nullptr);
    }
    if (hr == 0) {
        for (unsigned i = 0; i < count; ++i) {
            D3D12_TEXTURE_COPY_LOCATION to{}, from{};
            to.pResource = pc;
            to.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
            to.SubresourceIndex = i;
            from.pResource = carrier;
            from.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
            from.PlacedFootprint = places[i];
            c.list->CopyTextureRegion(&to, 0, 0, 0, &from, nullptr);
        }
        D3D12_RESOURCE_BARRIER done{};
        done.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        done.Transition.pResource = pc;
        done.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        done.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
        done.Transition.StateAfter = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE |
                                     D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
        c.list->ResourceBarrier(1, &done);
        hr = c.list->Close();
    }
    if (hr == 0) {
        ID3D12CommandList* const lists[] = {c.list};
        c.queue->ExecuteCommandLists(1, lists);
        hr = c.queue->Signal(c.fence, ++c.value);
        if (hr == 0) {
            hr = c.fence->SetEventOnCompletion(c.value, c.reached);
        }
        if (hr == 0 && WaitForSingleObject(c.reached, 20000) != WAIT_OBJECT_0) {
            hr = static_cast<HRESULT>(0x800705B4L);  // the wait ran out
        }
    }
    if (carrier) {
        carrier->Release();
    }
    g_card_ticks += ticks() - start;
    if (hr != 0 && pc) {
        pc->Release();
        pc = nullptr;
    }
    return pc;
}

// A texture the image made itself: where each of its subresources lies in the image's bytes (own_rows), and its rows
// put from there into the places the PC device names for them.
struct OwnPart {
    unsigned long long from = 0, flat_bytes = 0;
    unsigned row_bytes = 0, rows = 0;
};

void own_rows_from(const std::vector<OwnPart>& parts, const D3D12_PLACED_SUBRESOURCE_FOOTPRINT* places,
                   const std::uint8_t* bytes, std::uint8_t* rows) {
    for (std::size_t index = 0; index < parts.size(); ++index) {
        const OwnPart& part = parts[index];
        const D3D12_PLACED_SUBRESOURCE_FOOTPRINT& place = places[index];
        for (unsigned long long layer = 0; layer < place.Footprint.Depth; ++layer) {
            for (unsigned row = 0; row < part.rows; ++row) {
                std::memcpy(rows + place.Offset + (layer * part.rows + row) * place.Footprint.RowPitch,
                            bytes + part.from + layer * part.flat_bytes + static_cast<unsigned long long>(row) * part.row_bytes,
                            part.row_bytes);
            }
        }
    }
}

// An archive texture's rows from its bytes, by AMD's rule (whiwhi_addr.dll): each level of each slice of a flat
// texture or a stack (a cube's six faces are six slices of one), each layer of each level's depth of a volume, into
// the place the PC device names for it. 0 when done, else the address library's answer, with its level in bad_level.
int archive_rows_from(const WhiwhiAddrSurface& surface, bool volume, unsigned slices, unsigned levels,
                      const D3D12_PLACED_SUBRESOURCE_FOOTPRINT* places, const UINT* row_counts,
                      const std::vector<std::uint8_t>& bytes, std::uint8_t* rows, unsigned& bad_level) {
    for (unsigned slice = 0; slice < (volume ? 1u : slices); ++slice) {
        for (unsigned level = 0; level < levels; ++level) {
            const unsigned index = level + slice * levels;
            const D3D12_PLACED_SUBRESOURCE_FOOTPRINT& place = places[index];
            const unsigned layers = volume ? place.Footprint.Depth : 1u;
            for (unsigned z = 0; z < layers; ++z) {
                const int copied =
                    g_rows(&surface, level, volume ? z : slice, bytes.data(), bytes.size(),
                           rows + place.Offset + static_cast<UINT64>(z) * place.Footprint.RowPitch * row_counts[index],
                           place.Footprint.RowPitch);
                if (copied != 0) {
                    bad_level = level;
                    return copied;
                }
            }
        }
    }
    return 0;
}

// ---- the follow: what the program writes into such a texture later reaches the card's copy ----------------------
//
// ExCorvus, 2026-12-01: "i think we somewhere weaved in a yes that turns into a no when applying the textures or
// smth". A view of a texture whose bytes lie in the program's memory (an archive texture behind its page record, or a
// texture the program made itself in ordinary memory) is answered with a PC texture filled from those bytes at the
// moment the view is asked. On the Windows console the graphics chip reads the bytes where they lie, each time it
// draws, so what the program writes into them after the view is in every picture after it; on the PC the card reads
// its own copy, which never heard of those writes. So once a second the weave reads the bytes of each texture it
// filled this way again, the way it read them the first time, and compares them with what it copied. A texture whose
// bytes changed is put into rows again by the same rule and copied onto the card at the program's next submission to
// a drawing queue, on that queue and before the program's lists: after everything the program handed over before,
// before everything it hands over after. Nothing of the program changes.
// What is not the same as on the console: the card sees a write up to about a second later, and a calculating job on
// another queue may read such a texture while the copy writes it.
namespace follow {

// A print of all of the bytes (four lanes of 64-bit words, mixed at the end), to tell whether any of them changed.
std::uint64_t whole_print(const std::uint8_t* p, std::size_t n) {
    constexpr std::uint64_t k1 = 0x9E3779B185EBCA87ull, k2 = 0xC2B2AE3D27D4EB4Full, k3 = 0x165667B19E3779F9ull;
    const auto turn = [](std::uint64_t v, int r) { return (v << r) | (v >> (64 - r)); };
    std::uint64_t lane[4] = {k1 + k2, k2, 0, 0 - k1};
    std::size_t i = 0;
    for (; i + 32 <= n; i += 32) {
        std::uint64_t w[4];
        std::memcpy(w, p + i, 32);
        for (int j = 0; j < 4; ++j) {
            lane[j] = turn(lane[j] + w[j] * k2, 31) * k1;
        }
    }
    std::uint64_t h = turn(lane[0], 1) + turn(lane[1], 7) + turn(lane[2], 12) + turn(lane[3], 18) + n;
    for (; i < n; ++i) {
        h = turn(h ^ (p[i] * k3), 11) * k1;
    }
    h ^= h >> 33;
    h *= k2;
    h ^= h >> 29;
    h *= k3;
    h ^= h >> 32;
    return h;
}

struct Texture {
    ID3D12Resource* pc = nullptr;  // the PC texture (g_made keeps it for the whole run)
    bool archive = false;          // behind the page record in AMD's arrangement; else rows in ordinary memory
    bool by_record = false;        // rows (not archive) whose bytes are found through the page record
    bool in_memory = false;        // AMD's arrangement (archive) whose bytes lie in ordinary memory
    unsigned long long address = 0;
    std::size_t source_bytes = 0;
    WhiwhiAddrSurface surface{};  // an archive texture's arrangement
    bool volume = false;          // an archive texture: a volume, else a flat texture or a stack of `slices`
    unsigned slices = 1, levels = 1;
    std::vector<UINT> row_counts;  // an archive texture: the rows of each of its parts
    std::vector<OwnPart> parts;    // a texture the program made itself: where its subresources lie
    std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> places;
    UINT64 rows_bytes = 0;
    std::uint64_t print = 0;  // of all its bytes as they were last copied
    bool zero_at_first = false;
    unsigned changes = 0;
    double first_copied = 0;
    unsigned type = 0, height = 0, depth = 0, format = 0;
    unsigned long long width = 0;
};

// One texture of a round: its new rows in memory the card reads, and where each subresource lies in them.
struct Copy {
    ID3D12Resource* pc = nullptr;
    ID3D12Resource* upload = nullptr;
    std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> places;
};

constexpr unsigned long long kMostReadEachLook = 1ull << 30, kMostRowsEachRound = 256ull << 20;

std::mutex g_followed_lock;  // a leaf lock
std::vector<std::unique_ptr<Texture>> g_followed;
bool g_started = false;                  // under g_followed_lock
ID3D12Device* g_card_device = nullptr;   // set before the follow's thread starts

std::mutex g_round_lock;  // a leaf lock: the round waiting for the program's next submission, the rounds on the card
std::vector<Copy> g_waiting;
std::vector<std::pair<UINT64, ID3D12Resource*>> g_on_card;
std::atomic<bool> g_round_ready{false};

std::mutex g_submit_lock;  // the weave's own list for the copies, recorded on the thread of the program's submission
ID3D12CommandAllocator* g_allocator = nullptr;
ID3D12GraphicsCommandList* g_copies = nullptr;
ID3D12Fence* g_fence = nullptr;  // made by the follow's thread before its first round
UINT64 g_value = 0;              // under g_submit_lock

std::atomic<bool> g_stopped{false};
std::atomic<unsigned long long> g_changes{0}, g_changes_were_zero{0}, g_rounds{0}, g_textures_sent{0};

void stop(const char* why, HRESULT hr) {
    if (!g_stopped.exchange(true)) {
        logf("[file textures] the follow stops: %s (0x%lx); the textures stay as they were last copied\n", why,
             static_cast<unsigned long>(hr));
    }
}

// The bytes of a followed texture as they lie now, read the way they were read the first time.
bool read_now(const Texture& t, std::vector<std::uint8_t>& bytes) {
    if ((t.archive && !t.in_memory) || t.by_record) {
        unsigned named = 0;
        bool in_a_row = true;
        return texture_proof::through_page_record(t.address, t.source_bytes, bytes, named, in_a_row) == t.source_bytes;
    }
    bytes.resize(t.source_bytes);
    return can_read(reinterpret_cast<const void*>(t.address), t.source_bytes) &&
           texture_proof::guarded_copy(bytes.data(), reinterpret_cast<const void*>(t.address), t.source_bytes);
}

// Its rows, by the rule it was first filled with.
bool rows_now(const Texture& t, const std::vector<std::uint8_t>& bytes, std::vector<std::uint8_t>& rows) {
    rows.assign(static_cast<std::size_t>(t.rows_bytes), 0);
    if (!t.archive) {
        own_rows_from(t.parts, t.places.data(), bytes.data(), rows.data());
        return true;
    }
    unsigned bad_level = 0;
    return archive_rows_from(t.surface, t.volume, t.slices, t.levels, t.places.data(), t.row_counts.data(), bytes,
                             rows.data(), bad_level) == 0;
}

// The rows in a buffer of the PC device's that the card reads from.
ID3D12Resource* upload_of(const std::vector<std::uint8_t>& rows, HRESULT& hr) {
    D3D12_HEAP_PROPERTIES carrier_memory{};
    carrier_memory.Type = D3D12_HEAP_TYPE_UPLOAD;
    D3D12_RESOURCE_DESC buffer{};
    buffer.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    buffer.Width = rows.size();
    buffer.Height = 1;
    buffer.DepthOrArraySize = 1;
    buffer.MipLevels = 1;
    buffer.SampleDesc.Count = 1;
    buffer.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ID3D12Resource* upload = nullptr;
    hr = g_card_device->CreateCommittedResource(&carrier_memory, D3D12_HEAP_FLAG_NONE, &buffer,
                                                D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&upload));
    void* mapped = nullptr;
    if (hr == 0) {
        const D3D12_RANGE none{0, 0};
        hr = upload->Map(0, &none, &mapped);
    }
    if (hr != 0) {
        if (upload) {
            upload->Release();
        }
        return nullptr;
    }
    std::memcpy(mapped, rows.data(), rows.size());
    upload->Unmap(0, nullptr);
    return upload;
}

// The follow's own thread: once a second every followed texture is read again (at most a gigabyte of the program's
// bytes in one look; the next look goes on where this one stopped), and the textures whose bytes changed become the
// round that waits for the program's next submission to a drawing queue.
void follower() {
    ID3D12Device* const device = g_card_device;
    HRESULT hr = device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&g_allocator));
    if (hr == 0) {
        hr = device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, g_allocator, nullptr, IID_PPV_ARGS(&g_copies));
    }
    if (hr == 0) {
        hr = g_copies->Close();
    }
    if (hr == 0) {
        hr = device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g_fence));
    }
    if (hr != 0) {
        return stop("the PC device made no list and fence for the copies", hr);
    }
    logf("[file textures] the follow: the textures filled from the program's memory are read again once a second; one "
         "whose bytes changed since it was copied is copied onto the card again, before the program's next lists on a "
         "drawing queue\n");
    std::size_t cursor = 0;
    unsigned looks_with_changes = 0;
    std::vector<std::uint8_t> bytes, rows;
    for (unsigned look = 1;; ++look) {
        Sleep(1000);
        if (g_stopped) {
            return;
        }
        bool gone = false, waiting = false;
        {
            std::lock_guard<std::mutex> hold(g_round_lock);
            const UINT64 reached = g_fence->GetCompletedValue();
            gone = reached == ~0ull;
            for (auto it = g_on_card.begin(); !gone && it != g_on_card.end();) {
                if (it->first <= reached) {
                    it->second->Release();
                    it = g_on_card.erase(it);
                } else {
                    ++it;
                }
            }
            waiting = g_round_ready;
        }
        if (gone) {
            return stop("the graphics device is gone", static_cast<HRESULT>(0x887A0005L));
        }
        if (waiting) {
            continue;  // the round before still waits for the program's next submission to a drawing queue
        }
        std::vector<Texture*> all;
        {
            std::lock_guard<std::mutex> hold(g_followed_lock);
            all.reserve(g_followed.size());
            for (const auto& t : g_followed) {
                all.push_back(t.get());
            }
        }
        const long long t0 = ticks();
        const double now = flow::run_seconds();
        std::vector<Copy> round;
        std::vector<std::pair<Texture*, std::uint64_t>> prints;
        unsigned long long read = 0, in_rows = 0;
        unsigned looked = 0, unreadable = 0, not_laid = 0;
        const std::size_t n = all.size();
        std::size_t k = 0;
        for (; k < n && read < kMostReadEachLook && in_rows < kMostRowsEachRound; ++k) {
            Texture& t = *all[(cursor + k) % n];
            ++looked;
            read += t.source_bytes;
            if (!read_now(t, bytes)) {
                ++unreadable;
                continue;
            }
            const std::uint64_t print = whole_print(bytes.data(), bytes.size());
            if (print == t.print) {
                continue;
            }
            if (!rows_now(t, bytes, rows)) {
                ++not_laid;
                continue;
            }
            HRESULT made = 0;
            ID3D12Resource* const upload = upload_of(rows, made);
            if (!upload) {
                for (Copy& c : round) {
                    c.upload->Release();
                }
                return stop("the PC device made no buffer for the copies", made);
            }
            Copy c;
            c.pc = t.pc;
            c.upload = upload;
            c.places = t.places;
            round.push_back(std::move(c));
            prints.emplace_back(&t, print);
            in_rows += t.rows_bytes;
        }
        cursor = n ? (cursor + k) % n : 0;
        unsigned were_zero = 0;
        for (const auto& p : prints) {
            Texture& t = *p.first;
            t.print = p.second;
            ++t.changes;
            were_zero += t.zero_at_first;
            const unsigned long long change = ++g_changes;
            if (t.zero_at_first) {
                ++g_changes_were_zero;
            }
            if (change <= 16) {
                logf("[file textures] the follow, %.1f s: %s at 0x%llx (type %u, %llu x %u x %u, format %u, in %u "
                     "part(s)), first copied at %.1f s%s, has changed since its last copy (change %u of it) - its rows go "
                     "to the card again\n",
                     now, t.archive ? "an archive texture behind the page record" : "a texture the program made itself",
                     t.address, t.type, t.width, t.height, t.depth, t.format, static_cast<unsigned>(t.places.size()),
                     t.first_copied, t.zero_at_first ? " when all its bytes were zero" : "", t.changes);
            }
        }
        if (!round.empty()) {
            std::lock_guard<std::mutex> hold(g_round_lock);
            g_waiting = std::move(round);
            g_round_ready = true;
        }
        if ((!prints.empty() && ++looks_with_changes <= 12) || (look & (look - 1)) == 0) {
            logf("[file textures] the follow, %.1f s, look %u: %u of %zu texture(s) read again (%llu bytes, %.3f s); %zu "
                 "changed since their last copy (%u of them all zero when first copied), %llu bytes in rows wait for "
                 "the program's next drawing submission; %u could not be read, %u not put into rows; so far %llu "
                 "change(s), %llu of them in textures all zero when first copied, %llu round(s) copied onto the card\n",
                 now, look, looked, n, read, seconds(ticks() - t0), prints.size(), were_zero, in_rows, unreadable,
                 not_laid, g_changes.load(), g_changes_were_zero.load(), g_rounds.load());
        }
    }
}

// A texture the weave has just filled from these bytes of the program's: from now on it is followed.
void add(ID3D12Device* device, Texture&& t, const std::vector<std::uint8_t>& bytes) {
    if (g_stopped || !device) {
        return;
    }
    t.print = whole_print(bytes.data(), bytes.size());
    t.zero_at_first = std::all_of(bytes.begin(), bytes.end(), [](std::uint8_t b) { return b == 0; });
    t.first_copied = flow::run_seconds();
    std::lock_guard<std::mutex> hold(g_followed_lock);
    g_followed.push_back(std::make_unique<Texture>(std::move(t)));
    if (!g_started) {
        g_started = true;
        device->AddRef();
        g_card_device = device;
        std::thread(follower).detach();
    }
}

// At the program's submission to a queue, before its lists: a waiting round goes onto a drawing queue - each texture
// moved from being read to being copied into, its rows copied, moved back - and the fence after it.
void submit_waiting(ID3D12CommandQueue* queue) {
    if (!queue || !g_round_ready.load() || g_stopped) {
        return;
    }
    if (queue->GetDesc().Type != D3D12_COMMAND_LIST_TYPE_DIRECT) {
        return;
    }
    std::unique_lock<std::mutex> one(g_submit_lock, std::try_to_lock);
    if (!one.owns_lock()) {
        return;  // another of the program's threads is handing the round over at this moment
    }
    std::vector<Copy> round;
    {
        std::lock_guard<std::mutex> hold(g_round_lock);
        if (!g_round_ready || g_fence->GetCompletedValue() < g_value) {
            return;  // the weave's list is still on the card with the round before: a later submission takes it
        }
        round = std::move(g_waiting);
        g_waiting.clear();
        g_round_ready = false;
    }
    const auto let_go = [&round](const char* why, HRESULT hr) {
        for (Copy& c : round) {
            c.upload->Release();
        }
        stop(why, hr);
    };
    HRESULT hr = g_allocator->Reset();
    if (hr == 0) {
        hr = g_copies->Reset(g_allocator, nullptr);
    }
    if (hr != 0) {
        return let_go("the weave's own list for the copies could not be opened", hr);
    }
    std::vector<D3D12_RESOURCE_BARRIER> to_copy(round.size()), back(round.size());
    for (std::size_t i = 0; i < round.size(); ++i) {
        D3D12_RESOURCE_BARRIER& b = to_copy[i];
        b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        b.Transition.pResource = round[i].pc;
        b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        b.Transition.StateBefore =
            D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
        b.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
        back[i] = b;
        std::swap(back[i].Transition.StateBefore, back[i].Transition.StateAfter);
    }
    g_copies->ResourceBarrier(static_cast<UINT>(to_copy.size()), to_copy.data());
    for (const Copy& c : round) {
        for (std::size_t i = 0; i < c.places.size(); ++i) {
            D3D12_TEXTURE_COPY_LOCATION to{}, from{};
            to.pResource = c.pc;
            to.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
            to.SubresourceIndex = static_cast<UINT>(i);
            from.pResource = c.upload;
            from.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
            from.PlacedFootprint = c.places[i];
            g_copies->CopyTextureRegion(&to, 0, 0, 0, &from, nullptr);
        }
    }
    g_copies->ResourceBarrier(static_cast<UINT>(back.size()), back.data());
    hr = g_copies->Close();
    if (hr != 0) {
        return let_go("the weave's own list for the copies could not be closed", hr);
    }
    ID3D12CommandList* const lists[] = {g_copies};
    queue->ExecuteCommandLists(1, lists);
    hr = queue->Signal(g_fence, ++g_value);
    {
        std::lock_guard<std::mutex> hold(g_round_lock);
        for (const Copy& c : round) {
            g_on_card.emplace_back(g_value, c.upload);  // let go by the follow's thread once the card is past it
        }
    }
    if (hr != 0) {
        return stop("the program's queue took no fence after the copies", hr);
    }
    const unsigned long long rounds = ++g_rounds;
    const unsigned long long textures = (g_textures_sent += round.size());
    if (rounds <= 4 || (rounds & (rounds - 1)) == 0) {
        logf("[file textures] the follow, %.1f s: round %llu, %zu texture(s), copied onto the card on the program's "
             "drawing queue before its lists (%llu texture copies in all)\n",
             flow::run_seconds(), rounds, round.size(), textures);
    }
}

}  // namespace follow

void before_execute(ID3D12CommandQueue* queue) {
    follow::submit_waiting(queue);
}

// A view of a texture the image made itself (ExCorvus, 2026-11-29: "we're not giving the fixes tasks that the exe
// already does, right?"). Read in the image and measured: the image builds such a texture as memory plus a
// description, takes the memory from its own allocator in the size this weave's layout library names, and has
// that library copy the pixels in - so the bytes already lie in that library's rows, level after level, slice
// after slice (xg_xs.h). Nothing is rearranged: the rows are handed to a PC texture of the described shape as
// they lie, and the view is written as the image described it. This is where the one-pixel stand-ins, the curves
// and the small tables come through, in whatever shape their shader declares (flat, line, volume, stack, cube -
// a cube exists only in the view). A layout number of one of AMD's block arrangements does not come here: it takes
// the archive road with its bytes from ordinary memory (answer, in_memory). Not answered here, by name: any other
// layout number than rows. What the image writes into the memory after the view is made (an empty canvas, counted when all its
// bytes are zero) reaches the card through the follow (above), once a second. An address where the program placed a
// texture (device slot 133) does not come here: the view names that texture (named_placed). With `by_record` the
// texture lies behind the program's page record (its view for the graphics side) and says rows (layout 0 or 0x100):
// its bytes are found through the page record, as the archive textures' are, and laid by the same rows rule; the
// follow reads them again the same way (ExCorvus, 2026-12-01: "build it, yes"; until then such a view was refused,
// "layout number 0x100 (not one of AMD's block modes)", thousands of times in each start). g_lock held.
bool own_rows(Wrap* self, const unsigned char* block_a, D3D12_SHADER_RESOURCE_VIEW_DESC view,
              unsigned long long address, unsigned long long destination, unsigned long long asked,
              bool by_record = false) {
    WhiwhiXgDescription d{};
    static_assert(sizeof(d) == 0x38, "block A is the layout library's description");
    std::memcpy(&d, block_a, sizeof(d));
    if (d.layout != 0 && d.layout != 0x100) {
        return refuse("layout number 0x%x on a texture in ordinary memory (there the bytes lie in rows)", d.layout);
    }
    if (d.type < 2 || d.type > 4) {
        return refuse("a texture of type %u in ordinary memory", d.type);
    }
    if (d.samples > 1) {
        return refuse("a texture of %u samples per pixel in ordinary memory", d.samples);
    }
    const bool line = d.type == 2, volume = d.type == 4;
    const unsigned height = line ? 1 : d.height;
    const unsigned slices = volume ? 1 : (d.depth_or_array ? d.depth_or_array : 1);
    const unsigned mips = d.mips;
    const unsigned dimension = static_cast<unsigned>(view.ViewDimension);
    const bool fits = line     ? (dimension == 2 || dimension == 3)
                      : volume ? dimension == 8
                               : (dimension == 4 || dimension == 5 || ((dimension == 9 || dimension == 10) && slices >= 6));
    if (!fits) {
        return refuse("a view of dimension %u on a texture of type %u with %u slice(s)", dimension, d.type, slices);
    }
    const unsigned view_format = view.Format ? static_cast<unsigned>(view.Format) : d.format;
    if (family_of(view_format) != family_of(d.format)) {
        return refuse("a view of format %u on a texture of format %u (another family)", view_format, d.format);
    }
    view.Format = static_cast<DXGI_FORMAT>(view_format);

    using LayoutFn = int (*)(const WhiwhiXgDescription*, void*);
    using TotalFn = unsigned long long (*)(const WhiwhiXgDescription*);
    static const auto layout = reinterpret_cast<LayoutFn>(xg_function("whiwhi_xg_layout"));
    static const auto total_of = reinterpret_cast<TotalFn>(xg_function("whiwhi_xg_total_bytes"));
    unsigned char block[WHIWHI_XG_LAYOUT_BYTES];
    const unsigned long long total = layout && total_of && layout(&d, block) ? total_of(&d) : 0;
    if (!total || total > (1ull << 28)) {
        return refuse("a texture the weave's layout library does not lay (type %u, %llu x %u x %u, %u level(s), "
                      "format %u)",
                      d.type, d.width, height, static_cast<unsigned>(d.depth_or_array), mips, d.format);
    }
    unsigned long long slice_stride = 0;
    std::memcpy(&slice_stride, block + 0x10, 8);

    auto* device = static_cast<ID3D12Device*>(self->pc);
    D3D12_RESOURCE_DESC texture{};
    texture.Dimension = line     ? D3D12_RESOURCE_DIMENSION_TEXTURE1D
                        : volume ? D3D12_RESOURCE_DIMENSION_TEXTURE3D
                                 : D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    texture.Width = d.width;
    texture.Height = height;
    texture.DepthOrArraySize = static_cast<UINT16>(volume ? d.depth_or_array : slices);
    texture.MipLevels = static_cast<UINT16>(mips);
    texture.Format = static_cast<DXGI_FORMAT>(family_of(d.format));
    texture.SampleDesc.Count = 1;
    const unsigned count = mips * slices;
    std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> places(count);
    std::vector<UINT> row_counts(count);
    std::vector<UINT64> row_sizes(count);
    UINT64 rows_bytes = 0;
    device->GetCopyableFootprints(&texture, 0, count, 0, places.data(), row_counts.data(), row_sizes.data(), &rows_bytes);
    if (!rows_bytes) {
        return refuse("the PC device names no rows for a texture of type %u, format %u", d.type, d.format);
    }

    const long long t0 = ticks();
    std::vector<std::uint8_t> bytes;
    std::vector<unsigned long long> view_pages;
    if (by_record) {
        unsigned named = 0;
        bool in_a_row = true;
        const std::size_t have = texture_proof::through_page_record(address, static_cast<std::size_t>(total), bytes,
                                                                     named, in_a_row);
        g_read_ticks += ticks() - t0;
        if (have < total) {
            return refuse(have ? "a texture in rows behind the page record, only part of whose pages the image has shown"
                               : "a texture in rows behind the page record, none of whose pages the image has shown");
        }
        for (unsigned long long page = address >> 16; page <= (address + total - 1) >> 16; ++page) {
            view_pages.push_back(page);
        }
    } else {
        bytes.resize(static_cast<std::size_t>(total));
        const bool read = can_read(reinterpret_cast<const void*>(address), bytes.size()) &&
                          texture_proof::guarded_copy(bytes.data(), reinterpret_cast<const void*>(address), bytes.size());
        g_read_ticks += ticks() - t0;
        if (!read) {
            return refuse("a texture in ordinary memory whose bytes cannot all be read");
        }
    }
    std::uint64_t print = 1469598103934665603ull;
    bool all_zero = true;
    for (std::size_t at = 0; at < bytes.size(); ++at) {
        all_zero = all_zero && bytes[at] == 0;
        if ((at & 0xFFF) < 16) {
            print = (print ^ bytes[at]) * 1099511628211ull;
        }
    }
    char key[160];
    std::snprintf(key, sizeof(key), "%s|%llx|%u|%llu|%u|%u|%u|%u|%llx", by_record ? "rec" : "own", address, d.type,
                  d.width, height,
                  static_cast<unsigned>(d.depth_or_array), mips, d.format, static_cast<unsigned long long>(print));
    Made& made = g_made[key];
    const bool again = made.pc != nullptr;
    if (!again) {
        // The rows as they lie, each into the place the PC device names for it.
        const long long t1 = ticks();
        std::vector<OwnPart> parts(count);
        for (unsigned slice = 0; slice < slices; ++slice) {
            for (unsigned mip = 0; mip < mips; ++mip) {
                const unsigned char* record = block + 0x38 + mip * 0x70;
                unsigned long long mip_offset = 0, flat_bytes = 0;
                unsigned row_bytes = 0;
                std::memcpy(&mip_offset, record + 0x08, 8);
                std::memcpy(&flat_bytes, record + 0x10, 8);
                std::memcpy(&row_bytes, record + 0x1c, 4);
                const unsigned index = mip + slice * mips;
                const unsigned long long layers = places[index].Footprint.Depth;
                const unsigned long long from = slice * slice_stride + mip_offset;
                if (row_bytes != row_sizes[index] || flat_bytes != static_cast<unsigned long long>(row_bytes) * row_counts[index] ||
                    from + flat_bytes * layers > bytes.size()) {
                    g_rows_ticks += ticks() - t1;
                    g_made.erase(key);
                    return refuse("a texture whose rows the weave's layout library and the PC device count differently "
                                  "(type %u, %llu x %u, format %u, level %u)",
                                  d.type, d.width, height, d.format, mip);
                }
                parts[index] = OwnPart{from, flat_bytes, row_bytes, row_counts[index]};
            }
        }
        std::vector<std::uint8_t> rows(static_cast<std::size_t>(rows_bytes));
        own_rows_from(parts, places.data(), bytes.data(), rows.data());
        g_rows_ticks += ticks() - t1;
        HRESULT hr = 0;
        ID3D12Resource* const pc = filled(device, texture, rows, places.data(), count, hr);
        if (!pc) {
            g_made.erase(key);
            return refuse("the PC device did not take a texture of type %u, %llu x %u x %u, %u level(s), format %u "
                          "(0x%lx)",
                          d.type, d.width, height, static_cast<unsigned>(d.depth_or_array), mips,
                          static_cast<unsigned>(texture.Format), static_cast<unsigned long>(hr));
        }
        made.pc = pc;
        made.bytes = rows_bytes;
        g_row_bytes += rows_bytes;
        if (lens::on() && row_counts[0] && d.width) {  // its first slice's largest level, as it was handed to the card
            char who[140];
            std::snprintf(who, sizeof(who), "%s, handed on as it lies (type %u, %u slice%s, %u level%s)",
                          by_record ? "rows behind the page record" : "made by the image itself", d.type, slices,
                          slices == 1 ? "" : "s", mips, mips == 1 ? "" : "s");
            lens::rows(who, static_cast<unsigned>(d.width), height, d.format,
                       static_cast<unsigned>(row_sizes[0] / d.width), places[0].Footprint.RowPitch,
                       rows.data() + places[0].Offset,
                       static_cast<std::size_t>(row_counts[0] - 1) * places[0].Footprint.RowPitch +
                           static_cast<std::size_t>(row_sizes[0]),
                       address);
        }
        ++g_own_made;
        g_own_zero += all_zero;
        if (by_record) {
            std::lock_guard<std::mutex> pages(g_pages_lock);
            g_pages_under.insert(view_pages.begin(), view_pages.end());
        }
        follow::Texture followed;
        followed.pc = pc;
        followed.by_record = by_record;
        followed.address = address;
        followed.source_bytes = bytes.size();
        followed.parts = std::move(parts);
        followed.places = places;
        followed.rows_bytes = rows_bytes;
        followed.type = d.type;
        followed.width = d.width;
        followed.height = height;
        followed.depth = d.depth_or_array;
        followed.format = d.format;
        follow::add(device, std::move(followed), bytes);
    } else {
        ++g_taken_again;
    }
    const D3D12_CPU_DESCRIPTOR_HANDLE at{static_cast<SIZE_T>(handle_to_pc(destination, false))};
    device->CreateShaderResourceView(made.pc, &view, at);
    look::note(at.ptr, look::of_resource(1, by_record ? "a texture in rows behind the page record, copied from its pages"
                                                      : "a texture the program made itself, copied from its memory",
                                         made.pc, static_cast<unsigned>(view.Format),
                                         static_cast<unsigned>(view.ViewDimension), address));
    speak_slots(destination, 1, 70);
    ++g_answered;
    if (by_record) {
        static std::set<std::string> kinds;
        char kind[96];
        std::snprintf(kind, sizeof(kind), "%u|%llu|%u|%u|%u|%u", d.type, d.width, height,
                      static_cast<unsigned>(d.depth_or_array), mips, d.format);
        if (kinds.size() < 32 && kinds.insert(kind).second) {
            logf("[file textures] view %llu answered, a texture in rows behind the page record: type %u, %llu x %u x %u, "
                 "%u level(s), format %u, layout number 0x%x, flags 0x%x, %llu bytes found through the page record at "
                 "0x%llx%s - %s; the view (dimension %u, format %u) written where the image named\n",
                 asked, d.type, d.width, height, static_cast<unsigned>(d.depth_or_array), mips, d.format, d.layout,
                 d.flags, total, address, all_zero ? " (all zero now)" : "",
                 again ? "the PC texture already made for it is taken again" : "a PC texture made and filled, nothing rearranged",
                 dimension, view_format);
        }
    } else if (++g_own_answered <= 40) {
        logf("[file textures] view %llu answered, a texture the image made itself: type %u, %llu x %u x %u, %u "
             "level(s), format %u, layout number 0x%x, flags 0x%x, %llu bytes in rows in ordinary memory at 0x%llx%s - "
             "%s; the view (dimension %u, format %u) written where the image named\n",
             asked, d.type, d.width, height, static_cast<unsigned>(d.depth_or_array), mips, d.format, d.layout, d.flags,
             total, address, all_zero ? " (all zero now)" : "",
             again ? "the PC texture already made for it is taken again" : "a PC texture made and filled, nothing rearranged",
             dimension, view_format);
    }
    return true;
}

// The public DXGI families: a typeless format and the typed formats numbered after it (the blue-first ones have
// their typeless member after the plain one). A format of no family is its own.
unsigned public_family(unsigned format) {
    static const unsigned families[][2] = {{1, 4},   {5, 8},   {9, 14},  {15, 18}, {19, 22}, {23, 25}, {27, 32},
                                           {33, 38}, {39, 43}, {44, 47}, {48, 52}, {53, 59}, {60, 64}, {70, 72},
                                           {73, 75}, {76, 78}, {79, 81}, {82, 84}, {94, 96}, {97, 99}};
    for (const auto& family : families) {
        if (format >= family[0] && format <= family[1]) {
            return family[0];
        }
    }
    if (format == 87 || format == 90 || format == 91) {
        return 90;
    }
    if (format == 88 || format == 92 || format == 93) {
        return 92;
    }
    return format;
}

bool typeless_format(unsigned format) {
    switch (format) {
    case 1: case 5: case 9: case 15: case 19: case 23: case 27: case 33: case 39: case 44: case 48: case 53: case 60:
    case 70: case 73: case 76: case 79: case 82: case 90: case 92: case 94: case 97:
        return true;
    default:
        return false;
    }
}

// The depth formats and the formats that read only a part of a depth texture (its depth or its stencil).
bool depth_format(unsigned format) {
    return (format >= 19 && format <= 22) || format == 40 || (format >= 44 && format <= 47) || format == 55;
}

// The formats a depth texture is read in, by the public rule of each depth format.
bool depth_read_format(unsigned texture_format, unsigned view_format) {
    switch (texture_format) {
    case 19: case 20: return view_format == 21 || view_format == 22;
    case 39: case 40: return view_format == 41;
    case 44: case 45: return view_format == 46 || view_format == 47;
    case 53: case 55: return view_format == 56;
    default: return false;
    }
}

// Whether a view of this description fits the shape of this PC texture: its dimension, and the levels and slices it
// names. Empty when it does, else why not, in words without addresses.
std::string view_shape_fits(const D3D12_RESOURCE_DESC& t, const D3D12_SHADER_RESOURCE_VIEW_DESC& view) {
    char text[200];
    const unsigned dimension = static_cast<unsigned>(view.ViewDimension);
    const unsigned slices = t.Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE3D ? 1u : t.DepthOrArraySize;
    const unsigned levels = t.MipLevels;
    bool shape = false;
    if (t.Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE1D) {
        shape = dimension == 2 || dimension == 3;
    } else if (t.Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE2D) {
        shape = t.SampleDesc.Count > 1 ? (dimension == 6 || dimension == 7)
                                       : (dimension == 4 || dimension == 5 ||
                                          ((dimension == 9 || dimension == 10) && t.Width == t.Height && slices >= 6));
    } else if (t.Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE3D) {
        shape = dimension == 8;
    }
    if (!shape) {
        std::snprintf(text, sizeof(text), "a view of dimension %u on a texture of dimension %d (%u slice(s), %u sample(s))",
                      dimension, static_cast<int>(t.Dimension), slices, t.SampleDesc.Count);
        return text;
    }
    auto beyond = [](UINT first, UINT count, unsigned have) {
        return first >= have || (count != UINT_MAX && static_cast<unsigned long long>(first) + count > have);
    };
    UINT first_level = 0, level_count = UINT_MAX, first_slice = 0, slice_count = 1;
    switch (dimension) {
    case 2: first_level = view.Texture1D.MostDetailedMip; level_count = view.Texture1D.MipLevels; break;
    case 3:
        first_level = view.Texture1DArray.MostDetailedMip;
        level_count = view.Texture1DArray.MipLevels;
        first_slice = view.Texture1DArray.FirstArraySlice;
        slice_count = view.Texture1DArray.ArraySize;
        break;
    case 4: first_level = view.Texture2D.MostDetailedMip; level_count = view.Texture2D.MipLevels; break;
    case 5:
        first_level = view.Texture2DArray.MostDetailedMip;
        level_count = view.Texture2DArray.MipLevels;
        first_slice = view.Texture2DArray.FirstArraySlice;
        slice_count = view.Texture2DArray.ArraySize;
        break;
    case 7:
        first_slice = view.Texture2DMSArray.FirstArraySlice;
        slice_count = view.Texture2DMSArray.ArraySize;
        break;
    case 8: first_level = view.Texture3D.MostDetailedMip; level_count = view.Texture3D.MipLevels; break;
    case 9: first_level = view.TextureCube.MostDetailedMip; level_count = view.TextureCube.MipLevels; break;
    case 10:
        first_level = view.TextureCubeArray.MostDetailedMip;
        level_count = view.TextureCubeArray.MipLevels;
        first_slice = view.TextureCubeArray.First2DArrayFace;
        slice_count = view.TextureCubeArray.NumCubes == UINT_MAX ? UINT_MAX : view.TextureCubeArray.NumCubes * 6;
        break;
    default: break;
    }
    if (dimension != 6 && dimension != 7 && beyond(first_level, level_count, levels)) {
        std::snprintf(text, sizeof(text), "a view of level(s) %u (+%d) on a texture of %u level(s)", first_level,
                      static_cast<int>(level_count), levels);
        return text;
    }
    if ((dimension == 3 || dimension == 5 || dimension == 7 || dimension == 10) && beyond(first_slice, slice_count, slices)) {
        std::snprintf(text, sizeof(text), "a view of slice(s) %u (+%d) on a texture of %u slice(s)", first_slice,
                      static_cast<int>(slice_count), slices);
        return text;
    }
    return {};
}

// Whether a view of this description can show this PC texture: empty when it can (the view's format filled in when
// the program left it 0), else why not, in words without addresses. Its shape first (view_shape_fits), then its
// format. Four kinds of PC texture: a texture in rows on the program's memory is made by the fork with no other format
// allowed (its linear image has no flags), so only its own format; a depth texture only with its read formats; a
// texture of blocks only with its own family; every other one the weave makes (placed_texture) with every plain format
// of its size the PC device has, since 2026-12-01 (before, one drawn into as a target only with its own family).
std::string placed_view_fits(const D3D12_RESOURCE_DESC& t, D3D12_SHADER_RESOURCE_VIEW_DESC& view, bool in_rows) {
    const std::string shape = view_shape_fits(t, view);
    if (!shape.empty()) {
        return shape;
    }
    char text[200];
    const unsigned dimension = static_cast<unsigned>(view.ViewDimension);
    const unsigned texture_format = static_cast<unsigned>(t.Format);
    const unsigned view_format = view.Format ? static_cast<unsigned>(view.Format) : texture_format;
    const unsigned flags = static_cast<unsigned>(t.Flags);
    unsigned block = 0;
    bool decoded = false;
    const bool texture_blocks = texture_proof::block_compressed(texture_format, block, decoded);
    bool allowed = false;
    const char* kind = "";
    if (in_rows) {
        // Its own format only, and not a typeless one (no shader view can be typeless); one plane.
        const UINT plane = dimension == 4 ? view.Texture2D.PlaneSlice : dimension == 5 ? view.Texture2DArray.PlaneSlice : 0;
        allowed = view_format == texture_format && !typeless_format(view_format) && plane == 0;
        kind = "a texture in rows on the program's memory (read only in its own format, one plane, never typeless)";
    } else if (flags & D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL) {
        allowed = depth_read_format(texture_format, view_format);
        kind = "a depth texture (read only in its read formats)";
    } else if (texture_blocks) {
        allowed = !typeless_format(view_format) && public_family(view_format) == public_family(texture_format);
        kind = "a texture of blocks (read only in its own family)";
    } else {
        // Made by the weave with every plain format of its size the PC device has named (same_size_formats), drawn
        // into as a target or not.
        const std::vector<DXGI_FORMAT> same = same_size_formats(nullptr, texture_format);
        allowed = std::find(same.begin(), same.end(), static_cast<DXGI_FORMAT>(view_format)) != same.end();
        kind = "a texture made with every plain format of its size the PC device has";
    }
    if (!allowed) {
        std::snprintf(text, sizeof(text), "a view of format %u on %s of format %u", view_format, kind, texture_format);
        return text;
    }
    view.Format = static_cast<DXGI_FORMAT>(view_format);
    return {};
}

// A view by address of a texture the program placed at that address (placed_textures): made of that very PC
// texture, with the program's own view description, written where the program named; nothing is copied. The
// newest texture there that the view fits is taken; in_rows says for each whether it lies in the program's memory in
// rows. g_lock held.
bool named_placed(Wrap* self, const std::vector<ID3D12Resource*>& placed, const std::vector<bool>& in_rows,
                  const D3D12_SHADER_RESOURCE_VIEW_DESC& asked_view, unsigned long long address,
                  unsigned long long destination, unsigned long long asked) {
    std::string why;
    for (std::size_t i = 0; i < placed.size(); ++i) {
        ID3D12Resource* const pc = placed[i];
        const D3D12_RESOURCE_DESC t = pc->GetDesc();
        D3D12_SHADER_RESOURCE_VIEW_DESC view = asked_view;
        const std::string not_fitting = placed_view_fits(t, view, i < in_rows.size() && in_rows[i]);
        if (!not_fitting.empty()) {
            if (why.empty()) {
                why = not_fitting;
            }
            continue;
        }
        auto* device = static_cast<ID3D12Device*>(self->pc);
        const D3D12_CPU_DESCRIPTOR_HANDLE at{static_cast<SIZE_T>(handle_to_pc(destination, false))};
        device->CreateShaderResourceView(pc, &view, at);
        look::note(at.ptr, look::of_resource(1, "the texture the program placed at this address", pc,
                                             static_cast<unsigned>(view.Format), static_cast<unsigned>(view.ViewDimension),
                                             address));
        speak_slots(destination, 1, 70);
        ++g_answered;
        ++g_placed_named;
        char key[200];
        std::snprintf(key, sizeof(key), "%d|%llu|%u|%u|%u|%d|%x|%u|%u", static_cast<int>(t.Dimension),
                      static_cast<unsigned long long>(t.Width), t.Height, static_cast<unsigned>(t.DepthOrArraySize),
                      static_cast<unsigned>(t.MipLevels), static_cast<int>(t.Format), static_cast<unsigned>(t.Flags),
                      static_cast<unsigned>(view.ViewDimension), static_cast<unsigned>(view.Format));
        static std::set<std::string> kinds;
        if (kinds.size() < 32 && kinds.insert(key).second) {
            logf("[file textures] view %llu names the texture the program placed at its address 0x%llx: the PC texture "
                 "(dimension %d, %llu x %u x %u, %u level(s), format %d, flags 0x%x), the view (dimension %u, format %u) "
                 "written where the program named - nothing copied\n",
                 asked, address, static_cast<int>(t.Dimension), static_cast<unsigned long long>(t.Width), t.Height,
                 static_cast<unsigned>(t.DepthOrArraySize), static_cast<unsigned>(t.MipLevels), static_cast<int>(t.Format),
                 static_cast<unsigned>(t.Flags), static_cast<unsigned>(view.ViewDimension),
                 static_cast<unsigned>(view.Format));
        }
        return true;
    }
    ++g_placed_not_fitting;
    return refuse("a view by address of a texture the program placed there: %s", why.c_str());
}

// True when the view was made. False: the caller goes on as before (the view stays unanswered and is said so).
bool answer(Wrap* self, const unsigned char* block_a, const unsigned char* block_b, unsigned long long destination) {
    if (!on() || !can_read(block_a, 0x38) || !can_read(block_b, 0x30)) {
        return false;
    }
    unsigned type = 0, height = 0, format = 0, mode = 0, flags = 0;
    unsigned long long width = 0, address = 0;
    unsigned short depth = 0, mips = 0;
    std::memcpy(&type, block_a, 4);
    std::memcpy(&width, block_a + 0x10, 8);
    std::memcpy(&height, block_a + 0x18, 4);
    std::memcpy(&depth, block_a + 0x1c, 2);
    std::memcpy(&mips, block_a + 0x1e, 2);
    std::memcpy(&format, block_a + 0x20, 4);
    std::memcpy(&mode, block_a + 0x2c, 4);
    std::memcpy(&flags, block_a + 0x30, 4);
    std::memcpy(&address, block_b + 0x28, 8);
    D3D12_SHADER_RESOURCE_VIEW_DESC view{};
    std::memcpy(&view, block_b, sizeof(view));

    std::lock_guard<std::mutex> hold(g_lock);
    const unsigned long long asked = ++g_asked;
    struct AtEnd {
        unsigned long long n;
        ~AtEnd() {
            if (n >= 16 && (n & (n - 1)) == 0) {
                picture("so far");
            }
        }
    } at_end{asked};

    // Two families (FINDINGS 2026-11-29, "what the kinds of textures really are"): a texture from the archives
    // lies behind the image's page record, in the arrangement its layout number names; a texture the image makes
    // itself lies in ordinary memory, in the rows the weave's own layout library laid when the image copied its
    // pixels in. Who laid the bytes decides how they are read, not the number in the description.
    unsigned shown_pool_page = 0;
    const bool on_page = address && whiwhi_d3d12_view_page(address, &shown_pool_page);
    if (!address) {
        // A view of no texture: the program names none. Windows' library has the same, the public null view, whose
        // reads give zero; it is written where the program named, with the program's own description. Until
        // 2026-12-01 refused ("no address").
        if (view.ViewDimension == D3D12_SRV_DIMENSION_UNKNOWN) {
            return refuse("a view of no texture with no dimension");
        }
        if (!view.Format) {
            view.Format = static_cast<DXGI_FORMAT>(format);
        }
        auto* device = static_cast<ID3D12Device*>(self->pc);
        const D3D12_CPU_DESCRIPTOR_HANDLE at{static_cast<SIZE_T>(handle_to_pc(destination, false))};
        device->CreateShaderResourceView(nullptr, &view, at);
        look::note(at.ptr, look::of_resource(1, "the program named no texture", nullptr,
                                             static_cast<unsigned>(view.Format), static_cast<unsigned>(view.ViewDimension),
                                             0));
        speak_slots(destination, 1, 70);
        ++g_answered;
        if (++g_null_views <= 4) {
            logf("[file textures] view %llu names no texture: Windows' null view written where the program named "
                 "(dimension %u, format %u)\n",
                 asked, static_cast<unsigned>(view.ViewDimension), static_cast<unsigned>(view.Format));
        }
        return true;
    }
    // Where the bytes are found and how they are laid are two questions: a texture in ordinary memory whose
    // description names one of AMD's block arrangements takes the archive road below with its bytes read from that
    // memory (ExCorvus, 2026-12-01: "build it"; the weave's layout library tells the program AMD's arrangement for
    // such a description, xg_xs.cpp, so the program lays the bytes so). Until then refused, "layout number 0x105 on a
    // texture in ordinary memory (there the bytes lie in rows)", about 11,000 times in the start of 20:17.
    bool in_memory = false;
    if (address && !on_page) {
        // A texture the program placed at this address is the texture the view shows (placed_textures); only an
        // address where none was placed is read as a texture the program fills itself.
        std::vector<bool> in_rows;
        const std::vector<ID3D12Resource*> placed = placed_textures::at(address, &in_rows);
        if (!placed.empty()) {
            const bool made = named_placed(self, placed, in_rows, view, address, destination, asked);
            for (ID3D12Resource* pc : placed) {
                pc->Release();
            }
            return made;
        }
        if (!(mode > 0x100 && mode < 0x120)) {
            return own_rows(self, block_a, view, address, destination, asked);
        }
        in_memory = true;
    }
    if (on_page && placed_textures::any_at(address)) {
        // A texture in rows the program placed here was made on the pool's own pages (texture_in_program_memory), the
        // pages the program writes through Map (the video's layers: ExCorvus, 2026-12-01, "send those 4 preprocessed
        // videolayers to the cpu unchanged"). While the record still shows the texture's pool page at this address,
        // the view names that very texture, as at an address outside the record: one memory, nothing copied, nothing
        // laid anew. Until 2026-12-01 such a view took the archive road below, which reads only AMD's block modes,
        // and was refused ("layout number 0x100"; 14,934 times in each of the starts of 15:40 and 15:42).
        const unsigned long long shown_at = reinterpret_cast<std::uintptr_t>(g_pool_address) +
                                            (static_cast<unsigned long long>(shown_pool_page) << 16) +
                                            (address & 0xFFFFull);
        std::vector<bool> in_rows;
        std::vector<unsigned long long> pool_at;
        const std::vector<ID3D12Resource*> placed = placed_textures::at(address, &in_rows, &pool_at);
        std::vector<ID3D12Resource*> on_shown_page;
        for (std::size_t i = 0; i < placed.size(); ++i) {
            if (in_rows[i] && pool_at[i] && pool_at[i] == shown_at) {
                on_shown_page.push_back(placed[i]);
            }
        }
        bool made = false;
        if (!on_shown_page.empty()) {
            made = named_placed(self, on_shown_page, std::vector<bool>(on_shown_page.size(), true), view, address,
                                destination, asked);
        }
        for (ID3D12Resource* pc : placed) {
            pc->Release();
        }
        if (!on_shown_page.empty()) {
            return made;
        }
    }
    if (on_page && placed_textures::any_at(address) && ++g_placed_on_page <= 4) {
        logf("[file textures] view %llu: a texture the program placed lies at 0x%llx, an address behind a page record "
             "too - answered from the page record, as before\n",
             asked, address);
    }
    // Rows behind the page record (layout 0 or 0x100: the program's own rows, xg_xs.cpp): the rows road, with the
    // bytes found through the page record (own_rows, by_record). The block arrangements below are AMD's modes.
    if (on_page && (mode == 0 || mode == 0x100)) {
        return own_rows(self, block_a, view, address, destination, asked, true);
    }
    // Flat textures and stacks of them (type 3; a cube's six faces are six slices of a stack) and volumes (type 4),
    // in AMD's block modes. Stacks, cubes and volumes since 2026-12-01 (ExCorvus: "let's build it"); until then
    // refused by name, as not proven.
    if (type != 3 && type != 4) {
        return refuse("a texture of type %u (flat textures, stacks and cubes are type 3, volumes type 4)", type);
    }
    const bool volume = type == 4;
    const unsigned slices = depth ? depth : 1u;
    if (mode <= 0x100 || mode >= 0x120) {
        return refuse("layout number 0x%x (not one of AMD's block modes)", mode);
    }
    if (!width || !height || !mips || mips > 15 || slices > 2048 ||
        (volume ? (width > 2048 || height > 2048) : (width > 16384 || height > 16384))) {
        return refuse("a size the weave does not take (type %u, %llu x %u x %u, %u levels)", type, width, height, slices,
                      static_cast<unsigned>(mips));
    }
    unsigned block_bytes = 0;
    bool decoded = false;
    const bool blocks = texture_proof::block_compressed(format, block_bytes, decoded);
    const unsigned element_size = blocks ? block_bytes : element_bytes(format);
    if (element_size != 1 && element_size != 2 && element_size != 4 && element_size != 8 && element_size != 16) {
        return refuse("format %u, whose element size the weave does not know", format);
    }
    const unsigned view_format = view.Format ? static_cast<unsigned>(view.Format) : format;
    if (family_of(view_format) != family_of(format)) {
        return refuse("a view of format %u on a texture of format %u (another family)", view_format, format);
    }
    view.Format = static_cast<DXGI_FORMAT>(view_format);
    if (!address_library()) {
        return refuse("the address library is not beside the weave (whiwhi_addr.dll, scripts\\setup_addrlib.ps1)");
    }
    auto* device = static_cast<ID3D12Device*>(self->pc);

    D3D12_RESOURCE_DESC texture{};
    texture.Dimension = volume ? D3D12_RESOURCE_DIMENSION_TEXTURE3D : D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    texture.Width = width;
    texture.Height = height;
    texture.DepthOrArraySize = static_cast<UINT16>(slices);
    texture.MipLevels = mips;
    texture.Format = static_cast<DXGI_FORMAT>(family_of(format));
    texture.SampleDesc.Count = 1;
    const std::string shape = view_shape_fits(texture, view);
    if (!shape.empty()) {
        return refuse("%s", shape.c_str());
    }

    WhiwhiAddrSurface surface{};
    surface.mode = mode - 0x100;
    surface.kind = volume ? 2 : 1;
    surface.element_bits = element_size * 8;
    surface.width = blocks ? static_cast<std::uint32_t>((width + 3) / 4) : static_cast<std::uint32_t>(width);
    surface.height = blocks ? (height + 3) / 4 : height;
    surface.slices = slices;
    surface.levels = mips;
    WhiwhiAddrLevel levels[16] = {};
    std::uint64_t whole = 0;
    std::uint32_t alignment = 0;
    const int laid = g_layout(&surface, &whole, &alignment, levels);
    if (laid != 0 || !whole || whole > (1ull << 30)) {
        return refuse("the address library gave no layout (answer %d) for a texture of type %u, format %u, %u slice(s), "
                      "%u levels, layout number 0x%x",
                      laid, type, format, slices, static_cast<unsigned>(mips), mode);
    }

    // The parts of the PC texture: each level of each slice; of a volume, each level, its depth in it.
    const unsigned count = volume ? mips : mips * slices;
    std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> places(count);
    std::vector<UINT> row_counts(count);
    std::vector<UINT64> row_sizes(count);
    UINT64 rows_bytes = 0;
    device->GetCopyableFootprints(&texture, 0, count, 0, places.data(), row_counts.data(), row_sizes.data(), &rows_bytes);
    if (!rows_bytes || rows_bytes == ~0ull) {
        return refuse("the PC device names no rows for a texture of type %u, format %u, %u slice(s)", type, format,
                      slices);
    }
    for (unsigned level = 0; level < mips; ++level) {
        const unsigned layers = volume ? ((slices >> level) ? (slices >> level) : 1u) : 1u;
        if (levels[level].height_elements != row_counts[level] ||
            static_cast<UINT64>(levels[level].width_elements) * element_size != row_sizes[level] ||
            places[level].Footprint.Depth != layers) {
            return refuse("a texture whose levels the address library and the PC device count differently (type %u, "
                          "%llu x %u x %u, format %u, level %u)",
                          type, width, height, slices, format, level);
        }
    }

    // The bytes: by the image's page record, or, for a texture in ordinary memory, from that memory.
    const long long t0 = ticks();
    std::vector<std::uint8_t> bytes;
    unsigned named = 0;
    bool in_a_row = true;
    std::size_t have = 0;
    if (in_memory) {
        bytes.resize(static_cast<std::size_t>(whole));
        have = can_read(reinterpret_cast<const void*>(address), bytes.size()) &&
                       texture_proof::guarded_copy(bytes.data(), reinterpret_cast<const void*>(address), bytes.size())
                   ? bytes.size()
                   : 0;
    } else {
        have = texture_proof::through_page_record(address, static_cast<std::size_t>(whole), bytes, named, in_a_row);
    }
    const bool by_record = !in_memory && have != 0;
    g_read_ticks += ticks() - t0;
    if (have < whole) {
        if (in_memory) {
            return refuse("a texture in one of AMD's block arrangements in ordinary memory whose bytes cannot all be read");
        }
        return refuse(have ? "a texture only part of whose pages the image has shown"
                           : "a texture none of whose bytes can be found (no page shown at its address)");
    }

    // The same texture asked again: the same address, description, pool pages and a sample of the bytes.
    std::uint64_t print = 1469598103934665603ull;
    const auto mix = [&](const void* data, std::size_t count) {
        const auto* p = static_cast<const std::uint8_t*>(data);
        for (std::size_t i = 0; i < count; ++i) {
            print = (print ^ p[i]) * 1099511628211ull;
        }
    };
    for (std::size_t at = 0; at + 16 <= bytes.size(); at += 4096) {
        mix(bytes.data() + at, 16);
    }
    std::vector<unsigned long long> view_pages;
    for (unsigned long long page = address >> 16; by_record && page <= (address + whole - 1) >> 16; ++page) {
        unsigned pool_page = 0;
        whiwhi_d3d12_view_page(page << 16, &pool_page);
        mix(&pool_page, sizeof(pool_page));
        view_pages.push_back(page);
    }
    char key[160];
    std::snprintf(key, sizeof(key), "%s%llx|%u|%llu|%u|%u|%u|%u|%llx", in_memory ? "mem|" : "", address, type, width,
                  height, slices, static_cast<unsigned>(mips), format, static_cast<unsigned long long>(print));
    Made& made = g_made[key];
    const bool again = made.pc != nullptr;
    if (!again) {
        // Each part into rows, in ordinary memory (never read back from the card's memory).
        const long long t1 = ticks();
        std::vector<std::uint8_t> rows(static_cast<std::size_t>(rows_bytes));
        unsigned bad_level = 0;
        const int copied = archive_rows_from(surface, volume, slices, mips, places.data(), row_counts.data(), bytes,
                                             rows.data(), bad_level);
        g_rows_ticks += ticks() - t1;
        if (copied != 0) {
            g_made.erase(key);
            return refuse("the address library gave no rows (answer %d) for level %u of a texture of type %u, format %u",
                          copied, bad_level, type, format);
        }

        HRESULT hr = 0;
        ID3D12Resource* const pc = filled(device, texture, rows, places.data(), count, hr);
        if (!pc) {
            g_made.erase(key);
            return refuse("the PC device did not take a texture of type %u, %llu x %u x %u, %u levels, format %u (0x%lx)",
                          type, width, height, slices, static_cast<unsigned>(mips),
                          static_cast<unsigned>(texture.Format), static_cast<unsigned long>(hr));
        }
        made.pc = pc;
        made.bytes = rows_bytes;
        g_row_bytes += rows_bytes;
        if (lens::on() && row_counts[0]) {  // the largest level, as it was handed to the card
            char who[120];
            std::snprintf(who, sizeof(who), "%s, rearranged by AMD's rule (%u level%s)",
                          in_memory ? "a texture in AMD's arrangement in ordinary memory" : "archive texture",
                          static_cast<unsigned>(mips), mips == 1 ? "" : "s");
            lens::rows(who, static_cast<unsigned>(width), height, format, element_size, places[0].Footprint.RowPitch,
                       rows.data() + places[0].Offset,
                       static_cast<std::size_t>(row_counts[0] - 1) * places[0].Footprint.RowPitch +
                           static_cast<std::size_t>(row_sizes[0]),
                       address);
        }
        {
            std::lock_guard<std::mutex> pages(g_pages_lock);
            g_pages_under.insert(view_pages.begin(), view_pages.end());
        }
        follow::Texture followed;
        followed.pc = pc;
        followed.archive = true;
        followed.in_memory = in_memory;
        followed.address = address;
        followed.source_bytes = bytes.size();
        followed.surface = surface;
        followed.volume = volume;
        followed.slices = slices;
        followed.levels = mips;
        followed.row_counts = row_counts;
        followed.places = places;
        followed.rows_bytes = rows_bytes;
        followed.type = type;
        followed.width = width;
        followed.height = height;
        followed.depth = depth;
        followed.format = format;
        follow::add(device, std::move(followed), bytes);
    } else {
        ++g_taken_again;
    }

    const D3D12_CPU_DESCRIPTOR_HANDLE at{static_cast<SIZE_T>(handle_to_pc(destination, false))};
    device->CreateShaderResourceView(made.pc, &view, at);
    look::note(at.ptr, look::of_resource(1, in_memory ? "a texture in AMD's arrangement in ordinary memory"
                                            : volume  ? "an archive volume"
                                            : slices > 1 ? "an archive stack"
                                                         : "an archive texture",
                                         made.pc, static_cast<unsigned>(view.Format),
                                         static_cast<unsigned>(view.ViewDimension), address));
    speak_slots(destination, 1, 70);
    if (in_memory) {
        static std::set<std::string> kinds;
        char kind[96];
        std::snprintf(kind, sizeof(kind), "%u|%llu|%u|%u|%u|%u|%x", type, width, height, slices,
                      static_cast<unsigned>(mips), format, mode);
        if (kinds.size() < 32 && kinds.insert(kind).second) {
            logf("[file textures] view %llu answered, a texture in AMD's arrangement in ordinary memory: type %u, %llu x "
                 "%u x %u, %u level(s), format %u, layout number 0x%x, flags 0x%x, %llu bytes read from the memory at "
                 "0x%llx - %s; the view (format %u) written where the image named\n",
                 asked, type, width, height, slices, static_cast<unsigned>(mips), format, mode, flags,
                 static_cast<unsigned long long>(whole), address,
                 again ? "the PC texture already made for it is taken again" : "a PC texture made and filled, rearranged by AMD's rule",
                 view_format);
        }
    }
    // Every view's description begins with its first level and its count of levels, whatever its dimension.
    if (++g_answered <= 12) {
        logf("[file textures] view %llu answered: a texture of %llu x %u, %u level(s), format %u, layout number 0x%x, "
             "flags 0x%x at the image's 0x%llx (%s, %llu bytes as they lie) - %s, %llu bytes in rows; the view (format "
             "%u, levels %u from %u) written where the image named\n",
             asked, width, height, static_cast<unsigned>(mips), format, mode, flags, address,
             by_record ? (in_a_row ? "found by its page record, pool pages in a row" : "found by its page record")
                       : "ordinary memory",
             static_cast<unsigned long long>(whole),
             again ? "the PC texture already made for it is taken again" : "a PC texture made and filled",
             static_cast<unsigned long long>(made.bytes), view_format, view.Texture2D.MipLevels,
             view.Texture2D.MostDetailedMip);
    }
    if (volume || slices > 1) {
        const unsigned long long n = volume ? ++g_volumes_answered : ++g_stacks_answered;
        if (n <= 8) {
            logf("[file textures] view %llu answered: %s of %llu x %u x %u, %u level(s), format %u, layout number 0x%x "
                 "at the image's 0x%llx (%llu bytes as they lie, found by its page record) - %s, %llu bytes in rows; the "
                 "view (dimension %u, format %u, levels %u from %u) written where the image named\n",
                 asked, volume ? "a volume" : "a stack", width, height, slices, static_cast<unsigned>(mips), format, mode,
                 address, static_cast<unsigned long long>(whole),
                 again ? "the PC texture already made for it is taken again" : "a PC texture made and filled",
                 static_cast<unsigned long long>(made.bytes), static_cast<unsigned>(view.ViewDimension), view_format,
                 view.Texture2D.MipLevels, view.Texture2D.MostDetailedMip);
        }
    }
    return true;
}

// ---- a texture the program placed at an address and writes itself (resource slot 8, Map) ---------------------------
//
// ExCorvus, 2026-12-01 ("build it"). On the Windows console a texture the program placed at an address of its own IS
// that memory: Map answers the address, and the processor writes the pixels where the graphics chip reads them. Read in
// the program (its write request, fn 0x5121690, the call at image+0x5121891): it asks Map for subresource 0 only, adds
// the place of the level it wants by itself - from the layout block the weave's layout library gives for its own
// description - and writes its rows there; after its settings were saved it writes a table of 128 x 72 numbers so
// (format 41, 7 levels; fn 0x3259290). Until 2026-12-01 the weave refused that Map for a texture with a PC texture of its
// own (one not lying in the program's memory: more than one level, or drawn into), and the program wrote into address 0
// (image+0x3259358, the stops of 02:00 and 13:55). Now Map answers the address; and as on the PC the card reads its own
// copy, the texture joins the follow from its first Map: once a second its bytes are read again in the layout the
// program wrote them in (the layout library's rows), and a change is copied onto the card before the program's next
// lists. Not carried yet, said by name: a texture in AMD's arrangement (layout numbers 0x101 to 0x11f) - its address is
// still the answer.

// The description the program gave the layout library for this texture, as the PC texture and its layout number tell
// it; the layout block and total from the library.
bool mapped_layout(Wrap* self, WhiwhiXgDescription& d, unsigned char* block, unsigned long long& total) {
    using LayoutFn = int (*)(const WhiwhiXgDescription*, void*);
    using TotalFn = unsigned long long (*)(const WhiwhiXgDescription*);
    static const auto layout = reinterpret_cast<LayoutFn>(xg_function("whiwhi_xg_layout"));
    static const auto total_of = reinterpret_cast<TotalFn>(xg_function("whiwhi_xg_total_bytes"));
    const D3D12_RESOURCE_DESC t = static_cast<ID3D12Resource*>(self->pc)->GetDesc();
    if (t.Dimension < D3D12_RESOURCE_DIMENSION_TEXTURE1D || t.Dimension > D3D12_RESOURCE_DIMENSION_TEXTURE3D ||
        !layout || !total_of) {
        return false;
    }
    d = WhiwhiXgDescription{};
    d.type = static_cast<unsigned>(t.Dimension);  // 2, 3, 4: the library's numbers are the public dimensions
    d.width = t.Width;
    d.height = t.Height;
    d.depth_or_array = t.DepthOrArraySize;
    d.mips = t.MipLevels;
    d.format = static_cast<unsigned>(t.Format);
    d.samples = t.SampleDesc.Count;
    d.layout = self->console_layout;
    total = layout(&d, block) ? total_of(&d) : 0;
    return total != 0;
}

// Where subresource `subresource` lies from the texture's address, by the layout block.
bool mapped_offset(Wrap* self, unsigned subresource, unsigned long long& offset) {
    offset = 0;
    if (subresource == 0) {
        return true;
    }
    WhiwhiXgDescription d{};
    unsigned char block[WHIWHI_XG_LAYOUT_BYTES];
    unsigned long long total = 0;
    if (!mapped_layout(self, d, block, total) || !d.mips) {
        return false;
    }
    const unsigned mip = subresource % d.mips, slice = subresource / d.mips;
    if (mip >= 15 || (d.type == 4 && slice > 0)) {
        return false;
    }
    unsigned long long slice_stride = 0, mip_offset = 0;
    std::memcpy(&slice_stride, block + 0x10, 8);
    std::memcpy(&mip_offset, block + 0x38 + mip * 0x70 + 0x08, 8);
    offset = slice * slice_stride + mip_offset;
    return offset < total;
}

// From the first Map on, the follow carries what the program writes at the texture's address onto the card.
void carry_mapped(Wrap* self) {
    bool first = false;
    if (!self->carried.compare_exchange_strong(first, true)) {
        return;
    }
    static std::atomic<int> told{0};
    auto* pc = static_cast<ID3D12Resource*>(self->pc);
    const D3D12_RESOURCE_DESC t = pc->GetDesc();
    const auto say = [&](const char* what) {
        if (told.fetch_add(1) < 16) {
            logf("[file textures] Map: the texture the program placed at 0x%llx (dimension %u, %llu x %u x %u, %u "
                 "level(s), format %u, layout number 0x%x) - %s\n",
                 self->title_address, static_cast<unsigned>(t.Dimension), static_cast<unsigned long long>(t.Width),
                 t.Height, static_cast<unsigned>(t.DepthOrArraySize), static_cast<unsigned>(t.MipLevels),
                 static_cast<unsigned>(t.Format), self->console_layout, what);
        }
    };
    if (self->console_layout > 0x100 && self->console_layout < 0x120) {
        return say("answered with its address; its writes are NOT carried to the card yet: it lies in AMD's "
                   "arrangement, not in rows");
    }
    WhiwhiXgDescription d{};
    unsigned char block[WHIWHI_XG_LAYOUT_BYTES];
    unsigned long long total = 0;
    if (!mapped_layout(self, d, block, total) || total > (1ull << 28)) {
        return say("answered with its address; its writes are NOT carried to the card: the weave's layout library "
                   "does not lay it");
    }
    const bool volume = d.type == 4;
    const unsigned slices = volume ? 1u : (d.depth_or_array ? d.depth_or_array : 1u);
    const unsigned mips = d.mips;
    const unsigned count = mips * slices;
    ID3D12Device* device = nullptr;
    if (pc->GetDevice(IID_PPV_ARGS(&device)) != 0 || !device) {
        return say("answered with its address; its writes are NOT carried to the card: the PC texture names no device");
    }
    std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> places(count);
    std::vector<UINT> row_counts(count);
    std::vector<UINT64> row_sizes(count);
    UINT64 rows_bytes = 0;
    device->GetCopyableFootprints(&t, 0, count, 0, places.data(), row_counts.data(), row_sizes.data(), &rows_bytes);
    unsigned long long slice_stride = 0;
    std::memcpy(&slice_stride, block + 0x10, 8);
    std::vector<OwnPart> parts(count);
    for (unsigned slice = 0; slice < slices; ++slice) {
        for (unsigned mip = 0; mip < mips; ++mip) {
            const unsigned char* record = block + 0x38 + mip * 0x70;
            unsigned long long mip_offset = 0, flat_bytes = 0;
            unsigned row_bytes = 0;
            std::memcpy(&mip_offset, record + 0x08, 8);
            std::memcpy(&flat_bytes, record + 0x10, 8);
            std::memcpy(&row_bytes, record + 0x1c, 4);
            const unsigned index = mip + slice * mips;
            const unsigned long long from = slice * slice_stride + mip_offset;
            if (!rows_bytes || row_bytes != row_sizes[index] ||
                flat_bytes != static_cast<unsigned long long>(row_bytes) * row_counts[index] ||
                from + flat_bytes * places[index].Footprint.Depth > total) {
                device->Release();
                return say("answered with its address; its writes are NOT carried to the card: the weave's layout "
                           "library and the PC device count its rows differently");
            }
            parts[index] = OwnPart{from, flat_bytes, row_bytes, row_counts[index]};
        }
    }
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(total));
    if (!can_read(reinterpret_cast<const void*>(self->title_address), bytes.size()) ||
        !texture_proof::guarded_copy(bytes.data(), reinterpret_cast<const void*>(self->title_address), bytes.size())) {
        device->Release();
        return say("answered with its address; its writes are NOT carried to the card: its bytes cannot all be read");
    }
    // The follow holds a reference of its own: it copies into the texture for the rest of the run.
    pc->AddRef();
    follow::Texture followed;
    followed.pc = pc;
    followed.address = self->title_address;
    followed.source_bytes = bytes.size();
    followed.parts = std::move(parts);
    followed.places = std::move(places);
    followed.rows_bytes = rows_bytes;
    followed.type = d.type;
    followed.width = d.width;
    followed.height = d.height;
    followed.depth = d.depth_or_array;
    followed.format = d.format;
    follow::add(device, std::move(followed), bytes);
    device->Release();
    say("answered with its address, as the Windows console answers; what the program writes there is carried onto the "
        "card by the follow");
}

}  // namespace file_textures

// ---- the lens's eye on what the program's shaders write ---------------------------------------------------------
//
// ExCorvus, 2026-12-01: "can you test it by kinda extracting a frame from them?" What the program's shaders write and
// draw lies on the card only, in a PC texture of the weave's own (device slot 133, "a PC texture of its own instead";
// FINDINGS 2026-11-29: such targets "exist twice"), where the lens did not look. Here those textures (made at device
// slot 133 with the mark 'writable by compute' or 'render target', not depth, two- or three-dimensional, one sample)
// are copied back from the card after a submission of the program's that ran one of its own calculating jobs (queue
// slot 35, the program's own way to submit; also the public one, which it does not use): on the same queue, after the
// program's own lists, so that nothing runs beside the copy; at most every two seconds, at most
// six textures each time, at most thirty times in a run. Where a texture is held on the card is followed from the
// layout the program names when it makes it, through the barriers of list slot 26 (the newer kind of barrier does not
// pass through the weave). The pictures go to the helper's window (texture_proof.exe): a volume as its slices side by
// side with a black line between them, a large picture every second or fourth pixel. A picture that has shown content
// is copied in every round and shown each time it has changed, twelve times at most; one that was empty is shown when
// first copied and again when it has changed, four times at most. In memory only: nothing of the program is written to disk, and
// nothing the program is answered changes. On when the file %LOCALAPPDATA%\whiwhi\lens-written exists, or in a
// measuring run with the lens on.
namespace written_eye {

enum class Held { kCommon, kWritable, kTarget, kDepth };

Held held_of_layout(unsigned layout) {
    switch (layout) {
    case D3D12_BARRIER_LAYOUT_UNORDERED_ACCESS:
    case D3D12_BARRIER_LAYOUT_DIRECT_QUEUE_UNORDERED_ACCESS:
    case D3D12_BARRIER_LAYOUT_COMPUTE_QUEUE_UNORDERED_ACCESS:
        return Held::kWritable;
    case D3D12_BARRIER_LAYOUT_RENDER_TARGET:
        return Held::kTarget;
    case D3D12_BARRIER_LAYOUT_DEPTH_STENCIL_WRITE:
    case D3D12_BARRIER_LAYOUT_DEPTH_STENCIL_READ:
        return Held::kDepth;
    default:
        return Held::kCommon;
    }
}

Held held_of_state(D3D12_RESOURCE_STATES s) {
    if (s == D3D12_RESOURCE_STATE_UNORDERED_ACCESS) {
        return Held::kWritable;
    }
    if (s == D3D12_RESOURCE_STATE_RENDER_TARGET) {
        return Held::kTarget;
    }
    if (s & (D3D12_RESOURCE_STATE_DEPTH_WRITE | D3D12_RESOURCE_STATE_DEPTH_READ)) {
        return Held::kDepth;
    }
    return Held::kCommon;
}

D3D12_RESOURCE_STATES state_of(Held h) {
    return h == Held::kWritable ? D3D12_RESOURCE_STATE_UNORDERED_ACCESS
           : h == Held::kTarget ? D3D12_RESOURCE_STATE_RENDER_TARGET
                                : D3D12_RESOURCE_STATE_COMMON;
}

struct Watched {
    ID3D12Resource* pc = nullptr;
    unsigned long long address = 0;
    D3D12_RESOURCE_DESC desc{};
    Held held = Held::kCommon;
    bool gone = false;
    bool content = false;  // a copy of it held a byte that is not zero: it is looked at again in every round
    int copies = 0, sent = 0;
    std::uint64_t print = 0;
};

// What a command list did that the eye follows, from its recording to its execution.
struct Notes {
    std::vector<std::pair<ID3D12Resource*, Held>> after;  // its transitions of watched textures, in order
    bool ran_job = false;                                 // it ran a calculating job of the program's
};

struct Piece {
    std::size_t index = 0;
    ID3D12Resource* pc = nullptr;  // one reference of the eye's own while the copy is on its way
    D3D12_RESOURCE_DESC desc{};
    unsigned long long address = 0;
    Held held = Held::kCommon;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT place{};
    UINT rows = 0;
    bool ok = false;
    int copy = 0;
};

// One list and allocator of the weave's own for each kind of queue the program's jobs run on (direct, compute).
struct Ours {
    bool tried = false, ready = false;
    ID3D12CommandAllocator* allocator = nullptr;
    ID3D12GraphicsCommandList* list = nullptr;
};

// A picture with content (ExCorvus, 2026-12-01: "the video shows them by turning around instead of folding them") is
// copied in every round and shown each time it has changed, up to twelve times; an empty one is shown once, and again
// only if it changes.
constexpr int kMostRounds = 30, kMostPieces = 6, kMostSends = 4, kMostCopies = 10, kMostSendsContent = 12,
              kMostCopiesContent = 30;

bool looks_again(const Watched& w) {
    return w.content ? (w.copies < kMostCopiesContent && w.sent < kMostSendsContent)
                     : (w.copies < kMostCopies && w.sent < kMostSends);
}
constexpr unsigned long long kMostReadback = 192ull << 20, kMostPicture = 8ull << 20;

SRWLOCK g_lock = SRWLOCK_INIT;
std::vector<Watched> g_watched;
std::unordered_map<const ID3D12Resource*, std::size_t> g_index;
std::unordered_map<const void*, Notes> g_notes;
Ours g_ours[2];
ID3D12Fence* g_fence = nullptr;
UINT64 g_value = 0;
bool g_in_flight = false, g_off = false, g_thread = false;
int g_rounds = 0;
double g_last = -1.0;
// The round on its way to the eye's thread.
ID3D12Resource* g_readback = nullptr;
UINT64 g_readback_bytes = 0;
std::vector<Piece> g_pieces;
UINT64 g_round_value = 0;
double g_round_seconds = 0;

bool on() {
    static const bool value = [] {
        if (lens::on()) {
            return true;
        }
        char base[MAX_PATH] = {};
        const DWORD n = GetEnvironmentVariableA("LOCALAPPDATA", base, MAX_PATH);
        if (!n || n >= MAX_PATH) {
            return false;
        }
        const std::string file = std::string(base) + "\\whiwhi\\lens-written";
        const bool there = GetFileAttributesA(file.c_str()) != INVALID_FILE_ATTRIBUTES;
        if (there) {
            logf("[lens] the eye on what the program's shaders write is on (%s is there)\n", file.c_str());
        }
        return there;
    }();
    return value;
}

void watch(ID3D12Resource* pc, unsigned long long address, const D3D12_RESOURCE_DESC1& d, unsigned layout) {
    if (!on() || !pc) {
        return;
    }
    const unsigned flags = static_cast<unsigned>(d.Flags);
    if (!(flags & (D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS | D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET)) ||
        (flags & D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL) || d.SampleDesc.Count != 1 ||
        (d.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D && d.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE3D) ||
        !row_texture_pixel_bytes(d.Format)) {
        return;
    }
    AcquireSRWLockExclusive(&g_lock);
    if (!g_off && g_watched.size() < 512 && !g_index.count(pc)) {
        Watched w;
        w.pc = pc;
        w.address = address;
        std::memcpy(&w.desc, &d, sizeof(D3D12_RESOURCE_DESC));
        w.held = held_of_layout(layout);
        g_index[pc] = g_watched.size();
        g_watched.push_back(w);
    }
    ReleaseSRWLockExclusive(&g_lock);
}

void forget(const void* pc) {
    if (!on() || !pc) {
        return;
    }
    AcquireSRWLockExclusive(&g_lock);
    const auto it = g_index.find(static_cast<const ID3D12Resource*>(pc));
    if (it != g_index.end()) {
        g_watched[it->second].gone = true;
        g_watched[it->second].pc = nullptr;
        g_index.erase(it);
    }
    ReleaseSRWLockExclusive(&g_lock);
}

void note_barriers(const void* list, const D3D12_RESOURCE_BARRIER* pc, unsigned count) {
    if (!on() || !pc) {
        return;
    }
    AcquireSRWLockExclusive(&g_lock);
    if (!g_index.empty()) {
        for (unsigned i = 0; i < count; ++i) {
            if (pc[i].Type == D3D12_RESOURCE_BARRIER_TYPE_TRANSITION && g_index.count(pc[i].Transition.pResource)) {
                g_notes[list].after.emplace_back(pc[i].Transition.pResource, held_of_state(pc[i].Transition.StateAfter));
            }
        }
    }
    ReleaseSRWLockExclusive(&g_lock);
}

void note_job(const void* list) {
    if (!on() || !list) {
        return;
    }
    AcquireSRWLockExclusive(&g_lock);
    g_notes[list].ran_job = true;
    ReleaseSRWLockExclusive(&g_lock);
}

// The picture of a piece as the helper shows it: a volume's slices side by side with a black line between them, a
// flat picture whole or every second or fourth pixel.
bool picture(const Piece& p, const std::uint8_t* base, double at, lens::Item& item) {
    const unsigned element = row_texture_pixel_bytes(p.desc.Format);
    if (!element) {
        return false;
    }
    const unsigned w = static_cast<unsigned>(p.desc.Width), h = p.desc.Height;
    const std::size_t pitch = p.place.Footprint.RowPitch;
    const std::uint8_t* from = base + p.place.Offset;
    char who[240];
    if (p.desc.Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE3D) {
        const unsigned depth = p.place.Footprint.Depth;
        unsigned columns = 1;
        while (columns * columns < depth) {
            ++columns;
        }
        const unsigned rows = (depth + columns - 1) / columns;
        const unsigned wide = columns * w + (columns - 1), high = rows * h + (rows - 1);
        if (static_cast<unsigned long long>(wide) * high * element > kMostPicture) {
            return false;
        }
        item.bytes.assign(static_cast<std::size_t>(wide) * high * element, 0);
        for (unsigned z = 0; z < depth; ++z) {
            const unsigned x0 = (z % columns) * (w + 1), y0 = (z / columns) * (h + 1);
            for (unsigned y = 0; y < h; ++y) {
                std::memcpy(item.bytes.data() + (static_cast<std::size_t>(y0 + y) * wide + x0) * element,
                            from + (static_cast<std::size_t>(z) * p.rows + y) * pitch, static_cast<std::size_t>(w) * element);
            }
        }
        std::snprintf(who, sizeof(who),
                      "what the program's shaders wrote, copied back from the card: a volume %u x %u x %u, its %u "
                      "slices side by side (copy %d, %.1f s)",
                      w, h, depth, depth, p.copy, at);
        item.width = wide;
        item.height = high;
    } else {
        unsigned step = 1;
        while (static_cast<unsigned long long>(w / step) * (h / step) * element > kMostPicture) {
            step *= 2;
        }
        const unsigned wide = w / step, high = h / step;
        if (!wide || !high) {
            return false;
        }
        item.bytes.resize(static_cast<std::size_t>(wide) * high * element);
        for (unsigned y = 0; y < high; ++y) {
            for (unsigned x = 0; x < wide; ++x) {
                std::memcpy(item.bytes.data() + (static_cast<std::size_t>(y) * wide + x) * element,
                            from + static_cast<std::size_t>(y) * step * pitch + static_cast<std::size_t>(x) * step * element,
                            element);
            }
        }
        char every[40] = "";
        if (step > 1) {
            std::snprintf(every, sizeof(every), ", every %u. pixel", step);
        }
        std::snprintf(who, sizeof(who), "what the program's shaders %s, copied back from the card: %u x %u%s (copy %d, %.1f s)",
                      (p.desc.Flags & D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET) ? "draw into" : "write into", w, h, every,
                      p.copy, at);
        item.width = wide;
        item.height = high;
    }
    item.who = who;
    item.format = static_cast<unsigned>(p.desc.Format);
    item.element_bytes = element;
    item.row_bytes = item.width * element;
    item.address = p.address;
    return true;
}

void stop(const char* why, HRESULT hr) {
    logf("[lens] the eye on what the program's shaders write stops: %s (0x%lx)\n", why, static_cast<unsigned long>(hr));
    AcquireSRWLockExclusive(&g_lock);
    g_off = true;
    ReleaseSRWLockExclusive(&g_lock);
}

// The eye's own thread: waits until the card has done a round's copy, then shows each picture that is new or changed.
void eye() {
    for (;;) {
        Sleep(50);
        ID3D12Resource* readback = nullptr;
        UINT64 value = 0, bytes = 0;
        double at = 0;
        AcquireSRWLockShared(&g_lock);
        readback = g_readback;
        value = g_round_value;
        bytes = g_readback_bytes;
        at = g_round_seconds;
        ReleaseSRWLockShared(&g_lock);
        if (!readback) {
            continue;
        }
        for (int waited = 0; g_fence->GetCompletedValue() < value && waited < 400; ++waited) {
            Sleep(50);
        }
        const UINT64 reached = g_fence->GetCompletedValue();
        if (reached < value || reached == ~0ull) {
            // The card is not done (or the device is gone): the buffer and the textures' references stay, unused.
            stop(reached == ~0ull ? "the graphics device is gone" : "the card did not finish a copy within 20 s",
                 0x80004005L);
            return;
        }
        std::vector<Piece> pieces;
        AcquireSRWLockExclusive(&g_lock);
        pieces = std::move(g_pieces);
        g_pieces.clear();
        g_readback = nullptr;
        ReleaseSRWLockExclusive(&g_lock);
        void* mapped = nullptr;
        const D3D12_RANGE all{0, static_cast<SIZE_T>(bytes)};
        const HRESULT hr = readback->Map(0, &all, &mapped);
        unsigned shown = 0, copied = 0;
        bool helper_gone = false;
        for (Piece& p : pieces) {
            lens::Item item;
            if (hr == 0 && mapped && p.ok && picture(p, static_cast<const std::uint8_t*>(mapped), at, item)) {
                ++copied;
                std::uint64_t print = 1469598103934665603ull;
                for (std::uint8_t b : item.bytes) {
                    print = (print ^ b) * 1099511628211ull;
                }
                const bool has = std::any_of(item.bytes.begin(), item.bytes.end(), [](std::uint8_t b) { return b != 0; });
                bool send = false;
                AcquireSRWLockExclusive(&g_lock);
                Watched& w = g_watched[p.index];
                w.content = w.content || has;
                if (w.sent < (w.content ? kMostSendsContent : kMostSends) && (w.sent == 0 || print != w.print)) {
                    w.print = print;
                    ++w.sent;
                    send = true;
                }
                ReleaseSRWLockExclusive(&g_lock);
                if (send && !helper_gone) {
                    if (lens::send(item)) {
                        ++shown;
                    } else {
                        helper_gone = true;
                    }
                }
            }
            p.pc->Release();
        }
        if (mapped) {
            const D3D12_RANGE none{0, 0};
            readback->Unmap(0, &none);
        }
        readback->Release();
        logf("[lens] %.1f s: %u of %zu picture(s) of the program's copied back from the card after one of its "
             "calculating jobs ran; %u shown in the helper's window (new or changed)\n",
             at, copied, pieces.size(), shown);
        if (helper_gone) {
            stop("the helper's window is gone", 0);
        }
        AcquireSRWLockExclusive(&g_lock);
        g_in_flight = false;
        ++g_rounds;
        g_last = flow::run_seconds();
        const bool off = g_off;
        ReleaseSRWLockExclusive(&g_lock);
        if (off) {
            return;
        }
    }
}

// Records and submits one round: each piece moved from where it is held to a copy source, copied into a buffer the
// CPU can read, moved back; then the fence, which the eye's thread waits for.
void submit(ID3D12CommandQueue* queue, std::vector<Piece> pieces) {
    const auto let_go = [&](const char* why, HRESULT hr) {
        for (Piece& p : pieces) {
            p.pc->Release();
        }
        AcquireSRWLockExclusive(&g_lock);
        g_in_flight = false;
        ReleaseSRWLockExclusive(&g_lock);
        if (why) {
            stop(why, hr);
        }
    };
    const D3D12_COMMAND_QUEUE_DESC qd = queue->GetDesc();
    const bool direct = qd.Type == D3D12_COMMAND_LIST_TYPE_DIRECT;
    if (!direct && qd.Type != D3D12_COMMAND_LIST_TYPE_COMPUTE) {
        return let_go(nullptr, 0);
    }
    ID3D12Device* device = nullptr;
    HRESULT hr = queue->GetDevice(IID_PPV_ARGS(&device));
    if (hr != 0 || !device) {
        return let_go("the program's queue names no device", hr);
    }
    Ours& o = g_ours[direct ? 0 : 1];
    if (!o.tried) {
        o.tried = true;
        hr = device->CreateCommandAllocator(qd.Type, IID_PPV_ARGS(&o.allocator));
        if (hr == 0) {
            hr = device->CreateCommandList(0, qd.Type, o.allocator, nullptr, IID_PPV_ARGS(&o.list));
        }
        if (hr == 0) {
            hr = o.list->Close();
        }
        o.ready = hr == 0;
    }
    if (o.ready && !g_fence) {
        hr = device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g_fence));
    }
    if (!o.ready || !g_fence) {
        device->Release();
        return let_go("no list of the weave's own for the copy", hr);
    }
    UINT64 total = 0;
    for (Piece& p : pieces) {
        // A render target cannot be moved on a compute queue's list; a depth target is not watched.
        if (!direct && p.held == Held::kTarget) {
            continue;
        }
        UINT64 row_bytes = 0, bytes = 0;
        device->GetCopyableFootprints(&p.desc, 0, 1, total, &p.place, &p.rows, &row_bytes, &bytes);
        if (bytes == 0 || bytes == ~0ull || total + bytes > kMostReadback) {
            continue;
        }
        p.ok = true;
        total = (total + bytes + 511) & ~511ull;
    }
    if (!total) {
        device->Release();
        return let_go(nullptr, 0);
    }
    D3D12_HEAP_PROPERTIES readable{};
    readable.Type = D3D12_HEAP_TYPE_READBACK;
    D3D12_RESOURCE_DESC buffer{};
    buffer.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    buffer.Width = total;
    buffer.Height = 1;
    buffer.DepthOrArraySize = 1;
    buffer.MipLevels = 1;
    buffer.SampleDesc.Count = 1;
    buffer.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ID3D12Resource* readback = nullptr;
    hr = device->CreateCommittedResource(&readable, D3D12_HEAP_FLAG_NONE, &buffer, D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                         IID_PPV_ARGS(&readback));
    device->Release();
    if (hr != 0 || !readback) {
        return let_go("the PC device made no buffer to copy into", hr);
    }
    hr = o.allocator->Reset();
    if (hr == 0) {
        hr = o.list->Reset(o.allocator, nullptr);
    }
    if (hr != 0) {
        readback->Release();
        return let_go("the weave's own list could not be opened", hr);
    }
    for (Piece& p : pieces) {
        if (!p.ok) {
            continue;
        }
        D3D12_RESOURCE_BARRIER move{};
        move.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        move.Transition.pResource = p.pc;
        move.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        move.Transition.StateBefore = state_of(p.held);
        move.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
        o.list->ResourceBarrier(1, &move);
        D3D12_TEXTURE_COPY_LOCATION to{}, from{};
        to.pResource = readback;
        to.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        to.PlacedFootprint = p.place;
        from.pResource = p.pc;
        from.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        from.SubresourceIndex = 0;
        o.list->CopyTextureRegion(&to, 0, 0, 0, &from, nullptr);
        std::swap(move.Transition.StateBefore, move.Transition.StateAfter);
        o.list->ResourceBarrier(1, &move);
    }
    hr = o.list->Close();
    if (hr != 0) {
        readback->Release();
        return let_go("the weave's own list could not be closed", hr);
    }
    ID3D12CommandList* const lists[] = {o.list};
    queue->ExecuteCommandLists(1, lists);
    hr = queue->Signal(g_fence, ++g_value);
    if (hr != 0) {
        // The copy is on the queue: the buffer and the references stay, unused.
        stop("the program's queue took no fence after the copy", hr);
        return;
    }
    AcquireSRWLockExclusive(&g_lock);
    g_readback = readback;
    g_readback_bytes = total;
    g_pieces = std::move(pieces);
    g_round_value = g_value;
    g_round_seconds = flow::run_seconds();
    const bool start = !g_thread;
    g_thread = true;
    ReleaseSRWLockExclusive(&g_lock);
    if (start) {
        std::thread(eye).detach();
    }
}

// After the program's lists went to a queue: their transitions of watched textures are taken as done, in the order
// the lists were handed over; and when one of them ran a calculating job of the program's, a round may be copied.
void after_execute(ID3D12CommandQueue* queue, unsigned count, void* const* lists) {
    if (!on() || !queue || !lists) {
        return;
    }
    bool ran = false;
    std::vector<Piece> pieces;
    AcquireSRWLockExclusive(&g_lock);
    for (unsigned i = 0; i < count; ++i) {
        const auto it = g_notes.find(lists[i]);
        if (it == g_notes.end()) {
            continue;
        }
        for (const auto& t : it->second.after) {
            const auto w = g_index.find(t.first);
            if (w != g_index.end()) {
                g_watched[w->second].held = t.second;
            }
        }
        ran = ran || it->second.ran_job;
        g_notes.erase(it);
    }
    const double now = flow::run_seconds();
    if (ran && !g_off && !g_in_flight && g_rounds < kMostRounds && (g_last < 0 || now - g_last >= 2.0)) {
        // Pictures with content first, in every round; then never copied, then the fewest copies; volumes before flat
        // pictures; the small before the large.
        std::vector<std::size_t> order;
        for (std::size_t i = 0; i < g_watched.size(); ++i) {
            const Watched& w = g_watched[i];
            if (!w.gone && w.pc && w.held != Held::kDepth && looks_again(w)) {
                order.push_back(i);
            }
        }
        std::stable_sort(order.begin(), order.end(), [](std::size_t a, std::size_t b) {
            const Watched& x = g_watched[a];
            const Watched& y = g_watched[b];
            if (x.content != y.content) {
                return x.content;
            }
            if (x.copies != y.copies) {
                return x.copies < y.copies;
            }
            const bool vx = x.desc.Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE3D;
            const bool vy = y.desc.Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE3D;
            if (vx != vy) {
                return vx;
            }
            return x.desc.Width * x.desc.Height < y.desc.Width * y.desc.Height;
        });
        for (std::size_t k = 0; k < order.size() && pieces.size() < static_cast<std::size_t>(kMostPieces); ++k) {
            Watched& w = g_watched[order[k]];
            Piece p;
            p.index = order[k];
            p.pc = w.pc;
            p.desc = w.desc;
            p.address = w.address;
            p.held = w.held;
            p.copy = ++w.copies;
            p.pc->AddRef();
            pieces.push_back(p);
        }
        g_in_flight = !pieces.empty();
    }
    ReleaseSRWLockExclusive(&g_lock);
    if (!pieces.empty()) {
        submit(queue, std::move(pieces));
    }
}

}  // namespace written_eye

void __stdcall w_device_slot70(Wrap* self, const unsigned char* block_a, const unsigned char* block_b,
                               unsigned long long destination) {
    const span_asker::Scope asker("device slot 70", _ReturnAddress());
    static std::atomic<int> shown{0};
    static std::atomic<int> textures{0};
    if (!block_a || !block_b) {
        return;
    }
    unsigned type = 0;
    std::memcpy(&type, block_a, sizeof(type));
    if (type != 1) {
        if (!file_textures::answer(self, block_a, block_b, destination)) {
            if (few(textures)) {
                logf("device slot 70: a texture view (block A type %u) - not answered (the reason is said once in a "
                     "[file textures] line)\n",
                     type);
            }
            if (writers::on()) {
                writers::note_unanswered(destination, 70);
            }
        }
        // Measuring run: which texture views are asked for - the texture's description (block A, the same
        // structure the texture layout library is handed; old map, not re-read), the view's dimension,
        // and whether the texture's address lies on a 4 KiB boundary. Each different one once, with a count at the
        // end of every power of two of requests. Nothing is answered differently.
        if (measuring() && can_read(block_a, 0x38) && can_read(block_b, 0x30)) {
            unsigned long long width = 0, at = 0;
            unsigned height = 0, format = 0, mode = 0, flags = 0, view_format = 0, view_dimension = 0;
            unsigned short depth = 0, mips = 0;
            std::memcpy(&width, block_a + 0x10, 8);
            std::memcpy(&height, block_a + 0x18, 4);
            std::memcpy(&depth, block_a + 0x1c, 2);
            std::memcpy(&mips, block_a + 0x1e, 2);
            std::memcpy(&format, block_a + 0x20, 4);
            std::memcpy(&mode, block_a + 0x2c, 4);
            std::memcpy(&flags, block_a + 0x30, 4);
            std::memcpy(&view_format, block_b, 4);
            std::memcpy(&view_dimension, block_b + 4, 4);
            std::memcpy(&at, block_b + 0x28, 8);
            texture_proof::note(type, width, height, depth, mips, format, mode, at);
            char key[240];
            std::snprintf(key, sizeof(key),
                          "type %u, %llu x %u x %u, %u mips, format %u, layout number 0x%x, flags 0x%x; view dimension "
                          "%u, format %u; its address %s",
                          type, width, height, static_cast<unsigned>(depth), static_cast<unsigned>(mips), format, mode,
                          flags, view_dimension, view_format,
                          !at ? "is 0" : (at & 0xFFFull) ? "is not on a 4 KiB boundary" : "is on a 4 KiB boundary");
            // What each kind really is (ExCorvus, 2026-11-29: "even the descriptions of the kinds of textures are
            // wrong ... we need to analyze what these liars really are"): how often it is asked, from where in the
            // image, where its bytes lie and what they hold when it is first asked. Read only, into the log only.
            struct Kind {
                unsigned long long count = 0;
                unsigned number = 0;
                std::set<void*> callers;
            };
            static std::mutex lock;
            static std::map<std::string, Kind> kinds;
            static unsigned long long asked = 0;
            void* const caller = _ReturnAddress();
            std::lock_guard<std::mutex> hold(lock);
            const unsigned long long n = ++asked;
            Kind& kind = kinds[key];
            const bool first = ++kind.count == 1;
            if (kind.callers.size() < 4) {
                kind.callers.insert(caller);
            }
            if (first && kinds.size() <= 96) {
                kind.number = static_cast<unsigned>(kinds.size());
                logf("[texture views] request %llu, a new kind: %s\n", n, key);
                unsigned block = 0;
                bool decoded = false;
                const bool blocks = texture_proof::block_compressed(format, block, decoded);
                const unsigned long long element = blocks ? block : element_bytes(format);
                const unsigned long long elements =
                    blocks ? ((width + 3) / 4) * ((height + 3) / 4) : width * static_cast<unsigned long long>(height);
                const unsigned long long level0 = elements * element * (depth ? depth : 1);
                const std::size_t want = static_cast<std::size_t>((std::min)(level0 ? level0 : 64ull, 4096ull));
                std::vector<std::uint8_t> bytes;
                unsigned named = 0;
                bool in_a_row = true;
                std::size_t have = at ? texture_proof::through_page_record(at, want, bytes, named, in_a_row) : 0;
                const char* lies = "found by the image's page record";
                if (!have && at && can_read(reinterpret_cast<const void*>(at), want)) {
                    bytes.resize(want);
                    have = texture_proof::guarded_copy(bytes.data(), reinterpret_cast<const void*>(at), want) ? want : 0;
                    lies = "in ordinary memory of the process";
                }
                if (!have) {
                    logf("[texture views]   kind %u (returns to %p): level 0 would be %llu bytes; nothing can be read "
                         "at its address 0x%llx (no page shown, no memory)\n",
                         kind.number, caller, level0, at);
                } else {
                    std::size_t not_zero = 0;
                    std::set<std::uint32_t> words;
                    for (std::size_t i = 0; i < have; ++i) {
                        not_zero += bytes[i] != 0;
                    }
                    for (std::size_t i = 0; i + 4 <= have && words.size() < 9; i += 4) {
                        std::uint32_t w = 0;
                        std::memcpy(&w, bytes.data() + i, 4);
                        words.insert(w);
                    }
                    char start[100] = {};
                    int used = 0;
                    for (std::size_t i = 0; i < have && i < 24 && used < 90; ++i) {
                        used += std::snprintf(start + used, sizeof(start) - used, "%02x%s", bytes[i],
                                              (i & 3) == 3 ? " " : "");
                    }
                    logf("[texture views]   kind %u (returns to %p): level 0 would be %llu bytes; its bytes are %s at "
                         "0x%llx; of the first %zu, %zu are not zero, %s%zu different 32-bit value(s); they start %s\n",
                         kind.number, caller, level0, lies, at, have, not_zero, words.size() >= 9 ? "at least " : "",
                         words.size(), start);
                }
            }
            if ((n & (n - 1)) == 0) {
                logf("[texture views] %llu asked so far, %zu different kinds\n", n, kinds.size());
                if (n >= 64) {
                    std::vector<const std::pair<const std::string, Kind>*> by_count;
                    for (const auto& k : kinds) {
                        by_count.push_back(&k);
                    }
                    std::sort(by_count.begin(), by_count.end(),
                              [](const auto* a, const auto* b) { return a->second.count > b->second.count; });
                    for (std::size_t i = 0; i < by_count.size() && i < 24; ++i) {
                        char from[120] = {};
                        int used = 0;
                        for (void* c : by_count[i]->second.callers) {
                            used += std::snprintf(from + used, sizeof(from) - used, " %p", c);
                        }
                        logf("[texture views]   asked %llu time(s), from%s: kind %u = %.110s\n",
                             by_count[i]->second.count, from, by_count[i]->second.number, by_count[i]->first.c_str());
                    }
                }
            }
        }
        return;
    }
    unsigned long long bytes = 0;
    unsigned long long address = 0;
    std::memcpy(&bytes, block_a + 0x10, sizeof(bytes));
    std::memcpy(&address, block_b + 0x28, sizeof(address));
    D3D12_SHADER_RESOURCE_VIEW_DESC view{};
    static_assert(sizeof(view) == 0x28, "the public view description is the first 0x28 bytes of block B");
    std::memcpy(&view, block_b, sizeof(view));
    unsigned long long delta = 0;
    HRESULT hr = 0;
    ID3D12Resource* resource = address && bytes ? view_buffer(self, address, bytes, delta, hr) : nullptr;
    if (!resource) {
        if (few(shown, 8)) {
            logf("device slot 70: no PC buffer could be made for the program's buffer at 0x%llx (%llu bytes) (0x%lx) - "
                 "no view made\n",
                 address, bytes, static_cast<unsigned long>(hr));
        }
        return;
    }
    if (delta) {
        const unsigned element = (view.Buffer.Flags & D3D12_BUFFER_SRV_FLAG_RAW) ? 4u
                                 : view.Buffer.StructureByteStride   ? view.Buffer.StructureByteStride
                                                                     : element_bytes(view.Format);
        if (!element || delta % element) {
            if (few(shown, 8)) {
                logf("device slot 70: the buffer at 0x%llx lies 0x%llx bytes after a 64 KiB boundary, not a whole "
                     "number of elements (%u bytes) - no view made\n",
                     address, delta, element);
            }
            return;
        }
        view.Buffer.FirstElement += delta / element;
    }
    const D3D12_CPU_DESCRIPTOR_HANDLE at{static_cast<SIZE_T>(handle_to_pc(destination, false))};
    static_cast<ID3D12Device*>(self->pc)->CreateShaderResourceView(resource, &view, at);
    if (look::on()) {
        look::Seen seen;
        seen.kind = 1;
        seen.source = "a buffer view of the program's memory (device slot 70)";
        seen.view_format = static_cast<unsigned>(view.Format);
        seen.view_dimension = static_cast<unsigned>(view.ViewDimension);
        seen.address = address;
        seen.bytes = bytes;
        look::note(at.ptr, seen);
    }
    speak_slots(destination, 1, 70);
    if (few(shown, 8)) {
        logf("device slot 70: a buffer view of the image's memory at 0x%llx (%llu bytes, format %u, first element "
             "%llu, %u elements) made on the PC device (no copy)\n",
             address, bytes, static_cast<unsigned>(view.Format),
             static_cast<unsigned long long>(view.Buffer.FirstElement), view.Buffer.NumElements);
    }
}

// The image sets resource flag bits above the ones the public D3D12_RESOURCE_FLAGS has. What they ask of the
// console is not known; they are taken off before the PC device sees the description, and each new set of such
// bits is logged once.
unsigned public_resource_flags(unsigned flags, const char* where) {
    const unsigned known = 0x1FF;
    const unsigned extra = flags & ~known;
    if (extra) {
        static std::mutex lock;
        static std::set<unsigned> seen;
        bool first = false;
        {
            std::lock_guard<std::mutex> guard(lock);
            first = seen.insert(extra).second;
        }
        if (first) {
            logf("%s: resource flag bits 0x%x are console-only; they are not understood and not applied\n", where,
                 extra);
        }
    }
    return flags & known;
}

// A function of the weave's texture layout library (xg_xs.dll, beside this library).
void* xg_function(const char* name) {
    static const HMODULE xg = []() -> HMODULE {
        if (const HMODULE loaded = GetModuleHandleA("xg_xs.dll")) {
            return loaded;
        }
        HMODULE self = nullptr;
        char path[MAX_PATH * 2] = {};
        if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                reinterpret_cast<LPCSTR>(&g_wraps_lock), &self) ||
            !GetModuleFileNameA(self, path, sizeof(path))) {
            return nullptr;
        }
        std::string beside = path;
        const std::size_t slash = beside.find_last_of("\\/");
        beside = (slash == std::string::npos ? std::string() : beside.substr(0, slash + 1)) + "xg_xs.dll";
        return LoadLibraryA(beside.c_str());
    }();
    return xg ? reinterpret_cast<void*>(GetProcAddress(xg, name)) : nullptr;
}

// Device slot 25, GetResourceAllocationInfo(visible mask, count, descriptions): returns a 16-byte structure, so
// the place for it comes first and the device second (measured).
//
// What the image does with the answer (measured, the texture creation function at +0x193de10 and the function at
// +0x343e80 that makes this call): it sets aside that many bytes of its OWN memory with that alignment, has the
// texture layout library copy the texture's rows into that memory, and later names the memory's address in the
// views it creates. For a texture with starting data no resource object is created at all: on the console a
// texture is memory plus a description. It asks for alignment 0x1000 first when its own estimate is small and
// asks again without it unless the answer's alignment is 0x1000; it stops itself when the size does not fit in
// 32 bits.
//
// So for a texture the answer has to be the size of the texture's bytes in the layout those bytes will have in
// the image's memory, which is the texture library's layout for the description (xg_xs.h): for a description in
// one of AMD's block modes (layout number 0x101 to 0x11f) the Windows console's own arrangement and size, since
// 2026-11-30; for rows (0x100) the library's untiled layout. A description whose layout field is 0 (the public
// "layout unknown": the device chooses) gets, since 2026-11-30 evening (ExCorvus: "let's do the textures, yes"),
// the arrangement the Windows console's device chooses - AMD's public address library's own chooser, asked through
// the texture library (whiwhi_xg_device_layout) - and the size of that arrangement. Until then it was answered with
// rows, the PC's answer, and the image then asked its archive for a quarter of a packed piece and stopped itself at
// its own check (FINDINGS 2026-11-30, "where the length of the range at the stop comes from"). The answer is that
// library's total for the description, rounded up to the alignment: 0x1000 when the image asks for it, 64 KiB
// otherwise, and never less than the arrangement's own (64 KiB for a 64 KiB block mode). It is not what the PC device
// would need for a texture of its own. A description the texture library does not answer gets the public failure
// value (a size of all ones). A buffer has no layout; its description goes to the PC device, without the console-only
// flag bits.
// The size readings (ExCorvus, 2026-12-01: "i think the textureproof textzres might be the key to this. let's test it";
// "no, exactly let's buld it"). As a Series S the program's texture pool (fn 0x2473e20) stops itself because the
// textures it plans need more than its room, though no answer is out of the ordinary. Every texture size answer of
// this library is written, one line each, to %LOCALAPPDATA%\whiwhi\sizes\sizes-<process>.txt on this PC (descriptions
// and numbers only, nothing of the program's bytes): the time, the thread, which slot asked, the description, the
// arrangement the program named and the one answered, what kind of texture it is (one in a block arrangement the
// program names, the texture proof's kind; one whose arrangement the device chooses; one in rows), what it is used as
// (drawn into, depth, written by shaders, read only), the program's own flag bits, the size and alignment answered,
// and its plain rows. Each line is written out at once, so the lines before a stop are kept.
namespace size_readings {
std::mutex g_lock;
FILE* g_file = nullptr;
bool g_tried = false;

void note(const char* where, const D3D12_RESOURCE_DESC& d, unsigned program_layout, unsigned answered_layout,
          unsigned long long bytes, unsigned long long alignment, unsigned long long rows) {
    std::lock_guard<std::mutex> hold(g_lock);
    if (!g_tried) {
        g_tried = true;
        char base[MAX_PATH] = {};
        const DWORD n = GetEnvironmentVariableA("LOCALAPPDATA", base, MAX_PATH);
        if (n && n < MAX_PATH) {
            const std::string folder = std::string(base) + "\\whiwhi\\sizes";
            CreateDirectoryA(folder.c_str(), nullptr);
            const std::string path = folder + "\\sizes-" + std::to_string(GetCurrentProcessId()) + ".txt";
            g_file = std::fopen(path.c_str(), "w");
            if (g_file) {
                std::fprintf(g_file, "seconds\tthread\tasked at\tdimension\twidth\theight\tdepth or slices\tlevels\t"
                                     "format\tsamples\tprogram's layout\tanswered layout\tkind\tused as\tflags\tbytes\t"
                                     "alignment\tin rows\n");
                std::fflush(g_file);
            }
            logf("[sizes] every texture size answer is written to %s%s\n", path.c_str(),
                 g_file ? "" : " - the file could not be made, nothing is written");
        }
    }
    if (!g_file) {
        return;
    }
    const char* kind = program_layout == 0                                ? "the device chooses"
                       : program_layout == 0x100                          ? "rows"
                       : program_layout > 0x100 && program_layout < 0x120 ? "a block arrangement the program names (the texture proof's kind)"
                                                                          : "another layout number";
    const unsigned f = static_cast<unsigned>(d.Flags);
    std::string used;
    if (f & 0x1) {
        used += "drawn into ";
    }
    if (f & 0x2) {
        used += "depth ";
    }
    if (f & 0x4) {
        used += "written by shaders ";
    }
    if (used.empty()) {
        used = "read only";
    } else {
        used.pop_back();
    }
    std::fprintf(g_file, "%.3f\t%lu\t%s\t%d\t%llu\t%u\t%u\t%u\t%d\t%u\t0x%x\t0x%x\t%s\t%s\t0x%x\t%llu\t0x%llx\t%llu\n",
                 flow::run_seconds(), GetCurrentThreadId(), where, static_cast<int>(d.Dimension),
                 static_cast<unsigned long long>(d.Width), d.Height, static_cast<unsigned>(d.DepthOrArraySize),
                 static_cast<unsigned>(d.MipLevels), static_cast<int>(d.Format), d.SampleDesc.Count, program_layout,
                 answered_layout, kind, used.c_str(), f, bytes, alignment, rows);
    std::fflush(g_file);
}
}  // namespace size_readings

D3D12_RESOURCE_ALLOCATION_INFO weave_allocation_info(Wrap* self, unsigned int visible_mask, unsigned int count,
                                                     const void* descs, std::size_t stride,
                                                     D3D12_RESOURCE_ALLOCATION_INFO1* each, const char* where) {
    static_assert(sizeof(D3D12_RESOURCE_DESC) == sizeof(WhiwhiXgDescription), "one description, two names");
    const auto total_bytes =
        reinterpret_cast<unsigned long long (*)(const WhiwhiXgDescription*)>(xg_function("whiwhi_xg_total_bytes"));
    const auto own_alignment =
        reinterpret_cast<unsigned long long (*)(const WhiwhiXgDescription*)>(xg_function("whiwhi_xg_alignment"));
    const auto device_layout =
        reinterpret_cast<unsigned (*)(const WhiwhiXgDescription*)>(xg_function("whiwhi_xg_device_layout"));
    static std::atomic<int> chosen_shown{0};
    D3D12_RESOURCE_ALLOCATION_INFO info{};
    info.Alignment = 1;
    bool failed = !descs || count == 0;
    static std::atomic<int> shown{0};
    for (unsigned i = 0; !failed && i < count; ++i) {
        D3D12_RESOURCE_DESC d;
        std::memcpy(&d, static_cast<const unsigned char*>(descs) + i * stride, sizeof(d));
        unsigned long long bytes = 0;
        unsigned long long alignment = 0;
        if (d.Dimension == D3D12_RESOURCE_DIMENSION_BUFFER) {
            D3D12_RESOURCE_DESC pc = d;
            pc.Flags = static_cast<D3D12_RESOURCE_FLAGS>(public_resource_flags(static_cast<unsigned>(d.Flags), where));
            const D3D12_RESOURCE_ALLOCATION_INFO one =
                static_cast<ID3D12Device*>(self->pc)->GetResourceAllocationInfo(visible_mask, 1, &pc);
            bytes = one.SizeInBytes;
            alignment = one.Alignment;
            failed = bytes == ~0ull || alignment == 0;
        } else {
            WhiwhiXgDescription asked;
            std::memcpy(&asked, &d, sizeof(asked));
            const unsigned program_layout = asked.layout;
            if (asked.layout == 0) {
                // The device chooses the arrangement (see above).
                const unsigned chosen = device_layout ? device_layout(&asked) : 0;
                const unsigned long long in_rows = total_bytes ? total_bytes(&asked) : 0;
                if (chosen) {
                    asked.layout = chosen;
                }
                const int nth = chosen_shown.fetch_add(1);
                if (nth < 40 || (nth & (nth + 1)) == 0) {
                    logf("%s: a texture of dimension %d, %llu x %u x %u, %u mips, format %d, flags 0x%x leaves the "
                         "arrangement to the device: %s 0x%x; in rows it would take %llu bytes (%d so far)\n",
                         where, static_cast<int>(d.Dimension), static_cast<unsigned long long>(d.Width), d.Height,
                         static_cast<unsigned>(d.DepthOrArraySize), static_cast<unsigned>(d.MipLevels),
                         static_cast<int>(d.Format), static_cast<unsigned>(d.Flags),
                         chosen ? "the Windows console's device chooses layout number"
                                : "AMD's chooser could not be asked for it, so it stays in rows, layout number",
                         chosen ? chosen : 0x100u, in_rows, nth + 1);
                }
            }
            bytes = total_bytes ? total_bytes(&asked) : 0;
            alignment = d.Alignment == 0x1000 ? 0x1000 : 0x10000;
            const unsigned long long arrangement = own_alignment ? own_alignment(&asked) : 0;
            if (arrangement > alignment) {
                alignment = arrangement;
            }
            // An answer out of the ordinary (ExCorvus, 2026-12-01: "builf it"): as a Series S the program's texture
            // pool (fn 0x2473e20) stopped itself at image+0x2473e88 because the pool's need, built from these answers
            // and padded to the largest alignment among them (fn 0x1a0da90), was larger than its room. Each
            // description whose answer has an alignment above 64 KiB, or a size more than twice its plain rows and
            // at least 1 MiB above them, is written once.
            if (bytes && total_bytes) {
                WhiwhiXgDescription plain = asked;
                plain.layout = 0x100;
                const unsigned long long rows = total_bytes(&plain);
                size_readings::note(where, d, program_layout, asked.layout,
                                    (bytes + alignment - 1) / alignment * alignment, alignment, rows);
                if (alignment > 0x10000 || (rows && bytes > 2 * rows && bytes - rows >= (1ull << 20))) {
                    static std::mutex odd_lock;
                    static std::set<std::string> odd_seen;
                    char key[160];
                    std::snprintf(key, sizeof(key), "%d %llu %u %u %u %d %x %x", static_cast<int>(d.Dimension),
                                  static_cast<unsigned long long>(d.Width), d.Height,
                                  static_cast<unsigned>(d.DepthOrArraySize), static_cast<unsigned>(d.MipLevels),
                                  static_cast<int>(d.Format), asked.layout, static_cast<unsigned>(d.Flags));
                    bool first = false;
                    {
                        std::lock_guard<std::mutex> hold(odd_lock);
                        first = odd_seen.size() < 128 && odd_seen.insert(key).second;
                    }
                    if (first) {
                        logf("%s: AN ANSWER OUT OF THE ORDINARY: a texture of dimension %d, %llu x %u x %u, %u mips, "
                             "format %d, %u samples, layout number 0x%x, flags 0x%x takes %llu bytes with alignment "
                             "0x%llx (its arrangement's own 0x%llx); in rows it would take %llu bytes\n",
                             where, static_cast<int>(d.Dimension), static_cast<unsigned long long>(d.Width), d.Height,
                             static_cast<unsigned>(d.DepthOrArraySize), static_cast<unsigned>(d.MipLevels),
                             static_cast<int>(d.Format), d.SampleDesc.Count, asked.layout,
                             static_cast<unsigned>(d.Flags), bytes, alignment, arrangement, rows);
                    }
                }
            }
            if (bytes == 0) {
                failed = true;
                logf("%s: no size for a texture of dimension %d, %llu x %u x %u, %u mips, format %d, %u samples, "
                     "layout number 0x%x, flags 0x%x - the texture library does not answer this description; "
                     "answered the failure value\n",
                     where, static_cast<int>(d.Dimension), static_cast<unsigned long long>(d.Width), d.Height,
                     static_cast<unsigned>(d.DepthOrArraySize), static_cast<unsigned>(d.MipLevels),
                     static_cast<int>(d.Format), d.SampleDesc.Count, asked.layout, static_cast<unsigned>(d.Flags));
            } else if (shown.fetch_add(1) < 12) {
                logf("%s: a texture of dimension %d, %llu x %u x %u, %u mips, format %d, layout number 0x%x, flags "
                     "0x%x takes %llu bytes in the texture library's layout for it (alignment 0x%llx)\n",
                     where, static_cast<int>(d.Dimension), static_cast<unsigned long long>(d.Width), d.Height,
                     static_cast<unsigned>(d.DepthOrArraySize), static_cast<unsigned>(d.MipLevels),
                     static_cast<int>(d.Format), asked.layout, static_cast<unsigned>(d.Flags), bytes, alignment);
            }
        }
        if (!failed) {
            const unsigned long long rounded = (bytes + alignment - 1) / alignment * alignment;
            info.SizeInBytes = (info.SizeInBytes + alignment - 1) / alignment * alignment;
            if (each) {
                each[i].Offset = info.SizeInBytes;
                each[i].Alignment = alignment;
                each[i].SizeInBytes = rounded;
            }
            info.SizeInBytes += rounded;
            if (alignment > info.Alignment) {
                info.Alignment = alignment;
            }
        }
    }
    if (failed) {
        info.SizeInBytes = ~0ull;
        info.Alignment = 0;
    }
    return info;
}

void* __stdcall w_device_allocation_info(void* place, Wrap* self, unsigned int visible_mask, unsigned int count,
                                         const D3D12_RESOURCE_DESC* descs) {
    if (!is_wrap(self) || !place) {
        logf("device slot 25: called without a place for the result and the device after it; nothing done\n");
        return place;
    }
    const D3D12_RESOURCE_ALLOCATION_INFO info = weave_allocation_info(
        self, visible_mask, count, descs, sizeof(D3D12_RESOURCE_DESC), nullptr, "device slot 25");
    std::memcpy(place, &info, sizeof(info));
    return place;
}

// Device slot 108: the same question with one more argument. Measured at the image's call (+0xabfe07, in the
// function at +0xabfae0): place for the 16-byte result, the device, 1, 1, a description, and the address of a
// 24-byte block. That is the argument list of the public GetResourceAllocationInfo2 (the longer description
// whose first 56 bytes are the plain one, and an optional offset / alignment / size record per description),
// and the image checks the answer the same way as for slot 25. Answered the same way; the 24-byte record is
// filled when given. The extra bytes of the longer description are not used.
void* __stdcall w_device_allocation_info2(void* place, Wrap* self, unsigned int visible_mask, unsigned int count,
                                          const D3D12_RESOURCE_DESC1* descs,
                                          D3D12_RESOURCE_ALLOCATION_INFO1* each) {
    if (!is_wrap(self) || !place) {
        logf("device slot 108: called without a place for the result and the device after it; nothing done\n");
        return place;
    }
    const D3D12_RESOURCE_ALLOCATION_INFO info = weave_allocation_info(
        self, visible_mask, count, descs, sizeof(D3D12_RESOURCE_DESC1), each, "device slot 108");
    std::memcpy(place, &info, sizeof(info));
    return place;
}

// Device slot 127: a committed resource. Measured at the image's call (+0x193e1b4): heap properties (20 bytes),
// heap flags, description, a number, clear value, three zeros (pointer, 32-bit, pointer), the public resource
// identifier, place for the result. That is the argument list of the public CreateCommittedResource3 (initial
// layout, protected session, castable-format count and list); the number 0xffffffff the image passes elsewhere
// in that position is the public "undefined layout" value. So the call is answered with the PC device's
// CreateCommittedResource3. The image takes this path for surfaces it creates with the "can be displayed" heap
// flag (8), which the PC library knows for committed resources.
// Read from the description: the first 56 bytes, which the public description and its longer form share.
//
// Memory of a surface that can be displayed. Measured in the image (the function that creates these surfaces,
// +0x247ad10): before creating them it registers one of its allocation routines for requests whose attributes
// have allocator class 0x80 and the value 2 in bits 14-15, hands such requests out of one block of its own, and
// afterwards stops itself unless nearly the whole block was handed out. So the console's graphics library asks
// XMemAlloc for each such surface's memory. This library does the same: one request per surface, with attributes
// 0x00808000, of the size this library answered the image for the same description a moment before (device slot 25,
// weave_allocation_info: the Windows console's own arrangement and size). The image sizes its block from that answer
// and afterwards stops itself (image+0x247af2d) when more than 2 MiB of the block stayed unused. Until 2026-12-01 the
// request was the plain pixel size: as a Series X (two surfaces of 3840 x 2160) the block's rest stayed under 2 MiB;
// as a Series S (two of 3840 x 2160 and two of 1920 x 1080) it did not, and the image stopped there 2.6 s in.
// What is ours and not measured: the low attribute bits the console's library asks with.
// The surface lies on that block (ExCorvus, 2026-12-01: the program's memory and the weave's are not pushed into
// different heaps; what they make draws the frame together into the one pool). Until then the pixels were in the PC
// device's memory and the block stood empty beside them: held twice. The fork makes the PC surface on the block in
// rows, drawn into and written by shaders as its description allows (display_surface_on_block). Where it cannot, that
// is said and the surface is the PC device's own as before.
constexpr unsigned long long kDisplaySurfaceAttributes = 0x00808000ull;

// Bytes per pixel of the formats a displayable surface can have here; 0 for a format not in the list.
unsigned display_pixel_bytes(DXGI_FORMAT format) {
    switch (format) {
    case DXGI_FORMAT_R8G8B8A8_TYPELESS:
    case DXGI_FORMAT_R8G8B8A8_UNORM:
    case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
    case DXGI_FORMAT_B8G8R8A8_UNORM:
    case DXGI_FORMAT_B8G8R8X8_UNORM:
    case DXGI_FORMAT_B8G8R8A8_TYPELESS:
    case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
    case DXGI_FORMAT_R10G10B10A2_TYPELESS:
    case DXGI_FORMAT_R10G10B10A2_UNORM:
    case DXGI_FORMAT_R11G11B10_FLOAT:
        return 4;
    case DXGI_FORMAT_R16G16B16A16_TYPELESS:
    case DXGI_FORMAT_R16G16B16A16_FLOAT:
    case DXGI_FORMAT_R16G16B16A16_UNORM:
        return 8;
    default:
        return 0;
    }
}

// The PC surface made on the surface's own block, in rows of the program's width, with one reference for the caller;
// nullptr with the reason in `why` where it is not. The block is read through the page record first, as every picture
// on the program's memory is (texture_in_program_memory): when its pages are the pool's, the surface is made on the
// pool heap's own memory there and `pool_bytes_at` names that place.
ID3D12Resource* display_surface_on_block(Wrap* self, unsigned long long block, unsigned long long bytes,
                                         const D3D12_RESOURCE_DESC1& pc_desc, unsigned layout,
                                         unsigned long long& pool_bytes_at, std::string& why) {
    pool_bytes_at = 0;
    if (block & 0xFFFull) {
        why = "its block does not start on a 4 KiB boundary";
        return nullptr;
    }
    if (pc_desc.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || pc_desc.MipLevels != 1 ||
        pc_desc.DepthOrArraySize != 1 || pc_desc.SampleDesc.Count != 1) {
        why = "it is not a two-dimensional surface of one level, one slice and one sample";
        return nullptr;
    }
    D3D12_RESOURCE_DESC1 rows = pc_desc;
    rows.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    rows.Flags = static_cast<D3D12_RESOURCE_FLAGS>(static_cast<unsigned>(rows.Flags) |
                                                   D3D12_RESOURCE_FLAG_ALLOW_CROSS_ADAPTER);
    // The slot's fourth argument is a layout number of the newer calls; the fork's calls take the older state.
    const D3D12_RESOURCE_STATES state =
        layout == D3D12_BARRIER_LAYOUT_RENDER_TARGET       ? D3D12_RESOURCE_STATE_RENDER_TARGET
        : layout == D3D12_BARRIER_LAYOUT_UNORDERED_ACCESS  ? D3D12_RESOURCE_STATE_UNORDERED_ACCESS
        : layout == D3D12_BARRIER_LAYOUT_SHADER_RESOURCE   ? D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE
        : layout == D3D12_BARRIER_LAYOUT_GENERIC_READ      ? D3D12_RESOURCE_STATE_GENERIC_READ
        : layout == D3D12_BARRIER_LAYOUT_COPY_SOURCE       ? D3D12_RESOURCE_STATE_COPY_SOURCE
        : layout == D3D12_BARRIER_LAYOUT_COPY_DEST         ? D3D12_RESOURCE_STATE_COPY_DEST
                                                           : D3D12_RESOURCE_STATE_COMMON;
    const HMODULE core = GetModuleHandleA("d3d12core.dll");
    unsigned long long pool_address = 0;
    const char* record_why = nullptr;
    const record_road::Road road = record_road::place(block, bytes, pool_address, record_why, false);
    if (road == record_road::Road::kRefused) {
        why = std::string("its block lies where the page record maps onto the pool, but: ") +
              (record_why ? record_why : "no reason given");
        return nullptr;
    }
    ID3D12Resource* surface = nullptr;
    HRESULT made = 0;
    if (road == record_road::Road::kOnPool) {
        using OnHeap = HRESULT(__stdcall*)(ID3D12Device*, const D3D12_RESOURCE_DESC1*, ID3D12Heap*, UINT64,
                                           D3D12_RESOURCE_STATES, REFIID, void**);
        const auto on_heap = core ? reinterpret_cast<OnHeap>(GetProcAddress(core, "vkd3d_xbox_texture_on_heap")) : nullptr;
        if (!on_heap) {
            why = "its block is the pool's, and the graphics library has no texture on a heap";
            return nullptr;
        }
        const unsigned long long offset = pool_address - reinterpret_cast<std::uintptr_t>(g_pool_address);
        made = on_heap(static_cast<ID3D12Device*>(self->pc), &rows, g_pool_heap, offset, state,
                       __uuidof(ID3D12Resource), reinterpret_cast<void**>(&surface));
        if (made == 0 && surface) {
            record_road::mark(block, bytes);
            pool_bytes_at = pool_address;
        }
    } else {
        using OnMemory = HRESULT(__stdcall*)(ID3D12Device*, const D3D12_RESOURCE_DESC1*, void*, D3D12_RESOURCE_STATES,
                                             REFIID, void**);
        const auto on_memory =
            core ? reinterpret_cast<OnMemory>(GetProcAddress(core, "vkd3d_xbox_texture_on_memory")) : nullptr;
        if (!on_memory) {
            why = "the graphics library has no texture on memory";
            return nullptr;
        }
        made = on_memory(static_cast<ID3D12Device*>(self->pc), &rows, reinterpret_cast<void*>(block), state,
                         __uuidof(ID3D12Resource), reinterpret_cast<void**>(&surface));
    }
    if (made != 0 || !surface) {
        char text[160];
        std::snprintf(text, sizeof(text), "the graphics library did not make it there (0x%lx; its own line in the log "
                      "says why)", static_cast<unsigned long>(made));
        why = text;
        return nullptr;
    }
    return surface;
}

HRESULT __stdcall w_device_slot127(Wrap* self, const D3D12_HEAP_PROPERTIES* properties, unsigned int heap_flags,
                                   const D3D12_RESOURCE_DESC* desc, unsigned int layout,
                                   const D3D12_CLEAR_VALUE* clear, void* session, unsigned int castable_count,
                                   const void* castable, const GUID* riid, void** out) {
    if (out) {
        *out = nullptr;
    }
    if (!properties || !desc || !out) {
        return 0x80004003L;  // E_POINTER
    }
    static std::atomic<int> shown{0};
    const bool show = shown.fetch_add(1) < 12;
    if (show) {
        logf("device slot 127: committed resource - heap type %d, heap flags 0x%x; dimension %d, %llu x %u x %u, "
             "mips %u, format %d, samples %u, layout order %d, flags 0x%x; initial layout 0x%x, clear value %p, "
             "then %p %u %p, identifier {%08lx-...}\n",
             static_cast<int>(properties->Type), heap_flags, static_cast<int>(desc->Dimension),
             static_cast<unsigned long long>(desc->Width), desc->Height, static_cast<unsigned>(desc->DepthOrArraySize),
             static_cast<unsigned>(desc->MipLevels), static_cast<int>(desc->Format), desc->SampleDesc.Count,
             static_cast<int>(desc->Layout), static_cast<unsigned>(desc->Flags), layout, clear, session,
             castable_count, castable, riid ? static_cast<unsigned long>(riid->Data1) : 0ul);
    }
    if (session || castable_count || castable) {
        logf("device slot 127: a protected session or castable formats were given; not provided, answered not "
             "implemented\n");
        return 0x80004001L;  // E_NOTIMPL
    }
    ID3D12Device13* device = pc_device13(self);
    if (!device) {
        logf("device slot 127: the PC device has no CreateCommittedResource3; answered not implemented\n");
        return 0x80004001L;
    }
    D3D12_RESOURCE_DESC1 pc_desc{};
    std::memcpy(&pc_desc, desc, sizeof(D3D12_RESOURCE_DESC));
    pc_desc.Layout = public_texture_layout(static_cast<unsigned>(desc->Layout), "device slot 127");
    pc_desc.Flags = static_cast<D3D12_RESOURCE_FLAGS>(
        public_resource_flags(static_cast<unsigned>(desc->Flags), "device slot 127"));
    const auto give_back = [](unsigned long long at) {
        if (const auto release = reinterpret_cast<void (*)(void*, unsigned long long)>(xmem_function("XMemFree"))) {
            release(reinterpret_cast<void*>(at), kDisplaySurfaceAttributes);
        }
    };
    ID3D12Resource* resource = nullptr;
    unsigned long long block = 0;
    unsigned long long block_bytes = 0;
    unsigned long long pool_bytes_at = 0;
    bool on_block = false;
    std::string why;
    if (heap_flags & D3D12_HEAP_FLAG_ALLOW_DISPLAY) {
        const unsigned pixel = display_pixel_bytes(desc->Format);
        const auto allocate =
            reinterpret_cast<void* (*)(unsigned long long, unsigned long long)>(xmem_function("XMemAlloc"));
        if (!pixel || desc->Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || !allocate) {
            logf("device slot 127: a displayable surface of format %d, dimension %d - its memory request cannot be "
                 "made (unknown pixel size, or no memory library); answered not implemented\n",
                 static_cast<int>(desc->Format), static_cast<int>(desc->Dimension));
            return 0x80004001L;
        }
        // The size the image was told for this description (device slot 25); the surface's rows lie at its start.
        const D3D12_RESOURCE_ALLOCATION_INFO told =
            weave_allocation_info(self, 0, 1, desc, sizeof(D3D12_RESOURCE_DESC), nullptr, "device slot 127");
        const unsigned long long rows_bytes = desc->Width * desc->Height * desc->DepthOrArraySize * pixel;
        if (told.SizeInBytes == ~0ull || told.SizeInBytes < rows_bytes) {
            logf("device slot 127: a displayable surface of %llu x %u, format %d has no size of the texture library's "
                 "layout that holds its rows; its block is asked for its rows' %llu bytes\n",
                 static_cast<unsigned long long>(desc->Width), desc->Height, static_cast<int>(desc->Format),
                 rows_bytes);
            block_bytes = rows_bytes;
        } else {
            block_bytes = told.SizeInBytes;
        }
        block = reinterpret_cast<unsigned long long>(allocate(block_bytes, kDisplaySurfaceAttributes));
        if (!block) {
            logf("device slot 127: XMemAlloc refused the %llu bytes of a displayable surface; answered out of "
                 "memory\n",
                 block_bytes);
            return 0x8007000EL;  // E_OUTOFMEMORY
        }
        resource = display_surface_on_block(self, block, block_bytes, pc_desc, layout, pool_bytes_at, why);
        on_block = resource != nullptr;
    }
    if (!resource) {
        const HRESULT hr = device->CreateCommittedResource3(properties, static_cast<D3D12_HEAP_FLAGS>(heap_flags),
                                                            &pc_desc, static_cast<D3D12_BARRIER_LAYOUT>(layout), clear,
                                                            nullptr, 0, nullptr, __uuidof(ID3D12Resource),
                                                            reinterpret_cast<void**>(&resource));
        if (hr != 0 || !resource) {
            logf("device slot 127: the PC device refused the committed resource (0x%lx)\n",
                 static_cast<unsigned long>(hr));
            if (block) {
                give_back(block);
            }
            return hr ? hr : 0x80004005L;
        }
    }
    Wrap* wrapped = wrap_kind(resource, kResource);
    wrapped->requested_block = block;
    wrapped->requested_bytes = block_bytes;
    wrapped->requested_attributes = kDisplaySurfaceAttributes;
    if (on_block) {
        // On its block, as every picture on the program's memory: its address is that memory (Map, the GPU address),
        // and a view the program asks for at that address names this surface (placed_textures).
        wrapped->title_address = block;
        wrapped->title_bytes = block_bytes;
        wrapped->over_image_memory = true;
        wrapped->pool_bytes_at = pool_bytes_at;
        placed_textures::note(wrapped);
    }
    *out = wrapped;
    if (block) {
        // The lens's eye watches the screen surfaces too (ExCorvus, 2026-12-01: "start it", to see the HDR scene plane
        // on its own): only looked at, nothing changes.
        written_eye::watch(resource, block, pc_desc, layout);
    }
    if (block) {
        // Every screen surface says where it lies (the program makes two).
        static std::atomic<int> told{0};
        if (told.fetch_add(1) < 8) {
            if (on_block) {
                logf("device slot 127: the screen surface (%llu x %u, format %d) lies on its own block of the memory "
                     "library at 0x%llx (%llu bytes)%s, in rows - drawn into and written there, one memory, nothing "
                     "held twice\n",
                     static_cast<unsigned long long>(desc->Width), desc->Height, static_cast<int>(desc->Format), block,
                     block_bytes, pool_bytes_at ? ", on the pool's own pages" : "");
            } else {
                logf("device slot 127: the screen surface (%llu x %u, format %d) is NOT on its block of the memory "
                     "library at 0x%llx: %s - a PC surface of its own instead, the block stands empty beside it (held "
                     "twice)\n",
                     static_cast<unsigned long long>(desc->Width), desc->Height, static_cast<int>(desc->Format), block,
                     why.c_str());
            }
        }
    } else if (show) {
        logf("device slot 127: a real PC resource was created and wrapped\n");
    }
    return 0;
}

// Device slot 76: a committed resource in the argument order of the public CreateCommittedResource (heap properties,
// heap flags, description, initial state, clear value, identifier, place for the result). Seen at the call of the
// installation's own upscaler (amd_fidelityfx_upscaler_xbox.dll, from its context creation; port starts 2026-12-01
// 23:02): a description 0x30 bytes behind the heap properties on its stack, state 8 (public: written by shaders), no
// clear value, the identifier in the library's own data. No start had the program itself call this slot. Answered by
// the PC device's CreateCommittedResource, the road of device slot 27, with the description's console layout number
// and console-only flag bits taken off as at slot 127. Where a piece does not check out the answer is "not yet"
// (E_PENDING) with the reason in the log.
HRESULT __stdcall w_device_slot76(Wrap* self, const D3D12_HEAP_PROPERTIES* properties, unsigned int heap_flags,
                                  const D3D12_RESOURCE_DESC* desc, unsigned int state, const D3D12_CLEAR_VALUE* clear,
                                  const GUID* riid, void** out) {
    if (out) {
        *out = nullptr;
    }
    static std::atomic<int> shown{0};
    const bool show = shown.fetch_add(1) < 12;
    const auto not_yet = [](const char* why) -> HRESULT {
        logf("device slot 76: committed resource answered \"not yet\" (E_PENDING): %s\n", why);
        return static_cast<HRESULT>(0x8000000AL);  // E_PENDING
    };
    if (!out) {
        return not_yet("no place for the result was given");
    }
    if (!properties || !can_read(properties, sizeof(D3D12_HEAP_PROPERTIES))) {
        return not_yet("the heap properties cannot be read");
    }
    if (!desc || !can_read(desc, sizeof(D3D12_RESOURCE_DESC))) {
        return not_yet("the description cannot be read");
    }
    if (!riid || !can_read(riid, sizeof(GUID))) {
        return not_yet("the identifier cannot be read");
    }
    if (clear && !can_read(clear, sizeof(D3D12_CLEAR_VALUE))) {
        return not_yet("the clear value cannot be read");
    }
    if (show) {
        logf("device slot 76: committed resource - heap type %d, heap flags 0x%x; dimension %d, %llu x %u x %u, mips "
             "%u, format %d, samples %u, layout order 0x%x, flags 0x%x; initial state 0x%x, clear value %p, identifier "
             "{%08lx-...}\n",
             static_cast<int>(properties->Type), heap_flags, static_cast<int>(desc->Dimension),
             static_cast<unsigned long long>(desc->Width), desc->Height, static_cast<unsigned>(desc->DepthOrArraySize),
             static_cast<unsigned>(desc->MipLevels), static_cast<int>(desc->Format), desc->SampleDesc.Count,
             static_cast<unsigned>(desc->Layout), static_cast<unsigned>(desc->Flags), state, clear,
             static_cast<unsigned long>(riid->Data1));
    }
    const int type = static_cast<int>(properties->Type);
    if (type < D3D12_HEAP_TYPE_DEFAULT || type > D3D12_HEAP_TYPE_GPU_UPLOAD) {
        char why[96];
        std::snprintf(why, sizeof(why), "heap type %d is not one the public description knows", type);
        return not_yet(why);
    }
    D3D12_RESOURCE_DESC pc_desc = *desc;
    pc_desc.Layout = public_texture_layout(static_cast<unsigned>(desc->Layout), "device slot 76");
    pc_desc.Flags = static_cast<D3D12_RESOURCE_FLAGS>(
        public_resource_flags(static_cast<unsigned>(desc->Flags), "device slot 76"));
    ID3D12Device* device = static_cast<ID3D12Device*>(self->pc);
    void* resource = nullptr;
    HRESULT hr = device->CreateCommittedResource(properties, static_cast<D3D12_HEAP_FLAGS>(heap_flags), &pc_desc,
                                                 static_cast<D3D12_RESOURCE_STATES>(state), clear, *riid, &resource);
    if (hr == static_cast<HRESULT>(0x80004002L)) {
        // As at slot 27: an identifier the PC device does not know is the console's name of the same kind.
        logf("device slot 76: the PC device does not know the identifier {%08lx-...}; the resource is made by the PC "
             "resource identifier\n",
             static_cast<unsigned long>(riid->Data1));
        hr = device->CreateCommittedResource(properties, static_cast<D3D12_HEAP_FLAGS>(heap_flags), &pc_desc,
                                             static_cast<D3D12_RESOURCE_STATES>(state), clear,
                                             __uuidof(ID3D12Resource), &resource);
    }
    if (hr != 0 || !resource) {
        logf("device slot 76: the PC device refused the committed resource (0x%lx)\n", static_cast<unsigned long>(hr));
        return hr ? hr : 0x80004005L;
    }
    *out = wrap_kind(resource, kResource);
    if (show) {
        logf("device slot 76: a real PC resource was created and wrapped\n");
    }
    return 0;
}

// Resource slots 8 and 9, Map and Unmap (the public argument lists). A buffer placed over the image's own
// memory IS that memory, so its data pointer is the image's address and nothing has to be done to make it
// readable or to write it back. A texture on the pool's own pages is those pages: its data pointer is where its
// bytes lie. Any other texture the image placed at an address is answered with that address, its memory, and the
// follow carries what is written there onto the card's copy (see "a texture the program placed at an address and
// writes itself"). Every other resource goes to the PC device.
HRESULT __stdcall w_resource_map(Wrap* self, unsigned int subresource, const D3D12_RANGE* range, void** data) {
    fsr_shader::heard_open(_ReturnAddress(), self->pc, subresource);
    if (self->over_image_memory && !self->pool_bytes_at) {
        if (data) {
            *data = reinterpret_cast<void*>(self->title_address);
        }
        return 0;
    }
    if (self->pool_bytes_at) {
        // A texture on the pool's own pages, placed at an address the page record maps onto the pool. The fork made it
        // there in the program's own rows (texture_in_program_memory: one level, one slice, rows as the program laid
        // them), so the pool's pages at pool_bytes_at are the texture: the processor writes the pixels there and the
        // graphics card reads the same bytes (ExCorvus, 2026-11-30: "the cpu doing all the job anyways"). Such a
        // texture has only subresource 0.
        static std::atomic<int> shown{0};
        if (subresource != 0) {
            if (shown.fetch_add(1) < 8) {
                logf("resource: Map asked for subresource %u of the texture the image placed at 0x%llx, which lies on "
                     "the pool's own pages at 0x%llx and has only subresource 0 (returns to %p) - refused\n",
                     subresource, self->title_address, self->pool_bytes_at, _ReturnAddress());
            }
            if (data) {
                *data = nullptr;
            }
            return 0x80070057L;  // E_INVALIDARG
        }
        if (shown.fetch_add(1) < 8) {
            logf("resource: Map asked for the texture the image placed at 0x%llx (returns to %p) - answered with its "
                 "bytes on the pool's own pages at 0x%llx\n",
                 self->title_address, _ReturnAddress(), self->pool_bytes_at);
        }
        if (data) {
            *data = reinterpret_cast<void*>(self->pool_bytes_at);
        }
        return 0;
    }
    if (self->title_address) {
        // A texture the program placed at its own address with a PC texture of its own: the address is its memory, as
        // on the Windows console, and the follow carries what is written there onto the card (file_textures,
        // carry_mapped). Until 2026-12-01 refused here.
        unsigned long long offset = 0;
        const bool placed = file_textures::mapped_offset(self, subresource, offset);
        static std::atomic<int> shown{0};
        if (shown.fetch_add(1) < 8) {
            const D3D12_RESOURCE_DESC d = static_cast<ID3D12Resource*>(self->pc)->GetDesc();
            logf("resource: Map asked for the texture the image placed at 0x%llx (subresource %u, range %llu..%llu, "
                 "returns to %p; the texture: dimension %u, %llu x %u x %u, %u mips, format %u, flags 0x%x, layout number "
                 "0x%x) - answered with %s\n",
                 self->title_address, subresource, range ? static_cast<unsigned long long>(range->Begin) : 0ull,
                 range ? static_cast<unsigned long long>(range->End) : 0ull, _ReturnAddress(),
                 static_cast<unsigned>(d.Dimension), d.Width, d.Height, static_cast<unsigned>(d.DepthOrArraySize),
                 static_cast<unsigned>(d.MipLevels), static_cast<unsigned>(d.Format), static_cast<unsigned>(d.Flags),
                 self->console_layout,
                 placed ? "its place in the program's memory, as the Windows console answers"
                        : "the texture's address (where this subresource lies is not known to the layout library)");
        }
        file_textures::carry_mapped(self);
        if (data) {
            *data = reinterpret_cast<void*>(self->title_address + offset);
        }
        return 0;
    }
    return static_cast<ID3D12Resource*>(self->pc)->Map(subresource, range, data);
}

void __stdcall w_resource_unmap(Wrap* self, unsigned int subresource, const D3D12_RANGE* range) {
    if (self->title_address) {
        return;
    }
    static_cast<ID3D12Resource*>(self->pc)->Unmap(subresource, range);
}

// Resource slot 10, GetDesc: the 56-byte description, in either argument order (see struct_return_thunk; the
// image was seen calling it with the resource first and the place second). For a buffer over the image's memory
// the width told is the one the image asked for, not the longer PC buffer's. A texture keeps its own width: read
// in the program at its call (image+0x501f80e, in fn 0x501f530), it takes the answer as the texture's description
// for a view of it (device slot 70), with only the format and two flag bits changed.
void* __stdcall w_resource_desc(void* first, void* second) {
    Wrap* self = is_wrap(first) ? static_cast<Wrap*>(first) : is_wrap(second) ? static_cast<Wrap*>(second) : nullptr;
    void* const place = self == first ? second : first;
    static std::once_flag once;
    void* const returns_to = _ReturnAddress();
    std::call_once(once, [self, first, returns_to] {
        logf("resource slot 10 (description): called with %s (returns to %p)\n",
             !self ? "no object of ours" : self == first ? "the resource first, the place second"
                                                         : "the place first, the resource second",
             returns_to);
    });
    if (!self || !place) {
        return nullptr;
    }
    D3D12_RESOURCE_DESC desc = static_cast<ID3D12Resource*>(self->pc)->GetDesc();
    if (self->over_image_memory && desc.Dimension == D3D12_RESOURCE_DIMENSION_BUFFER) {
        desc.Width = self->title_bytes;
    }
    std::memcpy(place, &desc, sizeof(desc));
    return place;
}

// Resource slot 11 (GetGPUVirtualAddress): on the console a resource placed at an address of the image's memory
// has that address as its GPU address, so that is what the image is told. Other resources answer the PC address; a
// buffer's is remembered (card_addresses), so that the calls that name it later pass it on as it is.
unsigned long long __stdcall w_resource_gpu_address(Wrap* self) {
    if (self->title_address) {
        return self->title_address;
    }
    auto* resource = static_cast<ID3D12Resource*>(self->pc);
    const unsigned long long address = resource->GetGPUVirtualAddress();
    if (address) {
        const D3D12_RESOURCE_DESC desc = resource->GetDesc();
        if (desc.Dimension == D3D12_RESOURCE_DIMENSION_BUFFER) {
            static std::atomic<int> shown{0};
            card_addresses::answered(self, address, desc.Width);
            if (few(shown, 8)) {
                logf("resource slot 11: answered the PC card's own address 0x%llx of a buffer of %llu bytes; "
                     "remembered, so that it is passed on as it is where it is named again\n",
                     address, static_cast<unsigned long long>(desc.Width));
            }
        }
    }
    return address;
}

// ---- queue slot 31 (CopyPageMappingsBatchX): which pool page each page of the GPU-only view shows ------------
//
// Read off the image's page mapper (fn 0xf2c470; the call is at 0xf2cc7f): the arguments are (number of batches,
// batches, pool address, pool size in 64 KiB pages as a 32-bit number, a 32-bit 0). A batch is 24 bytes
// {destination address in the GPU-only view, number of ranges, pointer to ranges} and a range is 12 bytes
// {kind, first pool page, count}. The image passes exactly two shapes: to show pages, one range of kind 1 with
// count 1 per page, naming the pool page; to stop showing pages, one range of kind 2 with first page 0 and the
// number of pages. The ranges of a batch follow each other from the destination address.
//
// The console's graphics processor has page tables for this; a PC one does not share the process's addresses, so
// the PC form of the work is the record below: for every 64 KiB page of the view, the pool page it shows. The
// pool itself is open on the PC device as a heap (device slot 74), so a pool page is an offset in that heap.
// Everything that later resolves an address in the view has to go through this record. Built: the textures found
// by it (file_textures) and the buffers named in the view (record_road below). Not built: views made from raw
// descriptor words, translated shaders. A call is checked completely before anything changes, and a shape the
// image was not seen to use is refused, not guessed.
SRWLOCK g_view_pages_lock = SRWLOCK_INIT;
std::unordered_map<unsigned long long, unsigned> g_view_pages;  // view address >> 16 -> pool page
std::atomic<unsigned long long> g_view_calls{0};
std::atomic<unsigned long long> g_view_refused{0};
std::atomic<unsigned long long> g_view_shown{0};    // pages shown, counted over all calls
std::atomic<unsigned long long> g_view_removed{0};  // pages no longer shown, counted over all calls

// Bytes the program names in the view for the graphics side only, for a buffer (device slot 70's buffer views, the
// constants of slot 17, a buffer placed by slot 133, list slot 48 - all of them through span_heap). The record says,
// page by page, which pool page each page of the view shows. When it names EVERY 64 KiB page of the range, and their
// pool pages follow each other, the bytes are the pool's own at (first pool page x 64 KiB + the address's place in
// its page); the pool is open on the PC device as one heap (device slot 74), so the PC buffer is placed there: one
// memory, nothing copied. When the record names only some of the pages, or pool pages that do not follow each other,
// nothing is opened for the range and that is said; the call that asked answers its own failure. Measured 2026-11-30
// (run 07:04): two buffer views of the program's at slot 70 named such addresses; until then the weave asked the
// driver to take the empty reserved range of the view over, the driver refused, and vkd3d used memory of its own.
// Slot 17, slot 133 and list slot 48 take the same road; no run has shown any of them at such an address.
// A texture in rows that the program places at such an address (slot 133, texture_in_program_memory) takes the same
// look-up: on the pool's pages the fork makes it on the pool heap's own memory at that place (vkd3d_xbox_texture_on_heap);
// refused, it is said with its own line and gets a PC texture of its own, as before (measured 2026-11-30, the port start
// of 10:14: nine one-channel textures in rows were placed at addresses in this view).
// Not followed, but said: a later call of slot 31 that changes a page under a buffer placed here. The PC buffer stays
// on the pool pages it was placed on; such a change is counted (page_taken_away, page_shown) and written.
namespace record_road {
std::mutex g_under_lock;                         // a leaf: taken only while g_view_pages_lock is held
std::unordered_set<unsigned long long> g_under;  // view pages under a buffer placed through the record
std::atomic<unsigned long long> g_placed{0}, g_taken_away{0}, g_shown_anew{0};
// The lowest and the highest view page the record has ever named: written by widen() while g_view_pages_lock is held
// exclusively (apply_page_mappings), read while it is held. A range that does not reach between them names no page
// and is not walked; one that reaches beyond them is walked only where it overlaps them. So the walk is never longer
// than the view the record covers, whatever size the program's call gives.
unsigned long long g_low = ~0ull;
unsigned long long g_high = 0;

void widen(unsigned long long view_page) {
    if (view_page < g_low) {
        g_low = view_page;
    }
    if (view_page > g_high) {
        g_high = view_page;
    }
}

Road place(unsigned long long address, unsigned long long bytes, unsigned long long& pool_address, const char*& why,
           bool marking) {
    why = nullptr;
    pool_address = 0;
    const unsigned long long span = bytes ? bytes : 1;
    const unsigned long long first = address >> 16;
    // The last page, without running past the top of the address space.
    const unsigned long long last = address > ~0ull - (span - 1) ? (~0ull >> 16) : (address + span - 1) >> 16;
    const unsigned long long pages = last - first + 1;
    unsigned long long named = 0;
    unsigned long long first_pool_page = 0;
    bool in_a_row = true;
    Road road = Road::kNone;
    unsigned long long offset = 0;
    // The record itself is read under its lock (whiwhi_d3d12_view_page takes the same lock; it is not taken twice).
    AcquireSRWLockShared(&g_view_pages_lock);
    if (!g_view_pages.empty() && last >= g_low && first <= g_high) {
        const unsigned long long from = first > g_low ? first : g_low;
        const unsigned long long to = last < g_high ? last : g_high;
        // Pages outside the overlap are named by nobody. Once one named and one unnamed page are seen, the answer is
        // "only some" whatever the rest says, so the walk stops there.
        bool unnamed = to - from + 1 < pages;
        for (unsigned long long page = from; page <= to; ++page) {
            const auto found = g_view_pages.find(page);
            if (found == g_view_pages.end()) {
                unnamed = true;
                if (named) {
                    break;
                }
                continue;
            }
            if (page == first) {
                first_pool_page = found->second;
            } else if (found->second != first_pool_page + (page - first)) {
                in_a_row = false;
            }
            ++named;
            if (unnamed) {
                break;
            }
        }
    }
    if (named) {
        road = Road::kRefused;
        offset = (first_pool_page << 16) + (address & 0xFFFFull);
        if (named != pages) {
            why = "the page record names only some of its 64 KiB pages";
        } else if (!in_a_row) {
            why = "the pool pages the page record names for it do not follow each other";
        } else if (!g_pool_heap || !g_pool_address) {
            why = "the program's page pool is not open on the PC device";
        } else if (span > g_pool_bytes || offset > g_pool_bytes - span) {
            why = "it would run past the end of the program's page pool";
        } else {
            road = Road::kOnPool;
            if (marking) {
                std::lock_guard<std::mutex> hold(g_under_lock);
                for (unsigned long long i = 0; i < pages; ++i) {
                    g_under.insert(first + i);
                }
            }
        }
    }
    ReleaseSRWLockShared(&g_view_pages_lock);
    if (road == Road::kOnPool) {
        pool_address = reinterpret_cast<std::uintptr_t>(g_pool_address) + offset;
    }
    return road;
}

// The pages of [address, address + bytes) now lie under something placed through the record (a texture the fork has
// made on the pool's pages). Taken in the same order as place() and apply_page_mappings: the record's lock, then the
// leaf.
void mark(unsigned long long address, unsigned long long bytes) {
    const unsigned long long span = bytes ? bytes : 1;
    const unsigned long long first = address >> 16;
    const unsigned long long last = address > ~0ull - (span - 1) ? (~0ull >> 16) : (address + span - 1) >> 16;
    AcquireSRWLockShared(&g_view_pages_lock);
    {
        std::lock_guard<std::mutex> hold(g_under_lock);
        for (unsigned long long page = first; page <= last && page - first < (1ull << 20); ++page) {
            g_under.insert(page);
        }
    }
    ReleaseSRWLockShared(&g_view_pages_lock);
}

void say(unsigned long long address, unsigned long long bytes, unsigned long long pool_address, Road road,
         const char* why) {
    if (road == Road::kOnPool) {
        if (g_placed.fetch_add(1) < 4) {
            const unsigned long long offset = pool_address - reinterpret_cast<std::uintptr_t>(g_pool_address);
            logf("[page record] %llu bytes at 0x%llx, in the view for the graphics side only, are the pool's own at "
                 "0x%llx (pool page %llu, %llu bytes into it): a PC buffer is placed there - one memory, nothing "
                 "copied\n",
                 bytes, address, pool_address, offset >> 16, offset & 0xFFFFull);
        }
    } else if (road == Road::kRefused && why) {
        static std::mutex said_lock;
        static std::set<const char*> said;
        bool first = false;
        {
            std::lock_guard<std::mutex> hold(said_lock);
            first = said.insert(why).second;
        }
        if (first) {
            logf("[page record] %llu bytes at 0x%llx, in the view for the graphics side only, are not placed: %s - no "
                 "memory is opened for them (said once for this reason)\n",
                 bytes, address, why);
        }
    }
}

// Called by apply_page_mappings for each page it changes, with g_view_pages_lock held exclusively. True when the page
// lies under a buffer placed through the record.
bool page_taken_away(unsigned long long view_page) {
    std::lock_guard<std::mutex> hold(g_under_lock);
    if (!g_under.count(view_page)) {
        return false;
    }
    g_taken_away.fetch_add(1);
    return true;
}

bool page_shown(unsigned long long view_page) {
    std::lock_guard<std::mutex> hold(g_under_lock);
    if (!g_under.count(view_page)) {
        return false;
    }
    g_shown_anew.fetch_add(1);
    return true;
}

// Written after the record's lock is given back: the first change and then at powers of two.
void say_changes() {
    static std::atomic<unsigned long long> said_at{0};
    const unsigned long long total = g_taken_away.load() + g_shown_anew.load();
    unsigned long long before = said_at.load();
    while (total > before && (before == 0 || total >= before * 2)) {
        if (said_at.compare_exchange_weak(before, total)) {
            logf("[page record] a page under a buffer placed through the record changed: %llu taken away, %llu shown "
                 "with another pool page so far - the PC buffer stays on the pool pages it was placed on\n",
                 g_taken_away.load(), g_shown_anew.load());
            break;
        }
    }
}
}  // namespace record_road

constexpr unsigned kPageRangeShow = 1;
constexpr unsigned kPageRangeRemove = 2;
constexpr unsigned kPageMappingLimit = 1u << 22;  // more batches or ranges than this is not a real call

HRESULT refuse_page_mappings(const char* why, unsigned long long a, unsigned long long b) {
    if (g_view_refused.fetch_add(1) < 8) {
        logf("queue slot 31 CopyPageMappingsBatchX: refused, nothing changed - %s (0x%llx, 0x%llx)\n", why, a, b);
    }
    return 0x80070057L;  // E_INVALIDARG
}

HRESULT apply_page_mappings(unsigned batch_count, const WhiwhiPageBatch* batches, unsigned long long pool_pages) {
    g_view_calls.fetch_add(1);
    if (batch_count == 0) {
        return 0;
    }
    if (!batches || batch_count > kPageMappingLimit) {
        return refuse_page_mappings("no batches given, or too many", batch_count, 0);
    }
    // First pass: every batch and range is checked; nothing is changed until all of them are sound.
    for (unsigned b = 0; b < batch_count; ++b) {
        const WhiwhiPageBatch& batch = batches[b];
        if (batch.destination & 0xFFFFull) {
            return refuse_page_mappings("a destination is not on a 64 KiB boundary", batch.destination, b);
        }
        if (batch.range_count > kPageMappingLimit || (batch.range_count && !batch.ranges)) {
            return refuse_page_mappings("a batch has no ranges, or too many", batch.range_count, b);
        }
        for (unsigned r = 0; r < batch.range_count; ++r) {
            const WhiwhiPageRange& range = batch.ranges[r];
            if (range.kind == kPageRangeShow) {
                if (range.count != 1) {
                    return refuse_page_mappings("a range that shows pages has a count other than 1, which the image "
                                                "was never seen to pass",
                                                range.count, range.first_pool_page);
                }
                if (range.first_pool_page >= pool_pages) {
                    return refuse_page_mappings("a range names a page past the end of the pool",
                                                range.first_pool_page, pool_pages);
                }
            } else if (range.kind == kPageRangeRemove) {
                if (range.count == 0 || range.count > kPageMappingLimit) {
                    return refuse_page_mappings("a range that removes pages has no count, or too large a one",
                                                range.count, b);
                }
            } else {
                return refuse_page_mappings("a range has a kind the image was never seen to pass", range.kind, b);
            }
        }
    }
    unsigned long long shown = 0, removed = 0;
    bool under_buffer = false;
    AcquireSRWLockExclusive(&g_view_pages_lock);
    for (unsigned b = 0; b < batch_count; ++b) {
        const WhiwhiPageBatch& batch = batches[b];
        unsigned long long page = batch.destination >> 16;
        for (unsigned r = 0; r < batch.range_count; ++r) {
            const WhiwhiPageRange& range = batch.ranges[r];
            if (range.kind == kPageRangeShow) {
                const auto before = g_view_pages.find(page);
                const bool another = before == g_view_pages.end() || before->second != range.first_pool_page;
                g_view_pages[page] = range.first_pool_page;
                record_road::widen(page);
                file_textures::page_shown(page);
                if (another && record_road::page_shown(page)) {
                    under_buffer = true;
                }
                ++page;
                ++shown;
            } else {
                for (unsigned i = 0; i < range.count; ++i) {
                    const bool was_shown = g_view_pages.erase(page + i) != 0;
                    removed += was_shown ? 1 : 0;
                    file_textures::page_taken_away(page + i);
                    if (was_shown && record_road::page_taken_away(page + i)) {
                        under_buffer = true;
                    }
                }
                page += range.count;
            }
        }
    }
    ReleaseSRWLockExclusive(&g_view_pages_lock);
    g_view_shown.fetch_add(shown);
    g_view_removed.fetch_add(removed);
    if (under_buffer) {
        record_road::say_changes();
    }
    return 0;
}

// ---- the view for the graphics side only, on the card: the program's page table handed to the driver ----------
//
// ExCorvus, 2026-12-02: "we need to correct the tables. it is important. if we don't place them pae by page there will
// never be a picture"; "the windows OS of the console sends the page table threads into the program, which then uses
// it to build the picture around it"; "write the correct tables onto your specifc piece of hardware"; "let's build it".
// On the Windows console its system owns the graphics side's page table; on the PC the driver does. The program
// reserves two views of one size through the memory library: the one for the processor gets its pages there, the one
// for the graphics side only gets them only through queue slot 31. That view is made on the PC device as reserved
// buffers with no memory of their own, so its addresses hold from the start, as on the console; each queue slot 31
// call is handed to the PC queue as the public UpdateTileMappings onto the pool heap (device slot 74; Microsoft: a
// heap opened from an address "can be used for placed and reserved resources, as orthogonally as other heaps"), and
// the driver writes the same pages into the card's table, in the queue's order. One buffer takes at most 2 GiB (the
// RX 9070 XT's maxBufferSize), so a view is laid as buffers of 2 GiB starting 1 GiB apart: a range of up to 1 GiB lies
// whole in one of them and a page in two (two addresses for the same bytes, AGENTS.md rule 11). Which regions are
// that view: the memory library's region of 64 KiB pages the first page-table call names, and every such region with
// the same protection. Nothing is mapped that the program did not name: AMD's chips hang when a shader reads constants
// from a page with nothing behind it (vkd3d, device_workarounds.c), as the console's would.
namespace view_on_card {
constexpr unsigned long long kTile = 0x10000ull;
constexpr unsigned long long kWindowBytes = 2ull << 30;
constexpr unsigned long long kWindowStep = 1ull << 30;

struct Window {
    unsigned long long base = 0;
    unsigned long long bytes = 0;
    ID3D12Resource* buffer = nullptr;
    unsigned long long gpu = 0;
};

struct View {
    unsigned long long base = 0;
    unsigned long long bytes = 0;
    std::vector<Window> windows;
};

SRWLOCK g_lock = SRWLOCK_INIT;
std::vector<View> g_views;
std::atomic<bool> g_made{false};
unsigned long g_protect = 0;  // written once, under g_lock

std::vector<WhiwhiXmemRegion> page_regions() {
    using Regions = unsigned long long (*)(WhiwhiXmemRegion*, unsigned long long);
    static const auto list = reinterpret_cast<Regions>(xmem_function("whiwhi_xmem_regions"));
    std::vector<WhiwhiXmemRegion> regions;
    if (!list) {
        return regions;
    }
    regions.resize(static_cast<std::size_t>(list(nullptr, 0)) + 256);
    regions.resize(static_cast<std::size_t>(
        std::min<unsigned long long>(list(regions.data(), regions.size()), regions.size())));
    regions.erase(std::remove_if(regions.begin(), regions.end(),
                                 [](const WhiwhiXmemRegion& r) { return r.kind != WHIWHI_XMEM_PAGES; }),
                  regions.end());
    return regions;
}

// Under g_lock held exclusively.
void make_view(unsigned long long base, unsigned long long bytes, unsigned long protect) {
    for (const View& v : g_views) {
        if (v.base == base) {
            return;
        }
    }
    View view;
    view.base = base;
    view.bytes = bytes;
    auto* device = g_device ? static_cast<ID3D12Device*>(g_device->pc) : nullptr;
    HRESULT failed = 0;
    for (unsigned long long at = 0; device && at < bytes; at += kWindowStep) {
        Window w;
        w.base = base + at;
        w.bytes = (std::min)(kWindowBytes, bytes - at);
        D3D12_RESOURCE_DESC desc{};
        desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        desc.Width = w.bytes;
        desc.Height = 1;
        desc.DepthOrArraySize = 1;
        desc.MipLevels = 1;
        desc.SampleDesc.Count = 1;
        desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
        const HRESULT hr = device->CreateReservedResource(&desc, D3D12_RESOURCE_STATE_COMMON, nullptr,
                                                          __uuidof(ID3D12Resource), reinterpret_cast<void**>(&w.buffer));
        if (hr != 0 || !w.buffer) {
            failed = hr ? hr : 0x80004005L;
            w.buffer = nullptr;
        } else {
            w.gpu = w.buffer->GetGPUVirtualAddress();
        }
        view.windows.push_back(w);
        if (at + w.bytes >= bytes) {
            break;
        }
    }
    unsigned made = 0;
    for (const Window& w : view.windows) {
        made += w.buffer ? 1 : 0;
    }
    logf("[view on card] the view for the graphics side only at 0x%llx, 0x%llx bytes (protect 0x%lx): %u of %zu "
         "reserved buffer(s) of up to 2 GiB made on the PC device%s\n",
         base, bytes, protect, made, view.windows.size(), failed ? " - the PC device refused one or more" : "");
    if (failed) {
        logf("[view on card] the PC device answered 0x%lx for a reserved buffer\n", static_cast<unsigned long>(failed));
    }
    g_views.push_back(std::move(view));
}

// The views, made the first time the program's page table names a page: the region that page lies in and every
// region of 64 KiB pages with the same protection. Later regions are made when a page-table call names them.
void make_views_for(const WhiwhiPageBatch* batches, unsigned count) {
    std::vector<WhiwhiXmemRegion> regions;
    AcquireSRWLockExclusive(&g_lock);
    for (unsigned b = 0; b < count; ++b) {
        const unsigned long long at = batches[b].destination;
        bool known = false;
        for (const View& v : g_views) {
            known = known || (at >= v.base && at < v.base + v.bytes);
        }
        if (known) {
            continue;
        }
        if (regions.empty()) {
            regions = page_regions();
        }
        for (const WhiwhiXmemRegion& r : regions) {
            const auto base = reinterpret_cast<unsigned long long>(r.base);
            if (at < base || at >= base + r.bytes) {
                continue;
            }
            if (!g_made.exchange(true)) {
                g_protect = r.protect;
                for (const WhiwhiXmemRegion& same : regions) {
                    if (same.protect == r.protect) {
                        make_view(reinterpret_cast<unsigned long long>(same.base), same.bytes, same.protect);
                    }
                }
            } else {
                make_view(base, r.bytes, r.protect);
            }
            break;
        }
    }
    ReleaseSRWLockExclusive(&g_lock);
}

// Hands one page-table call to the PC queue: each page shown or no longer shown, in every buffer it lies in.
void tell(Wrap* queue, const WhiwhiPageBatch* batches, unsigned count) {
    if (!queue || !queue->pc || !g_pool_heap || !batches) {
        return;
    }
    make_views_for(batches, count);
    struct Pages {
        std::vector<D3D12_TILED_RESOURCE_COORDINATE> where;
        std::vector<D3D12_TILE_RANGE_FLAGS> flags;
        std::vector<UINT> pool_pages;
    };
    std::map<ID3D12Resource*, Pages> by_buffer;
    unsigned long long shown = 0, removed = 0;
    AcquireSRWLockShared(&g_lock);
    const auto note = [&](unsigned long long page, bool show, unsigned pool_page) {
        const unsigned long long at = page << 16;
        for (const View& v : g_views) {
            if (at < v.base || at >= v.base + v.bytes) {
                continue;
            }
            for (const Window& w : v.windows) {
                if (!w.buffer || at < w.base || at >= w.base + w.bytes) {
                    continue;
                }
                Pages& p = by_buffer[w.buffer];
                D3D12_TILED_RESOURCE_COORDINATE c{};
                c.X = static_cast<UINT>((at - w.base) / kTile);
                p.where.push_back(c);
                p.flags.push_back(show ? D3D12_TILE_RANGE_FLAG_NONE : D3D12_TILE_RANGE_FLAG_NULL);
                p.pool_pages.push_back(show ? pool_page : 0);
            }
            break;
        }
    };
    for (unsigned b = 0; b < count; ++b) {
        unsigned long long page = batches[b].destination >> 16;
        for (unsigned r = 0; r < batches[b].range_count; ++r) {
            const WhiwhiPageRange& range = batches[b].ranges[r];
            if (range.kind == kPageRangeShow) {
                note(page, true, range.first_pool_page);
                ++page;
                ++shown;
            } else {
                for (unsigned i = 0; i < range.count; ++i) {
                    note(page + i, false, 0);
                }
                page += range.count;
                removed += range.count;
            }
        }
    }
    ReleaseSRWLockShared(&g_lock);
    auto* pc = static_cast<ID3D12CommandQueue*>(queue->pc);
    for (auto& [buffer, p] : by_buffer) {
        const UINT n = static_cast<UINT>(p.where.size());
        std::vector<D3D12_TILE_REGION_SIZE> sizes(n);
        std::vector<UINT> ones(n, 1);
        for (D3D12_TILE_REGION_SIZE& s : sizes) {
            s.NumTiles = 1;
        }
        pc->UpdateTileMappings(buffer, n, p.where.data(), sizes.data(), g_pool_heap, n, p.flags.data(),
                               p.pool_pages.data(), ones.data(), D3D12_TILE_MAPPING_FLAG_NONE);
    }
    static std::atomic<unsigned long long> calls{0};
    const unsigned long long c = ++calls;
    if (c <= 4 || (c & (c - 1)) == 0) {
        logf("[view on card] page-table call %llu handed to the PC queue: %llu page(s) shown, %llu no longer shown, "
             "in %zu reserved buffer(s)\n",
             c, shown, removed, by_buffer.size());
    }
}

// The PC's address of [address, address + bytes) when it lies in the view on the card; 0 otherwise.
unsigned long long address(unsigned long long address, unsigned long long bytes) {
    if (!g_made.load()) {
        return 0;
    }
    unsigned long long result = 0;
    AcquireSRWLockShared(&g_lock);
    for (const View& v : g_views) {
        if (address < v.base || address >= v.base + v.bytes) {
            continue;
        }
        const unsigned long long end = (std::min)(address + (bytes ? bytes : 1), v.base + v.bytes);
        for (const Window& w : v.windows) {
            if (w.buffer && address >= w.base && end <= w.base + w.bytes) {
                result = w.gpu + (address - w.base);
                break;
            }
        }
        break;
    }
    ReleaseSRWLockShared(&g_lock);
    return result;
}
}  // namespace view_on_card

HRESULT __stdcall w_queue_slot31(Wrap* self, void* batch_count, void* batches, void* pool_address, void* pool_pages,
                                 void* flags, void*, void*, void*) {
    // The count of pool pages and the last argument are written by the image as 32-bit numbers.
    const unsigned count = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(batch_count));
    const unsigned pages = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(pool_pages));
    const unsigned last = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(flags));
    static std::atomic<bool> first{true};
    const bool show = first.exchange(false);
    if (show) {
        logf("queue slot 31 CopyPageMappingsBatchX: first call, %u batches at 0x%llx, pool 0x%llx, %u pages, last "
             "argument 0x%x\n",
             count, static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(batches)),
             static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(pool_address)), pages, last);
    }
    if (g_pool_address && pool_address != g_pool_address) {
        return refuse_page_mappings("the pool named is not the pool the image registered with the device",
                                    reinterpret_cast<std::uintptr_t>(pool_address),
                                    reinterpret_cast<std::uintptr_t>(g_pool_address));
    }
    if (g_pool_address && (static_cast<unsigned long long>(pages) << 16) != g_pool_bytes) {
        return refuse_page_mappings("the pool size named is not the size the image registered", pages,
                                    g_pool_bytes >> 16);
    }
    const HRESULT hr = apply_page_mappings(count, static_cast<const WhiwhiPageBatch*>(batches), pages);
    if (hr == 0) {
        view_on_card::tell(self, static_cast<const WhiwhiPageBatch*>(batches), count);
    }
    if (show && hr == 0) {
        logf("queue slot 31 CopyPageMappingsBatchX: recorded - %llu pages of the view now show pool pages%s. "
             "Read for the textures found by it and the buffers named in the view; views from raw descriptor words "
             "and translated shaders do not read it yet\n",
             whiwhi_d3d12_view_pages_shown(),
             g_pool_heap ? "" : " (the pool is NOT open on the PC device, so the record has nothing behind it)");
    }
    return hr;
}

// ---- presentation -------------------------------------------------------------------------------------------
//
// Queue slot 32 (PresentX), measured at the image's call (+0x24824c1): (queue, plane count, plane records,
// present parameters); the result only goes to the image's device-lost check. A plane record is 0x48 bytes:
// +0x00 the frame token, +0x08 a 32-bit 1 (number of surfaces), +0x10 a pointer to the surface pointer,
// +0x18 a pointer to a 16-byte rectangle {0, 0, width, height}, +0x20 a pointer to 16 more bytes (not read
// here), +0x28 a 32-bit colour-space number.
//
// What is done with it: the surface the image names is a real PC texture (the image made it through device
// slot 127). It is copied into the next buffer of a swap chain on the window the image itself created, and that
// buffer is presented. The swap chain is the PC library's own (it hands one out through the command queue); its
// buffers have the surface's size and format and the library scales them to the window. So what reaches the
// window is exactly what the image's own commands left in its surface - nothing is drawn by the weave.
//
// Stated limits: only the first plane is shown (more than one is logged); the rectangle, the colour space, the
// frame token and the present parameters are not used; a picture is shown when the program presents it (no
// rhythm of the weave's own: the program keeps its own timing). The image's surface is copied without a state change of
// its own: which state the image left it in is not tracked.
const GUID kVkSwapChainFactoryId = {0xe7d6c3ca, 0x23a0, 0x4e08, {0x9f, 0x2f, 0xea, 0x52, 0x31, 0xdf, 0x66, 0x33}};
const GUID kVkSurfaceFactoryId = {0x1e7895a1, 0x1bc3, 0x4f9c, {0xa6, 0x70, 0x29, 0x0a, 0x4b, 0xc9, 0x58, 0x1a}};

// The three interfaces of the PC library this uses, declared from its published interface description
// (method order only; no code of the library is in this file).
struct VkSurfaceFactoryInterface : IUnknown {
    virtual int __stdcall CreateSurface(void* instance, void* adapter, unsigned long long* surface) = 0;
};

struct VkSwapChainInterface : IUnknown {
    virtual HRESULT __stdcall GetDesc(DXGI_SWAP_CHAIN_DESC1* desc) = 0;
    virtual HRESULT __stdcall GetAdapter(REFIID id, void** out) = 0;
    virtual HRESULT __stdcall GetDevice(REFIID id, void** out) = 0;
    virtual HRESULT __stdcall GetImage(UINT buffer, REFIID id, void** out) = 0;
    virtual UINT __stdcall GetImageIndex() = 0;
    virtual UINT __stdcall GetFrameLatency() = 0;
    virtual HANDLE __stdcall GetFrameLatencyEvent() = 0;
    virtual HRESULT __stdcall ChangeProperties(const DXGI_SWAP_CHAIN_DESC1* desc, const UINT* masks,
                                               IUnknown* const* queues) = 0;
    virtual HRESULT __stdcall SetPresentRegion(const RECT* region) = 0;
    virtual HRESULT __stdcall SetGammaControl(UINT count, const void* points) = 0;
    virtual HRESULT __stdcall SetFrameLatency(UINT latency) = 0;
    virtual HRESULT __stdcall Present(UINT interval, UINT flags, const DXGI_PRESENT_PARAMETERS* parameters) = 0;
};

// The same swap chain's second interface (IDXGIVkSwapChain1): all methods of the first, then the present count and
// the frame statistics (the newest shown present and the QueryPerformanceCounter time it was shown).
const GUID kVkSwapChain1Id = {0x785326d4, 0xb77b, 0x4826, {0xae, 0x70, 0x8d, 0x08, 0x30, 0x8e, 0xe6, 0xd1}};
struct VkFrameStatistics {
    unsigned long long present_count;
    unsigned long long present_qpc_time;
};
struct VkSwapChain1Interface : VkSwapChainInterface {
    virtual UINT __stdcall CheckColorSpaceSupport(DXGI_COLOR_SPACE_TYPE space) = 0;
    virtual HRESULT __stdcall SetColorSpace(DXGI_COLOR_SPACE_TYPE space) = 0;
    virtual HRESULT __stdcall SetHDRMetaData(const void* metadata) = 0;
    virtual void __stdcall GetLastPresentCount(unsigned long long* count) = 0;
    virtual void __stdcall GetFrameStatistics(VkFrameStatistics* statistics) = 0;
};

struct VkSwapChainFactoryInterface : IUnknown {
    virtual HRESULT __stdcall CreateSwapChain(VkSurfaceFactoryInterface* surface, const DXGI_SWAP_CHAIN_DESC1* desc,
                                              VkSwapChainInterface** out) = 0;
};

// Gives the PC library a Vulkan surface for one window, through the Vulkan loader's own function.
class WindowSurface final : public VkSurfaceFactoryInterface {
public:
    explicit WindowSurface(HWND window) : window_(window) {}

    HRESULT __stdcall QueryInterface(REFIID id, void** out) override {
        if (!out) {
            return 0x80004003L;
        }
        if (IsEqualGUID(id, __uuidof(IUnknown)) || IsEqualGUID(id, kVkSurfaceFactoryId)) {
            *out = this;
            AddRef();
            return 0;
        }
        *out = nullptr;
        return 0x80004002L;
    }
    ULONG __stdcall AddRef() override { return refs_.fetch_add(1) + 1; }
    ULONG __stdcall Release() override {
        const ULONG left = refs_.fetch_sub(1) - 1;
        if (left == 0) {
            delete this;
        }
        return left;
    }

    int __stdcall CreateSurface(void* instance, void*, unsigned long long* surface) override {
        const int kNotReady = -3;  // VK_ERROR_INITIALIZATION_FAILED
        const HMODULE loader = GetModuleHandleA("vulkan-1.dll");
        if (!loader || !surface) {
            return kNotReady;
        }
        using Lookup = void* (__stdcall*)(void*, const char*);
        const auto lookup = reinterpret_cast<Lookup>(GetProcAddress(loader, "vkGetInstanceProcAddr"));
        if (!lookup) {
            return kNotReady;
        }
        struct Request {  // VkWin32SurfaceCreateInfoKHR
            int type;
            const void* next;
            unsigned flags;
            HINSTANCE module;
            HWND window;
        };
        using Create = int(__stdcall*)(void*, const Request*, const void*, unsigned long long*);
        const auto create = reinterpret_cast<Create>(lookup(instance, "vkCreateWin32SurfaceKHR"));
        if (!create) {
            return kNotReady;
        }
        const Request request{1000009000, nullptr, 0,
                              reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(window_, GWLP_HINSTANCE)), window_};
        return create(instance, &request, nullptr, surface);
    }

private:
    HWND window_;
    std::atomic<ULONG> refs_{1};
};

// The window the image created: the top-level window of this process with the largest client area.
HWND find_image_window() {
    struct Best {
        HWND window = nullptr;
        long long area = -1;
    } best;
    EnumWindows(
        [](HWND window, LPARAM parameter) -> BOOL {
            auto* b = reinterpret_cast<Best*>(parameter);
            DWORD process = 0;
            GetWindowThreadProcessId(window, &process);
            if (process != GetCurrentProcessId() || GetWindow(window, GW_OWNER)) {
                return TRUE;
            }
            char name[64] = {};
            GetClassNameA(window, name, sizeof(name));
            if (std::strstr(name, "IME") || std::strstr(name, "ConsoleWindowClass")) {
                return TRUE;
            }
            RECT r{};
            GetClientRect(window, &r);
            const long long area = static_cast<long long>(r.right - r.left) * (r.bottom - r.top);
            if (area > b->area) {
                b->area = area;
                b->window = window;
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&best));
    return best.window;
}

struct Presenter {
    std::mutex lock;
    bool given_up = false;  // set when the swap chain could not be made; said once
    HWND window = nullptr;
    VkSwapChainInterface* chain = nullptr;
    VkSwapChain1Interface* chain1 = nullptr;  // for the frame statistics; null when the PC library has none
    bool chain1_asked = false;
    unsigned long long width = 0;
    unsigned height = 0;
    DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
    ID3D12CommandAllocator* allocator = nullptr;
    ID3D12GraphicsCommandList* list = nullptr;
    ID3D12Fence* fence = nullptr;
    HANDLE reached = nullptr;
    unsigned long long copies = 0;
    unsigned long long shown = 0;
};
Presenter g_presenter;

// The swap chain's report of the presents that were shown, handed to the screen's beat once the presenter has it and
// read at every refresh: the report names only the newest shown present, and on the screen's beat a new picture is
// shown at most once a refresh, so each shown present gets its time.
std::atomic<VkSwapChain1Interface*> g_shown_report{nullptr};

void poll_shown_frames() {
    VkSwapChain1Interface* const report = g_shown_report.load(std::memory_order_acquire);
    if (!report) {
        return;
    }
    VkFrameStatistics shown{};
    report->GetFrameStatistics(&shown);
    note_frame_shown(shown.present_count, shown.present_qpc_time);
}

// Makes the swap chain and the objects for the copy. Called with the presenter's lock held.
bool presenter_start(Presenter& p, Wrap* queue, const D3D12_RESOURCE_DESC& surface) {
    if (!g_device) {
        return false;
    }
    p.window = find_image_window();
    if (!p.window) {
        logf("PresentX: this process has no window to show the picture in - not shown\n");
        return false;
    }
    char name[64] = {};
    GetClassNameA(p.window, name, sizeof(name));
    RECT r{};
    GetClientRect(p.window, &r);
    const bool hidden = !IsWindowVisible(p.window);
    logf("PresentX: the image's window is %p (class \"%s\", client area %ld x %ld, %s)\n",
         static_cast<void*>(p.window), name, r.right - r.left, r.bottom - r.top,
         hidden ? "hidden - left as the program has it; the program shows its window itself" : "visible");

    VkSwapChainFactoryInterface* factory = nullptr;
    HRESULT hr = static_cast<IUnknown*>(queue->pc)->QueryInterface(kVkSwapChainFactoryId,
                                                                   reinterpret_cast<void**>(&factory));
    if (hr != 0 || !factory) {
        logf("PresentX: the PC queue hands out no swap chain (0x%lx) - not shown\n", static_cast<unsigned long>(hr));
        return false;
    }
    DXGI_SWAP_CHAIN_DESC1 desc{};
    desc.Width = static_cast<UINT>(surface.Width);
    desc.Height = surface.Height;
    desc.Format = surface.Format;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 3;
    desc.Scaling = DXGI_SCALING_STRETCH;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    desc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
    auto* surface_factory = new WindowSurface(p.window);
    hr = factory->CreateSwapChain(surface_factory, &desc, &p.chain);
    surface_factory->Release();
    factory->Release();
    if (hr != 0 || !p.chain) {
        logf("PresentX: the PC library made no swap chain of %u x %u, format %u, on the window (0x%lx) - not shown\n",
             desc.Width, desc.Height, static_cast<unsigned>(desc.Format), static_cast<unsigned long>(hr));
        p.chain = nullptr;
        return false;
    }
    auto* device = static_cast<ID3D12Device*>(g_device->pc);
    hr = device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&p.allocator));
    if (hr == 0) {
        hr = device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, p.allocator, nullptr, IID_PPV_ARGS(&p.list));
    }
    if (hr == 0) {
        p.list->Close();
        hr = device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&p.fence));
    }
    p.reached = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (hr != 0 || !p.reached) {
        logf("PresentX: the PC device made no command list for the copy (0x%lx) - not shown\n",
             static_cast<unsigned long>(hr));
        return false;
    }
    p.width = surface.Width;
    p.height = surface.Height;
    p.format = surface.Format;
    logf("PresentX: a swap chain of %u x %u, format %u, is on the image's window; the image's surface is copied "
         "into it at every present and shown at the screen's next refresh\n",
         desc.Width, desc.Height, static_cast<unsigned>(desc.Format));
    return true;
}

// Measurement (ExCorvus, 2026-11-27: the program may expect a particular first picture, down to the exact shade):
// for the first presents and then at 2, 4, 8, ... presents, the exact values of the picture the program presented
// are counted where it lies, in the program's own memory: the five most frequent pixel values with their counts and
// the number of different values (counted up to 65,536). Numbers only; nothing of the picture is kept or written.
// The window's focus at that moment is logged with it.
void log_picture_numbers(Wrap* surface, const D3D12_RESOURCE_DESC& desc, unsigned long long token,
                         unsigned long long shown, HWND window, const unsigned char* read_back = nullptr,
                         unsigned long long row_pitch = 0) {
    if (!measuring()) {
        return;
    }
    unsigned bytes_per_pixel = 0;
    switch (desc.Format) {
    case DXGI_FORMAT_R16G16B16A16_FLOAT:
        bytes_per_pixel = 8;
        break;
    case DXGI_FORMAT_R10G10B10A2_UNORM:
    case DXGI_FORMAT_R11G11B10_FLOAT:
    case DXGI_FORMAT_R8G8B8A8_UNORM:
    case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
    case DXGI_FORMAT_B8G8R8A8_UNORM:
    case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
        bytes_per_pixel = 4;
        break;
    default:
        break;
    }
    const HWND front = GetForegroundWindow();
    const char* focus = front == window ? "has the focus" : "does not have the focus";
    const unsigned long long pixels = desc.Width * desc.Height;
    const unsigned long long bytes = pixels * bytes_per_pixel;
    const auto* base = read_back ? read_back : reinterpret_cast<const unsigned char*>(surface->title_address);
    const unsigned long long pitch = read_back ? row_pitch : desc.Width * bytes_per_pixel;
    if (!bytes_per_pixel || !base || (!read_back && !can_read(base, bytes))) {
        logf("[picture] present %llu (frame token %llu): format %u, %s - the picture's values are not counted (%s)\n",
             shown, token, static_cast<unsigned>(desc.Format), focus,
             !bytes_per_pixel ? "a format not counted here"
             : !base         ? "the surface does not lie in the program's memory"
                             : "its memory cannot be read");
        return;
    }
    std::unordered_map<unsigned long long, unsigned long long> counts;
    counts.reserve(4096);
    bool capped = false;
    for (unsigned long long i = 0; i < pixels; ++i) {
        unsigned long long value = 0;
        std::memcpy(&value, base + (i / desc.Width) * pitch + (i % desc.Width) * bytes_per_pixel, bytes_per_pixel);
        auto found = counts.find(value);
        if (found != counts.end()) {
            ++found->second;
        } else if (counts.size() < 65536) {
            counts.emplace(value, 1);
        } else {
            capped = true;
        }
    }
    std::vector<std::pair<unsigned long long, unsigned long long>> top(counts.begin(), counts.end());
    std::partial_sort(top.begin(), top.begin() + std::min<std::size_t>(5, top.size()), top.end(),
                      [](const auto& a, const auto& b) { return a.second > b.second; });
    char line[512] = {};
    int at = 0;
    for (std::size_t i = 0; i < top.size() && i < 5; ++i) {
        at += std::snprintf(line + at, sizeof(line) - at, "%s0x%0*llx x %llu", i ? ", " : "",
                            static_cast<int>(bytes_per_pixel * 2), top[i].first, top[i].second);
    }
    logf("[picture] present %llu (frame token %llu): %llu x %u, format %u, %s, %s; %s%zu different values; most "
         "frequent: %s (of %llu pixels)\n",
         shown, token, desc.Width, desc.Height, static_cast<unsigned>(desc.Format), focus,
         read_back ? "read back from the graphics library's memory" : "read in the program's memory",
         capped ? "at least " : "", counts.size(), line, pixels);
    // What the program has written into the textures that lie in its memory (the video's layers): bytes not zero.
    std::vector<std::pair<unsigned long long, unsigned long long>> layers;
    {
        std::lock_guard<std::mutex> hold(g_in_memory_lock);
        layers = g_in_memory;
    }
    for (const auto& [at, size] : layers) {
        const auto* p = reinterpret_cast<const unsigned char*>(at);
        if (!can_read(p, size)) {
            continue;
        }
        unsigned long long written = 0;
        for (unsigned long long i = 0; i < size; ++i) {
            written += p[i] != 0;
        }
        logf("[picture] present %llu: the texture in the program's memory at 0x%llx (%llu bytes): %llu bytes not zero\n",
             shown, at, size, written);
    }
}

// ---- who else is there in the first frames (ExCorvus, 2026-11-29) ------------------------------------------------
//
// Twice (2026-11-28 20:44, 2026-11-29 00:51) the PC's graphics device was lost in the first frames, in runs that do
// the same steps in the same order as the runs that go through: this library's log does not tell them apart. So
// every run writes down, at its first pictures (1, 2, 4, 8, 16) and at the moment the device is found lost, what
// this library does not do itself: which libraries are in the process that are neither Windows' own files nor the
// weave's (drivers, and whatever attaches itself to a program that draws - overlays, recorders, capture hooks), and
// where the program's window stands (in front or not, over its whole screen or not). Read only, a few lines per
// run; nothing is switched off or changed.
namespace attached {

std::mutex lock;
std::set<std::wstring> seen;
bool lost_said = false;
ID3D12Device* device = nullptr;

std::wstring lowered(std::wstring text) {
    for (wchar_t& c : text) {
        c = static_cast<wchar_t>(towlower(c));
    }
    return text;
}

// The libraries that came into the process since the last look. Called with the lock held.
void libraries(const char* when) {
    static const std::wstring windows = [] {
        wchar_t text[MAX_PATH] = {};
        GetWindowsDirectoryW(text, MAX_PATH);
        return lowered(text) + L"\\";
    }();
    static const std::wstring own = [] {
        HMODULE self = nullptr;
        wchar_t text[MAX_PATH] = {};
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&lowered), &self);
        GetModuleFileNameW(self, text, MAX_PATH);
        std::wstring folder = lowered(text);
        return folder.substr(0, folder.find_last_of(L'\\') + 1);
    }();
    const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        logf("[attached] %s: the list of libraries could not be read (error %lu)\n", when, GetLastError());
        return;
    }
    unsigned all = 0, fresh = 0;
    MODULEENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    for (BOOL more = Module32FirstW(snapshot, &entry); more; more = Module32NextW(snapshot, &entry)) {
        ++all;
        const std::wstring path = lowered(entry.szExePath);
        const bool of_windows = path.compare(0, windows.size(), windows) == 0 &&
                                path.find(L"\\driverstore\\") == std::wstring::npos;
        const bool of_weave = path.compare(0, own.size(), own) == 0;
        if (of_windows || of_weave || !seen.insert(path).second) {
            continue;
        }
        if (++fresh <= 80) {
            logf("[attached] %s: in the process, not Windows' own and not the weave's: %ls\n", when, entry.szExePath);
        }
    }
    CloseHandle(snapshot);
    logf("[attached] %s: %u libraries in the process, %u of them new on this list (%zu on it so far)\n", when, all,
         fresh, seen.size());
}

void window_place(const char* when, HWND window) {
    const HWND front = GetForegroundWindow();
    char front_class[64] = "none";
    DWORD front_process = 0;
    if (front) {
        GetClassNameA(front, front_class, sizeof(front_class));
        GetWindowThreadProcessId(front, &front_process);
    }
    RECT r{};
    GetWindowRect(window, &r);
    MONITORINFO screen{};
    screen.cbSize = sizeof(screen);
    GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &screen);
    const bool whole = EqualRect(&r, &screen.rcMonitor) != 0;
    logf("[attached] %s: the program's window is %s, %s; in front is %s (class %s, process %lu%s); style 0x%lx, "
         "extended style 0x%lx\n",
         when, front == window ? "in front" : "not in front",
         whole ? "over its whole screen" : "not over its whole screen",
         front == window ? "itself" : (front ? "another window" : "nothing"), front_class, front_process,
         front_process == GetCurrentProcessId() ? ", this process" : "",
         static_cast<unsigned long>(GetWindowLongPtrW(window, GWL_STYLE)),
         static_cast<unsigned long>(GetWindowLongPtrW(window, GWL_EXSTYLE)));
}

// From PresentX, after each picture; `any` is an object of the PC device.
void note(unsigned long long shown, HWND window, ID3D12DeviceChild* any) {
    std::lock_guard<std::mutex> hold(lock);
    if (!device && any) {
        any->GetDevice(IID_PPV_ARGS(&device));  // kept for the run
    }
    const HRESULT reason = device ? device->GetDeviceRemovedReason() : 0;
    if (reason != 0 && !lost_said) {
        lost_said = true;
        logf("[attached] THE PC DEVICE IS LOST, found after picture %llu: reason 0x%lx\n", shown,
             static_cast<unsigned long>(reason));
        libraries("at the loss");
        window_place("at the loss", window);
        return;
    }
    if (shown <= 16 && (shown & (shown - 1)) == 0) {
        char when[32];
        std::snprintf(when, sizeof(when), "picture %llu", shown);
        libraries(when);
        window_place(when, window);
    }
}

}  // namespace attached

// Measuring runs: what the image itself says, with each picture it hands over, about how that picture goes onto the
// screen. These are the fields of the call this library does not use yet (see the comment above the presentation
// part): the rectangle of the picture, the 16 bytes behind the pointer at +0x20, the number at +0x28, the rest of the
// plane record, and the first words of the present parameters. Written down as given, not interpreted; a line at
// the first pictures and whenever one of these values is new.
void note_present_fields(const unsigned char* planes, unsigned int plane_count, const void* parameters,
                         const D3D12_RESOURCE_DESC& picture) {
    static std::atomic<unsigned long long> last{0};
    static std::atomic<int> lines{0};
    int rectangle[4] = {}, more[4] = {};
    unsigned long long rest[4] = {}, words[8] = {};
    const void* at_rectangle = nullptr;
    const void* at_more = nullptr;
    std::memcpy(&at_rectangle, planes + 0x18, 8);
    std::memcpy(&at_more, planes + 0x20, 8);
    std::memcpy(rest, planes + 0x28, sizeof(rest));
    const bool has_rectangle = can_read(at_rectangle, 16), has_more = can_read(at_more, 16);
    if (has_rectangle) {
        std::memcpy(rectangle, at_rectangle, 16);
    }
    if (has_more) {
        std::memcpy(more, at_more, 16);
    }
    const bool has_words = can_read(parameters, sizeof(words));
    if (has_words) {
        std::memcpy(words, parameters, sizeof(words));
    }
    unsigned long long print = 1469598103934665603ull;
    const auto mix = [&print](const void* data, std::size_t bytes) {
        const auto* b = static_cast<const unsigned char*>(data);
        for (std::size_t i = 0; i < bytes; ++i) {
            print = (print ^ b[i]) * 1099511628211ull;
        }
    };
    mix(rectangle, sizeof(rectangle));
    mix(more, sizeof(more));
    mix(rest, sizeof(rest));
    mix(words, sizeof(words));
    mix(&plane_count, sizeof(plane_count));
    if (last.exchange(print) == print || lines.fetch_add(1) >= 32) {
        return;
    }
    char rect_text[96] = "its rectangle cannot be read", more_text[96] = "nothing readable there";
    if (has_rectangle) {
        std::snprintf(rect_text, sizeof(rect_text), "%d, %d, %d, %d", rectangle[0], rectangle[1], rectangle[2], rectangle[3]);
    }
    if (has_more) {
        std::snprintf(more_text, sizeof(more_text), "%d, %d, %d, %d", more[0], more[1], more[2], more[3]);
    }
    logf("[present fields] %.2f s of the process: the image hands over a picture of %llu x %u (format %d), %u plane(s); as "
         "given: rectangle {%s}; the 16 bytes behind +0x20 (%s) {%s}; from +0x28 on 0x%llx 0x%llx 0x%llx 0x%llx; the "
         "present parameters%s 0x%llx 0x%llx 0x%llx 0x%llx 0x%llx 0x%llx 0x%llx 0x%llx\n",
         flow::run_seconds(), static_cast<unsigned long long>(picture.Width), picture.Height, static_cast<int>(picture.Format),
         plane_count, rect_text, at_more ? "a pointer" : "no pointer", more_text, rest[0], rest[1], rest[2], rest[3],
         has_words ? ", their first words" : " cannot be read:", words[0], words[1], words[2], words[3], words[4], words[5],
         words[6], words[7]);
}

// The planes of one present laid as the Windows console's display lays them (ExCorvus, 2026-12-01: "it continuously
// folders them to the front of the screen"; "if the answer is correct, we still have to use the correct answer xP").
// As a Series S the program presents two planes at every present: plane 0 (1920 x 1080) and plane 1 (3840 x 2160, its
// menus and loading screens are seen there). Until 2026-12-01 13:50 the weave showed only plane 0: black. Then until
// 16:10 it laid plane 1 over plane 0, as the public descriptions below assume (none of them measured the order; in
// Microsoft's public sample a second plane is the copy for game recording); since then plane 1 lies at the bottom and
// plane 0 over it (ExCorvus: "we should make them be swapped from the get go").
// A plane record (0x48 bytes, the public D3D12XBOX_PRESENT_PLANE_PARAMETERS in its order): +0x00 token, +0x08 count of
// resources, +0x10 the resources, +0x18 a source rectangle in the plane's pixels (D3D12_RECT, or none: all of it),
// +0x20 a placement on the screen in parts of it (four floats left, top, right, bottom, or none: all of it), +0x28 a
// colour space, +0x2c a scale filter, +0x40 flags. The picture shown is as large as the largest plane; the pass lays its
// first entry over the whole of it opaque, each further entry over it with its own transparency, its colours taken as
// already multiplied by it (a display plane's; the plane's flags are written in the log, not used; a plane in the HDR
// colour space 12 is made the plain picture first, as the console's hardware makes it for recording). The
// way to blend them is the Windows console display's own, as public descriptions of this program started as a Series S tell
// (the projects VIctory and xcl, descriptions only, none of their code); ExCorvus: "all of these people basically
// applied microsoft's correct way to do it". A small drawing pass does it on the graphics device: a triangle
// over the screen, its shaders compiled by Windows' own compiler (d3dcompiler_47.dll); up to four planes.
namespace compose {

struct Plane {
    ID3D12Resource* surface = nullptr;  // the PC surface
    D3D12_RESOURCE_DESC desc{};
    float source[4] = {0, 0, 1, 1};      // left, top, right, bottom in parts of the plane
    float place[4] = {0, 0, 1, 1};       // left, top, right, bottom in parts of the screen
    int colour_space = 0;
    unsigned scale_filter = 0, flags = 0;
};

const char kShaders[] =
    "#define RS \"RootFlags(0), DescriptorTable(SRV(t0, numDescriptors=4), visibility=SHADER_VISIBILITY_PIXEL), "
    "RootConstants(num32BitConstants=40, b0, visibility=SHADER_VISIBILITY_PIXEL), StaticSampler(s0, "
    "filter=FILTER_MIN_MAG_MIP_LINEAR, addressU=TEXTURE_ADDRESS_CLAMP, addressV=TEXTURE_ADDRESS_CLAMP, "
    "visibility=SHADER_VISIBILITY_PIXEL)\"\n"
    "Texture2D<float4> planes[4] : register(t0);\n"
    "SamplerState linear_clamp : register(s0);\n"
    "cbuffer Planes : register(b0) { float4 source[4]; float4 place[4]; uint count; uint3 unused; uint4 space; };\n"
    // A plane in DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020 (12, HDR10): its values are light by the PQ curve (SMPTE
    // ST 2084) in the BT.2020 colours, up to 10000 nits. On the PC's screen it is laid as the plain picture: the light in
    // nits, BT.2020 to BT.709 colours (the public matrix), then brought into the plain range with 200 nits as the plain
    // white and the 1000 nits the display told the program as its brightest kept apart (an extended Reinhard curve),
    // then the 2.2 curve of colour space 0. A premultiplied plane is turned back first and multiplied again after.
    "float3 plain_of_hdr(float3 e) {\n"
    "    const float m1 = 0.1593017578125, m2 = 78.84375, c1 = 0.8359375, c2 = 18.8515625, c3 = 18.6875;\n"
    "    float3 p = pow(saturate(e), 1.0 / m2);\n"
    "    float3 nits = 10000.0 * pow(max(p - c1, 0) / (c2 - c3 * p), 1.0 / m1);\n"
    "    float3 c = float3(dot(float3(1.6605, -0.5876, -0.0728), nits), dot(float3(-0.1246, 1.1329, -0.0083), nits),\n"
    "                      dot(float3(-0.0182, -0.1006, 1.1187), nits));\n"
    "    float3 x = max(c, 0) / 200.0;\n"
    "    const float w = 1000.0 / 200.0;\n"
    "    float3 y = x * (1 + x / (w * w)) / (1 + x);\n"
    "    return pow(saturate(y), 1.0 / 2.2);\n"
    "}\n"
    "float4 as_plain(uint i, float4 c) {\n"
    "    if (space[i] != 12) return c;\n"
    "    if (c.a <= 0) return float4(0, 0, 0, c.a);\n"
    "    return float4(plain_of_hdr(c.rgb / c.a) * c.a, c.a);\n"
    "}\n"
    "struct Between { float4 position : SV_Position; float2 uv : TEXCOORD0; };\n"
    "[RootSignature(RS)]\n"
    "Between vs(uint id : SV_VertexID) {\n"
    "    Between o;\n"
    "    o.uv = float2((id << 1) & 2, id & 2);\n"
    "    o.position = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);\n"
    "    return o;\n"
    "}\n"
    "float4 at(uint i, float2 uv) {\n"
    "    float2 local = (uv - place[i].xy) / max(place[i].zw - place[i].xy, 1e-6);\n"
    "    if (any(local < 0) || any(local > 1)) return float4(0, 0, 0, 0);\n"
    "    float2 s = lerp(source[i].xy, source[i].zw, local);\n"
    "    if (i == 0) return planes[0].SampleLevel(linear_clamp, s, 0);\n"
    "    if (i == 1) return planes[1].SampleLevel(linear_clamp, s, 0);\n"
    "    if (i == 2) return planes[2].SampleLevel(linear_clamp, s, 0);\n"
    "    return planes[3].SampleLevel(linear_clamp, s, 0);\n"
    "}\n"
    "[RootSignature(RS)]\n"
    "float4 ps(Between v) : SV_Target {\n"
    "    float3 colour = at(0, v.uv).rgb;\n"
    "    if (space[0] == 12) colour = plain_of_hdr(colour);\n"
    "    for (uint i = 1; i < count; ++i) { float4 over = as_plain(i, at(i, v.uv)); colour = over.rgb + colour * (1 - over.a); }\n"
    "    return float4(colour, 1);\n"
    "}\n";

struct Composer {
    bool tried = false;
    ID3D12RootSignature* root = nullptr;
    ID3D12PipelineState* pipeline = nullptr;
    ID3D12DescriptorHeap* views = nullptr;   // four shader resource views, shader-visible
    ID3D12DescriptorHeap* targets = nullptr; // one render target view
    DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
};
Composer g_composer;

// Makes the pass for pictures of `format`; said once either way.
bool ready(ID3D12Device* device, DXGI_FORMAT format) {
    Composer& c = g_composer;
    if (c.tried) {
        return c.pipeline && c.format == format;
    }
    c.tried = true;
    c.format = format;
    using Compile = HRESULT(WINAPI*)(const void*, SIZE_T, const char*, const void*, void*, const char*, const char*, UINT,
                                     UINT, ID3DBlob**, ID3DBlob**);
    const HMODULE compiler = LoadLibraryExA("d3dcompiler_47.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    const auto compile = compiler ? reinterpret_cast<Compile>(GetProcAddress(compiler, "D3DCompile")) : nullptr;
    if (!compile) {
        logf("PresentX: Windows' shader compiler (d3dcompiler_47.dll) is not there - the planes cannot be laid\n");
        return false;
    }
    ID3DBlob *vs = nullptr, *ps = nullptr, *errors = nullptr;
    HRESULT hr = compile(kShaders, sizeof(kShaders) - 1, "whiwhi planes", nullptr, nullptr, "vs", "vs_5_0", 0, 0, &vs,
                         &errors);
    if (hr == 0) {
        if (errors) {
            errors->Release();
            errors = nullptr;
        }
        hr = compile(kShaders, sizeof(kShaders) - 1, "whiwhi planes", nullptr, nullptr, "ps", "ps_5_0", 0, 0, &ps,
                     &errors);
    }
    if (hr != 0 || !vs || !ps) {
        logf("PresentX: Windows' shader compiler refused the planes' pass (0x%lx): %s\n", static_cast<unsigned long>(hr),
             errors ? static_cast<const char*>(errors->GetBufferPointer()) : "no message");
        if (errors) errors->Release();
        if (vs) vs->Release();
        if (ps) ps->Release();
        return false;
    }
    hr = device->CreateRootSignature(0, ps->GetBufferPointer(), ps->GetBufferSize(), IID_PPV_ARGS(&c.root));
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pd{};
    pd.pRootSignature = c.root;
    pd.VS = {vs->GetBufferPointer(), vs->GetBufferSize()};
    pd.PS = {ps->GetBufferPointer(), ps->GetBufferSize()};
    pd.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    pd.SampleMask = UINT_MAX;
    pd.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    pd.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    pd.RasterizerState.DepthClipEnable = TRUE;
    pd.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    pd.NumRenderTargets = 1;
    pd.RTVFormats[0] = format;
    pd.SampleDesc.Count = 1;
    if (hr == 0) {
        hr = device->CreateGraphicsPipelineState(&pd, IID_PPV_ARGS(&c.pipeline));
    }
    if (hr == 0) {
        D3D12_DESCRIPTOR_HEAP_DESC hd{};
        hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        hd.NumDescriptors = 4;
        hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        hr = device->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&c.views));
    }
    if (hr == 0) {
        D3D12_DESCRIPTOR_HEAP_DESC hd{};
        hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        hd.NumDescriptors = 1;
        hr = device->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&c.targets));
    }
    vs->Release();
    ps->Release();
    if (hr != 0) {
        logf("PresentX: the graphics device made no pass for the planes (0x%lx) - they cannot be laid\n",
             static_cast<unsigned long>(hr));
        if (c.pipeline) {
            c.pipeline->Release();
            c.pipeline = nullptr;
        }
        return false;
    }
    logf("PresentX: the pass that lays the planes is made (Windows' shader compiler, format %u)\n",
         static_cast<unsigned>(format));
    return true;
}

// Records the planes laid into `back` on `list`.
void record(ID3D12Device* device, ID3D12GraphicsCommandList* list, ID3D12Resource* back, const Plane* planes,
            unsigned count, unsigned long long width, unsigned height) {
    Composer& c = g_composer;
    const UINT step = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    D3D12_CPU_DESCRIPTOR_HANDLE at = c.views->GetCPUDescriptorHandleForHeapStart();
    std::vector<D3D12_RESOURCE_BARRIER> into, back_again;
    for (unsigned i = 0; i < 4; ++i) {
        const Plane& p = planes[i < count ? i : 0];
        D3D12_SHADER_RESOURCE_VIEW_DESC v{};
        v.Format = p.desc.Format;
        v.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        v.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        v.Texture2D.MipLevels = 1;
        device->CreateShaderResourceView(p.surface, &v, at);
        at.ptr += step;
    }
    for (unsigned i = 0; i < count; ++i) {
        D3D12_RESOURCE_BARRIER b{};
        b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        b.Transition.pResource = planes[i].surface;
        b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        b.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
        b.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
        into.push_back(b);
        std::swap(b.Transition.StateBefore, b.Transition.StateAfter);
        back_again.push_back(b);
    }
    D3D12_RESOURCE_BARRIER b{};
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource = back;
    b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    b.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
    b.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
    into.push_back(b);
    std::swap(b.Transition.StateBefore, b.Transition.StateAfter);
    back_again.push_back(b);
    list->ResourceBarrier(static_cast<UINT>(into.size()), into.data());
    const D3D12_CPU_DESCRIPTOR_HANDLE target = c.targets->GetCPUDescriptorHandleForHeapStart();
    device->CreateRenderTargetView(back, nullptr, target);
    list->OMSetRenderTargets(1, &target, FALSE, nullptr);
    const D3D12_VIEWPORT view{0, 0, static_cast<float>(width), static_cast<float>(height), 0, 1};
    const D3D12_RECT cut{0, 0, static_cast<LONG>(width), static_cast<LONG>(height)};
    list->RSSetViewports(1, &view);
    list->RSSetScissorRects(1, &cut);
    list->SetGraphicsRootSignature(c.root);
    ID3D12DescriptorHeap* heaps[1] = {c.views};
    list->SetDescriptorHeaps(1, heaps);
    list->SetGraphicsRootDescriptorTable(0, c.views->GetGPUDescriptorHandleForHeapStart());
    float constants[40] = {};
    for (unsigned i = 0; i < 4; ++i) {
        const Plane& p = planes[i < count ? i : 0];
        std::memcpy(constants + i * 4, p.source, sizeof(p.source));
        std::memcpy(constants + 16 + i * 4, p.place, sizeof(p.place));
        const unsigned space = static_cast<unsigned>(p.colour_space);
        std::memcpy(constants + 36 + i, &space, sizeof(space));
    }
    const unsigned n = count;
    std::memcpy(constants + 32, &n, sizeof(n));
    list->SetGraphicsRoot32BitConstants(1, 40, constants, 0);
    list->SetPipelineState(c.pipeline);
    list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    list->DrawInstanced(3, 1, 0, 0);
    list->ResourceBarrier(static_cast<UINT>(back_again.size()), back_again.data());
}

}  // namespace compose

HRESULT __stdcall w_presentx(Wrap* self, unsigned int plane_count, const unsigned char* planes,
                             const void* parameters) {
    rhythm::note_present();
    static std::atomic<int> refused{0}, more_planes{0};
    const unsigned long long kPlaneBytes = 0x48;
    void* surface = nullptr;
    unsigned long long token = 0;
    bool ok = plane_count >= 1 && plane_count <= 8 && can_read(planes, plane_count * kPlaneBytes);
    if (ok) {
        std::memcpy(&token, planes, 8);
        unsigned int surfaces = 0;
        void* const* list = nullptr;
        std::memcpy(&surfaces, planes + 0x08, 4);
        std::memcpy(&list, planes + 0x10, 8);
        ok = surfaces == 1 && can_read(list, sizeof(void*));
        if (ok) {
            surface = list[0];
            ok = kind_of(surface) == kResource;
        }
    }
    if (!ok) {
        if (few(refused, 6)) {
            logf("PresentX: (planes %u at %p, parameters %p) is not the call that was measured, or names no surface "
                 "of this library - not shown, answered not implemented (returns to %p)\n",
                 plane_count, static_cast<const void*>(planes), parameters, _ReturnAddress());
        }
        return 0x80004001L;
    }
    auto* source = static_cast<ID3D12Resource*>(static_cast<Wrap*>(surface)->pc);
    const D3D12_RESOURCE_DESC desc = source->GetDesc();
    if (desc.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || desc.SampleDesc.Count != 1) {
        if (few(refused, 6)) {
            logf("PresentX: the surface named is not a plain two-dimensional texture - not shown\n");
        }
        return 0x80004001L;
    }
    // More than one plane: each read (compose), the picture shown as large as the largest plane.
    compose::Plane laid[4];
    unsigned laid_count = 0;
    D3D12_RESOURCE_DESC shown_desc = desc;
    if (plane_count > 1) {
        for (unsigned i = 0; i < plane_count && laid_count < 4; ++i) {
            const unsigned char* record = planes + i * kPlaneBytes;
            unsigned int count = 0;
            void* const* resources = nullptr;
            std::memcpy(&count, record + 0x08, 4);
            std::memcpy(&resources, record + 0x10, 8);
            if (count < 1 || !can_read(resources, sizeof(void*)) || kind_of(resources[0]) != kResource) {
                if (few(more_planes, 4)) {
                    logf("PresentX: plane %u names no surface of this library - left out\n", i);
                }
                continue;
            }
            compose::Plane& p = laid[laid_count];
            p.surface = static_cast<ID3D12Resource*>(static_cast<Wrap*>(resources[0])->pc);
            p.desc = p.surface->GetDesc();
            if (p.desc.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || p.desc.SampleDesc.Count != 1) {
                if (few(more_planes, 4)) {
                    logf("PresentX: plane %u is not a plain two-dimensional texture - left out\n", i);
                }
                continue;
            }
            const D3D12_RECT* source_rect = nullptr;
            const float* placement = nullptr;
            std::memcpy(&source_rect, record + 0x18, 8);
            std::memcpy(&placement, record + 0x20, 8);
            if (source_rect && can_read(source_rect, sizeof(D3D12_RECT)) && source_rect->right > source_rect->left &&
                source_rect->bottom > source_rect->top) {
                const float w = static_cast<float>(p.desc.Width), h = static_cast<float>(p.desc.Height);
                p.source[0] = source_rect->left / w;
                p.source[1] = source_rect->top / h;
                p.source[2] = source_rect->right / w;
                p.source[3] = source_rect->bottom / h;
            }
            // The placement's form is not confirmed (four floats in parts of the screen is the reading): used only
            // when it reads as such, else the plane covers the whole picture; its raw words are in the log.
            if (placement && can_read(placement, 4 * sizeof(float))) {
                float f[4];
                std::memcpy(f, placement, sizeof(f));
                const bool parts = f[0] >= 0 && f[1] >= 0 && f[2] <= 1 && f[3] <= 1 && f[2] > f[0] && f[3] > f[1];
                if (parts) {
                    std::memcpy(p.place, f, sizeof(p.place));
                }
                static std::atomic<int> raw{0};
                if (few(raw, 4)) {
                    unsigned words[4];
                    std::memcpy(words, placement, sizeof(words));
                    logf("PresentX: plane %u's placement words 0x%x 0x%x 0x%x 0x%x - %s\n", i, words[0], words[1],
                         words[2], words[3],
                         parts ? "read as parts of the screen" : "not parts of the screen; the plane covers it all");
                }
            }
            std::memcpy(&p.colour_space, record + 0x28, 4);
            std::memcpy(&p.scale_filter, record + 0x2c, 4);
            std::memcpy(&p.flags, record + 0x40, 4);
            if (p.desc.Width * p.desc.Height > shown_desc.Width * shown_desc.Height) {
                shown_desc = p.desc;
            }
            ++laid_count;
        }
        static std::atomic<int> told{0};
        if (told.fetch_add(1) < 2) {
            for (unsigned i = 0; i < laid_count; ++i) {
                const compose::Plane& p = laid[i];
                logf("PresentX: plane %u of %u: %llu x %u, format %u; source %.3f,%.3f to %.3f,%.3f of it; placed at "
                     "%.3f,%.3f to %.3f,%.3f of the screen; colour space %d, scale filter %u, flags 0x%x\n",
                     i, plane_count, static_cast<unsigned long long>(p.desc.Width), p.desc.Height,
                     static_cast<unsigned>(p.desc.Format), p.source[0], p.source[1], p.source[2], p.source[3],
                     p.place[0], p.place[1], p.place[2], p.place[3], p.colour_space, p.scale_filter, p.flags);
            }
            logf("PresentX: %u planes laid into a picture of %llu x %u: the last at the bottom, plane 0 over it\n",
                 laid_count, static_cast<unsigned long long>(shown_desc.Width), shown_desc.Height);
        }
        // The order (ExCorvus, 2026-12-01, the intro empty: "the order iss off, and it gets 'projected' behind the screen
        // it is supposed to be shown in"; "we should make them be swapped from the get go"): the last plane lies at the
        // bottom and plane 0 is laid over it, with its own transparency. The pass lays its first entry opaque and each
        // further one over it, so the planes are handed to it from the last to plane 0.
        std::reverse(laid, laid + laid_count);
        shown_desc.Format = desc.Format;
    }
    if (measuring()) {
        note_present_fields(planes, plane_count, parameters, desc);
    }
    look::present(static_cast<const Wrap*>(surface));

    Presenter& p = g_presenter;
    std::lock_guard<std::mutex> guard(p.lock);
    if (p.given_up) {
        return 0x80004001L;
    }
    if (!p.chain && !presenter_start(p, self, shown_desc)) {
        p.given_up = true;
        return 0x80004001L;
    }
    // A plane of another size than the swap chain's picture (one plane after presents of two, or the other way) is
    // laid through the same pass, scaled to the picture; a plain copy only where the sizes agree.
    const bool same = desc.Width == p.width && desc.Height == p.height && desc.Format == p.format;
    if (laid_count == 0) {
        laid[0].surface = source;
        laid[0].desc = desc;
        std::memcpy(&laid[0].colour_space, planes + 0x28, 4);
        laid_count = 1;
    }
    // A plane in the HDR colour space (12; the display answers HDR on, xgameruntime.cpp) is always laid through the
    // pass, which makes the plain picture of it; so is a plane of another format than the swap chain's.
    bool hdr = false;
    for (unsigned i = 0; i < laid_count; ++i) {
        hdr = hdr || laid[i].colour_space == 12;
    }
    if (hdr) {
        static std::atomic<bool> said{false};
        if (!said.exchange(true)) {
            logf("PresentX: %.1f s: the first plane in the HDR colour space (12, PQ in BT.2020) - laid onto the PC's "
                 "screen as the plain picture\n",
                 flow::run_seconds());
        }
    }
    const bool laying = (laid_count > 1 || !same || hdr) &&
                        compose::ready(static_cast<ID3D12Device*>(g_device->pc), p.format);
    if (!laying && !same) {
        if (few(refused, 6)) {
            logf("PresentX: a picture of %llu x %u, format %u, where the swap chain was made for %llu x %u, format "
                 "%u - not shown\n",
                 desc.Width, desc.Height, static_cast<unsigned>(desc.Format), p.width, p.height,
                 static_cast<unsigned>(p.format));
        }
        return 0x80004001L;
    }

    // The copy before this one has to be done before its allocator is used again.
    if (p.copies && p.fence->GetCompletedValue() < p.copies) {
        if (p.fence->SetEventOnCompletion(p.copies, p.reached) == 0) {
            WaitForSingleObject(p.reached, 2000);
        }
        if (p.fence->GetCompletedValue() < p.copies) {
            if (few(refused, 6)) {
                logf("PresentX: the copy of the frame before has not finished after two seconds - this frame is "
                     "not shown\n");
            }
            return 0x80004001L;
        }
    }
    ID3D12Resource* back = nullptr;
    HRESULT hr = p.chain->GetImage(p.chain->GetImageIndex(), IID_PPV_ARGS(&back));
    if (hr == 0) {
        hr = p.allocator->Reset();
    }
    if (hr == 0) {
        hr = p.list->Reset(p.allocator, nullptr);
    }
    if (hr != 0 || !back) {
        if (back) {
            back->Release();
        }
        if (few(refused, 6)) {
            logf("PresentX: no buffer to copy into (0x%lx) - not shown\n", static_cast<unsigned long>(hr));
        }
        return hr ? hr : 0x80004005L;
    }
    if (laying) {
        compose::record(static_cast<ID3D12Device*>(g_device->pc), p.list, back, laid, laid_count, p.width, p.height);
    } else {
        // One plane (or the pass could not be made, which is said once): plane 0 as it is.
        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = back;
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
        p.list->ResourceBarrier(1, &barrier);
        p.list->CopyResource(back, source);
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
        p.list->ResourceBarrier(1, &barrier);
    }
    // Measuring run only: the pictures whose values are counted are also copied, in the same list, into a buffer
    // the CPU can read (the picture lies in the graphics library's memory, FINDINGS 2026-11-27), and counted there
    // once the copy has finished.
    ID3D12Resource* read_back = nullptr;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};
    const unsigned long long next_shown = p.shown + 1;
    if (measuring() && (next_shown <= 3 || (next_shown & (next_shown - 1)) == 0)) {
        ID3D12Device* device = nullptr;
        if (source->GetDevice(IID_PPV_ARGS(&device)) == 0 && device) {
            unsigned long long total = 0;
            device->GetCopyableFootprints(&desc, 0, 1, 0, &footprint, nullptr, nullptr, &total);
            D3D12_HEAP_PROPERTIES heap{};
            heap.Type = D3D12_HEAP_TYPE_READBACK;
            D3D12_RESOURCE_DESC buffer{};
            buffer.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
            buffer.Width = total;
            buffer.Height = 1;
            buffer.DepthOrArraySize = 1;
            buffer.MipLevels = 1;
            buffer.SampleDesc.Count = 1;
            buffer.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
            if (total && device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &buffer,
                                                         D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                                         IID_PPV_ARGS(&read_back)) == 0) {
                D3D12_TEXTURE_COPY_LOCATION to{};
                to.pResource = read_back;
                to.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
                to.PlacedFootprint = footprint;
                D3D12_TEXTURE_COPY_LOCATION from{};
                from.pResource = source;
                from.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
                from.SubresourceIndex = 0;
                p.list->CopyTextureRegion(&to, 0, 0, 0, &from, nullptr);
            }
            device->Release();
        }
    }
    hr = p.list->Close();
    back->Release();
    if (hr != 0) {
        if (few(refused, 6)) {
            logf("PresentX: the copy could not be recorded (0x%lx) - not shown\n", static_cast<unsigned long>(hr));
        }
        if (read_back) {
            read_back->Release();
        }
        return hr;
    }
    auto* queue = static_cast<ID3D12CommandQueue*>(self->pc);
    ID3D12CommandList* const lists[1] = {p.list};
    queue->ExecuteCommandLists(1, lists);
    queue->Signal(p.fence, ++p.copies);
    // Shown at the screen's next refresh, as Windows shows a picture on the screen's beat (sync interval 1; with 0 the
    // PC library shows it at once, between two refreshes). The Windows console's screen shows a presented plane at its
    // next refresh.
    const DXGI_PRESENT_PARAMETERS none{};
    hr = p.chain->Present(1, 0, &none);
    if (hr == 0) {
        ++p.shown;
        LARGE_INTEGER presented{};
        QueryPerformanceCounter(&presented);
        if (!p.chain1_asked) {
            p.chain1_asked = true;
            void* second = nullptr;
            if (p.chain->QueryInterface(kVkSwapChain1Id, &second) == 0 && second) {
                p.chain1 = static_cast<VkSwapChain1Interface*>(second);
                g_shown_report.store(p.chain1, std::memory_order_release);
            }
            logf("PresentX: the swap chain %s its frame statistics (when a present was shown)\n",
                 p.chain1 ? "reports" : "does not report");
        }
        unsigned long long present_count = 0;
        if (p.chain1) {
            p.chain1->GetLastPresentCount(&present_count);
            VkFrameStatistics shown{};
            p.chain1->GetFrameStatistics(&shown);
            note_frame_shown(shown.present_count, shown.present_qpc_time);
        }
        note_frame_presented(token, present_count, static_cast<unsigned long long>(presented.QuadPart));
        if (read_back) {
            if (p.fence->GetCompletedValue() < p.copies && p.fence->SetEventOnCompletion(p.copies, p.reached) == 0) {
                WaitForSingleObject(p.reached, 2000);
            }
            void* mapped = nullptr;
            const D3D12_RANGE whole{0, static_cast<SIZE_T>(footprint.Offset + footprint.Footprint.RowPitch *
                                                           static_cast<unsigned long long>(desc.Height))};
            if (p.fence->GetCompletedValue() >= p.copies && read_back->Map(0, &whole, &mapped) == 0 && mapped) {
                log_picture_numbers(static_cast<Wrap*>(surface), desc, token, p.shown, p.window,
                                    static_cast<const unsigned char*>(mapped) + footprint.Offset,
                                    footprint.Footprint.RowPitch);
                const D3D12_RANGE nothing{0, 0};
                read_back->Unmap(0, &nothing);
            } else {
                logf("[picture] present %llu: the copy to read it back did not finish or could not be read\n",
                     p.shown);
            }
        } else if (p.shown <= 3 || (p.shown & (p.shown - 1)) == 0) {
            log_picture_numbers(static_cast<Wrap*>(surface), desc, token, p.shown, p.window);
        }
    }
    if (read_back) {
        read_back->Release();
    }
    if (hr != 0 || (p.shown & (p.shown - 1)) == 0) {
        logf("PresentX: frame token %llu - the image's surface (%llu x %u) copied and presented to the window when "
             "the program presented it, 0x%lx; %llu frame(s) presented so far; the window is %s (its thread %lu, "
             "this thread %lu)\n",
             token, desc.Width, desc.Height, static_cast<unsigned long>(hr), p.shown,
             IsWindowVisible(p.window) ? "visible" : "still hidden", GetWindowThreadProcessId(p.window, nullptr),
             GetCurrentThreadId());
    }
    attached::note(p.shown, p.window, p.fence);
    return hr;
}

// The PC library the device comes from: a vkd3d-built d3d12.dll beside the weave (D3D12 on Vulkan, so the
// program's own memory can be imported into the GPU zero-copy), else the system's native d3d12.dll. The device
// and the functions of the same library that the program's own libraries import (the root signature serializer
// and reader) come from this one library, so a description reaches the device the way it was given.
HMODULE pc_d3d12() {
    static const HMODULE module = [] {
        HMODULE d3d12 = nullptr;
        char self[MAX_PATH * 2] = {};
        if (GetModuleFileNameA(nullptr, self, sizeof(self)) > 0) {
            std::string dir = self;
            const std::size_t slash = dir.find_last_of("\\/");
            if (slash != std::string::npos) {
                dir.resize(slash + 1);
            }
            const std::string vk = dir + "d3d12_vk.dll";
            // vkd3d's own pipeline cache (ExCorvus, 2026-11-28, AGENTS.md rule 5: on the PC, not committed) is kept
            // in %LOCALAPPDATA%\whiwhi\vkd3d-cache, so that what the PC device built in an earlier run is there
            // before the program asks again (measured 2026-11-28: building inside the PC device is the larger part
            // of the time the program goes without a progress report). A path the user set themselves is kept.
            if (GetEnvironmentVariableA("VKD3D_SHADER_CACHE_PATH", nullptr, 0) == 0) {
                char base[MAX_PATH] = {};
                const DWORD n = GetEnvironmentVariableA("LOCALAPPDATA", base, sizeof(base));
                if (n > 0 && n < sizeof(base)) {
                    std::string cache = std::string(base) + "\\whiwhi";
                    CreateDirectoryA(cache.c_str(), nullptr);
                    cache += "\\vkd3d-cache";
                    CreateDirectoryA(cache.c_str(), nullptr);
                    SetEnvironmentVariableA("VKD3D_SHADER_CACHE_PATH", cache.c_str());
                    logf("vkd3d's pipeline cache: %s\n", cache.c_str());
                } else {
                    SetEnvironmentVariableA("VKD3D_SHADER_CACHE_PATH", "0");
                    logf("vkd3d's pipeline cache: no place for it (LOCALAPPDATA not readable) - turned off\n");
                }
            }
            // vkd3d's heap robustness (on by default on the descriptor heap path) keeps a block of its own in front
            // of the slots of the heap shaders see; the program reads its slots directly by place and its heaps start
            // at the address the memory library gave (measured 2026-11-28, runs 17:37 and 17:40). Off, unless the
            // user set VKD3D_CONFIG themselves.
            // "fault" (ExCorvus, 2026-12-02: "do it"): after a lost device vkd3d asks the driver what failed
            // (VK_KHR_device_fault: the kind of failure, the card's address, the driver's own words) and writes it;
            // the device lost at the port start of 2026-12-02 01:41 came with no word of where. Only a report.
            if (GetEnvironmentVariableA("VKD3D_CONFIG", nullptr, 0) == 0) {
                SetEnvironmentVariableA("VKD3D_CONFIG", "no_default_heap_robustness,fault");
                logf("vkd3d's configuration: no_default_heap_robustness (the slots of a heap start at its memory), fault "
                     "(the driver's own report after a lost device)\n");
            }
            // Every shader vkd3d hands to the driver, written as the SPIR-V it made, to be checked afterwards by Vulkan's
            // validator outside the program (ExCorvus, 2026-12-02: "i feel like the reason the driver dies is because we
            // throw the shader at it in raw bytes, when it should be llvm.copysign.f32'ed"; "set it up, maybe we have to
            // make a bigger copysign door"). On 2026-11-27 the driver failed on a shader with a value the translator never
            // wrote. Khronos' validation layer cannot run in this process (it stopped in the installation's own C++
            // runtime, port starts of 2026-12-02 02:09 to 02:12), so vkd3d's own dump is used: only while the switch file
            // %LOCALAPPDATA%\whiwhi\shader-check exists (debugging, taken away afterwards), into
            // %LOCALAPPDATA%\whiwhi\shader-check-files\<process>. Only vkd3d's SPIR-V is written: the program's own
            // shaders in their own form only with VKD3D_SHADER_DUMP_INPUT, which the weave never sets (vkd3d-xbox
            // 62f6a5b3; safety rule 7). The files stay on this PC and never go into the repository.
            {
                char base[MAX_PATH] = {};
                const DWORD n = GetEnvironmentVariableA("LOCALAPPDATA", base, MAX_PATH);
                const std::string root = n && n < MAX_PATH ? std::string(base) + "\\whiwhi" : std::string();
                if (!root.empty() && GetFileAttributesA((root + "\\shader-check").c_str()) != INVALID_FILE_ATTRIBUTES &&
                    GetEnvironmentVariableA("VKD3D_SHADER_DUMP_PATH", nullptr, 0) == 0) {
                    const std::string folder = root + "\\shader-check-files";
                    CreateDirectoryA(folder.c_str(), nullptr);
                    const std::string mine = folder + "\\" + std::to_string(GetCurrentProcessId());
                    CreateDirectoryA(mine.c_str(), nullptr);
                    SetEnvironmentVariableA("VKD3D_SHADER_DUMP_INPUT", nullptr);
                    SetEnvironmentVariableA("VKD3D_SHADER_DUMP_PATH", mine.c_str());
                    logf("[shader check] vkd3d writes the SPIR-V of every shader it hands to the driver into %s (the "
                         "switch file %s\\shader-check is there); checked afterwards outside the program\n",
                         mine.c_str(), root.c_str());
                }
            }            d3d12 = LoadLibraryExA(vk.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
            if (d3d12) {
                logf("using the vkd3d-built d3d12.dll at %s (D3D12 on Vulkan)\n", vk.c_str());
            }
        }
        if (!d3d12) {
            d3d12 = LoadLibraryA("d3d12.dll");
        }
        return d3d12;
    }();
    return module;
}

} // namespace

extern "C" {

long __stdcall D3D12XboxCreateDevice(IUnknown* adapter, const void* parameters, const GUID* riid, void** device) {
    program_image::note(_ReturnAddress());
    if (parameters) {
        const auto* d = static_cast<const unsigned long*>(parameters);
        logf("D3D12XboxCreateDevice: adapter 0x%llx, parameters block dwords 0x%lx 0x%lx 0x%lx 0x%lx, riid "
             "{%08lx-%04x-%04x}\n",
             static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(adapter)), d[0], d[1], d[2], d[3],
             riid ? riid->Data1 : 0u, riid ? riid->Data2 : 0u, riid ? riid->Data3 : 0u);
    }
    if (!device) {
        return 0x80004003L;
    }
    *device = nullptr;
    const HMODULE d3d12 = pc_d3d12();
    if (!d3d12) {
        logf("d3d12.dll could not be loaded\n");
        return 0x80004005L;
    }
    const auto create = reinterpret_cast<HRESULT(__stdcall*)(IUnknown*, D3D_FEATURE_LEVEL, const GUID*, void**)>(
        GetProcAddress(d3d12, "D3D12CreateDevice"));
    if (!create) {
        logf("d3d12.dll has no D3D12CreateDevice\n");
        return 0x80004005L;
    }
    ID3D12Device* pc = nullptr;
    HRESULT hr = create(adapter, D3D_FEATURE_LEVEL_12_1, &__uuidof(ID3D12Device), reinterpret_cast<void**>(&pc));
    if (hr != 0) {
        hr = create(adapter, D3D_FEATURE_LEVEL_11_0, &__uuidof(ID3D12Device), reinterpret_cast<void**>(&pc));
    }
    if (hr != 0 || !pc) {
        logf("D3D12CreateDevice failed 0x%lx\n", static_cast<unsigned long>(hr));
        return hr ? static_cast<long>(hr) : 0x80004005L;
    }
    heap_memory::attach(pc);
    // Creating methods, by their public D3D12 slot: (slot, position of the identifier, position of the place for
    // the result, kind of object).
    g_device = wrap_object(
        pc, kDevice, "device", 43,
        {{8, reinterpret_cast<void*>(&create_thunk<8, 2, 3, kQueue>)},
         {9, reinterpret_cast<void*>(&create_thunk<9, 2, 3, kAllocator>)},
         {10, reinterpret_cast<void*>(&w_device_pipeline)},
         {11, reinterpret_cast<void*>(&w_device_pipeline)},
         {12, reinterpret_cast<void*>(&create_thunk<12, 5, 6, kList>)},
         {14, reinterpret_cast<void*>(&w_device_slot14)},
         {16, reinterpret_cast<void*>(&w_device_slot16)},
         {17, reinterpret_cast<void*>(&w_device_slot17)},  // constant buffer view (description, handle)
         {18, reinterpret_cast<void*>(&cpu_handle_thunk<18, 3, 0>)},  // shader resource view (resource, description, handle)
         {19, reinterpret_cast<void*>(&cpu_handle_thunk<19, 4, 0>)},  // unordered access view (resource, counter, description, handle)
         {20, reinterpret_cast<void*>(&cpu_handle_thunk<20, 3, 0>)},  // render target view
         {21, reinterpret_cast<void*>(&cpu_handle_thunk<21, 3, 0>)},  // depth stencil view
         {22, reinterpret_cast<void*>(&cpu_handle_thunk<22, 2, 0>)},  // sampler (description, handle)
         {23, reinterpret_cast<void*>(&w_device_copy_descriptors)},
         {24, reinterpret_cast<void*>(&cpu_handle_thunk<24, 2, 3>)},  // copy (count, to, from, type)
         {25, reinterpret_cast<void*>(&w_device_allocation_info)},
         {61, reinterpret_cast<void*>(&w_device_slot61)},  // the console's sampler (description, destination)
         {62, reinterpret_cast<void*>(&w_device_slot62)},  // compute pipeline (description, 0, 0, identifier, out)
         {67, reinterpret_cast<void*>(&first_way::slot67_not_yet)},  // compute pipeline from finished code
         {70, reinterpret_cast<void*>(&w_device_slot70)},  // a shader view of the image's own memory
         {108, reinterpret_cast<void*>(&w_device_allocation_info2)},
         {26, reinterpret_cast<void*>(&struct_return_thunk<26, 20>)},  // GetCustomHeapProperties
         {27, reinterpret_cast<void*>(&create_thunk<27, 6, 7, kResource>)},  // committed resource
         {28, reinterpret_cast<void*>(&create_thunk<28, 2, 3, kMemoryHeap>)},
         {29, reinterpret_cast<void*>(&create_thunk<29, 6, 7, kResource>)},  // placed resource
         {30, reinterpret_cast<void*>(&create_thunk<30, 4, 5, kResource>)},  // reserved resource
         {36, reinterpret_cast<void*>(&create_thunk<36, 3, 4, kFence>)},
         {39, reinterpret_cast<void*>(&create_thunk<39, 2, 3, kQueryHeap>)},
         {41, reinterpret_cast<void*>(&w_device_slot41)},
         {43, reinterpret_cast<void*>(&struct_return_thunk<43, 8>)},  // GetAdapterLuid
         {48, reinterpret_cast<void*>(&w_device_slot48)},
         {49, reinterpret_cast<void*>(&w_device_driver_hint)},  // a driver hint (hint, value)
         {86, reinterpret_cast<void*>(&w_device_stream_pipeline)},
         {73, reinterpret_cast<void*>(&w_device_slot73)},
         {74, reinterpret_cast<void*>(&w_device_slot74)},
         {76, reinterpret_cast<void*>(&w_device_slot76)},  // committed resource (the public CreateCommittedResource's order)
         {127, reinterpret_cast<void*>(&w_device_slot127)},
         {133, reinterpret_cast<void*>(&w_device_slot133)},
         {78, reinterpret_cast<void*>(&w_set_frame_interval)},
         {79, reinterpret_cast<void*>(&w_schedule_frame_event)},
         {80, reinterpret_cast<void*>(&w_wait_frame_event)},
         {81, reinterpret_cast<void*>(&w_device_slot81)}});
    if (first_way::on()) {
        g_device->vt[55] = reinterpret_cast<void*>(&first_way::slot55);
        g_device->vt[57] = reinterpret_cast<void*>(&first_way::slot57);
        g_device->vt[67] = reinterpret_cast<void*>(&first_way::slot67);
        logf("[first way] WHIWHI_FIRST_WAY=1, a trial: device slots 57, 67 and 55 are accepted in this run - the "
             "finished code is kept unchanged, nothing is translated, and draws with it are held and counted\n");
    }
    *device = g_device;
    logf("D3D12XboxCreateDevice: PC device created, wrapper returned\n");
    return 0;
}

long __stdcall D3D12ConfigureVirtualMemoryX(void* parameters) {
    if (parameters) {
        const auto* d = static_cast<const unsigned long*>(parameters);
        logf("D3D12ConfigureVirtualMemoryX: block dwords 0x%lx 0x%lx (on a PC the driver manages virtual memory; "
             "answered success)\n",
             d[0], d[1]);
    }
    return 0;
}

long __stdcall whiwhi_d3d12_apply_page_mappings(unsigned int batch_count, const WhiwhiPageBatch* batches,
                                                unsigned long long pool_pages) {
    return apply_page_mappings(batch_count, batches, pool_pages);
}

int __stdcall whiwhi_d3d12_view_page(unsigned long long address, unsigned int* pool_page) {
    AcquireSRWLockShared(&g_view_pages_lock);
    const auto found = g_view_pages.find(address >> 16);
    const bool shown = found != g_view_pages.end();
    if (shown && pool_page) {
        *pool_page = found->second;
    }
    ReleaseSRWLockShared(&g_view_pages_lock);
    return shown ? 1 : 0;
}

unsigned long long __stdcall whiwhi_d3d12_view_pages_shown(void) {
    AcquireSRWLockShared(&g_view_pages_lock);
    const unsigned long long shown = g_view_pages.size();
    ReleaseSRWLockShared(&g_view_pages_lock);
    return shown;
}

// A measurement at the end of a run, numbers only: the memory the image holds through the memory library, grouped
// by what it asked for - the kind of request, its type, its protection with the graphics bits above the low byte,
// and its attributes. It shows which memory the image means for the graphics side.
void log_memory_kinds() {
    using Regions = unsigned long long (*)(WhiwhiXmemRegion*, unsigned long long);
    const auto regions = reinterpret_cast<Regions>(xmem_function("whiwhi_xmem_regions"));
    if (!regions) {
        return;
    }
    std::vector<WhiwhiXmemRegion> list(static_cast<std::size_t>(regions(nullptr, 0)) + 256);
    const unsigned long long count = regions(list.data(), list.size());
    list.resize(static_cast<std::size_t>(std::min<unsigned long long>(count, list.size())));
    struct Total {
        unsigned long long regions = 0, bytes = 0, mapped_pages = 0;
    };
    std::map<std::tuple<unsigned long, unsigned long, unsigned long, unsigned long long>, Total> kinds;
    for (const WhiwhiXmemRegion& r : list) {
        Total& t = kinds[std::make_tuple(r.kind, r.type, r.protect, r.attributes)];
        ++t.regions;
        t.bytes += r.bytes;
        t.mapped_pages += r.mapped_pages;
    }
    for (const auto& item : kinds) {
        logf("memory the image holds: kind %lu, type 0x%lx, protect 0x%lx (graphics bits 0x%lx), attributes 0x%llx: "
             "%llu regions, %llu bytes, %llu pages mapped\n",
             std::get<0>(item.first), std::get<1>(item.first), std::get<2>(item.first),
             std::get<2>(item.first) & ~0xFFul, std::get<3>(item.first), item.second.regions, item.second.bytes,
             item.second.mapped_pages);
    }
}

void __stdcall whiwhi_d3d12_report_last_frames(void) {
    report_last_frames();
}

unsigned long long __stdcall whiwhi_d3d12_report_image_writes(void) {
    log_memory_kinds();
    log_pipeline_refusals();
    log_ray_census();
    write_shader_check();
    write_wants();
    // Per kind of object: which offsets of the image's area are not zero in at least one live object.
    std::map<std::string, std::pair<std::size_t, std::vector<bool>>> by_kind;
    AcquireSRWLockShared(&g_wraps_lock);
    for (const void* entry : g_wraps) {
        const Wrap* w = static_cast<const Wrap*>(entry);
        auto& item = by_kind[w->kind];
        ++item.first;
        if (item.second.empty()) {
            item.second.assign(kImageAreaEnd, false);
        }
        for (std::size_t offset = sizeof(void*); offset < kImageAreaEnd; ++offset) {
            if (*w->at(offset) != 0 && !(w->kind_id == kDevice && offset == kDeviceCopiesDescriptors)) {
                item.second[offset] = true;
            }
        }
    }
    ReleaseSRWLockShared(&g_wraps_lock);
    unsigned long long written = 0;
    for (const auto& item : by_kind) {
        std::string ranges;
        for (std::size_t offset = sizeof(void*); offset < kImageAreaEnd;) {
            if (!item.second.second[offset]) {
                ++offset;
                continue;
            }
            std::size_t end = offset;
            while (end < kImageAreaEnd && item.second.second[end]) {
                ++end;
            }
            written += end - offset;
            char text[48];
            std::snprintf(text, sizeof(text), " +0x%zx..+0x%zx", offset, end - 1);
            if (ranges.size() < 600) {
                ranges += text;
            }
            offset = end;
        }
        if (!ranges.empty()) {
            logf("%s (%zu live): the image has written into its objects at%s\n", item.first.c_str(), item.second.first,
                 ranges.c_str());
        }
    }
    if (written == 0) {
        logf("the image has written nothing into the objects it was given\n");
    }
    logf("render-target and depth views in the image's heap memory: %llu filled, %llu empty\n",
         g_image_heap_views_filled.load(), g_image_heap_views_empty.load());
    return written;
}

int __stdcall whiwhi_d3d12_object_layout(unsigned long long* image_area_end, unsigned long long* list_position,
                                         unsigned long long* list_end, unsigned long long* device_copy_byte) {
    if (image_area_end) *image_area_end = kImageAreaEnd;
    if (list_position) *list_position = kListWritePosition;
    if (list_end) *list_end = kListWriteEnd;
    if (device_copy_byte) *device_copy_byte = kDeviceCopiesDescriptors;
    return 1;
}

} // extern "C"

// Exported under the PC's own plain name: the program's import resolves to this definition, which forwards to the
// one in the library the device comes from (pc_d3d12). Measured 2026-11-26: the installation's XboxBvhBuilder.dll
// describes its root signature with flags 0x3000000, two bits the PC's list does not have; Windows' own
// d3d12.dll refuses them, vkd3d-proton's serializer writes them as given and its device creates the root signature.
extern "C" __declspec(dllexport) long __stdcall D3D12SerializeVersionedRootSignature(const void* desc, void** blob,
                                                                                    void** error_blob) {
    static const auto fn = reinterpret_cast<long(__stdcall*)(const void*, void**, void**)>(
        GetProcAddress(pc_d3d12(), "D3D12SerializeVersionedRootSignature"));
    if (!fn) {
        return 0x80004005L;
    }
    void* own_error = nullptr;
    const long hr = fn(desc, blob, error_blob ? error_blob : &own_error);
    if (hr < 0) {
        // Recorded only: the answer stays the one d3d12.dll gave. What the caller described, and the reason
        // d3d12.dll gives in its error text.
        const auto* d = static_cast<const D3D12_VERSIONED_ROOT_SIGNATURE_DESC*>(desc);
        std::string line;
        const auto add = [&line](const char* format, auto... values) {
            char piece[256];
            std::snprintf(piece, sizeof(piece), format, values...);
            line += piece;
        };
        add("D3D12SerializeVersionedRootSignature (returns to %p): d3d12.dll refused, 0x%08lx; version %d",
            _ReturnAddress(), static_cast<unsigned long>(hr), d ? static_cast<int>(d->Version) : -1);
        if (d && d->Version == D3D_ROOT_SIGNATURE_VERSION_1_1) {
            const D3D12_ROOT_SIGNATURE_DESC1& r = d->Desc_1_1;
            add(", %u parameters, %u fixed samplers, flags 0x%x", r.NumParameters, r.NumStaticSamplers,
                static_cast<unsigned>(r.Flags));
            for (UINT i = 0; i < r.NumParameters && r.pParameters && i < 16; ++i) {
                const D3D12_ROOT_PARAMETER1& p = r.pParameters[i];
                add("; parameter %u: type %d, visibility %d", i, static_cast<int>(p.ParameterType),
                    static_cast<int>(p.ShaderVisibility));
                if (p.ParameterType == D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE) {
                    add(", %u ranges", p.DescriptorTable.NumDescriptorRanges);
                    for (UINT k = 0; k < p.DescriptorTable.NumDescriptorRanges && p.DescriptorTable.pDescriptorRanges &&
                                     k < 16;
                         ++k) {
                        const D3D12_DESCRIPTOR_RANGE1& g = p.DescriptorTable.pDescriptorRanges[k];
                        add(" [kind %d, %u from register %u space %u, flags 0x%x, offset %u]",
                            static_cast<int>(g.RangeType), g.NumDescriptors, g.BaseShaderRegister, g.RegisterSpace,
                            static_cast<unsigned>(g.Flags), g.OffsetInDescriptorsFromTableStart);
                    }
                } else if (p.ParameterType == D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS) {
                    add(", %u constants at register %u space %u", p.Constants.Num32BitValues,
                        p.Constants.ShaderRegister, p.Constants.RegisterSpace);
                } else {
                    add(", register %u space %u, flags 0x%x", p.Descriptor.ShaderRegister, p.Descriptor.RegisterSpace,
                        static_cast<unsigned>(p.Descriptor.Flags));
                }
            }
        }
        logf("%s\n", line.c_str());
        void* const error = error_blob ? *error_blob : own_error;
        if (error) {
            auto* text = static_cast<ID3DBlob*>(error);
            logf("D3D12SerializeVersionedRootSignature: d3d12.dll's reason: %.*s\n",
                 static_cast<int>(text->GetBufferSize()), static_cast<const char*>(text->GetBufferPointer()));
        }
    }
    if (own_error) {
        static_cast<ID3DBlob*>(own_error)->Release();
    }
    return hr;
}

// The game itself does not import this one; the upscaler library that ships with the game does (measured from
// that library's import table). It is the PC's own function: forwarded unchanged to the library the device comes
// from (pc_d3d12).
extern "C" __declspec(dllexport) long __stdcall D3D12CreateRootSignatureDeserializer(const void* data,
                                                                                    unsigned long long size,
                                                                                    const GUID* riid, void** out) {
    static const auto fn = reinterpret_cast<long(__stdcall*)(const void*, unsigned long long, const GUID*, void**)>(
        GetProcAddress(pc_d3d12(), "D3D12CreateRootSignatureDeserializer"));
    if (!fn) {
        return 0x80004005L;
    }
    return fn(data, size, riid, out);
}

// FidelityFX border (ExCorvus, 2026-11-28: "FSR doesn't overtake all of the graphics job, it only upscales it and we
// need to check how"; 2026-12-01: "vulkan FSR. the console fsr, might wall against the driver"). The program imports
// ffxCreateContext, ffxDestroyContext, ffxDispatch and ffxQuery from its FidelityFX loader; in the port the weave
// points them here (own_process.cpp) when AMD's Vulkan FSR lies beside the program: AMD's signed
// amd_fidelityfx_loader_vk.dll, which finds amd_fidelityfx_upscaler_vk.dll beside itself (AMD's FSR SDK 2.4.0; FSR
// Upscaling 4.1.2, with FSR 3.1.6 where the card has not the newer). Each call goes to that loader. What the program
// hands over in its descriptions are the Windows console's objects, the weave's wrappers (its graphics device, its
// command list, its pictures); Vulkan FSR needs the Vulkan objects behind the PC's D3D12 ones, which vkd3d hands out
// through its interop device (ID3D12DXVKInteropDevice1). So each call gets a copy of the description chain (the public
// header {u64 type; next} and up to 512 bytes of each description) in which:
// - the program's description of its graphics device (type 0x1000002: header, then the device) is Vulkan FSR's
//   (FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_VK, 0x1000003: header, then vkd3d's VkDevice, VkPhysicalDevice and the
//   loader's vkGetDeviceProcAddr);
// - every other value that is exactly one of the weave's live wrappers is the Vulkan object behind its PC object: a
//   picture or buffer its VkImage or VkBuffer, a command list the VkCommandBuffer vkd3d is recording it into, opened
//   for Vulkan work (BeginVkCommandBufferInterop: vkd3d lets go of the state it tracks for that list and sets it again
//   afterwards) and closed after the call, a graphics device a VkDeviceContext;
// everything else is handed on as it is, and the program's own memory is not written. After a dispatch, the
// descriptor heaps the program last set on that command list are set on it again. Written down: which call, the type
// of each description in its chain, for an upscaler's create description its flags and its two sizes, how many
// objects were handed on in Vulkan's terms, the answer, and how often. From 2026-12-01 morning to 07:40 the partner was
// the AMD driver's D3D12 FSR (amd_fidelityfx_dx12.dll), which works only with AMD's own D3D12 driver and not with the
// port's device (FINDINGS 2026-12-01 "the driver's FSR and the port's device do not meet").
// From 2026-12-01 night the partner can be AMD's D3D12 FSR of the same kit (amd_fidelityfx_loader_dx12.dll, which
// finds amd_fidelityfx_upscaler_dx12.dll beside itself): ExCorvus, "the game and the weave both need to talk to the same
// FSR. think of it as their agent", "the agent is our fsr", "is the vulkan FSR really correct? we can use the normal une
// too, and i think it passes FSR before vkd3d", "let's try". It works at the D3D12 level, before vkd3d, with the PC's
// D3D12 objects: the program's device description (type 0x1000002) is the same description under the public D3D12
// number (FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_DX12, 0x2: a header, then the ID3D12Device), and every other value
// that is one of the weave's live wrappers is the PC object behind it. No list is opened for Vulkan work. When the D3D12
// loader lies beside the program it is the partner; otherwise the Vulkan one.
namespace ffx_border {

bool g_dx12 = false;

HMODULE windows_library() {
    static HMODULE m = [] {
        char program[MAX_PATH] = {};
        const DWORD n = GetModuleFileNameA(nullptr, program, MAX_PATH);
        if (!n || n >= MAX_PATH) {
            return static_cast<HMODULE>(nullptr);
        }
        std::string folder(program, n);
        folder.erase(folder.find_last_of("\\/") + 1);
        const std::string dx12 = folder + "amd_fidelityfx_loader_dx12.dll";
        if (GetFileAttributesA(dx12.c_str()) != INVALID_FILE_ATTRIBUTES) {
            const HMODULE loaded = LoadLibraryExA(dx12.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
            logf("[fidelityfx] AMD's D3D12 FSR loader %s: %s\n", dx12.c_str(),
                 loaded ? "loaded - FSR works with the PC's D3D12 objects, before vkd3d"
                        : "NOT loaded - every FSR call answers 1");
            g_dx12 = loaded != nullptr;
            return loaded;
        }
        const std::string path = folder + "amd_fidelityfx_loader_vk.dll";
        const HMODULE loaded = LoadLibraryExA(path.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        logf("[fidelityfx] AMD's Vulkan FSR loader %s: %s\n", path.c_str(),
             loaded ? "loaded" : "NOT loaded - every FSR call answers 1");
        return loaded;
    }();
    return m;
}

// vkd3d's interop device (include/vkd3d_device_vkd3d_ext.idl of the fork), in its own method order; Vulkan handles as
// plain words (dispatchable ones are pointers, the others 64-bit numbers).
const GUID kVkd3dInteropDevice1 = {0x902d8115, 0x59eb, 0x4406, {0x95, 0x18, 0xfe, 0x00, 0xf9, 0x91, 0xee, 0x65}};
struct Vkd3dInteropDevice1 : IUnknown {
    virtual HRESULT __stdcall GetDXGIAdapter(REFIID, void**) = 0;
    virtual HRESULT __stdcall GetInstanceExtensions(UINT*, const char**) = 0;
    virtual HRESULT __stdcall GetDeviceExtensions(UINT*, const char**) = 0;
    virtual HRESULT __stdcall GetDeviceFeatures(const void**) = 0;
    virtual HRESULT __stdcall GetVulkanHandles(void** instance, void** physical_device, void** device) = 0;
    virtual HRESULT __stdcall GetVulkanQueueInfo(ID3D12CommandQueue*, void** queue, UINT32* family) = 0;
    virtual void __stdcall GetVulkanImageLayout(ID3D12Resource*, D3D12_RESOURCE_STATES, int* layout) = 0;
    virtual HRESULT __stdcall GetVulkanResourceInfo(ID3D12Resource*, UINT64* handle, UINT64* buffer_offset) = 0;
    virtual HRESULT __stdcall LockCommandQueue(ID3D12CommandQueue*) = 0;
    virtual HRESULT __stdcall UnlockCommandQueue(ID3D12CommandQueue*) = 0;
    virtual HRESULT __stdcall GetVulkanResourceInfo1(ID3D12Resource*, UINT64* handle, UINT64* buffer_offset,
                                                      int* format) = 0;
    virtual HRESULT __stdcall CreateInteropCommandQueue(const D3D12_COMMAND_QUEUE_DESC*, UINT32,
                                                         ID3D12CommandQueue**) = 0;
    virtual HRESULT __stdcall CreateInteropCommandAllocator(D3D12_COMMAND_LIST_TYPE, UINT32,
                                                             ID3D12CommandAllocator**) = 0;
    virtual HRESULT __stdcall BeginVkCommandBufferInterop(ID3D12CommandList*, void** command_buffer) = 0;
    virtual HRESULT __stdcall EndVkCommandBufferInterop(ID3D12CommandList*) = 0;
};

// Vulkan FSR's VkDeviceContext (AMD's ffx_api_vk.h).
struct VkDeviceContext {
    void* device = nullptr;
    void* physical_device = nullptr;
    void* get_device_proc_addr = nullptr;
};

std::mutex g_vk_lock;
Vkd3dInteropDevice1* g_interop = nullptr;  // one reference, kept for the process
VkDeviceContext g_vk_context;

// The interop device of the PC device behind `pc_device`, kept the first time; nullptr when vkd3d has none.
Vkd3dInteropDevice1* interop_of(IUnknown* pc_device) {
    std::lock_guard<std::mutex> hold(g_vk_lock);
    if (!g_interop && pc_device) {
        void* out = nullptr;
        if (pc_device->QueryInterface(kVkd3dInteropDevice1, &out) == 0 && out) {
            g_interop = static_cast<Vkd3dInteropDevice1*>(out);
            void* instance = nullptr;
            if (g_interop->GetVulkanHandles(&instance, &g_vk_context.physical_device, &g_vk_context.device) != 0) {
                g_vk_context = VkDeviceContext{};
            }
            if (const HMODULE vulkan = GetModuleHandleA("vulkan-1.dll")) {
                g_vk_context.get_device_proc_addr = reinterpret_cast<void*>(GetProcAddress(vulkan, "vkGetDeviceProcAddr"));
            }
            logf("[fidelityfx] vkd3d's Vulkan objects for FSR: VkDevice %p, VkPhysicalDevice %p, vkGetDeviceProcAddr %p\n",
                 g_vk_context.device, g_vk_context.physical_device, g_vk_context.get_device_proc_addr);
        } else {
            logf("[fidelityfx] the PC device has no vkd3d interop device - FSR is handed no Vulkan objects\n");
        }
    }
    return g_interop;
}

template <typename F>
F windows_fn(const char* name) {
    HMODULE m = windows_library();
    return m ? reinterpret_cast<F>(GetProcAddress(m, name)) : nullptr;
}

constexpr unsigned long long kCreateUpscale = 0x00010000ull;
// The description that names the graphics device: the program's (the Windows console's) type 0x1000002, a header and
// then the device (read in the program, fn 0x28ef1d0: the device kept at 0x8759d00 at +0x10); Vulkan FSR's is
// FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_VK (0x1000003), a header and then a VkDeviceContext (AMD's ffx_api_vk.h).
constexpr unsigned long long kConsoleBackend = 0x01000002ull;
constexpr unsigned long long kVulkanBackend = 0x01000003ull;
constexpr unsigned long long kDx12Backend = 0x00000002ull;  // AMD's ffx_api_dx12.h

std::string chain(const void* desc) {
    std::string out;
    const unsigned char* p = static_cast<const unsigned char*>(desc);
    for (int i = 0; p && i < 8; ++i) {
        if (!can_read(p, 16)) {
            out += " (not readable)";
            break;
        }
        unsigned long long type = 0;
        const unsigned char* next = nullptr;
        std::memcpy(&type, p, 8);
        std::memcpy(&next, p + 8, 8);
        char t[32];
        std::snprintf(t, sizeof(t), "%s0x%llx", out.empty() ? "" : " -> ", type);
        out += t;
        p = next;
    }
    return out.empty() ? "(none)" : out;
}

std::string upscale_sizes(const void* desc) {
    const unsigned char* p = static_cast<const unsigned char*>(desc);
    if (!p || !can_read(p, 36)) {
        return {};
    }
    unsigned long long type = 0;
    std::memcpy(&type, p, 8);
    if (type != kCreateUpscale) {
        return {};
    }
    unsigned int f[5] = {};
    std::memcpy(f, p + 16, sizeof(f));
    char t[128];
    std::snprintf(t, sizeof(t), "; upscaler flags 0x%x, largest render size %u x %u, largest output size %u x %u",
                  f[0], f[1], f[2], f[3], f[4]);
    return t;
}

// A copy of a description chain with the weave's wrappers swapped for their PC objects.
struct Swapped {
    std::vector<std::vector<unsigned char>> nodes;
    void* head = nullptr;
    unsigned devices = 0, lists = 0, resources = 0, others = 0;
    unsigned backends = 0;   // device descriptions handed on as Vulkan FSR's (kConsoleBackend -> kVulkanBackend)
    unsigned not_vulkan = 0; // objects for which vkd3d gave no Vulkan object (handed on as the PC object)
    Wrap* list = nullptr;    // the program's command list, when one was handed over
    bool list_open = false;  // its Vulkan command buffer was opened for Vulkan work and must be closed after the call
    std::string first_pictures;  // for the first calls: each picture's Vulkan format, in the order handed on
};

constexpr std::size_t kMostDescription = 512;

// For AMD's D3D12 FSR: the device description under the public D3D12 number with the PC device, and every wrapper
// the PC object behind it.
void swap_for_dx12(unsigned char* mine, std::size_t n, unsigned long long type, Swapped& s) {
    if (type == kConsoleBackend && n >= 24) {
        void* named = nullptr;
        std::memcpy(&named, mine + 16, 8);
        Wrap* device = is_wrap(named) ? static_cast<Wrap*>(named) : nullptr;
        if (device && device->pc) {
            std::memcpy(mine, &kDx12Backend, 8);
            std::memcpy(mine + 16, &device->pc, 8);
            ++s.backends;
            ++s.devices;
        } else {
            ++s.not_vulkan;
        }
        return;
    }
    for (std::size_t at = 16; at + 8 <= n; at += 8) {
        void* value = nullptr;
        std::memcpy(&value, mine + at, 8);
        if (!is_wrap(value)) {
            continue;
        }
        Wrap* w = static_cast<Wrap*>(value);
        if (!w->pc) {
            continue;
        }
        std::memcpy(mine + at, &w->pc, 8);
        if (w->kind_id == kResource) {
            ++s.resources;
        } else if (w->kind_id == kList) {
            ++s.lists;
            if (!s.list) {
                s.list = w;
            }
        } else if (w->kind_id == kDevice) {
            ++s.devices;
        } else {
            ++s.others;
        }
    }
}

Swapped swap_objects(const void* desc) {
    windows_library();
    Swapped s;
    s.nodes.reserve(16);
    const unsigned char* p = static_cast<const unsigned char*>(desc);
    unsigned char* before = nullptr;
    for (int i = 0; p && i < 16; ++i) {
        std::size_t n = kMostDescription;
        while (n > 16 && !can_read(p, n)) {
            n -= 16;
        }
        if (n < 16 || !can_read(p, n)) {
            break;
        }
        s.nodes.emplace_back(kMostDescription, 0);
        unsigned char* mine = s.nodes.back().data();
        std::memcpy(mine, p, n);
        unsigned long long type = 0;
        std::memcpy(&type, mine, 8);
        if (g_dx12) {
            swap_for_dx12(mine, n, type, s);
        } else if (type == kConsoleBackend && n >= 24) {
            void* named = nullptr;
            std::memcpy(&named, mine + 16, 8);
            Wrap* device = is_wrap(named) ? static_cast<Wrap*>(named) : nullptr;
            if (device && device->pc && interop_of(static_cast<IUnknown*>(device->pc)) && g_vk_context.device &&
                n >= 16 + sizeof(VkDeviceContext)) {
                std::memcpy(mine, &kVulkanBackend, 8);
                std::memcpy(mine + 16, &g_vk_context, sizeof(VkDeviceContext));
                ++s.backends;
                ++s.devices;
            } else {
                ++s.not_vulkan;
            }
        } else {
            for (std::size_t at = 16; at + 8 <= n; at += 8) {
                void* value = nullptr;
                std::memcpy(&value, mine + at, 8);
                if (!is_wrap(value)) {
                    continue;
                }
                Wrap* w = static_cast<Wrap*>(value);
                if (!w->pc) {
                    continue;
                }
                Vkd3dInteropDevice1* interop = g_interop;
                if (w->kind_id == kResource && interop) {
                    UINT64 handle = 0, offset = 0;
                    int format = 0;
                    if (interop->GetVulkanResourceInfo1(static_cast<ID3D12Resource*>(w->pc), &handle, &offset, &format) ==
                            0 &&
                        handle) {
                        std::memcpy(mine + at, &handle, 8);
                        ++s.resources;
                        char f[24];
                        std::snprintf(f, sizeof(f), "%s%d", s.first_pictures.empty() ? "" : " ", format);
                        s.first_pictures += f;
                        continue;
                    }
                } else if (w->kind_id == kList && at != 16) {
                    // A list named elsewhere than in a dispatch's own field (beyond the description, in the window
                    // copied with it) is not opened: opening changes what vkd3d tracks for that list.
                    std::memcpy(mine + at, &w->pc, 8);
                    ++s.others;
                    continue;
                } else if (w->kind_id == kList && interop && !s.list_open) {
                    void* command_buffer = nullptr;
                    if (interop->BeginVkCommandBufferInterop(static_cast<ID3D12CommandList*>(w->pc), &command_buffer) ==
                            0 &&
                        command_buffer) {
                        std::memcpy(mine + at, &command_buffer, 8);
                        ++s.lists;
                        s.list = w;
                        s.list_open = true;
                        continue;
                    }
                } else if (w->kind_id == kDevice && interop_of(static_cast<IUnknown*>(w->pc)) && g_vk_context.device) {
                    const void* context = &g_vk_context;
                    std::memcpy(mine + at, &context, 8);
                    ++s.devices;
                    continue;
                }
                // No Vulkan object behind it: the PC object, and it is counted and said.
                std::memcpy(mine + at, &w->pc, 8);
                ++s.not_vulkan;
                ++s.others;
            }
        }
        const unsigned char* next = nullptr;
        std::memcpy(&next, mine + 8, 8);
        if (before) {
            std::memcpy(before + 8, &mine, 8);
        } else {
            s.head = mine;
        }
        before = mine;
        p = next;
    }
    return s;
}

// After a call: the command list opened for Vulkan work is closed again (vkd3d sets its state on it anew).
void close_list(Swapped& s) {
    if (s.list_open && s.list && s.list->pc && g_interop) {
        g_interop->EndVkCommandBufferInterop(static_cast<ID3D12CommandList*>(s.list->pc));
    }
    s.list_open = false;
}

void note(const char* call, std::atomic<unsigned long long>& count, const void* desc, const Swapped* swapped,
          unsigned int answer) {
    const unsigned long long n = ++count;
    const bool first = n <= 8;
    if (!first && (n & (n - 1)) != 0) {
        return;
    }
    const std::string types = desc ? chain(desc) : std::string("-");
    const std::string sizes = desc ? upscale_sizes(desc) : std::string();
    char objects[384] = "";
    if (swapped && g_dx12) {
        std::snprintf(objects, sizeof(objects),
                      "; handed on as the PC's D3D12 objects: %u device description(s) under the D3D12 number, %u "
                      "graphics device(s), %u command list(s), %u picture(s) or buffer(s), %u other(s); %u device "
                      "description(s) with no PC device behind them",
                      swapped->backends, swapped->devices, swapped->lists, swapped->resources, swapped->others,
                      swapped->not_vulkan);
    } else if (swapped) {
        std::snprintf(objects, sizeof(objects),
                      "; handed on in Vulkan's terms: %u device description(s) as Vulkan FSR's, %u graphics device(s), "
                      "%u command buffer(s), %u image(s) or buffer(s) (Vulkan formats: %s); %u object(s) with no Vulkan "
                      "object behind them, %u other(s)",
                      swapped->backends, swapped->devices, swapped->lists, swapped->resources,
                      swapped->first_pictures.empty() ? "-" : swapped->first_pictures.c_str(), swapped->not_vulkan,
                      swapped->others);
    }
    logf("[fidelityfx] %.1f s: %s #%llu, descriptions %s%s%s - AMD's FSR library answered 0x%x\n", flow::run_seconds(),
         call, n, types.c_str(), sizes.c_str(), objects, answer);
}

std::atomic<unsigned long long> g_create{0}, g_destroy{0}, g_dispatch{0}, g_query{0}, g_configure{0};

} // namespace ffx_border

extern "C" __declspec(dllexport) unsigned int whiwhi_ffx_ffxCreateContext(void* context, void* desc,
                                                                          const void* callbacks) {
    using F = unsigned int (*)(void*, void*, const void*);
    static const F fn = ffx_border::windows_fn<F>("ffxCreateContext");
    ffx_border::Swapped s = ffx_border::swap_objects(desc);
    const unsigned int r = fn ? fn(context, s.head ? s.head : desc, callbacks) : 1u;
    ffx_border::close_list(s);
    ffx_border::note("create", ffx_border::g_create, desc, &s, r);
    return r;
}

extern "C" __declspec(dllexport) unsigned int whiwhi_ffx_ffxDestroyContext(void* context, const void* callbacks) {
    using F = unsigned int (*)(void*, const void*);
    static const F fn = ffx_border::windows_fn<F>("ffxDestroyContext");
    const unsigned int r = fn ? fn(context, callbacks) : 1u;
    ffx_border::note("destroy", ffx_border::g_destroy, nullptr, nullptr, r);
    return r;
}

extern "C" __declspec(dllexport) unsigned int whiwhi_ffx_ffxDispatch(void* context, const void* desc) {
    using F = unsigned int (*)(void*, const void*);
    static const F fn = ffx_border::windows_fn<F>("ffxDispatch");
    ffx_border::Swapped s = ffx_border::swap_objects(desc);
    const unsigned int r = fn ? fn(context, s.head ? s.head : desc) : 1u;
    ffx_border::close_list(s);
    if (s.list && s.list->pc && s.list->pc_heap_count) {
        static_cast<ID3D12GraphicsCommandList*>(s.list->pc)->SetDescriptorHeaps(s.list->pc_heap_count, s.list->pc_heaps);
    }
    ffx_border::note("dispatch", ffx_border::g_dispatch, desc, &s, r);
    return r;
}

extern "C" __declspec(dllexport) unsigned int whiwhi_ffx_ffxQuery(void* context, void* desc) {
    using F = unsigned int (*)(void*, void*);
    static const F fn = ffx_border::windows_fn<F>("ffxQuery");
    ffx_border::Swapped s = ffx_border::swap_objects(desc);
    const unsigned int r = fn ? fn(context, s.head ? s.head : desc) : 1u;
    ffx_border::close_list(s);
    ffx_border::note("query", ffx_border::g_query, desc, &s, r);
    return r;
}

extern "C" __declspec(dllexport) unsigned int whiwhi_ffx_ffxConfigure(void* context, const void* desc) {
    using F = unsigned int (*)(void*, const void*);
    static const F fn = ffx_border::windows_fn<F>("ffxConfigure");
    ffx_border::Swapped s = ffx_border::swap_objects(desc);
    const unsigned int r = fn ? fn(context, s.head ? s.head : desc) : 1u;
    ffx_border::close_list(s);
    ffx_border::note("configure", ffx_border::g_configure, desc, &s, r);
    return r;
}

// The way back into the game's own FSR (ExCorvus, 2026-12-02: "our weave needs to translate from our loader into the
// game's fsr"; "yes, the d3d12"; "we can just translate, because we understand both sides too, we don't need to look
// behind either"; "buiild it"). AMD's D3D12 loader (amd_fidelityfx_loader_dx12.dll, the agent the border hands the
// program's calls to) opens its upscaler by the file name amd_fidelityfx_upscaler_dx12.dll (AMD's ffx-api.md, "Effect
// DLL lookup": a module of that name already in the process, else the program's folder, else the loader's). In the
// port that name is the weave's thin file (weave/fsr_upscaler_door.cpp), which hands the five public calls here. AMD's
// open source of an effect's inside (api/internal/ffx_api.cpp, MIT) offers exactly these five under their public names;
// that the loader asks for them is not seen yet. Here each call goes to the installation's own upscaler
// (amd_fidelityfx_upscaler_xbox.dll, the game's FSR) by the same public names, with the description chain copied and
// translated back: the device description under the public D3D12 number (0x2) is the program's again (0x1000002) with
// the weave's wrapper of that device, and every other value that is a PC object behind one of the weave's live wrappers
// is that wrapper - the game's FSR is handed the Windows console's objects, as the program handed them. Nothing of
// either library is read; the game's upscaler is found by its file name in the program's folder.
namespace ffx_way_back {

HMODULE game_upscaler() {
    static HMODULE m = [] {
        if (const HMODULE loaded = GetModuleHandleA("amd_fidelityfx_upscaler_xbox.dll")) {
            logf("[fidelityfx] the game's own upscaler is in the process already\n");
            return loaded;
        }
        char program[MAX_PATH] = {};
        const DWORD n = GetModuleFileNameA(nullptr, program, MAX_PATH);
        if (!n || n >= MAX_PATH) {
            return static_cast<HMODULE>(nullptr);
        }
        std::string path(program, n);
        path.erase(path.find_last_of("\\/") + 1);
        path += "amd_fidelityfx_upscaler_xbox.dll";
        const HMODULE loaded = LoadLibraryExA(path.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        logf("[fidelityfx] the game's own upscaler %s: %s\n", path.c_str(),
             loaded ? "loaded - our loader's calls go to it" : "NOT loaded - every call from our loader answers 1");
        return loaded;
    }();
    return m;
}

template <typename F>
F game_fn(const char* name) {
    const HMODULE m = game_upscaler();
    const F fn = m ? reinterpret_cast<F>(GetProcAddress(m, name)) : nullptr;
    if (m && !fn) {
        logf("[fidelityfx] the game's own upscaler offers no function named %s\n", name);
    }
    return fn;
}

// Each PC object behind one of the weave's live wrappers, and that wrapper.
std::unordered_map<const void*, Wrap*> wrappers_by_pc() {
    std::unordered_map<const void*, Wrap*> out;
    AcquireSRWLockShared(&g_wraps_lock);
    out.reserve(g_wraps.size());
    for (const void* w : g_wraps) {
        Wrap* wrap = static_cast<Wrap*>(const_cast<void*>(w));
        if (wrap->pc) {
            out.emplace(wrap->pc, wrap);
        }
    }
    ReleaseSRWLockShared(&g_wraps_lock);
    return out;
}

struct Back {
    std::vector<std::vector<unsigned char>> nodes;
    void* head = nullptr;
    unsigned backends = 0, objects = 0, devices_missing = 0;
};

Back translate_back(const void* desc) {
    Back b;
    if (!desc) {
        return b;
    }
    const std::unordered_map<const void*, Wrap*> by_pc = wrappers_by_pc();
    b.nodes.reserve(16);
    const unsigned char* p = static_cast<const unsigned char*>(desc);
    unsigned char* before = nullptr;
    for (int i = 0; p && i < 16; ++i) {
        std::size_t n = ffx_border::kMostDescription;
        while (n > 16 && !can_read(p, n)) {
            n -= 16;
        }
        if (n < 16 || !can_read(p, n)) {
            break;
        }
        b.nodes.emplace_back(ffx_border::kMostDescription, 0);
        unsigned char* mine = b.nodes.back().data();
        std::memcpy(mine, p, n);
        unsigned long long type = 0;
        std::memcpy(&type, mine, 8);
        if (type == ffx_border::kDx12Backend && n >= 24) {
            void* named = nullptr;
            std::memcpy(&named, mine + 16, 8);
            const auto found = by_pc.find(named);
            if (found != by_pc.end()) {
                std::memcpy(mine, &ffx_border::kConsoleBackend, 8);
                void* wrap = found->second;
                std::memcpy(mine + 16, &wrap, 8);
                ++b.backends;
            } else {
                ++b.devices_missing;
            }
        } else {
            for (std::size_t at = 16; at + 8 <= n; at += 8) {
                void* value = nullptr;
                std::memcpy(&value, mine + at, 8);
                if (reinterpret_cast<std::uintptr_t>(value) < 0x10000) {
                    continue;
                }
                const auto found = by_pc.find(value);
                if (found == by_pc.end()) {
                    continue;
                }
                void* wrap = found->second;
                std::memcpy(mine + at, &wrap, 8);
                ++b.objects;
            }
        }
        const unsigned char* next = nullptr;
        std::memcpy(&next, mine + 8, 8);
        if (before) {
            std::memcpy(before + 8, &mine, 8);
        } else {
            b.head = mine;
        }
        before = mine;
        p = next;
    }
    return b;
}

void note(const char* call, std::atomic<unsigned long long>& count, const void* desc, const Back* back,
          unsigned int answer) {
    const unsigned long long n = ++count;
    if (n > 8 && (n & (n - 1)) != 0) {
        return;
    }
    const std::string types = desc ? ffx_border::chain(desc) : std::string("-");
    char objects[200] = "";
    if (back) {
        std::snprintf(objects, sizeof(objects),
                      "; handed back as the Windows console's: %u device description(s) under the program's number, "
                      "%u object(s) in the weave's wrappers; %u device description(s) with no wrapper",
                      back->backends, back->objects, back->devices_missing);
    }
    logf("[fidelityfx] %.1f s: our loader -> the game's upscaler: %s #%llu, descriptions %s%s - the game's upscaler "
         "answered 0x%x\n",
         flow::run_seconds(), call, n, types.c_str(), objects, answer);
}

std::atomic<unsigned long long> g_create{0}, g_destroy{0}, g_dispatch{0}, g_query{0}, g_configure{0};

}  // namespace ffx_way_back

extern "C" __declspec(dllexport) unsigned int whiwhi_up_ffxCreateContext(void* context, void* desc,
                                                                        const void* callbacks) {
    using F = unsigned int (*)(void*, void*, const void*);
    static const F fn = ffx_way_back::game_fn<F>("ffxCreateContext");
    ffx_way_back::Back b = ffx_way_back::translate_back(desc);
    const unsigned int r = fn ? fn(context, b.head ? b.head : desc, callbacks) : 1u;
    ffx_way_back::note("create", ffx_way_back::g_create, desc, &b, r);
    return r;
}

extern "C" __declspec(dllexport) unsigned int whiwhi_up_ffxDestroyContext(void* context, const void* callbacks) {
    using F = unsigned int (*)(void*, const void*);
    static const F fn = ffx_way_back::game_fn<F>("ffxDestroyContext");
    const unsigned int r = fn ? fn(context, callbacks) : 1u;
    ffx_way_back::note("destroy", ffx_way_back::g_destroy, nullptr, nullptr, r);
    return r;
}

extern "C" __declspec(dllexport) unsigned int whiwhi_up_ffxConfigure(void* context, const void* desc) {
    using F = unsigned int (*)(void*, const void*);
    static const F fn = ffx_way_back::game_fn<F>("ffxConfigure");
    ffx_way_back::Back b = ffx_way_back::translate_back(desc);
    const unsigned int r = fn ? fn(context, b.head ? b.head : desc) : 1u;
    ffx_way_back::note("configure", ffx_way_back::g_configure, desc, &b, r);
    return r;
}

extern "C" __declspec(dllexport) unsigned int whiwhi_up_ffxQuery(void* context, void* desc) {
    using F = unsigned int (*)(void*, void*);
    static const F fn = ffx_way_back::game_fn<F>("ffxQuery");
    ffx_way_back::Back b = ffx_way_back::translate_back(desc);
    const unsigned int r = fn ? fn(context, b.head ? b.head : desc) : 1u;
    ffx_way_back::note("query", ffx_way_back::g_query, desc, &b, r);
    return r;
}

extern "C" __declspec(dllexport) unsigned int whiwhi_up_ffxDispatch(void* context, const void* desc) {
    using F = unsigned int (*)(void*, const void*);
    static const F fn = ffx_way_back::game_fn<F>("ffxDispatch");
    ffx_way_back::Back b = ffx_way_back::translate_back(desc);
    const unsigned int r = fn ? fn(context, b.head ? b.head : desc) : 1u;
    ffx_way_back::note("dispatch", ffx_way_back::g_dispatch, desc, &b, r);
    return r;
}

// The shader store is loaded when this library starts (ExCorvus, 2026-11-30: "the shaders draw the first frame..."):
// Windows' loader starts the library before the program's entry point when the program file is started by itself,
// and the boot tool's loader starts it while it connects the program's imports, so in both ways of starting the
// shaders written in earlier runs are there before the program's clock begins (AGENTS.md rule 5). Here, under the
// loader's lock, only one file is read and the library's own table is filled. A failed load never stops the start:
// the shaders are then written as the program asks for them, as before.
extern "C" BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        bool loaded = true;
        try {
            load_shader_store();
        } catch (...) {
            loaded = false;
        }
        if (!loaded) {
            try {
                logf("[shader store] not loaded: taking it into memory failed; the shaders are written as the program "
                     "asks for them\n");
            } catch (...) {
            }
        }
    }
    return TRUE;
}
