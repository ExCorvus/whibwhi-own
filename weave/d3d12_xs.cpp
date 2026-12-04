// Implementation of our d3d12_xs.dll. See d3d12_xs.h.
//
// The device the game gets is a wrapper around a real PC D3D12 device (D3D12CreateDevice from d3d12.dll). The
// wrapper's vtable forwards the standard slots to the PC object and answers the slots beyond the public
// interface itself.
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
//   device slot 74   pool registration     the pool's own memory is opened as heaps of at most 2 GiB on the PC device (no copy)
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
// signature, and the methods above slot 43, beyond the public interface). From the old map (deleted 2026-11-30), not read again.
#include "d3d12_xs.h"
#include "addr_bridge.h"         // the weave's own interface of whiwhi_addr.dll (AMD's address library, built on the PC)
#include "shader_container.hpp"  // the chunks of a shader container
#include "shader_dxbc.hpp"       // the rectangle geometry shader
#include "shader_program.hpp"    // the note beside a piece of finished code (its module's tables)
#include "xg_xs.h"  // the texture description; the library's functions are looked up by name at run time
#include "xmem.h"   // the memory library's region records; its functions are looked up by name at run time

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>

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

bool can_read(const void* address, std::size_t bytes);  // defined below, with the command-list checks

namespace flow {
double run_seconds();
}

// The rhythm of the program's other systems, looked at from outside (ExCorvus, 2026-11-28: "we should look at the
// other boys, the watchdog, framepacer and all that"): once a second, on its own thread, how many pictures the
// program presented, how many frame events it waited for and how long those waits took, how many command lists it
// handed to its queues, and the longest stretch without a present - on the clock of the process, like the boot
// tool's watchdog reports. A second in which nothing came is written too. Counts only; nothing answered differently.
bool can_read(const void* address, std::size_t bytes);  // defined below, with the command-list checks

// Device slots 57 and 67: their first argument is a root signature followed by (pointer, length) pairs
// (FINDINGS 2026-11-28). Each pair is looked at for its shape only - its length, whether its place is 0x100-aligned,
// and, for an aligned one, whether a walk of the console's instruction formats (shader_walk) from its first word
// lands on an end-of-program word and the rest up to the length is the filler word 0xBF9F0000, as in the
// program's modules. No bytes are logged: shapes and counts only. The first 6 calls each, then a count of shapes
// per pair at every power of two of calls.
void* xmem_function(const char* name);  // defined below

std::string handle_place(unsigned long long handle);

void log_slot(const char* kind, int kind_id, int slot, const void* caller, void* const* arguments) {
    if (std::strcmp(kind, "device") == 0 && (slot == 57 || slot == 67)) {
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
    // A depth texture the program also marked 'writable by compute' (device slot 133; its shadow pictures). The
    // program describes the same memory two ways: as depth it draws into, and as plain numbers of the same size a
    // compute job writes. The PC's road has one picture for each: the depth picture (pc) and, beside it, the
    // numbers face. A writable view is a view of the numbers face (device slot 19); when the program switches the
    // picture's use to or from 'writable', the card copies one face into the other on the program's own list (list
    // slot 26). numbers_parked: one bit for each part of the depth picture that waits as a copy source while the
    // program writes its numbers face. The copies are a debt (AGENTS.md rule 13): one picture with both faces is
    // the whole answer, and the PC's public road has no word for it yet.
    bool wanted_writable = false;
    void* numbers_face = nullptr;
    unsigned numbers_parts = 0;
    std::atomic<unsigned long long> numbers_parked{0};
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
    // For a command list: whether the pipeline last set on it is one of the program's handed back unchanged (see
    // "handed back unchanged" below). Draws, dispatches and indirect executions are held while it is.
    std::atomic<bool> unchanged_set{false};
    // For a command list, read only while unchanged_set is: whether that pipeline is a drawing pipeline.
    std::atomic<bool> unchanged_drawing{false};
    // For a pipeline: a calculating shader (device slot 62) or a drawing pipeline (device slot 86) of the program's
    // handed back unchanged, nothing behind it.
    bool handed_back = false;
    // For a handed-back pipeline: a drawing pipeline of the program's (device slot 86), not a calculating shader.
    bool held_drawing = false;
    // For a pipeline of a calculating shader of the program's own (device slot 62): the door's fingerprint of its
    // container (FNV-1a over its bytes) and its size, to name the frame's calculating jobs (see "the frame's
    // calculating jobs").
    unsigned long long shader_print = 0;
    unsigned long long shader_bytes = 0;
    // For a pipeline of a calculating shader (device slot 62): the thread group its container's own description part
    // declares, across, down and deep; all 0 when the part does not say. A dispatch on the PC starts whole thread
    // groups, and the console's own form of dispatch can ask for single threads (list slot 80).
    unsigned thread_group[3] = {0, 0, 0};
    // For a command list: the calculating shader's pipeline last set on it, the program's or a library's, or nullptr.
    std::atomic<const Wrap*> compute_set{nullptr};
    // For a command list: the calculating shader of the program's last set on it (made through the door or handed
    // back), or nullptr.
    std::atomic<const Wrap*> program_compute{nullptr};
    // For a command list: the PC descriptor heaps last set on it (console list slot 32), set on it again after the
    // driver's FidelityFX library recorded into it with heaps of its own (ffx_border).
    ID3D12DescriptorHeap* pc_heaps[2] = {nullptr, nullptr};
    unsigned pc_heap_count = 0;
    // For a command list: whether the program's vertex buffers were answered since the list started.
    std::atomic<bool> vertex_buffers{false};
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
    // The scalar register after its last parameter's, for a calculating shader: parameters start at register 4, a
    // table takes one register, root constants one for each value, a root buffer two (read in 2,800 of the
    // program's own first tables, 2026-12-02). The resource heap taken by number arrives there, the sampler heap
    // taken by number in the register after it. 0: not known.
    UINT layout_next_register = 0;
    // The shader register of each of its fixed samplers, in the description's order (fixed sampler number k is
    // entry k): what the program's own containers list at the head of their first table.
    std::vector<UINT> layout_fixed_registers;
    // For each of its parameters, in order: how many values it holds when it is root constants, else 0.
    std::vector<UINT> layout_constants;
    // The parameter the weave added for the sampler heap, indexed directly (program_layout_signature); UINT_MAX none.
    UINT sampler_heap_parameter = UINT_MAX;
    // For a command list: the start of the shader-visible sampler heap set on it, as the PC's shaders see it (0 none),
    // and the sampler heap parameter of the graphics and compute root signatures set on it (UINT_MAX none).
    std::atomic<unsigned long long> sampler_heap_gpu{0};
    std::atomic<UINT> graphics_heap_parameter{UINT_MAX};
    std::atomic<UINT> compute_heap_parameter{UINT_MAX};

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

// Slots 3..forward_last go to the PC object's vtable; the rest are stubs; overrides win over both. Arguments
// that are wrappers are replaced by their PC objects. This covers objects passed directly; an object named
// inside a structure or an array the image passes needs a method of its own (see w_queue_execute).
template <int I>
HRESULT __stdcall forward_thunk(Wrap* self, void* a1, void* a2, void* a3, void* a4, void* a5, void* a6, void* a7,
                                void* a8) {
    using Fn = HRESULT(__stdcall*)(void*, void*, void*, void*, void*, void*, void*, void*, void*);
    const HRESULT result = reinterpret_cast<Fn>(reinterpret_cast<void***>(self->pc)[0][I])(
        self->pc, to_pc(a1), to_pc(a2), to_pc(a3), to_pc(a4), to_pc(a5), to_pc(a6), to_pc(a7), to_pc(a8));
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
namespace placed_textures {
void forget(Wrap* texture);
}
std::string memory_at(unsigned long long address, unsigned long long bytes);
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
        }
        if (self->kind_id == kHeap) {
            forget_descriptor_heap(self);
        }
        if (self->kind_id == kPipeline) {
            note_pipeline_let_go();
            if (self->handed_back) {
                unchanged::forget(self);
            }
        }
        if (self->numbers_face) {
            using Fn = ULONG(__stdcall*)(void*);
            reinterpret_cast<Fn>(reinterpret_cast<void***>(self->numbers_face)[0][2])(self->numbers_face);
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

// ---- the slots beyond the public interfaces that are implemented ------------------------------------------------------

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
}

// The structures these three methods take are the public D3D12 ones; that the console's have the same layout
// is an inference from the shared method order, not something measured yet.

// List slot 26 when one of the barriers switches the use of a shadow picture (see Wrap::numbers_face). The barriers
// go on one by one, in the program's order. Where the program switches a shadow picture to 'writable', the card
// copies its depth into its numbers face and the depth waits as a copy source; where it switches away from
// 'writable', the card copies the numbers back into the depth, which then takes the state the program names.
void shadow_barriers(Wrap* self, unsigned int count, const D3D12_RESOURCE_BARRIER* barriers) {
    ID3D12GraphicsCommandList* list = static_cast<ID3D12GraphicsCommandList*>(self->pc);
    const auto move = [list](ID3D12Resource* resource, unsigned part, unsigned from, unsigned to) {
        if (from == to) {
            return;
        }
        D3D12_RESOURCE_BARRIER b{};
        b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        b.Transition.pResource = resource;
        b.Transition.Subresource = part;
        b.Transition.StateBefore = static_cast<D3D12_RESOURCE_STATES>(from);
        b.Transition.StateAfter = static_cast<D3D12_RESOURCE_STATES>(to);
        list->ResourceBarrier(1, &b);
    };
    const auto copy = [list](ID3D12Resource* to, ID3D12Resource* from, unsigned part) {
        if (part == D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES) {
            list->CopyResource(to, from);
            return;
        }
        D3D12_TEXTURE_COPY_LOCATION d{}, s{};
        d.pResource = to;
        d.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        d.SubresourceIndex = part;
        s.pResource = from;
        s.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        s.SubresourceIndex = part;
        list->CopyTextureRegion(&d, 0, 0, 0, &s, nullptr);
    };
    const unsigned writable = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    const unsigned source = D3D12_RESOURCE_STATE_COPY_SOURCE;
    const unsigned dest = D3D12_RESOURCE_STATE_COPY_DEST;
    for (unsigned int i = 0; i < count; ++i) {
        D3D12_RESOURCE_BARRIER b = barriers[i];
        Wrap* shadow = nullptr;
        if (b.Type == D3D12_RESOURCE_BARRIER_TYPE_TRANSITION) {
            if (b.Transition.pResource && is_wrap(b.Transition.pResource) &&
                reinterpret_cast<Wrap*>(b.Transition.pResource)->numbers_face) {
                shadow = reinterpret_cast<Wrap*>(b.Transition.pResource);
            }
            b.Transition.pResource = static_cast<ID3D12Resource*>(to_pc(b.Transition.pResource));
        } else if (b.Type == D3D12_RESOURCE_BARRIER_TYPE_ALIASING) {
            b.Aliasing.pResourceBefore = static_cast<ID3D12Resource*>(to_pc(b.Aliasing.pResourceBefore));
            b.Aliasing.pResourceAfter = static_cast<ID3D12Resource*>(to_pc(b.Aliasing.pResourceAfter));
        } else if (b.Type == D3D12_RESOURCE_BARRIER_TYPE_UAV) {
            if (b.UAV.pResource && is_wrap(b.UAV.pResource) && reinterpret_cast<Wrap*>(b.UAV.pResource)->numbers_face) {
                b.UAV.pResource = static_cast<ID3D12Resource*>(reinterpret_cast<Wrap*>(b.UAV.pResource)->numbers_face);
            } else {
                b.UAV.pResource = static_cast<ID3D12Resource*>(to_pc(b.UAV.pResource));
            }
        }
        const unsigned before = shadow ? static_cast<unsigned>(b.Transition.StateBefore) : 0u;
        const unsigned after = shadow ? static_cast<unsigned>(b.Transition.StateAfter) : 0u;
        const bool enters = shadow && !(before & writable) && (after & writable);
        const bool leaves = shadow && (before & writable) && !(after & writable);
        if (!enters && !leaves) {
            list->ResourceBarrier(1, &b);
            continue;
        }
        if (b.Flags & D3D12_RESOURCE_BARRIER_FLAG_BEGIN_ONLY) {
            continue;  // the first half of a switch in two halves: the whole switch is done at its second half
        }
        ID3D12Resource* depth = b.Transition.pResource;
        ID3D12Resource* numbers = static_cast<ID3D12Resource*>(shadow->numbers_face);
        const unsigned part = b.Transition.Subresource;
        const unsigned parts = shadow->numbers_parts < 64 ? shadow->numbers_parts : 64;
        const unsigned long long every = parts >= 64 ? ~0ull : ((1ull << parts) - 1);
        const unsigned long long bits =
            part == D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES ? every : (part < 64 ? (1ull << part) : 0ull);
        static std::atomic<int> told{0};
        if (told.fetch_add(1) < 8) {
            logf("list slot 26: a shadow picture (at the image's 0x%llx, part 0x%x) switches 0x%x -> 0x%x: the card "
                 "copies its %s\n",
                 shadow->title_address, part, before, after,
                 enters ? "depth into its numbers face" : "numbers face back into its depth");
        }
        if (enters) {
            move(depth, part, before, source);
            move(numbers, part, writable, dest);
            copy(numbers, depth, part);
            move(numbers, part, dest, writable);
            shadow->numbers_parked.fetch_or(bits);
        } else {
            // The depth waits as a copy source if this picture's switch to 'writable' came through here; a picture
            // whose first state was already 'writable' is in the state the program names.
            const bool parked = bits && (shadow->numbers_parked.fetch_and(~bits) & bits) == bits;
            move(numbers, part, writable, source);
            move(depth, part, parked ? source : before, dest);
            copy(depth, numbers, part);
            move(numbers, part, source, writable);
            move(depth, part, dest, after);
        }
    }
}

// List slot 26, ResourceBarrier(count, barriers): each barrier names one or two resources.
void __stdcall w_list_barrier(Wrap* self, unsigned int count, const D3D12_RESOURCE_BARRIER* barriers) {
    using Fn = void(__stdcall*)(void*, unsigned int, const D3D12_RESOURCE_BARRIER*);
    void** pc_vt = reinterpret_cast<void***>(self->pc)[0];
    if (!barriers || count == 0) {
        reinterpret_cast<Fn>(pc_vt[26])(self->pc, count, barriers);
        return;
    }
    for (unsigned int i = 0; i < count; ++i) {
        if (barriers[i].Type == D3D12_RESOURCE_BARRIER_TYPE_TRANSITION && barriers[i].Transition.pResource &&
            is_wrap(barriers[i].Transition.pResource) &&
            reinterpret_cast<const Wrap*>(barriers[i].Transition.pResource)->numbers_face) {
            shadow_barriers(self, count, barriers);
            return;
        }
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
}

// List slots 21 and 22 (RSSetViewports, RSSetScissorRects, the public order): handed on unchanged.
void __stdcall w_list_viewports(Wrap* self, unsigned int count, const D3D12_VIEWPORT* viewports) {
    using Fn = void(__stdcall*)(void*, unsigned int, const D3D12_VIEWPORT*);
    reinterpret_cast<Fn>(reinterpret_cast<void***>(self->pc)[0][21])(self->pc, count, viewports);
}

void __stdcall w_list_scissors(Wrap* self, unsigned int count, const D3D12_RECT* rects) {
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
    reinterpret_cast<Fn>(pc_vt[16])(self->pc, destination ? &d : nullptr, x, y, z, source ? &s : nullptr, box);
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
// the memory library: vkd3d_xbox_set_descriptor_heap_memory (d3d12core.dll). Its heaps are then
// made on memory from XMemAlloc, called inside the creating call, and that memory is the heap: the CPU sees the
// slots at the address the memory library gave, the GPU reads the heaps shaders see from it. Since 2026-12-03 that
// holds for every heap, of every type, whether shaders see it or not: the heaps are not sorted.
namespace heap_memory {
bool g_on = false;
thread_local void* t_given = nullptr;
thread_local unsigned long long t_given_bytes = 0;

void* allocate(void*, std::uint64_t bytes, std::uint32_t type, std::uint32_t flags) {
    const auto alloc = reinterpret_cast<void* (*)(unsigned long long, unsigned long long)>(xmem_function("XMemAlloc"));
    void* at = alloc ? alloc(bytes, kDescriptorHeapAttributes) : nullptr;
    t_given = at;
    t_given_bytes = bytes;
    (void)type;
    (void)flags;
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
    logf("descriptor heap memory: handed to the graphics library: 0x%lx - every heap is %s\n",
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

void speak_slots(unsigned long long program_handle, unsigned count, int by) {
    if (!program_handle || !count) {
        return;
    }
    struct Noted {
        unsigned long long handle;
        unsigned count;
        int by;
        ~Noted() {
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

namespace texture_proof {
std::size_t through_page_record(unsigned long long address, std::size_t want, std::vector<std::uint8_t>& bytes,
                                unsigned& named, bool& in_a_row);
}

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
}

// What the constant-buffer call leaves behind (measuring run with the first way on; nothing the program gets
// changes). Device slot 17 is the public CreateConstantBufferView (description {where the constants are, how many
// bytes}, place). Counted per call, after it: what kind of memory the address the program names lies in, whether
// the size is a multiple of 256, and whether the place the call wrote is empty afterwards.

// Device methods that take descriptor handles by value (one 8-byte value each). First and Second are the
// positions of the handle arguments after the object (Second 0 = none).
template <int Slot, int First, int Second>
void __stdcall cpu_handle_thunk(Wrap* self, void* a1, void* a2, void* a3, void* a4, void* a5, void* a6) {
    void* a[7] = {nullptr, to_pc(a1), to_pc(a2), to_pc(a3), to_pc(a4), to_pc(a5), to_pc(a6)};
    if (Slot == 19 && a1 && is_wrap(a1) && static_cast<const Wrap*>(a1)->wanted_writable) {
        // A writable view of a shadow picture (a depth texture the program also marked 'writable by compute', device
        // slot 133): it is a view of the picture's numbers face. Only a depth format with a stencil part has no
        // numbers face yet; there the view is made of no resource and the log says the writes are not done.
        const Wrap* shadow = static_cast<const Wrap*>(a1);
        static std::atomic<unsigned long long> asked{0};
        const unsigned long long n = asked.fetch_add(1) + 1;
        if (n <= 8) {
            unsigned view_format = 0, view_kind = 0;
            if (a3 && can_read(a3, 8)) {
                std::memcpy(&view_format, a3, 4);
                std::memcpy(&view_kind, static_cast<const unsigned char*>(a3) + 4, 4);
            }
            logf("device slot 19: a writable view of a shadow picture (at the image's 0x%llx; view format %u, kind %u; "
                 "the %llu. time): %s\n",
                 shadow->title_address, view_format, view_kind, n,
                 shadow->numbers_face ? "a view of its numbers face"
                                      : "NOT YET for a depth format with a stencil part - made of no resource, writes "
                                        "through it are NOT done");
        }
        a[1] = shadow->numbers_face;
        if (!shadow->numbers_face) {
            a[2] = nullptr;
        }
    }
    const unsigned long long written_at = reinterpret_cast<unsigned long long>(a[First]);  // as the program sees it
    a[First] = reinterpret_cast<void*>(handle_to_pc(reinterpret_cast<unsigned long long>(a[First]), false));
    if (Second) {
        a[Second] = reinterpret_cast<void*>(handle_to_pc(reinterpret_cast<unsigned long long>(a[Second]), false));
    }
    using Fn = void(__stdcall*)(void*, void*, void*, void*, void*, void*, void*);
    reinterpret_cast<Fn>(reinterpret_cast<void***>(self->pc)[0][Slot])(self->pc, a[1], a[2], a[3], a[4], a[5], a[6]);
    if (Slot == 17 || Slot == 18 || Slot == 19 || Slot == 22) {
        speak_slots(written_at, 1, Slot);
    } else if (Slot == 24) {
        speak_slots(written_at, static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(a[1])), Slot);
    }
    if (Slot == 20 || Slot == 21) {
        // A render-target or depth view (resource, description, handle): a view of no resource is not one a
        // clear or a binding can use.
        note_target_view(reinterpret_cast<unsigned long long>(a[First]), a[1] != nullptr);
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
}

// Console list slot 32: SetDescriptorHeaps(count, heaps). A PC list takes at most one heap of each of the two
// kinds shaders see.
void __stdcall w_list_set_heaps(Wrap* self, unsigned int count, void* const* heaps) {
    static std::atomic<int> refused{0};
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
        if (few(refused)) {
            logf("command list slot 50: (count %u, handles %p, one range %d, depth %p) does not name render-target "
                 "views made through this library - not passed on\n",
                 count, static_cast<const void*>(targets), single_range, static_cast<const void*>(depth));
        }
        return;
    }
    static_cast<ID3D12GraphicsCommandList*>(self->pc)->OMSetRenderTargets(count, count ? pc_targets : nullptr,
                                                                          single_range, depth ? &pc_depth : nullptr);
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

// ---- the first way: finished code -------------------------------------------------------------------------------
//
// The program asks for its pipelines a first way (FINDINGS 2026-11-28): device slot 67 (compute) hands a root
// signature and pieces of finished code with small pieces beside them. The door makes them (slot67_door, further
// down with the door's own helpers). The trial that kept slots 57, 67 and 55 in the weave itself
// (WHIWHI_FIRST_WAY=1) is taken out (2026-12-03, "declutter"); without the switch it never ran in the port.
namespace first_way {

// Measuring parts still ask for the trial's switch; it is off.
bool on() {
    return false;
}

using Bytes = std::shared_ptr<const std::vector<std::uint8_t>>;

HRESULT __stdcall slot67_door(Wrap* self, const void* description, const GUID*, void** out, void*, void*, void*,
                              void*, void*);

bool copy_guarded(std::uint8_t* to, const void* from, std::size_t bytes) {
    __try {
        std::memcpy(to, from, bytes);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

}  // namespace first_way

// ---- handed back unchanged ---------------------------------------------------------------------------------------
//
// Since 2026-12-03 the same holds for the program's drawing pipelines (device slot 86): their shader stages go to the
// PC device as the program gave them, and a pipeline the door cannot read yet is handed back the same way, with a
// copy of every stage's container; draws with it are held and counted under their own name.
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
std::atomic<unsigned long long> g_held_dispatches{0}, g_held_indirect{0}, g_held_draws{0}, g_held_drawing{0};
// The drawing pipelines handed back (device slot 86): a copy of every stage's container.
std::unordered_map<const Wrap*, std::vector<Bytes>> g_drawing_objects;
unsigned long long g_drawing_handed = 0, g_drawing_let_go = 0;

// A copy of one container of the program's, equal ones kept once; `hash` is the door's fingerprint of its bytes
// (FNV-1a). The program's memory is only read during the call it was handed over in.
Bytes copy_of(const void* container, unsigned long long bytes, bool& copied, unsigned long long& hash) {
    std::vector<std::uint8_t> copy;
    copied = false;
    if (container && bytes && bytes <= 0x1000000) {
        copy.resize(static_cast<std::size_t>(bytes));
        copied = first_way::copy_guarded(copy.data(), container, copy.size());
        if (!copied) {
            copy.clear();
        }
    }
    hash = 1469598103934665603ull;
    for (const std::uint8_t b : copy) {
        hash = (hash ^ b) * 1099511628211ull;
    }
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
    ReleaseSRWLockExclusive(&g_lock);
    return kept;
}

// The object handed back for one container; `n` the number handed back so far.
Wrap* hand_back(const void* container, unsigned long long bytes, bool& copied, unsigned long long& n) {
    unsigned long long hash = 0;
    Bytes kept = copy_of(container, bytes, copied, hash);
    Wrap* made = wrap_object(nullptr, kPipeline, "pipeline state (a compute shader of the program's, handed back unchanged)",
                             2, {{7, reinterpret_cast<void*>(&w_get_device)}});
    made->handed_back = true;
    made->shader_print = hash;
    made->shader_bytes = bytes;
    AcquireSRWLockExclusive(&g_lock);
    g_objects[made] = std::move(kept);
    n = ++g_handed;
    g_not_copied += copied ? 0 : 1;
    ReleaseSRWLockExclusive(&g_lock);
    return made;
}

// One shader stage a stream names, as the program gave it.
struct Stage {
    const void* container = nullptr;
    unsigned long long bytes = 0;
};

void forget(const Wrap* pipeline) {
    std::vector<Bytes> let_go;  // freed after the lock is given back
    AcquireSRWLockExclusive(&g_lock);
    if (g_objects.erase(pipeline)) {
        ++g_let_go;
    }
    if (auto at = g_drawing_objects.find(pipeline); at != g_drawing_objects.end()) {
        let_go = std::move(at->second);
        g_drawing_objects.erase(at);
        ++g_drawing_let_go;
    }
    ReleaseSRWLockExclusive(&g_lock);
}

// A draw, dispatch or indirect execution on a list with such a pipeline set: held, counted, said at the first and at
// every power of two.
void note_held(const char* what, bool drawing = false) {
    if (drawing) {
        const unsigned long long n = ++g_held_drawing;
        if ((n & (n - 1)) == 0) {
            logf("command list: %s with a drawing pipeline of the program's that the door cannot read yet (time %llu) "
                 "- held: nothing drawn\n",
                 what, n);
        }
        return;
    }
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

// List slot 25, SetPipelineState(pipeline state), in the part of the order shared with the public list. Kept
// track of because the PC library draws with whatever is set without checking that anything is.
void __stdcall w_list_set_pipeline(Wrap* self, void* state) {
    static std::atomic<int> shown{0}, refused{0};
    // The calculating shader of the program's set now, if it is one (named at its jobs: "the frame's calculating
    // jobs").
    self->program_compute.store(kind_of(state) == kPipeline && static_cast<const Wrap*>(state)->shader_print
                                    ? static_cast<const Wrap*>(state)
                                    : nullptr);
    self->compute_set.store(kind_of(state) == kPipeline ? static_cast<const Wrap*>(state) : nullptr);
    if (kind_of(state) == kPipeline && static_cast<const Wrap*>(state)->handed_back) {
        // A calculating shader or a drawing pipeline of the program's handed back unchanged (see "handed back
        // unchanged"): nothing stands behind it, so nothing is set on the PC list, and what the list is asked to run
        // while it is set is held.
        const bool drawing = static_cast<const Wrap*>(state)->held_drawing;
        self->unchanged_drawing.store(drawing);
        self->pipeline_set.store(false);
        self->pipeline_pc.store(nullptr);
        self->unchanged_set.store(true);
        return;
    }
    self->unchanged_set.store(false);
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
    if (self->unchanged_set.load() && self->unchanged_drawing.load()) {
        unchanged::note_held(what, true);
        return false;
    }
    if (self->unchanged_set.load()) {
        unchanged::note_held(what);
        return false;
    }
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

bool stream_subobject(unsigned type, std::size_t& payload_at, std::size_t& whole);

namespace rectangles {

struct Recipe {
    std::vector<std::uint8_t> stream;  // the PC stream, with its input layout pointing into this recipe
    std::vector<D3D12_INPUT_ELEMENT_DESC> layout;
    std::deque<std::string> names;
    std::shared_ptr<const void> keep;  // the first way's translated shaders the stream points at
    // The program's own containers the stream points at (device slot 86), copied: the program's memory is only
    // read during its call.
    std::vector<unchanged::Bytes> stages;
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

// For a pipeline made: keeps the stream so that its rectangle pipeline can be made later. From the first way,
// `vertex` is the translated vertex shader the stream points at, kept alive by `keep`. From device slot 86
// (`copy_stages`) the stream points at the program's own containers: each is copied and the stream pointed at the
// copy, and the vertex shader is the copy of the program's.
void remember(void* pc_state, const std::vector<std::uint8_t>& stream, std::shared_ptr<const void> keep,
              const std::uint8_t* vertex, std::size_t vertex_bytes, bool copy_stages = false) {
    auto recipe = std::make_shared<Recipe>();
    recipe->stream = stream;
    recipe->keep = std::move(keep);
    recipe->vertex = vertex;
    recipe->vertex_bytes = vertex_bytes;
    const auto is_stage = [](unsigned type) {
        return type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VS || type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS ||
               type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DS || type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_HS ||
               type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_GS || type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_AS ||
               type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_MS;
    };
    for (std::size_t at = 0; at + 4 <= recipe->stream.size();) {
        unsigned type = 0;
        std::memcpy(&type, recipe->stream.data() + at, 4);
        std::size_t payload_at = 0, whole = 0;
        if (!stream_subobject(type, payload_at, whole) || at + whole > recipe->stream.size()) {
            return not_kept(pc_state, "its stream could not be walked");
        }
        std::uint8_t* payload = recipe->stream.data() + at + payload_at;
        if (copy_stages && is_stage(type)) {
            D3D12_SHADER_BYTECODE code;
            std::memcpy(&code, payload, sizeof(code));
            if (code.pShaderBytecode && code.BytecodeLength) {
                bool copied = false;
                unsigned long long hash = 0;
                unchanged::Bytes kept = unchanged::copy_of(code.pShaderBytecode, code.BytecodeLength, copied, hash);
                if (!copied) {
                    return not_kept(pc_state, "a shader's bytes could not be copied");
                }
                code.pShaderBytecode = kept->data();
                std::memcpy(payload, &code, sizeof(code));
                if (type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VS) {
                    recipe->vertex = kept->data();
                    recipe->vertex_bytes = kept->size();
                }
                recipe->stages.push_back(std::move(kept));
            }
        }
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
                             ? "its pipeline was not made from a stream here (device slot 86)"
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

// List slots 12, 13 and 14 (DrawInstanced, DrawIndexedInstanced, Dispatch; all arguments are plain numbers).
template <int Slot>
void __stdcall w_list_draw(Wrap* self, void* a1, void* a2, void* a3, void* a4, void* a5) {
    const bool ready = pipeline_ready(self, Slot == 14 ? "a dispatch" : Slot == 13 ? "an indexed draw" : "a draw",
                                      _ReturnAddress());
    if (Slot == 14) {
    } else {
    }
    if (!ready) {
        return;
    }
    using Fn = void(__stdcall*)(void*, void*, void*, void*, void*, void*);
    if (Slot != 14 && self->rectangles.load()) {
        auto* list = static_cast<ID3D12GraphicsCommandList*>(self->pc);
        void* const program_pipeline = self->pipeline_pc.load();
        const auto made = rectangles::pipeline_for(program_pipeline, list);
        if (!made->state) {
            ++rectangles::g_held;
            return;
        }
        list->SetPipelineState(made->state);
        reinterpret_cast<Fn>(reinterpret_cast<void***>(self->pc)[0][Slot])(self->pc, a1, a2, a3, a4, a5);
        list->SetPipelineState(static_cast<ID3D12PipelineState*>(program_pipeline));
        const unsigned long long n = ++rectangles::g_draws;
        if ((n & (n - 1)) == 0) {
            logf("rectangles: draw %llu (%s, %llu and %llu as numbers) through the rectangle pipeline\n", n,
                 Slot == 13 ? "indexed" : "plain", reinterpret_cast<unsigned long long>(a1),
                 reinterpret_cast<unsigned long long>(a2));
        }
        return;
    }
    reinterpret_cast<Fn>(reinterpret_cast<void***>(self->pc)[0][Slot])(self->pc, a1, a2, a3, a4, a5);
}

// Console list slot 80: a dispatch in the Windows console's form (three counts across, down, deep; then the chip's own
// switches for how the work starts). Read in the installation's XboxBvhBuilder.dll (fn +0x1483d, FINDINGS 2026-12-02
// "slot 80 read"): with room in the list's own memory the library writes the same dispatch as a hardware record
// (0x4003cc00, the groups, the switches 0x8020); the weave keeps that room at zero, so the library sends it here.
// Until 2026-12-02 it was answered "not provided yet, not implemented" and the work never ran; in the starts of 02:21,
// 03:44 and 03:56 the device was lost right after it. Carried out as the program's other dispatches are (list slot
// 14, Dispatch): on the PC list with the calculating shader set before it, held like any other where that shader was
// handed back (ExCorvus: "build that yes"). Since 2026-12-02 evening the counts are translated: threads into the
// thread groups that hold them; see below.
void __stdcall w_list_console_dispatch(Wrap* self, void* across, void* down, void* deep, void* switches, void* a5,
                                       void* a6) {
    static std::atomic<int> shown{0};
    // The call, measured once: three counts and the chip's switches (the register COMPUTE_DISPATCH_INITIATOR, AMD's
    // published tables). Bit 5, USE_THREAD_DIMENSIONS: the counts are threads, not thread groups. Bit 15: 32 lanes.
    // The translation, and nothing else (ExCorvus, 2026-12-02: "you measure once what they call, you translate the
    // call, that is all that should happen"): the PC's dispatch counts thread groups, so threads become the thread
    // groups that hold them - the count divided by the thread group the shader set on the list declares, rounded up.
    // Counts that are thread groups already go on as they are. The weave holds nothing and decides nothing more.
    const unsigned asked[3] = {static_cast<unsigned int>(reinterpret_cast<unsigned long long>(across)),
                               static_cast<unsigned int>(reinterpret_cast<unsigned long long>(down)),
                               static_cast<unsigned int>(reinterpret_cast<unsigned long long>(deep))};
    const unsigned initiator = static_cast<unsigned int>(reinterpret_cast<unsigned long long>(switches));
    const bool in_threads = (initiator & (1u << 5)) != 0;
    const Wrap* const shader = self->compute_set.load();
    unsigned group[3] = {0, 0, 0};
    if (shader) {
        std::memcpy(group, shader->thread_group, sizeof(group));
    }
    unsigned groups[3] = {asked[0], asked[1], asked[2]};
    if (in_threads && group[0] && group[1] && group[2]) {
        for (int i = 0; i < 3; ++i) {
            groups[i] = (asked[i] + group[i] - 1) / group[i];
        }
    }
    if (shown.fetch_add(1) < 8) {
        logf("command list slot 80: a dispatch in the Windows console's form, %u x %u x %u %s, the chip's switches 0x%x "
             "(returns to %p) - on the PC list as %u x %u x %u thread groups (the shader's thread group: %u x %u x "
             "%u)\n",
             asked[0], asked[1], asked[2], in_threads ? "threads" : "thread groups", initiator, _ReturnAddress(),
             groups[0], groups[1], groups[2], group[0], group[1], group[2]);
    }
    (void)a5;
    (void)a6;
    const auto count = [](unsigned v) { return reinterpret_cast<void*>(static_cast<unsigned long long>(v)); };
    w_list_draw<14>(self, count(groups[0]), count(groups[1]), count(groups[2]), nullptr, nullptr);
}

// Console list slot 48 (answered always since 2026-12-01, before only with the first way on; old map: the public
// IASetVertexBuffers, four slots lower in the public order): (first slot, count, views). Measured at the program's calls (run 2026-11-29
// 05:43): a view is the public 16-byte one - the address of the vertices in the program's memory, their size in
// bytes, the stride. The PC answer is the one buffer views already get (device slot 70): the memory at that address
// is opened on the PC device as it is, nothing copied, and the PC list is told the PC's address of the same bytes.
ID3D12Resource* view_buffer(Wrap* device, unsigned long long address, unsigned long long bytes,
                            unsigned long long& delta, HRESULT& hr);

void __stdcall w_list_vertex_buffers(Wrap* self, unsigned int first, unsigned int count, const void* views) {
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
    if (!is_wrap(destination) || !is_wrap(source)) {
        logf("command list: buffer copy between %p and %p - not both objects of this library; nothing done\n",
             destination, source);
        return;
    }
    static_cast<ID3D12GraphicsCommandList*>(self->pc)->CopyBufferRegion(
        static_cast<ID3D12Resource*>(to_pc(destination)), destination_offset + placed_delta_of(destination),
        static_cast<ID3D12Resource*>(to_pc(source)), source_offset + placed_delta_of(source), bytes);
}

// List slot 61: the arguments of ExecuteIndirect (signature, maximum count, argument buffer, offset, count
// buffer, offset), measured at two calls of the image (+0x248cdef, +0x9444x). The PC list has it at slot 59.
void __stdcall w_list_execute_indirect(Wrap* self, void* signature, unsigned int max_count, void* arguments,
                                       unsigned long long arguments_offset, void* count_buffer,
                                       unsigned long long count_offset) {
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
    if (!ready) {
        return;
    }
    if (self->rectangles.load()) {
        // Not yet answered: the rectangle pipeline is set around plain and indexed draws only.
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

// Command allocator slot 9 (beyond the public interface): measured at the image's call (+0x1884fe): (allocator, a function of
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

// Command list slot 148 (beyond the public interface): upload memory. Read in the installation's XboxBvhBuilder.dll, which calls it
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
// Command list slots 132 and 131 (beyond the public interface), measured at the program's one call of each (+0x2478b9e and
// +0x2478bbf), right after it makes its first frame list (device slot 73): slot 132 with (0x700000, 0, 0,
// 0xffffffffff00), slot 131 with (0xc3c0, 0x80020000, 0, 0xffffffffff00). The program does not look at what comes
// back. Read as the sizes it names for the list's own memory (not proven: only the program's side can be read). A PC
// list keeps its own memory and has no such call, and the weave keeps a list's own room at zero so that every command
// comes as a call; so nothing is handed on. The answer is "taken": what was named is kept on the list and written.
template <int Slot>
HRESULT __stdcall w_list_own_memory(Wrap* self, unsigned bytes, unsigned number, unsigned third,
                                    unsigned long long mask) {
    static std::atomic<int> shown{0};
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

// Command list slot 139 (beyond the public interface): measured at the image's one call (+0x2474cce): (list, command allocator,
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
        self->unchanged_set.store(false);
        self->rectangles.store(false);
        self->vertex_buffers.store(false);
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
// Fence slot 12 (beyond the public interface), measured at the image's one call (+0x4fb0aec): called with the fence alone, and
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

// Queue slot 35 (beyond the public interface), measured at the image's call (+0x2482689): (queue, count, array of command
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
    if (hr == 0 && out && *out) {
        *out = wrap_kind(*out, Kind);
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

// The thread group a calculating shader declares, from the public 'PSV0' part of its container (the size of the
// runtime information, then the information; the three thread counts at +36 of it when it is 48 bytes or more).
// Kept on the pipeline's wrapper when the pipeline is made. Read once per shader, at its making.
void keep_thread_group(Wrap* pipeline, const void* container, unsigned long long bytes) {
    if (!pipeline || !container || bytes < 32 || bytes > (16u << 20) ||
        !can_read(container, static_cast<std::size_t>(bytes))) {
        return;
    }
    const auto* data = static_cast<const std::uint8_t*>(container);
    const whiwhi::weave::ShaderContainer parts =
        whiwhi::weave::read_shader_container(data, static_cast<std::size_t>(bytes));
    for (const whiwhi::weave::ShaderChunk& chunk : parts.chunks) {
        if (std::memcmp(chunk.name, "PSV0", 4) != 0 || chunk.size < 4 + 48) {
            continue;
        }
        const std::uint8_t* part = data + chunk.offset + 8;
        std::uint32_t info = 0;
        std::memcpy(&info, part, 4);
        if (info >= 48 && info <= chunk.size - 4) {
            std::memcpy(pipeline->thread_group, part + 4 + 36, 12);
        }
        return;
    }
}

// The process clock and a hash, used by the log lines and to key requests. The measurement of the flow of pipelines
// in and out that lived here (its timer around each request, its counts) is taken out (2026-12-03, "declutter").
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

}  // namespace flow

void note_pipeline_let_go() {
}

bool stream_subobject(unsigned type, std::size_t& payload_at, std::size_t& whole);  // defined below, at slot 86


HRESULT __stdcall w_device_slot62(Wrap* self, void* description, void* zero1, void* zero2, void* identifier,
                                  void** out) {
    if (out) {
        *out = nullptr;
    }
    if (!description || !out) {
        return 0x80070057L;
    }
    D3D12_COMPUTE_PIPELINE_STATE_DESC pc{};
    std::memcpy(&pc, description, sizeof(pc));
    if (!is_plain_pc_shader(pc.CS.pShaderBytecode, pc.CS.BytecodeLength)) {
        // A calculating shader of the program's own: its container carries the GPU's own machine code. It goes to the
        // graphics card as the same shader in the card's own words (AGENTS.md rule 9): the container is handed
        // unchanged to the PC device, whose dxil-spirv reads the machine code through its door (vkd3d-xbox,
        // subprojects/dxil-spirv/bc/module_xbox_ir.cpp) and writes the PC shader. A shader the door cannot read yet
        // is handed back unchanged, as before; the door's own log line ("xbox door: ...") names what stopped it.
        const unsigned long long bytes = static_cast<unsigned long long>(pc.CS.BytecodeLength);
        // The game's own FSR's calculating shader takes the same road as every other shader of the program (ExCorvus,
        // 2026-12-03: "we cannot bypass anything"; "it's all of them"). Until now the weave kept it from the card and
        // answered FSR's own questions on its object itself.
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
        static std::atomic<unsigned long long> reached{0}, waiting{0};
        if (hr == 0 && made) {
            // The door's own fingerprint of the container (FNV-1a over its bytes), to name the frame's jobs with it.
            Wrap* const wrapped = wrap_kind(made, kPipeline);
            keep_thread_group(wrapped, pc.CS.pShaderBytecode, bytes);
            unsigned long long print = 1469598103934665603ull;
            for (unsigned long long i = 0; i < bytes; ++i) {
                print = (print ^ static_cast<const unsigned char*>(pc.CS.pShaderBytecode)[i]) * 1099511628211ull;
            }
            wrapped->shader_print = print;
            wrapped->shader_bytes = bytes;
            *out = wrapped;
            const unsigned long long n = ++reached;
            if (n <= 8 || (n & (n - 1)) == 0) {
                logf("device slot 62: a calculating shader of the program's (%llu bytes) is on the graphics card, "
                     "written by the door; so far %llu on the card, %llu kept in the program's own form\n",
                     bytes, n, waiting.load());
            }
            return 0;
        }
        const unsigned long long w = ++waiting;
        bool copied = false;
        unsigned long long n = 0;
        *out = unchanged::hand_back(pc.CS.pShaderBytecode, bytes, copied, n);
        if (w <= 8 || (w & (w - 1)) == 0) {
            logf("device slot 62: a calculating shader of the program's (%llu bytes%s): the door's reading stopped "
                 "(the PC device answered 0x%lx; the door's line says where) - the program keeps it in its own form; so "
                 "far %llu kept, %llu on the card\n",
                 bytes, copied ? "" : ", its bytes could not be copied", static_cast<unsigned long>(hr), w,
                 reached.load());
        }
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
    if (hr == 0 && *out) {
        *out = wrap_kind(*out, kPipeline);
        keep_thread_group(static_cast<Wrap*>(*out), pc.CS.pShaderBytecode,
                          static_cast<unsigned long long>(pc.CS.BytecodeLength));
    }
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
// subobject shapes (boots b170-b171); its shader stages hold the program's own containers with the GPU's machine
// code. Since 2026-12-03 (ExCorvus: "The door") they go to the PC device as the program gave them, the same road as
// its calculating shaders at slot 62: the PC device's dxil-spirv reads the machine code through its door and writes
// the PC shader (AGENTS.md rule 9). The weave changes two things in its copy of the stream, neither of them a
// shader: the root signature becomes the PC object of the program's own root signature (made at device slot 16),
// and the console's rectangle topology type becomes the triangle type. A pipeline the door cannot read yet is
// handed back as an object with nothing behind it, the answer is success and its draws are held (see "handed back
// unchanged"); the door's own line names what stopped it. Only a call whose stream or result place cannot be read
// is answered with a failure.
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

// Why requests were not answered with a pipeline, counted per reason; each new reason is logged once.
SRWLOCK g_pipeline_refusals_lock = SRWLOCK_INIT;
std::map<std::string, unsigned long long> g_pipeline_refusals;

void note_pipeline_refusal(const std::string& reason) {
    AcquireSRWLockExclusive(&g_pipeline_refusals_lock);
    const bool first = ++g_pipeline_refusals[reason] == 1;
    const std::size_t reasons = g_pipeline_refusals.size();
    ReleaseSRWLockExclusive(&g_pipeline_refusals_lock);
    if (first && reasons <= 64) {
        logf("device slot 86: a pipeline is held for a reason not seen before in this start: %s\n", reason.c_str());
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
    logf("device slot 86 (whole run): the stages went to the PC device as the program gave them; %zu reason(s) a "
         "pipeline was held\n",
         sorted.size());
    for (std::size_t i = 0; i < sorted.size() && i < 40; ++i) {
        logf("device slot 86 (whole run): %llu x  %s\n", sorted[i].first, sorted[i].second.c_str());
    }
}


HMODULE pc_d3d12();

// The PC root signature for one the program's own code creates (the layout the door reads by register space): the same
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

// The scalar register after the last parameter of a root signature (Wrap::layout_next_register), from its PC
// description; added is the parameter the weave added itself, which the program's shaders do not know. 0 when the
// description cannot be read.
UINT register_after_parameters(const void* blob, std::size_t size, UINT added, std::vector<UINT>* fixed_registers,
                               std::vector<UINT>* constants) {
    using Read = HRESULT(WINAPI*)(const void*, SIZE_T, REFIID, void**);
    static const auto read =
        reinterpret_cast<Read>(GetProcAddress(pc_d3d12(), "D3D12CreateVersionedRootSignatureDeserializer"));
    ID3D12VersionedRootSignatureDeserializer* reader = nullptr;
    if (!read || read(blob, size, __uuidof(ID3D12VersionedRootSignatureDeserializer),
                      reinterpret_cast<void**>(&reader)) != 0 || !reader) {
        return 0;
    }
    UINT next = 0;
    const D3D12_VERSIONED_ROOT_SIGNATURE_DESC* desc = nullptr;
    if (reader->GetRootSignatureDescAtVersion(D3D_ROOT_SIGNATURE_VERSION_1_1, &desc) == 0 && desc) {
        next = 4;
        for (UINT i = 0; i < desc->Desc_1_1.NumParameters; ++i) {
            if (i == added) {
                continue;
            }
            const D3D12_ROOT_PARAMETER1& parameter = desc->Desc_1_1.pParameters[i];
            if (constants) {
                constants->push_back(parameter.ParameterType == D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS
                                         ? parameter.Constants.Num32BitValues
                                         : 0u);
            }
            next += parameter.ParameterType == D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE ? 1u
                    : parameter.ParameterType == D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS
                        ? parameter.Constants.Num32BitValues
                        : 2u;
        }
        if (fixed_registers) {
            for (UINT i = 0; i < desc->Desc_1_1.NumStaticSamplers; ++i) {
                fixed_registers->push_back(desc->Desc_1_1.pStaticSamplers[i].ShaderRegister);
            }
        }
    }
    reader->Release();
    return next;
}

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
        if (hr == 0 && made && is_wrap(*made)) {
            static_cast<Wrap*>(*made)->layout_shape = shape;
            static_cast<Wrap*>(*made)->layout_places = places;
            static_cast<Wrap*>(*made)->layout_fixed_samplers = fixed_samplers;
            static_cast<Wrap*>(*made)->layout_fixed_text = t_fixed_text;
            static_cast<Wrap*>(*made)->layout_pc_blob = renamed;
            static_cast<Wrap*>(*made)->layout_flags = flags;
            static_cast<Wrap*>(*made)->sampler_heap_parameter = heap_parameter;
            // From the program's own description (a2): its parameters and its fixed samplers with the registers
            // its shaders know them by. The PC description renames those registers and has one parameter more.
            static_cast<Wrap*>(*made)->layout_next_register =
                register_after_parameters(a2, reinterpret_cast<std::size_t>(a3), UINT_MAX,
                                          &static_cast<Wrap*>(*made)->layout_fixed_registers,
                                          &static_cast<Wrap*>(*made)->layout_constants);
        }
        if (few(said)) {
            logf("device slot 16: the program's root signature (%zu bytes) made with its parameters as register "
                 "spaces (%zu bytes), 0x%08lx\n",
                 reinterpret_cast<std::size_t>(a3), renamed.size(), static_cast<unsigned long>(hr));
        }
    } else {
        hr = create_thunk<16, 4, 5, kRootSignature>(self, a1, a2, a3, a4, a5, a6, a7, a8);
    }
    return hr;
}


// ---- the first way: the door's part --------------------------------------------------------------------------------
//
// Device slot 67 hands a root signature and four pieces of finished code (FINDINGS 2026-11-28). The pieces are laid
// out as a container for the door (door_container_of_pieces) and handed to the PC device (slot67_door). The helpers
// below read the pieces' words and the note beside the code.
namespace first_way {
namespace {

unsigned word_at(const std::vector<std::uint8_t>& bytes, std::size_t at) {
    unsigned value = 0;
    if (at + 4 <= bytes.size()) {
        std::memcpy(&value, bytes.data() + at, 4);
    }
    return value;
}

std::string text(const char* format, ...) {
    char buffer[240];
    va_list ap;
    va_start(ap, format);
    std::vsnprintf(buffer, sizeof(buffer), format, ap);
    va_end(ap);
    return buffer;
}

// The note beside a program: a header {2, its size less 12, two words}, then records of eight words. Tag 0x41 is
// one resource (the words of a container module's second-table entry: class and how it arrives, its word offset
// inside the table, its shader register, a word not read, and descriptor size / scalar register / root parameter
// or fixed sampler number); 0x42 one declared resource; 0x43 the shader's fingerprint. The pass's two tables are
// filled from the 0x41 records. A sampler that arrives in a table is given the first table's kind 6, as the
// container's two tables pair such an entry (taken from that pairing; not compared shader by shader yet).
std::string read_note(const std::vector<std::uint8_t>& note, whiwhi::weave::ModuleTables& tables) {
    using namespace whiwhi::weave;
    // The note beside a calculating program (device slot 67; seen in the port start of 18:37 on 2026-12-02, six
    // notes): a header of six words {0x403, its size less 20, a word that differs per program, 0, 0, a word whose
    // high half is the number of resources and whose low half was 0x440 in all six}, then the same records of eight
    // words, two for each resource. What the third word and 0x440 say is not established; they are not used.
    std::size_t first_record = 16;
    if (note.size() >= 24 && note.size() % 4 == 0 && word_at(note, 0) == 0x403) {
        // Port start 18:58 (three more notes): when the low half is 0x8440 the note has one record more than two
        // for each resource (5 for 2, 9 for 4, 27 for 13). What that record is, its own tag says below.
        const std::size_t records = (note.size() - 24) / 32;
        const std::size_t resources = word_at(note, 20) >> 16;
        const bool one_more = (word_at(note, 20) & 0x8000) != 0;
        if ((note.size() - 24) % 32 != 0 || word_at(note, 4) != note.size() - 20 ||
            records != resources * 2 + (one_more ? 1 : 0)) {
            return "a calculating program's note that is not of the form read";
        }
        first_record = 24;
    } else if (note.size() < 16 || note.size() % 4 != 0 || (note.size() - 16) % 32 != 0 || word_at(note, 0) != 2 ||
               word_at(note, 4) != note.size() - 12) {
        return "not of the form read";
    }
    for (std::size_t at = first_record; at < note.size(); at += 32) {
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
        ModuleLayoutEntry l;
        if (r.arrival == 0) {
            // Root constants (port start 18:58, two different records: {0x41, class 2 arriving in way 0, offset 0,
            // shader register 500 or 502, 0, 0x00010504 or 0x00020604}). Read as the other records are read: the
            // last word's low byte is the size in words, here the number of constants (4 in both), its second
            // byte the first scalar register (5, 6) and its third the root parameter (1, 2) - a calculating
            // program's parameters start at register 4, so parameter 1 at 5 and parameter 2 at 6 fit. A container's
            // first table says the same of a run of constants: one scalar register for each. Taken from these two
            // records and that description; not compared shader by shader.
            if (r.resource_class != 2 || r.descriptor_words == 0 || r.offset_words != 0) {
                return text("root constants of a kind not read (class %u, %u words, offset %u)", r.resource_class,
                            r.descriptor_words, r.offset_words);
            }
            l.count = r.descriptor_words;
        }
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

}  // namespace

// Device slot 67: a compute pipeline from finished code (ExCorvus, 2026-12-02: "let's let the compute pipelines
// in"). The program hands a calculating shader of its own as four pieces: two small ones (28 and 20 bytes), the code,
// and the note beside it. The door (vkd3d-xbox, dxil-spirv) writes the card's shader from a container of the
// program's form: a module with the code, two tables and the shader's setup words, and a description part that
// names the thread group. This function lays the four pieces out in that form and changes none of them:
//   - the code piece as the module's code (without the record at its end that only says the code's length);
//   - the note's records as the module's two tables (read_note);
//   - the first small piece's last word as the setup word (COMPUTE_PGM_RSRC2), and its fourth and fifth words as
//     the thread group (low half, high half, the next word's low half);
//   - the count of user registers and the group memory from the setup word itself.
// It reads no instruction: the code is copied, and the door alone turns it into the card's words. The layout was
// tried on 2026-12-02, without the game, on containers that carry the same four pieces together with a
// description part: the thread group read this way was the declared one in all 29. For the program's own requests
// that reading is still a reading; a shader the door refuses stays on the second road (device slot 62).
// Returns the container, or nothing and why.
//
// The first table is the root signature's, by register (ExCorvus, 2026-12-02: "i think we are supposed to sort these
// by register instead of heaps"). The note names only what this one shader uses. What belongs to the root signature
// as a whole is not in it: the resource heap taken by number and the sampler heap taken by number, which the
// program's own containers name in their first table as {5, 0, 1, 0, register} and {6, 0, 1, 0, register}, in the
// register after the last parameter's and the one after that. They are added here from the root signature the
// request names (next_register, flags), when the shader's setup word counts that register among its own. Until this
// was added, shaders laid out here were turned away for "a user register its table does not name" three times as
// often as on the second road (port starts of 22:42 to 22:57).
//
// The form is the one AMD's published FSR uses for its own passes (FidelityFX SDK, the backend's pipeline function,
// read 2026-12-02): a shader's list of what it uses and its root signature are one unit, arranged by register. So
// the head of the first table also comes from the root signature: every one of its fixed samplers, as the
// program's own containers list them ({4, 0, 0, the sampler's register, its number in the second byte}; they arrive
// as one table in s0:s1), whether this shader uses them or not. The note's own fixed-sampler lines are then left
// out of the first table; its lines stay the second table.
std::vector<std::uint8_t> door_container_of_pieces(const std::vector<std::uint8_t> piece[4], unsigned next_register,
                                                   unsigned signature_flags,
                                                   const std::vector<UINT>* fixed_registers,
                                                   const std::vector<UINT>* constants, std::string& why) {
    using namespace whiwhi::weave;
    std::vector<std::uint8_t> none;
    if (piece[0].size() != 0x1c || piece[2].size() % 4 != 0) {
        why = text("the pieces are not of the sizes read (%zu, %zu, %zu, %zu bytes)", piece[0].size(), piece[1].size(),
                   piece[2].size(), piece[3].size());
        return none;
    }
    ModuleTables tables;
    const std::string note_why = read_note(piece[3], tables);
    if (!note_why.empty()) {
        why = "its note: " + note_why;
        return none;
    }
    const std::uint32_t small3 = word_at(piece[0], 12), small4 = word_at(piece[0], 16), setup = word_at(piece[0], 24);
    const std::uint32_t threads[3] = {small3 & 0xffff, small3 >> 16, small4 & 0xffff};
    if (!threads[0] || !threads[1] || !threads[2]) {
        why = text("the first small piece's words %08x %08x name no thread group", small3, small4);
        return none;
    }
    if (next_register && fixed_registers) {
        std::vector<ModuleLayoutEntry> by_register;
        for (std::size_t k = 0; k < fixed_registers->size() && k < 256; ++k) {
            ModuleLayoutEntry fixed;
            fixed.kind = 4;
            fixed.shader_register = (*fixed_registers)[k];
            fixed.fixed_index = static_cast<std::uint8_t>(k);
            fixed.last = static_cast<std::uint32_t>(k) << 8;
            by_register.push_back(fixed);
        }
        for (ModuleLayoutEntry e : tables.layout) {
            if (e.kind == 4) {
                continue;
            }
            // Root constants: how many values there are is the root signature's to say. The note's own number was
            // taken as that count and is not it (the pair check, port start of 23:44 on 2026-12-02: the note gave 4
            // where the program's own container, for the same root signature, has 1).
            if (e.kind == 0 && constants && e.fixed_index < constants->size() && (*constants)[e.fixed_index]) {
                e.count = (*constants)[e.fixed_index];
            }
            by_register.push_back(e);
        }
        tables.layout = by_register;
    }
    if (next_register) {
        const unsigned user_registers = (setup >> 1) & 31;
        unsigned at = next_register;
        for (const unsigned kind : {5u, 6u}) {
            const unsigned flag = kind == 5 ? D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED
                                            : D3D12_ROOT_SIGNATURE_FLAG_SAMPLER_HEAP_DIRECTLY_INDEXED;
            if (!(signature_flags & flag)) {
                continue;
            }
            const unsigned reg = at++;
            bool named = reg >= user_registers;  // not one of this shader's registers: nothing to name
            for (const ModuleLayoutEntry& e : tables.layout) {
                named = named || (e.kind != 4 && e.scalar_register == reg);
            }
            if (!named) {
                ModuleLayoutEntry heap;
                heap.kind = kind;
                heap.count = 1;
                heap.scalar_register = static_cast<std::uint8_t>(reg);
                heap.last = reg;
                tables.layout.push_back(heap);
            }
        }
    }

    using Bytes = std::vector<std::uint8_t>;
    const auto put32 = [](Bytes& b, std::uint32_t v) {
        for (int shift = 0; shift < 32; shift += 8) {
            b.push_back(static_cast<std::uint8_t>(v >> shift));
        }
    };
    const auto set32 = [](Bytes& b, std::size_t at, std::uint32_t v) { std::memcpy(b.data() + at, &v, 4); };
    const auto put_tag = [](Bytes& b, const char* tag) { b.insert(b.end(), tag, tag + 4); };

    // The module, in the layout shader_program.hpp describes: header, record, the setup words, the code, the first
    // table, the second table, the name record.
    constexpr std::size_t kRecordAt = 0xC0, kCodeAt = 0x150;
    Bytes m;
    put_tag(m, "FSSM");
    put32(m, 0x101);
    put32(m, 0);
    put32(m, 0);
    put32(m, 6);
    put32(m, 0);
    while (m.size() < 0x78) {
        put32(m, 0xDEADBEEFu);
    }
    set32(m, 0x70, static_cast<std::uint32_t>(kRecordAt - 0x10));  // the place a calculating shader's module uses
    set32(m, 0x74, 0);
    while (m.size() < kCodeAt) {
        put32(m, 0);
    }
    // The code piece is: the program; filler words; one record of five words; filler to the piece's end. The record
    // (looked at with ExCorvus's word, 2026-12-02, in the 29 passes of the installation's library: only these five
    // words, nothing of the program) is {a word, 0, 0, 0, 0}, and the word is 1 in its low byte and, above it, twice
    // the number of words of the program and five more. So it says how long the code is; it is a description, not
    // something a shader computes with. A module of the program's has no such record (only filler follows its
    // program), so the module gets the piece up to the record, and the record is checked first: where it does not
    // say exactly the length of what lies before it, the shader is not laid out.
    const std::size_t code_words = piece[2].size() / 4;
    std::size_t record = code_words;
    while (record > 0 && word_at(piece[2], (record - 1) * 4) == kModuleFillerWord) {
        --record;  // the filler after the record
    }
    const bool has_record = record >= 5 && record < code_words && word_at(piece[2], (record - 1) * 4) == 0 &&
                            word_at(piece[2], (record - 2) * 4) == 0 && word_at(piece[2], (record - 3) * 4) == 0 &&
                            word_at(piece[2], (record - 4) * 4) == 0;
    if (!has_record) {
        why = "the code piece does not end as the ones read do (a record of five words, then filler)";
        return none;
    }
    record -= 5;  // the record's first word
    const std::uint32_t length_word = word_at(piece[2], record * 4);
    const std::size_t program_words = (length_word >> 8) / 2 >= 5 ? (length_word >> 8) / 2 - 5 : 0;
    bool only_filler = (length_word & 0xff) == 1 && (length_word >> 8) % 2 == 0 && program_words > 0 &&
                       program_words + 5 <= record;
    for (std::size_t i = program_words; only_filler && i < record; ++i) {
        only_filler = word_at(piece[2], i * 4) == kModuleFillerWord;
    }
    if (!only_filler) {
        why = text("the code piece's record (%08x) does not say the length of the program before it", length_word);
        return none;
    }
    m.insert(m.end(), piece[2].begin(), piece[2].begin() + record * 4);
    while ((m.size() - kCodeAt) % 64) {
        put32(m, kModuleFillerWord);
    }
    const std::size_t code_bytes = m.size() - kCodeAt;
    const std::size_t first_at = m.size();
    for (const ModuleLayoutEntry& e : tables.layout) {
        put32(m, e.kind);
        put32(m, e.offset_words);
        put32(m, e.kind == 0 ? e.count : e.kind == 4 ? 0u : 1u);  // as the program's own tables have it
        put32(m, e.shader_register);
        put32(m, static_cast<std::uint32_t>(e.scalar_register) | (static_cast<std::uint32_t>(e.fixed_index) << 8));
    }
    const std::size_t second_at = m.size();
    for (const ModuleResourceEntry& r : tables.resources) {
        put32(m, r.first);
        put32(m, r.offset_words);
        put32(m, r.shader_register);
        put32(m, r.word3);
        put32(m, r.last);
    }
    const std::size_t name_at = m.size();
    static const char kName[] = "from_the_four_pieces_of_slot_67";
    const std::uint32_t length = static_cast<std::uint32_t>(sizeof(kName) - 1);
    put32(m, 0);
    put32(m, 0);
    put32(m, 0xFFFFFFFFu);
    put32(m, 0);
    put32(m, length << 16);
    m.insert(m.end(), kName, kName + length);
    set32(m, 8, static_cast<std::uint32_t>(m.size() - 16));
    set32(m, kRecordAt, static_cast<std::uint32_t>(kCodeAt - 0x10));
    set32(m, kRecordAt + 8, static_cast<std::uint32_t>(code_bytes));
    set32(m, kRecordAt + 0x28, static_cast<std::uint32_t>(first_at - 0x10));
    set32(m, kRecordAt + 0x30, tables.resources.empty() ? 0xDEADBEEFu : static_cast<std::uint32_t>(second_at - 0x10));
    set32(m, kRecordAt + 0x38, static_cast<std::uint32_t>(tables.layout.size()));
    set32(m, kRecordAt + 0x3C, static_cast<std::uint32_t>(tables.resources.size()));
    set32(m, kRecordAt + 0x60, static_cast<std::uint32_t>(name_at - 0x10));
    set32(m, kRecordAt + 0x68, 1);
    set32(m, kRecordAt + 0x6C, 20 + length);
    set32(m, kRecordAt + 0x14, ((setup >> 1) & 31) << 16);    // the user registers the setup word counts
    set32(m, kRecordAt + 0x4C, ((setup >> 15) & 0x1ff) * 512);  // the group memory it reserves
    set32(m, kRecordAt + 0x70, 0xDEADBEEFu);
    set32(m, kRecordAt + 0x74, 0xDEADBEEFu);
    set32(m, kRecordAt + 0x78, setup);
    for (int i = 0; i < 3; ++i) {
        set32(m, kRecordAt + 0x7C + 4 * i, threads[i]);
    }

    // The module packed as the program's containers pack theirs: 'XBCH' around one zlib stream (stored blocks).
    Bytes stream = {0x78, 0x01};
    for (std::size_t at = 0; at < m.size();) {
        const std::size_t n = std::min<std::size_t>(m.size() - at, 65535);
        stream.push_back(at + n == m.size() ? 1 : 0);
        stream.push_back(static_cast<std::uint8_t>(n));
        stream.push_back(static_cast<std::uint8_t>(n >> 8));
        stream.push_back(static_cast<std::uint8_t>(~n));
        stream.push_back(static_cast<std::uint8_t>(~n >> 8));
        stream.insert(stream.end(), m.begin() + at, m.begin() + at + n);
        at += n;
    }
    std::uint32_t a = 1, b = 0;
    for (const std::uint8_t c : m) {
        a = (a + c) % 65521;
        b = (b + a) % 65521;
    }
    for (int shift = 24; shift >= 0; shift -= 8) {
        stream.push_back(static_cast<std::uint8_t>(((b << 16) | a) >> shift));
    }
    Bytes block;
    put_tag(block, "XBCH");
    put32(block, 3);
    put32(block, static_cast<std::uint32_t>(stream.size()));
    put32(block, 0);
    put32(block, static_cast<std::uint32_t>(m.size()));
    put32(block, 0);
    block.insert(block.end(), stream.begin(), stream.end());
    Bytes words7;
    for (const std::uint32_t w : {0x00050066u, 0x80000000u, 0x4C495844u, 0x106u, 0x10u, 4u, 0x43424F4Eu}) {
        put32(words7, w);
    }
    const Bytes words12(16, 0);

    // The 'DXIL' part: the public program header, the directory, the entries, and "NOBC" where bitcode would be.
    Bytes dxil;
    put32(dxil, 0x00050060);
    put32(dxil, 0);
    put_tag(dxil, "DXIL");
    put32(dxil, 0x100);
    put32(dxil, 0);
    put32(dxil, 4);
    put_tag(dxil, "XDAT");
    put32(dxil, 3);
    put32(dxil, 3 * 12);
    std::uint32_t at = static_cast<std::uint32_t>(dxil.size() + 3 * 12);
    const Bytes* entries[3] = {&words12, &block, &words7};
    const std::uint32_t kinds[3] = {0x12, 0x0D, 0x07};
    for (int i = 0; i < 3; ++i) {
        put32(dxil, kinds[i]);
        put32(dxil, at);
        put32(dxil, static_cast<std::uint32_t>(entries[i]->size()));
        at += static_cast<std::uint32_t>(entries[i]->size());
    }
    for (const Bytes* e : entries) {
        dxil.insert(dxil.end(), e->begin(), e->end());
    }
    while (dxil.size() % 4) {
        dxil.push_back(0);
    }
    set32(dxil, 16, static_cast<std::uint32_t>(dxil.size() - 8));
    put_tag(dxil, "NOBC");
    set32(dxil, 4, static_cast<std::uint32_t>(dxil.size() / 4));

    // The container: a description part ('PSV0': the stage and the thread group, nothing else) and the 'DXIL' part.
    Bytes out;
    put_tag(out, "DXBC");
    for (int i = 0; i < 16; ++i) {
        out.push_back(0);
    }
    put32(out, 1);
    put32(out, 0);
    put32(out, 2);
    const std::size_t table = out.size();
    put32(out, 0);
    put32(out, 0);
    set32(out, table, static_cast<std::uint32_t>(out.size()));
    put_tag(out, "PSV0");
    put32(out, 60);
    put32(out, 52);  // the size of the runtime information, then the information
    const std::size_t info = out.size();
    for (int i = 0; i < 13; ++i) {
        put32(out, 0);
    }
    out[info + 24] = 5;  // the stage: a calculating shader
    for (int i = 0; i < 3; ++i) {
        set32(out, info + 36 + 4 * i, threads[i]);
    }
    put32(out, 0);  // no resource records
    while (out.size() % 4) {
        out.push_back(0);
    }
    set32(out, table + 4, static_cast<std::uint32_t>(out.size()));
    put_tag(out, "DXIL");
    put32(out, static_cast<std::uint32_t>(dxil.size()));
    out.insert(out.end(), dxil.begin(), dxil.end());
    set32(out, 0x18, static_cast<std::uint32_t>(out.size()));

    // Read back with the weave's own readers of the program's containers: what was laid out must be found again,
    // piece for piece, before anything is handed on.
    const PackedProgram packed = read_packed_program(out.data(), out.size());
    if (!packed.ok()) {
        why = "the laid-out container does not read back: " + packed.reason;
        return none;
    }
    const ModuleProgram program = find_module_program(packed.bytes.data(), packed.bytes.size());
    if (!program.found) {
        why = "the laid-out module's program is not found again: " + program.reason;
        return none;
    }
    const ModuleTables back = read_module_tables(packed.bytes.data(), packed.bytes.size(), program);
    if (!back.found || !back.understood || back.layout.size() != tables.layout.size() ||
        back.resources.size() != tables.resources.size()) {
        why = "the laid-out module's tables do not read back: " +
              (!back.found ? back.reason : !back.understood ? back.not_understood : std::string("another count"));
        return none;
    }
    if (program.code_offset != kCodeAt || program.code_bytes != code_bytes || program.program_bytes > piece[2].size() ||
        std::memcmp(packed.bytes.data() + program.code_offset, piece[2].data(), program.program_bytes) != 0) {
        why = "the laid-out module's code is not the code piece handed in";
        return none;
    }
    return out;
}


// Device slot 67's method. The description: the root signature, then the four pieces as (address, length) pairs.
// The pieces are laid out for the door (door_container_of_pieces) and handed to the PC device with the root
// signature the program names, the same way the second road hands its container (device slot 62). A pipeline the
// door makes is the answer. A shader the door cannot make yet is answered "not yet" (E_PENDING), and the program
// takes the second road for it, as before.
// The log: the first three made, the first three not yet with their reason, and one line of counts at every power
// of two. Nothing is read or written down request by request (AGENTS.md rules 10 and 13).
// Still a debt (rule 13): the pipeline is made inside the program's request, as at device slot 62.
HRESULT __stdcall slot67_door(Wrap* self, const void* description, const GUID*, void** out, void*, void*, void*,
                              void*, void*) {
    static std::atomic<unsigned long long> asked{0}, reached{0};
    static std::atomic<int> shown_made{0}, shown_not{0};
    if (out && can_read(out, sizeof(void*))) {
        *out = nullptr;
    }
    std::string why;
    std::vector<std::uint8_t> laid;
    void* made = nullptr;
    const auto* base = static_cast<const std::uint8_t*>(description);
    if (!out || !base || !can_read(base, 8 + 4 * 16)) {
        why = "the description cannot be read";
    } else {
        void* signature = nullptr;
        std::memcpy(&signature, base, 8);
        std::vector<std::uint8_t> piece[4];
        for (int i = 0; i < 4 && why.empty(); ++i) {
            std::uint64_t pointer = 0, length = 0;
            std::memcpy(&pointer, base + 8 + i * 16, 8);
            std::memcpy(&length, base + 16 + i * 16, 8);
            if (!pointer || !length) {
                continue;  // laid out or refused by its size below
            }
            if (length > (16u << 20) || !can_read(reinterpret_cast<const void*>(pointer), length)) {
                why = text("piece %d cannot be read", i);
                break;
            }
            piece[i].resize(static_cast<std::size_t>(length));
            if (!copy_guarded(piece[i].data(), reinterpret_cast<const void*>(pointer), piece[i].size())) {
                why = text("piece %d cannot be read", i);
            }
        }
        if (why.empty()) {
            const Wrap* const named = signature && is_wrap(signature) ? static_cast<const Wrap*>(signature) : nullptr;
            laid = door_container_of_pieces(piece, named ? named->layout_next_register : 0u,
                                            named ? named->layout_flags : 0u,
                                            named ? &named->layout_fixed_registers : nullptr,
                                            named ? &named->layout_constants : nullptr, why);
        }
        if (!laid.empty()) {
            D3D12_COMPUTE_PIPELINE_STATE_DESC through{};
            through.pRootSignature = static_cast<ID3D12RootSignature*>(to_pc(signature));
            through.CS.pShaderBytecode = laid.data();
            through.CS.BytecodeLength = laid.size();
            if (!through.pRootSignature) {
                why = "the request names no root signature the PC device knows";
            } else {
                const HRESULT hr = static_cast<ID3D12Device*>(self->pc)->CreateComputePipelineState(
                    &through, *pc_identifier(kPipeline), &made);
                if (hr != 0 || !made) {
                    made = nullptr;
                    why = text("the door's reading stopped (the PC device answered 0x%lx; the door's own line says where)",
                               static_cast<unsigned long>(hr));
                }
            }
        }
    }
    const unsigned long long n = asked.fetch_add(1) + 1;
    unsigned long long on_card = reached.load();
    if (made) {
        Wrap* const wrapped = wrap_kind(made, kPipeline);
        keep_thread_group(wrapped, laid.data(), laid.size());
        // The door's fingerprint of the container, as device slot 62 sets it: a list that runs a job with this
        // pipeline is known to have run a calculating job of the program's (the lens's eye waits for that).
        unsigned long long print = 1469598103934665603ull;
        for (const std::uint8_t b : laid) {
            print = (print ^ b) * 1099511628211ull;
        }
        wrapped->shader_print = print ? print : 1;
        wrapped->shader_bytes = laid.size();
        *out = wrapped;
        on_card = reached.fetch_add(1) + 1;
        if (shown_made.load(std::memory_order_relaxed) < 3 && few(shown_made, 3)) {
            logf("device slot 67, %.1f s: a calculating shader of the program's, handed over as finished code, is on "
                 "the graphics card, written by the door (thread group %u x %u x %u)\n",
                 flow::run_seconds(), wrapped->thread_group[0], wrapped->thread_group[1], wrapped->thread_group[2]);
        }
    } else if (shown_not.load(std::memory_order_relaxed) < 3 && few(shown_not, 3)) {
        logf("device slot 67, %.1f s: a calculating shader handed over as finished code: %s - the answer given is "
             "E_PENDING, and the program goes on by its second road\n",
             flow::run_seconds(), why.c_str());
    }
    if ((n & (n - 1)) == 0 && n >= 16) {
        logf("device slot 67: %llu asked; %llu on the graphics card, %llu by the second road\n", n, on_card,
             n - on_card);
    }
    return made ? 0 : static_cast<HRESULT>(0x8000000AL);  // E_PENDING
}

}  // namespace first_way

HRESULT __stdcall w_device_stream_pipeline(Wrap* self, const void* desc, const GUID* riid, void** out, void*, void*,
                                           void*, void*, void*) {
    static std::atomic<unsigned long long> asked{0}, made{0}, held{0}, unread{0};
    const unsigned long long n = ++asked;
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
    std::string stages;  // the shader stages the stream names, as words
    std::string reason;
    HRESULT hr = 0x80070057L;  // E_INVALIDARG
    std::vector<std::uint8_t> copy;
    std::vector<std::size_t> signature_at;
    void* game_signature = nullptr;
    unsigned topology_type = 0xFFFFFFFFu;  // none named
    void* const returns_to = _ReturnAddress();
    // Every shader stage the stream names, as the program gave it: nothing of them is changed or rewritten here.
    std::vector<unchanged::Stage> named;
    bool has_vertex = false;
    const bool readable =
        out && stream && size >= 8 && size <= 0x10000 && can_read(stream, static_cast<std::size_t>(size));
    if (!readable) {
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
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS:
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DS:
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_HS:
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_GS:
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_CS:
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_AS:
            case D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_MS: {
                D3D12_SHADER_BYTECODE code;
                std::memcpy(&code, payload, sizeof(code));
                if (!code.pShaderBytecode && !code.BytecodeLength) {
                    break;
                }
                const bool vertex = type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VS;
                const bool pixel = type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS;
                const char* const stage = vertex ? "VS" : pixel ? "PS"
                                          : type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DS ? "DS"
                                          : type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_HS ? "HS"
                                          : type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_GS ? "GS"
                                          : type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_CS ? "CS"
                                          : type == D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_AS ? "AS" : "MS";
                if (!code.pShaderBytecode || code.BytecodeLength > 0x1000000 ||
                    !can_read(code.pShaderBytecode, static_cast<std::size_t>(code.BytecodeLength))) {
                    reason = std::string(stage) + " shader: its bytes cannot be read";
                    break;
                }
                // The stage stays in the stream as the program gave it: the PC device reads it during its call.
                named.push_back({code.pShaderBytecode, static_cast<unsigned long long>(code.BytecodeLength)});
                stages += (stages.empty() ? "" : " ") + std::string(stage);
                has_vertex = has_vertex || vertex;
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
                    reason = "the stream names a cached pipeline the program brought";
                }
                break;
            }
            default:
                break;
            }
            at += whole;
        }
        if (reason.empty() && named.empty()) {
            reason = "the stream names no shader";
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
    }
    if (readable && reason.empty()) {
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
            if (hr == 0 && state) {
                *out = wrap_kind(state, kPipeline);
                // A triangle pipeline can be drawn with the console's rectangle list: its stream is kept for the
                // rectangle pipeline (see "rectangles"), with a copy of each of the program's containers it names.
                if ((topology_type != D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE && topology_type != kConsoleRectangleType) ||
                    !has_vertex) {
                    rectangles::not_kept(state, "its primitive topology type is " + std::to_string(topology_type) +
                                                    (has_vertex ? "" : ", and it has no vertex shader"));
                } else {
                    rectangles::remember(state, copy, nullptr, nullptr, 0, true);
                }
            } else {
                char text[96];
                std::snprintf(text, sizeof(text), "the PC device answered 0x%08lx (the door's line says where)",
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
    // A stream that could be read and is not on the graphics card: the program gets the PC device's own answer and
    // no object (ExCorvus, 2026-12-03: "we cannot bypass anything. why are we doing that"; "it's all of them"). Until
    // now it got an object with nothing behind it and the answer success, and its draws came to nothing (AGENTS.md
    // rule 4: no success for work that was not done). Where the PC device was not asked (the stream names no root
    // signature this library made), the answer is the one Windows gives for a description it cannot take.
    bool is_held = false, copied = true;
    if (readable && !reason.empty()) {
        if (out) {
            *out = nullptr;
        }
        is_held = true;
        if (hr == 0) {
            hr = E_INVALIDARG;
        }
        (void)named;
        note_pipeline_refusal(reason);
    }
    if (readable) {
    }
    if (is_held) {
        const unsigned long long h = ++held;
        if (h <= 8 || (h & (h - 1)) == 0) {
            logf("device slot 86 #%llu: a drawing pipeline of the program's (stages %s, %llu bytes, subobject types "
                 "%s%s) is not on the graphics card: %s - the program is given that answer, 0x%08lx, and no object; so "
                 "far %llu on the card, %llu not (returns to %p)\n",
                 n, stages.empty() ? "none" : stages.c_str(), size, types.c_str(),
                 copied ? "" : "; a stage's bytes could not be copied", reason.c_str(), static_cast<unsigned long>(hr),
                 made.load(), h, returns_to);
        }
    } else if (hr == 0) {
        const unsigned long long m = ++made;
        if (m <= 8 || (m & (m - 1)) == 0) {
            logf("device slot 86 #%llu: a drawing pipeline of the program's (stages %s, %llu bytes) is on the graphics "
                 "card, its shaders written by the door; so far %llu on the card, %llu held (returns to %p)\n",
                 n, stages.c_str(), size, m, held.load(), returns_to);
        }
    } else {
        const unsigned long long u = ++unread;
        if (u <= 8 || (u & (u - 1)) == 0) {
            logf("device slot 86 #%llu: %s -> 0x%08lx; %llu such calls so far (returns to %p)\n", n, reason.c_str(),
                 static_cast<unsigned long>(hr), u, returns_to);
        }
    }
    (void)riid;
    return hr;
}

// Device slot 14, CreateDescriptorHeap(description, identifier, out). The description is the public 16-byte one
// (type, count, flags, node mask; measured at the image's call). See "descriptor heaps" above for the address
// the image sees. Heap type 4 is not in the public list of heap types; a heap of it is answered not implemented
// (the program makes none in the starts read).
HRESULT __stdcall w_device_slot14(Wrap* self, const D3D12_DESCRIPTOR_HEAP_DESC* desc, const GUID*, void** out, void*,
                                  void*, void*, void*, void*) {
    if (!desc || !out) {
        return 0x80004003L;  // E_POINTER
    }
    *out = nullptr;
    if (static_cast<unsigned>(desc->Type) > 3u) {
        logf("device slot 14: descriptor heap type %u: answered not implemented\n",
             static_cast<unsigned>(desc->Type));
        return 0x80004001L;  // E_NOTIMPL
    }
    ID3D12Device* device = static_cast<ID3D12Device*>(self->pc);
    ID3D12DescriptorHeap* heap = nullptr;
    // Every heap the program makes is one memory with the PC heap, whatever its type and whether shaders see it
    // (ExCorvus, 2026-12-03: "you are sorting heaps"; "remove them"). Until then only the heaps of types 0 and 1 that
    // shaders see were; the others were kept a second time in the graphics library's own memory.
    const bool one_memory = heap_memory::g_on;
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
    *out = wrapped;
    return 0;
}

// Device slot 49 (beyond the public interface), read at the program's one call of it (+0x2478698, in fn 0x2478440, right after the
// device is made): two numbers, 0x11f and 1, and the program does not look at what comes back. It is made only when
// the program presents a second plane of its own size (the byte at 0xa9438f4, in its display record: seen only as a
// Series S, which presents a 1920 x 1080 plane and a 3840 x 2160 plane, with HDR and without) and the system's
// version, asked of the runtime, is 10.0.26100.9628 or newer. Just before the call the program sets a byte of its own (0x765a6d9); with it set, its
// per-frame function (fn 0x162ddb0) no longer asks its own list of names (fn 0x25f3a60) and writes "no" each frame.
// By its shape and by the names in Microsoft's open topic index this is the device's "set a driver hint"
// (ID3D12Device::SetDriverHintX; D3D12XBOX_DRIVER_HINT: "hints passed to the driver to enable specific functions"):
// a hint and its value. Microsoft's public page "Dynamic Power States" names it in the open:
// SetDriverHintX(UINT feature, UINT value), 1 on and 0 off; the one feature it gives is the dynamic power state
// (0xEFF1C1E7). No public page gives 0x11f.
//
// Hint 0x11f goes to the PC's driver as AMD Fluid Motion Frames, the driver's frame generation (ExCorvus,
// 2026-12-03: "Fluid Motion Frames"; "Yes, build it"). On the PC the driver takes a program's switch for its own
// functions through AMD's settings library, ADLX (amdadlx64.dll, installed with AMD's driver); Windows' Direct3D 12
// and vkd3d have no driver hints. The setting is the driver's for the whole PC: it stays as switched when the program
// ends. The driver is asked on a thread of the weave's own, beside the program's flow (AGENTS.md rule 13); the
// program's call returns at once, and the program does not look at what comes back. A hint whose function is not
// known is answered "not yet".
namespace driver_hints {
constexpr unsigned kFluidMotionFrames = 0x11f;

// AMD's settings library in its own layout, as AMD's public SDK gives it (GPUOpen-LibrariesAndSDKs/ADLX: ADLX.h,
// ISystem.h, I3DSettings.h, I3DSettings1.h); nothing of AMD's headers is in the repository. Exports (C):
// ADLXQueryFullVersion(uint64*), ADLXInitialize(uint64 version, IADLXSystem**), ADLXTerminate(). Virtual method
// places, from 0:
//   IADLXInterface               0 Acquire, 1 Release, 2 QueryInterface(const wchar_t* name, void**)
//   IADLXSystem (no base)        7 Get3DSettingsServices(IADLX3DSettingsServices**)
//   IADLX3DSettingsServices1     17 GetAMDFluidMotionFrames(IADLX3DAMDFluidMotionFrames**) (after the 17 places of
//                                IADLX3DSettingsServices; asked for by its name L"IADLX3DSettingsServices1")
//   IADLX3DAMDFluidMotionFrames  3 IsSupported(bool*), 4 IsEnabled(bool*), 5 SetEnabled(bool)
// ADLX_RESULT: ADLX_OK is 0.
using AdlxResult = int;

template <typename... A>
AdlxResult adlx(void* object, int place, A... args) {
    using Method = AdlxResult (*)(void*, A...);
    return (*reinterpret_cast<Method**>(object))[place](object, args...);
}

void adlx_release(void* object) {
    if (object) {
        using Release = long (*)(void*);
        (*reinterpret_cast<Release**>(object))[1](object);
    }
}

void fluid_motion_frames(unsigned value) {
    const bool on = value != 0;
    const HMODULE library = LoadLibraryExW(L"amdadlx64.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!library) {
        logf("device slot 49: hint 0x11f (value %u), Fluid Motion Frames: AMD's settings library amdadlx64.dll is not "
             "in System32 (error %lu); the driver was not asked\n",
             value, GetLastError());
        return;
    }
    using QueryFullVersion = AdlxResult (*)(unsigned long long*);
    using Initialize = AdlxResult (*)(unsigned long long, void**);
    using Terminate = AdlxResult (*)();
    const auto query = reinterpret_cast<QueryFullVersion>(GetProcAddress(library, "ADLXQueryFullVersion"));
    const auto initialize = reinterpret_cast<Initialize>(GetProcAddress(library, "ADLXInitialize"));
    const auto terminate = reinterpret_cast<Terminate>(GetProcAddress(library, "ADLXTerminate"));
    unsigned long long version = 0;
    AdlxResult r = (query && initialize && terminate) ? query(&version) : -1;
    void* system = nullptr;
    if (r == 0) {
        r = initialize(version, &system);
    }
    if (r != 0 || !system) {
        logf("device slot 49: hint 0x11f (value %u), Fluid Motion Frames: AMD's settings library (version "
             "0x%llx) did not start (ADLX answer %d); the driver was not asked\n",
             value, version, r);
        return;
    }
    void* services = nullptr;
    void* services1 = nullptr;
    void* frames = nullptr;
    bool supported = false;
    bool enabled = false;
    const char* step = "the 3D settings";
    r = adlx(system, 7, &services);
    if (r == 0 && services) {
        step = "the 3D settings with Fluid Motion Frames";
        r = adlx(services, 2, L"IADLX3DSettingsServices1", &services1);
    }
    if (r == 0 && services1) {
        step = "Fluid Motion Frames";
        r = adlx(services1, 17, &frames);
    }
    if (r == 0 && frames) {
        step = "whether Fluid Motion Frames is supported";
        r = adlx(frames, 3, &supported);
    }
    if (r == 0 && frames && supported) {
        step = "whether Fluid Motion Frames is on";
        r = adlx(frames, 4, &enabled);
    }
    AdlxResult set = 0;
    const bool change = r == 0 && frames && supported && enabled != on;
    if (change) {
        set = adlx(frames, 5, on);
    }
    if (r != 0 || !frames) {
        logf("device slot 49: hint 0x11f (value %u), Fluid Motion Frames: AMD's settings library answered %d at %s\n",
             value, r, step);
    } else if (!supported) {
        logf("device slot 49: hint 0x11f (value %u), Fluid Motion Frames: AMD's driver says it is not supported on "
             "this graphics card\n",
             value);
    } else if (!change) {
        logf("device slot 49: hint 0x11f (value %u), Fluid Motion Frames: AMD's driver has it %s already\n", value,
             on ? "on" : "off");
    } else {
        logf("device slot 49: hint 0x11f (value %u), Fluid Motion Frames: AMD's driver had it %s; switched %s, "
             "AMD's answer %d\n",
             value, enabled ? "on" : "off", on ? "on" : "off", set);
    }
    adlx_release(frames);
    adlx_release(services1);
    adlx_release(services);
    terminate();
}
}  // namespace driver_hints

HRESULT __stdcall w_device_driver_hint(Wrap* self, unsigned hint, unsigned value) {
    if (hint == driver_hints::kFluidMotionFrames) {
        std::thread(driver_hints::fluid_motion_frames, value).detach();
        return 0;
    }
    static std::atomic<int> shown{0};
    if (few(shown)) {
        logf("device slot 49: the program gives the driver hint 0x%x (value %u; returns to %p; device %p); which of "
             "the driver's functions it switches is not known - answered \"not yet\" (E_PENDING)\n",
             hint, value, _ReturnAddress(), static_cast<void*>(self));
    }
    return static_cast<HRESULT>(0x8000000AL);  // E_PENDING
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
        logf("device slot 48: queue type %u: answered not implemented\n", desc[0]);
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
    return 0;
}

// Device slot 73 is the console's command-list creation (measured at its first call: the device, a 16-byte
// description, the allocator, a fourth argument that was 0, a list identifier that is not public, a place for the result;
// the image then calls two list methods beyond the public interface and Close). The description's first number is the list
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
        logf("device slot 73: list type %u: answered not implemented\n", desc[0]);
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
        static std::once_flag once;
        std::call_once(once, [] {
            logf("WaitFrameEventX: a wait ran out of time; answered the Windows wait-timed-out failure (what "
                 "the console answers here is not known)\n");
        });
        return 0x80070102L;  // HRESULT_FROM_WIN32(WAIT_TIMEOUT)
    }
    if (!(flags & 2u)) {
        sleep_until_us(when);
    } else {
    }
    AcquireSRWLockExclusive(&g_clock.lock);
    if (frame + 1 > g_clock.handed_out[type]) {
        g_clock.handed_out[type] = frame + 1;
    }
    ReleaseSRWLockExclusive(&g_clock.lock);
    *token = frame + 1;
    return 0;
}

// ---- device slot 74: the image registers its page pool with the graphics device ---------------------------
//
// Arguments read off the call: (pool address, pool size in 64 KiB pages, a place for a result the image never
// reads again). The PC work is to make that memory readable by the GPU where it lies: the PC device opens the
// pool's own memory as heaps (ID3D12Device13::OpenExistingHeapFromAddress1; vkd3d-proton does this with a Vulkan
// host-memory import, nothing is copied). The heaps are kept here; nothing is written to the third argument because
// what the console writes there is not known.
//
// In pieces (ExCorvus, 2026-12-03: "Yes, build it"): the graphics library lays one buffer over each heap, and the
// driver takes at most 2 GiB in one buffer (the RX 9070 XT's maxBufferSize; until then every start said "Buffer size
// 4170186752 exceeds maxBufferSize of 2147483648" for the pool of 3,977 MiB). So the pool is opened as heaps of at
// most 2 GiB, one after the other from its start, none overlapping (the driver does not take the same memory over
// twice). The program's addresses stay as they are; each place in the pool lies in exactly one piece. Bytes that
// would lie across the border of two pieces cannot be placed on one heap, and that is said where it happens.
void* g_pool_address = nullptr;
unsigned long long g_pool_bytes = 0;

constexpr unsigned long long kPoolPieceBytes = 2ull << 30;
constexpr unsigned kPoolPiecesMax = 64;
struct PoolPiece {
    unsigned long long offset = 0;  // from the pool's start
    unsigned long long bytes = 0;
    ID3D12Heap* heap = nullptr;
};
PoolPiece g_pool_pieces[kPoolPiecesMax];
std::atomic<unsigned> g_pool_piece_count{0};

bool pool_open() {
    return g_pool_piece_count.load(std::memory_order_acquire) != 0;
}

// The piece of the pool on the card that holds [offset, offset + bytes) of the pool, and where in it they begin;
// null when they lie across the border of two pieces or outside the pool.
ID3D12Heap* pool_piece(unsigned long long offset, unsigned long long bytes, unsigned long long& in_piece) {
    const unsigned count = g_pool_piece_count.load(std::memory_order_acquire);
    const unsigned long long span = bytes ? bytes : 1;
    for (unsigned i = 0; i < count; ++i) {
        const PoolPiece& p = g_pool_pieces[i];
        if (offset >= p.offset && offset - p.offset < p.bytes) {
            if (span > p.bytes - (offset - p.offset)) {
                return nullptr;
            }
            in_piece = offset - p.offset;
            return p.heap;
        }
    }
    return nullptr;
}

// The piece that holds the 64 KiB pool page `page`, and that page's number inside the piece.
ID3D12Heap* pool_piece_of_page(unsigned page, unsigned& page_in_piece) {
    unsigned long long in_piece = 0;
    ID3D12Heap* heap = pool_piece(static_cast<unsigned long long>(page) << 16, 0x10000ull, in_piece);
    page_in_piece = static_cast<unsigned>(in_piece >> 16);
    return heap;
}

bool is_pool_piece(const ID3D12Heap* heap) {
    const unsigned count = g_pool_piece_count.load(std::memory_order_acquire);
    for (unsigned i = 0; heap && i < count; ++i) {
        if (g_pool_pieces[i].heap == heap) {
            return true;
        }
    }
    return false;
}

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
    const unsigned long long wanted = (bytes + kPoolPieceBytes - 1) / kPoolPieceBytes;
    if (wanted > kPoolPiecesMax) {
        device13->Release();
        logf("device slot 74: the pool of %llu MiB would take %llu pieces of at most 2 GiB, more than the %u kept "
             "here - answered that the arguments are not valid\n",
             bytes >> 20, wanted, kPoolPiecesMax);
        return 0x80070057L;
    }
    PoolPiece opened[kPoolPiecesMax];
    unsigned count = 0;
    for (unsigned long long at = 0; at < bytes; at += kPoolPieceBytes) {
        PoolPiece& piece = opened[count];
        piece.offset = at;
        piece.bytes = (std::min)(kPoolPieceBytes, bytes - at);
        hr = device13->OpenExistingHeapFromAddress1(static_cast<std::uint8_t*>(pool_address) + at, piece.bytes,
                                                    __uuidof(ID3D12Heap), reinterpret_cast<void**>(&piece.heap));
        if (hr != 0 || !piece.heap) {
            logf("device slot 74: opening piece %u of the pool's memory (%llu bytes from pool byte %llu) as a heap "
                 "failed (0x%lx) - answered that failure\n",
                 count + 1, piece.bytes, at, static_cast<unsigned long>(hr));
            for (unsigned i = 0; i < count; ++i) {
                opened[i].heap->Release();
            }
            device13->Release();
            return hr ? hr : 0x80004005L;
        }
        ++count;
    }
    device13->Release();
    const unsigned before = g_pool_piece_count.exchange(0, std::memory_order_acq_rel);
    for (unsigned i = 0; i < before; ++i) {
        g_pool_pieces[i].heap->Release();
        g_pool_pieces[i] = PoolPiece{};
    }
    for (unsigned i = 0; i < count; ++i) {
        g_pool_pieces[i] = opened[i];
    }
    g_pool_address = pool_address;
    g_pool_bytes = bytes;
    g_pool_piece_count.store(count, std::memory_order_release);
    logf("device slot 74: the pool's own memory is open on the PC device as %u heap(s) of at most 2 GiB, one after the "
         "other (no copy)\n",
         count);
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
// they are answered with the piece of the pool heap that holds them, and no other memory is opened for them.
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
            // place() has seen that the bytes lie inside one piece of the pool.
            ID3D12Heap* piece =
                pool_piece(pool_address - reinterpret_cast<std::uintptr_t>(g_pool_address), bytes, offset);
            if (!piece) {
                hr = 0x80070057L;  // E_INVALIDARG
            }
            return piece;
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
    if (pool_open() && address >= reinterpret_cast<std::uintptr_t>(g_pool_address) &&
        address + bytes <= reinterpret_cast<std::uintptr_t>(g_pool_address) + g_pool_bytes) {
        const unsigned long long in_pool = address - reinterpret_cast<std::uintptr_t>(g_pool_address);
        if (ID3D12Heap* piece = pool_piece(in_pool, bytes, offset)) {
            return piece;
        }
        static std::atomic<bool> said{false};
        if (!said.exchange(true)) {
            logf("[pool] %llu bytes at 0x%llx (pool byte %llu) lie across the border of two pieces of the pool on the "
                 "card: not placed on one heap; the call that asked answers that (said once)\n",
                 bytes, address, in_pool);
        }
        hr = 0x80070057L;  // E_INVALIDARG
        return nullptr;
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
    if (is_pool_piece(heap)) {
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
    static std::atomic<unsigned long long> refused{0};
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
    if (why[0]) {
        const unsigned long long n = ++refused;
        if (n <= 4 || (n & (n - 1)) == 0) {
            logf("device slot 17: a constant-buffer view NOT made (time %llu): %s; its place is left as it is\n", n, why);
        }
        return;
    }
    const D3D12_CPU_DESCRIPTOR_HANDLE at{static_cast<SIZE_T>(handle_to_pc(destination, false))};
    static_cast<ID3D12Device*>(self->pc)->CreateConstantBufferView(given, at);
    speak_slots(destination, 1, 17);
}

Wrap* wrap_kind(void* pc, int kind);
unsigned public_resource_flags(unsigned flags, const char* where);

// The image writes its own tiling numbers (0x100 and up; 0x105 for a volume) where the public description has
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
        logf("%s: the program's texture layout number 0x%x is not handed on; the PC texture gets the PC device's own "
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
// Taken off the description: the program's layout number and the flag bits whose Windows form is not found yet.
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
// the first piece of the range (and whether the range goes on past that piece), and, when the address lies in one of
// the memory library's ranges for pages, that range with the protection the program named for it. Only read; nothing
// is changed.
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
    using Ranges = unsigned long long (*)(WhiwhiXmemPageRange*, unsigned long long);
    if (const auto ranges = reinterpret_cast<Ranges>(xmem_function("whiwhi_xmem_page_ranges"))) {
        std::vector<WhiwhiXmemPageRange> list(static_cast<std::size_t>(ranges(nullptr, 0)) + 256);
        const unsigned long long count = ranges(list.data(), list.size());
        for (unsigned long long i = 0; i < count && i < list.size(); ++i) {
            const auto base = reinterpret_cast<unsigned long long>(list[i].base);
            if (address >= base && address < base + list[i].bytes) {
                std::snprintf(item, sizeof(item),
                              "; the memory library's range for pages, 0x%llx bytes from 0x%llx, protect 0x%lx",
                              list[i].bytes, base, list[i].protect);
                text += item;
                break;
            }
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
        unsigned long long in_piece = 0;
        ID3D12Heap* const piece = pool_piece(pool_offset, bytes, in_piece);
        if (!piece) {
            if (first_for_format("across two pieces of the pool", static_cast<unsigned>(rows.Format))) {
                logf("device slot 133: the texture at 0x%llx (%llu x %u, format %d) would lie across the border of two "
                     "pieces of the pool on the card (pool page %llu) - a PC texture of its own instead (said once for "
                     "this format)\n",
                     address, static_cast<unsigned long long>(rows.Width), rows.Height, static_cast<int>(rows.Format),
                     pool_offset >> 16);
            }
            return S_FALSE;
        }
        if (on_heap) {
            ID3D12Resource* on_pool = nullptr;
            const HRESULT made = on_heap(static_cast<ID3D12Device*>(self->pc), &rows, piece, in_piece, state,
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

// The numbers face of a shadow picture (see Wrap::numbers_face): a picture of the same shape in the same family of
// format, which compute may write and the card may copy into and out of. A depth format with a stencil part has two
// parts where the numbers have one; that case has no face yet.
void make_numbers_face(ID3D12Device13* device, Wrap* shadow, const D3D12_RESOURCE_DESC1& depth_desc) {
    unsigned format = static_cast<unsigned>(depth_desc.Format);
    if (format == 55) {
        format = 53;  // 16-bit depth -> its family's name
    } else if (format == 40) {
        format = 39;  // 32-bit depth -> its family's name
    }
    if (format != 53 && format != 39) {
        return;
    }
    D3D12_RESOURCE_DESC face{};
    std::memcpy(&face, &depth_desc, sizeof(face));
    face.Format = static_cast<DXGI_FORMAT>(format);
    face.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS | D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    D3D12_HEAP_PROPERTIES heap{};
    heap.Type = D3D12_HEAP_TYPE_DEFAULT;
    heap.CreationNodeMask = 1;
    heap.VisibleNodeMask = 1;
    ID3D12Resource* made = nullptr;
    const HRESULT hr = device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &face,
                                                       D3D12_RESOURCE_STATE_UNORDERED_ACCESS, nullptr,
                                                       __uuidof(ID3D12Resource), reinterpret_cast<void**>(&made));
    if (hr != 0 || !made) {
        logf("device slot 133: the PC device refused the numbers face of a shadow picture (%llu x %u x %u, format "
             "%u): 0x%lx\n",
             static_cast<unsigned long long>(face.Width), face.Height, static_cast<unsigned>(face.DepthOrArraySize),
             format, static_cast<unsigned long>(hr));
        return;
    }
    shadow->numbers_face = made;
    shadow->numbers_parts = static_cast<unsigned>(face.DepthOrArraySize) * static_cast<unsigned>(face.MipLevels);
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
    if (wanted_writable) {
        make_numbers_face(device, wrapped, pc_desc);
    }
    wrapped->console_layout = console_layout;
    placed_textures::note(wrapped);
    *out = wrapped;
    if (wanted_writable) {
        static std::atomic<int> told{0};
        if (told.fetch_add(1) < 8) {
            logf("device slot 133: the texture at 0x%llx (%llu x %u x %u, format %d) is marked 'depth target' and "
                 "'writable by compute' (a shadow picture): made as a depth picture %s (first state 0x%x passed on "
                 "as named)\n",
                 address, static_cast<unsigned long long>(desc->Width), desc->Height,
                 static_cast<unsigned>(desc->DepthOrArraySize), static_cast<int>(desc->Format),
                 wrapped->numbers_face ? "with its numbers face beside it" : "WITHOUT a numbers face yet", layout);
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
    // The Windows console's resource flag 0x20000 says "the video is written here" (ExCorvus, 2026-12-03: "it is the
    // media creation tool"; "the video gets assembled live"; "the console is windows"). Windows' Direct3D 12 has the
    // same number, 0x20000, as a state: D3D12_RESOURCE_STATE_VIDEO_DECODE_WRITE. The console says it in the buffer's
    // flags when the buffer is made, the PC in the buffer's state; so it is given to the PC device as the state.
    constexpr unsigned kConsoleVideoWritten = 0x20000;
    const bool video_written = (static_cast<unsigned>(desc->Flags) & kConsoleVideoWritten) != 0;
    D3D12_RESOURCE_DESC pc_desc = *desc;
    pc_desc.Flags = static_cast<D3D12_RESOURCE_FLAGS>(
        public_resource_flags(static_cast<unsigned>(desc->Flags) & ~kConsoleVideoWritten, "device slot 133"));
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
    // A buffer marked "the video is written here" starts in Windows' state for it; a state the program names itself
    // stays the program's.
    D3D12_RESOURCE_STATES pc_state =
        state == 0xFFFFFFFFu ? D3D12_RESOURCE_STATE_COMMON : static_cast<D3D12_RESOURCE_STATES>(state);
    if (video_written && state == 0xFFFFFFFFu) {
        pc_state = D3D12_RESOURCE_STATE_VIDEO_DECODE_WRITE;
    }
    if (video_written && show) {
        if (state == 0xFFFFFFFFu) {
            logf("device slot 133: the buffer at 0x%llx carries the console's flag 0x20000 (the video is written "
                 "here); the PC device has it in Windows' form, the buffer's state VIDEO_DECODE_WRITE (0x20000)\n",
                 address);
        } else {
            logf("device slot 133: the buffer at 0x%llx carries the console's flag 0x20000 (the video is written "
                 "here) and the program names its own state 0x%x; the buffer starts in the program's state\n",
                 address, state);
        }
    }
    ID3D12Resource* resource = nullptr;
    hr = static_cast<ID3D12Device*>(self->pc)->CreatePlacedResource(heap, offset, &pc_desc, pc_state, clear,
                                                                    __uuidof(ID3D12Resource),
                                                                    reinterpret_cast<void**>(&resource));
    if (hr != 0 || !resource) {
        logf("device slot 133: the PC device refused the buffer placed at 0x%llx (0x%lx): width %llu, alignment "
             "0x%llx, format %d, layout %d, flags 0x%x (as given 0x%x), state 0x%x (as given 0x%x), offset 0x%llx "
             "in the opened memory\n",
             address, static_cast<unsigned long>(hr), static_cast<unsigned long long>(desc->Width),
             static_cast<unsigned long long>(desc->Alignment), static_cast<int>(desc->Format),
             static_cast<int>(desc->Layout), static_cast<unsigned>(pc_desc.Flags),
             static_cast<unsigned>(desc->Flags), static_cast<unsigned>(pc_state), state, offset);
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

// Reading the program's bytes for its textures (file_textures, follow): whether a format is block-compressed, a
// guarded copy, how much is readable, and the bytes behind an address of the view for the graphics side only by the
// program's page record. They were the texture proof's; the proof itself (WHIWHI_TEXTURE_PROOF and its helper
// texture_proof.exe) is taken out (2026-12-03, "declutter").
namespace texture_proof {

bool block_compressed(unsigned format, unsigned& block_bytes, bool& decoded) {
    decoded = format >= 70 && format <= 84;
    block_bytes = ((format >= 70 && format <= 72) || (format >= 79 && format <= 81)) ? 8 : 16;
    return decoded || (format >= 94 && format <= 99);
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

}  // namespace texture_proof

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

void __stdcall w_device_slot70(Wrap* self, const unsigned char* block_a, const unsigned char* block_b,
                               unsigned long long destination) {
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
        }
        // Measuring run: which texture views are asked for - the texture's description (block A, the same
        // structure the texture layout library is handed; old map, not re-read), the view's dimension,
        // and whether the texture's address lies on a 4 KiB boundary. Each different one once, with a count at the
        // end of every power of two of requests. Nothing is answered differently.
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
    speak_slots(destination, 1, 70);
    if (few(shown, 8)) {
        logf("device slot 70: a buffer view of the image's memory at 0x%llx (%llu bytes, format %u, first element "
             "%llu, %u elements) made on the PC device (no copy)\n",
             address, bytes, static_cast<unsigned>(view.Format),
             static_cast<unsigned long long>(view.Buffer.FirstElement), view.Buffer.NumElements);
    }
}

// The image sets resource flag bits above the ones Windows' public D3D12_RESOURCE_FLAGS names. Their Windows form
// is not found yet; they are taken off before the PC device sees the description, and each new set of such bits
// is logged once.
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
            logf("%s: resource flag bits 0x%x are not handed to the PC device yet\n", where,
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
            // Both readings ask the texture library a second time, for the same texture in plain rows, only to
            // compare: a measurement inside the program's size question. Since 2026-12-02 evening they are made only
            // in a measuring run (AGENTS.md rule 13); the answer itself does not use them.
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
        unsigned long long in_piece = 0;
        ID3D12Heap* const piece = pool_piece(offset, bytes, in_piece);
        if (!piece) {
            why = "its block is the pool's, across the border of two pieces of the pool on the card";
            return nullptr;
        }
        made = on_heap(static_cast<ID3D12Device*>(self->pc), &rows, piece, in_piece, state,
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
    }
    return 0;
}

// Device slot 76: a committed resource in the argument order of the public CreateCommittedResource (heap properties,
// heap flags, description, initial state, clear value, identifier, place for the result). Seen at the call of the
// installation's own upscaler (amd_fidelityfx_upscaler_xbox.dll, from its context creation; port starts 2026-12-01
// 23:02): a description 0x30 bytes behind the heap properties on its stack, state 8 (public: written by shaders), no
// clear value, the identifier in the library's own data. No start had the program itself call this slot. Answered by
// the PC device's CreateCommittedResource, the road of device slot 27, with the description's layout number
// and the flag bits whose Windows form is not found yet taken off as at slot 127. Where a piece does not check out the answer is "not yet"
// (E_PENDING) with the reason in the log.
HRESULT __stdcall w_device_slot76(Wrap* self, const D3D12_HEAP_PROPERTIES* properties, unsigned int heap_flags,
                                  const D3D12_RESOURCE_DESC* desc, unsigned int state, const D3D12_CLEAR_VALUE* clear,
                                  const GUID* riid, void** out) {
    if (out) {
        *out = nullptr;
    }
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
    return 0;
}

// Resource slots 8 and 9, Map and Unmap (the public argument lists). A buffer placed over the image's own
// memory IS that memory, so its data pointer is the image's address and nothing has to be done to make it
// readable or to write it back. A texture on the pool's own pages is those pages: its data pointer is where its
// bytes lie. Any other texture the image placed at an address is answered with that address, its memory, and the
// follow carries what is written there onto the card's copy (see "a texture the program placed at an address and
// writes itself"). Every other resource goes to the PC device.
HRESULT __stdcall w_resource_map(Wrap* self, unsigned int subresource, const D3D12_RANGE* range, void** data) {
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
// its page); the pool is open on the PC device in pieces of at most 2 GiB (device slot 74), so the PC buffer is
// placed in the piece that holds the bytes: one memory, nothing copied. When the record names only some of the pages,
// or pool pages that do not follow each other, or bytes across the border of two pieces,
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
        } else if (!pool_open() || !g_pool_address) {
            why = "the program's page pool is not open on the PC device";
        } else if (span > g_pool_bytes || offset > g_pool_bytes - span) {
            why = "it would run past the end of the program's page pool";
        } else if (unsigned long long in_piece = 0; !pool_piece(offset, span, in_piece)) {
            why = "it would lie across the border of two pieces of the pool on the card (one piece takes at most 2 GiB)";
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
// call is handed to the PC queue as the public UpdateTileMappings onto the pool's heaps (device slot 74; Microsoft: a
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

std::vector<WhiwhiXmemPageRange> page_regions() {
    using Ranges = unsigned long long (*)(WhiwhiXmemPageRange*, unsigned long long);
    static const auto list = reinterpret_cast<Ranges>(xmem_function("whiwhi_xmem_page_ranges"));
    std::vector<WhiwhiXmemPageRange> regions;
    if (!list) {
        return regions;
    }
    regions.resize(static_cast<std::size_t>(list(nullptr, 0)) + 256);
    regions.resize(static_cast<std::size_t>(
        std::min<unsigned long long>(list(regions.data(), regions.size()), regions.size())));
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
    std::vector<WhiwhiXmemPageRange> regions;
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
        for (const WhiwhiXmemPageRange& r : regions) {
            const auto base = reinterpret_cast<unsigned long long>(r.base);
            if (at < base || at >= base + r.bytes) {
                continue;
            }
            if (!g_made.exchange(true)) {
                g_protect = r.protect;
                for (const WhiwhiXmemPageRange& same : regions) {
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
    if (!queue || !queue->pc || !pool_open() || !batches) {
        return;
    }
    make_views_for(batches, count);
    // Each page in the order the call names it, with the piece of the pool its pool page lies in (device slot 74) and
    // its place in that piece. A page no longer shown has no piece of its own; it goes with the pages around it.
    struct Page {
        D3D12_TILED_RESOURCE_COORDINATE where{};
        D3D12_TILE_RANGE_FLAGS flag = D3D12_TILE_RANGE_FLAG_NONE;
        ID3D12Heap* piece = nullptr;
        UINT page_in_piece = 0;
    };
    std::map<ID3D12Resource*, std::vector<Page>> by_buffer;
    unsigned long long shown = 0, removed = 0, outside = 0;
    AcquireSRWLockShared(&g_lock);
    const auto note = [&](unsigned long long page, bool show, unsigned pool_page) {
        const unsigned long long at = page << 16;
        Page entry;
        entry.flag = show ? D3D12_TILE_RANGE_FLAG_NONE : D3D12_TILE_RANGE_FLAG_NULL;
        if (show) {
            entry.piece = pool_piece_of_page(pool_page, entry.page_in_piece);
            if (!entry.piece) {
                ++outside;  // a pool page past the pool's end lies in no piece; it is not shown
                return;
            }
        }
        for (const View& v : g_views) {
            if (at < v.base || at >= v.base + v.bytes) {
                continue;
            }
            for (const Window& w : v.windows) {
                if (!w.buffer || at < w.base || at >= w.base + w.bytes) {
                    continue;
                }
                entry.where.X = static_cast<UINT>((at - w.base) / kTile);
                by_buffer[w.buffer].push_back(entry);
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
    ID3D12Heap* const first_piece = g_pool_pieces[0].heap;
    // One UpdateTileMappings takes one heap: the pages of a buffer go in runs that keep the call's order, a new run
    // where the next shown page lies in another piece of the pool.
    for (auto& [buffer, pages] : by_buffer) {
        std::size_t from = 0;
        while (from < pages.size()) {
            ID3D12Heap* piece = nullptr;
            std::size_t to = from;
            for (; to < pages.size(); ++to) {
                if (pages[to].piece && piece && pages[to].piece != piece) {
                    break;
                }
                if (pages[to].piece) {
                    piece = pages[to].piece;
                }
            }
            const UINT n = static_cast<UINT>(to - from);
            std::vector<D3D12_TILED_RESOURCE_COORDINATE> where(n);
            std::vector<D3D12_TILE_REGION_SIZE> sizes(n);
            std::vector<D3D12_TILE_RANGE_FLAGS> flags(n);
            std::vector<UINT> places(n);
            std::vector<UINT> ones(n, 1);
            for (UINT i = 0; i < n; ++i) {
                where[i] = pages[from + i].where;
                sizes[i].NumTiles = 1;
                flags[i] = pages[from + i].flag;
                places[i] = pages[from + i].page_in_piece;
            }
            pc->UpdateTileMappings(buffer, n, where.data(), sizes.data(), piece ? piece : first_piece, n, flags.data(),
                                   places.data(), ones.data(), D3D12_TILE_MAPPING_FLAG_NONE);
            from = to;
        }
    }
    static std::atomic<unsigned long long> calls{0};
    const unsigned long long c = ++calls;
    if (c <= 4 || (c & (c - 1)) == 0) {
        logf("[view on card] page-table call %llu handed to the PC queue: %llu page(s) shown, %llu no longer shown, "
             "in %zu reserved buffer(s)%s\n",
             c, shown, removed, by_buffer.size(), outside ? " (some pool pages lie past the pool's end)" : "");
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
             pool_open() ? "" : " (the pool is NOT open on the PC device, so the record has nothing behind it)");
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

// The planes of one present laid as the Windows console's display lays them (ExCorvus, 2026-12-01: "it continuously
// folders them to the front of the screen"; "if the answer is correct, we still have to use the correct answer xP").
// As a Series S the program presents two planes at every present: plane 0 (1920 x 1080) and plane 1 (3840 x 2160, its
// menus and loading screens are seen there). Until 2026-12-01 13:50 the weave showed only plane 0: black. Then until
// 16:10 it laid plane 1 over plane 0, as the public descriptions below assume (none of them measured the order; in
// Microsoft's public sample a second plane is the copy for game recording); then until 2026-12-03 plane 1 lay at the
// bottom and plane 0 over it (ExCorvus: "we should make them be swapped from the get go"); since 2026-12-03 plane 0
// lies at the bottom again and plane 1 over it (ExCorvus: "you need to work from inside out").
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
            logf("PresentX: %u planes laid into a picture of %llu x %u: plane 0 at the bottom, each further one over it\n",
                 laid_count, static_cast<unsigned long long>(shown_desc.Width), shown_desc.Height);
        }
        // The order, from inside out (ExCorvus, 2026-12-03, the intro playing and the window black: "i think you are
        // not putting the layers correctly. you need to work from inside out"; "The two planes"): plane 0, the scene,
        // is the innermost and lies at the bottom; each further plane is laid over it with its own transparency. The
        // pass lays its first entry opaque and each further one over it, so the planes are handed to it as they come.
        // From 2026-12-01 16:10 to this day they were handed the other way round (plane 1 at the bottom), decided when
        // the intro was empty; the start of 03:17 on 2026-12-03 showed it had not been playing then.
        shown_desc.Format = desc.Format;
    }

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
                const D3D12_RANGE nothing{0, 0};
                read_back->Unmap(0, &nothing);
            } else {
                logf("[picture] present %llu: the copy to read it back did not finish or could not be read\n",
                     p.shown);
            }
        } else if (p.shown <= 3 || (p.shown & (p.shown - 1)) == 0) {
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
         {67, reinterpret_cast<void*>(&first_way::slot67_door)},  // compute pipeline from finished code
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

void __stdcall whiwhi_d3d12_report_last_frames(void) {
    report_last_frames();
}

unsigned long long __stdcall whiwhi_d3d12_report_image_writes(void) {
    log_pipeline_refusals();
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

// FSR redirect (ExCorvus, 2026-12-03: "you need to redirect them, not WRITE THEM DOWN"; "THEY ARE PC OBJECTS THERE
// IS NO REASON TO RETRANSLATE IT ONLY TO TELL TO MY FSR THROUGH THE CORRECT INPUTS"). The program's five FidelityFX
// calls (own_process.cpp points them here when AMD's Direct3D FSR lies beside the program) go to AMD's Direct3D FSR
// loader, each with the inputs it can take: where a description names one of the weave's objects, the PC object
// behind it; the program's description of its graphics device (type 0x1000002, the device at +16) under the public
// Direct3D 12 number (0x2) with the PC device. The descriptions are copies, so the program's own memory is not
// written; nothing else in them changes and nothing is written down. After a dispatch the descriptor heaps the
// program last set on its command list are set on it again, since FSR sets its own on that list.
namespace fsr_redirect {

HMODULE loader() {
    static const HMODULE m = [] {
        char program[MAX_PATH] = {};
        const DWORD n = GetModuleFileNameA(nullptr, program, MAX_PATH);
        if (!n || n >= MAX_PATH) {
            return static_cast<HMODULE>(nullptr);
        }
        std::string folder(program, n);
        folder.erase(folder.find_last_of("\\/") + 1);
        return LoadLibraryExA((folder + "amd_fidelityfx_loader_dx12.dll").c_str(), nullptr,
                              LOAD_WITH_ALTERED_SEARCH_PATH);
    }();
    return m;
}

template <typename F>
F fn(const char* name) {
    const HMODULE m = loader();
    return m ? reinterpret_cast<F>(GetProcAddress(m, name)) : nullptr;
}

constexpr unsigned long long kConsoleDevice = 0x01000002ull;
constexpr unsigned long long kPcDevice = 0x00000002ull;
constexpr std::size_t kMost = 512;

struct Inputs {
    std::vector<std::vector<unsigned char>> nodes;
    void* head = nullptr;
    Wrap* list = nullptr;
};

Inputs pc_inputs(const void* desc) {
    Inputs s;
    s.nodes.reserve(16);
    const unsigned char* p = static_cast<const unsigned char*>(desc);
    unsigned char* before = nullptr;
    for (int i = 0; p && i < 16; ++i) {
        std::size_t n = kMost;
        while (n > 16 && !can_read(p, n)) {
            n -= 16;
        }
        if (n < 16 || !can_read(p, n)) {
            break;
        }
        s.nodes.emplace_back(kMost, 0);
        unsigned char* mine = s.nodes.back().data();
        std::memcpy(mine, p, n);
        unsigned long long type = 0;
        std::memcpy(&type, mine, 8);
        if (type == kConsoleDevice && n >= 24) {
            void* named = nullptr;
            std::memcpy(&named, mine + 16, 8);
            if (is_wrap(named) && static_cast<Wrap*>(named)->pc) {
                std::memcpy(mine, &kPcDevice, 8);
                std::memcpy(mine + 16, &static_cast<Wrap*>(named)->pc, 8);
            }
        } else {
            for (std::size_t at = 16; at + 8 <= n; at += 8) {
                void* value = nullptr;
                std::memcpy(&value, mine + at, 8);
                if (!is_wrap(value) || !static_cast<Wrap*>(value)->pc) {
                    continue;
                }
                Wrap* w = static_cast<Wrap*>(value);
                if (w->kind_id == kList && !s.list) {
                    s.list = w;
                }
                std::memcpy(mine + at, &w->pc, 8);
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

}  // namespace fsr_redirect

extern "C" __declspec(dllexport) unsigned int whiwhi_ffx_ffxCreateContext(void* context, void* desc,
                                                                          const void* callbacks) {
    using F = unsigned int (*)(void*, void*, const void*);
    static const F f = fsr_redirect::fn<F>("ffxCreateContext");
    fsr_redirect::Inputs s = fsr_redirect::pc_inputs(desc);
    return f ? f(context, s.head ? s.head : desc, callbacks) : 1u;
}

extern "C" __declspec(dllexport) unsigned int whiwhi_ffx_ffxDestroyContext(void* context, const void* callbacks) {
    using F = unsigned int (*)(void*, const void*);
    static const F f = fsr_redirect::fn<F>("ffxDestroyContext");
    return f ? f(context, callbacks) : 1u;
}

extern "C" __declspec(dllexport) unsigned int whiwhi_ffx_ffxQuery(void* context, void* desc) {
    using F = unsigned int (*)(void*, void*);
    static const F f = fsr_redirect::fn<F>("ffxQuery");
    fsr_redirect::Inputs s = fsr_redirect::pc_inputs(desc);
    return f ? f(context, s.head ? s.head : desc) : 1u;
}

extern "C" __declspec(dllexport) unsigned int whiwhi_ffx_ffxConfigure(void* context, const void* desc) {
    using F = unsigned int (*)(void*, const void*);
    static const F f = fsr_redirect::fn<F>("ffxConfigure");
    fsr_redirect::Inputs s = fsr_redirect::pc_inputs(desc);
    return f ? f(context, s.head ? s.head : desc) : 1u;
}

extern "C" __declspec(dllexport) unsigned int whiwhi_ffx_ffxDispatch(void* context, const void* desc) {
    using F = unsigned int (*)(void*, const void*);
    static const F f = fsr_redirect::fn<F>("ffxDispatch");
    fsr_redirect::Inputs s = fsr_redirect::pc_inputs(desc);
    const unsigned int r = f ? f(context, s.head ? s.head : desc) : 1u;
    if (s.list && s.list->pc && s.list->pc_heap_count) {
        static_cast<ID3D12GraphicsCommandList*>(s.list->pc)->SetDescriptorHeaps(s.list->pc_heap_count, s.list->pc_heaps);
    }
    return r;
}
