// Unit tests for the storage library (no GPU, no game data): the built xcrdapi.dll beside this test must export
// DStorageGetFactory and answer the console factory identifier with its own factory in the console method
// layout. Its queue holds its entries until the go (Submit, or more than half its capacity filled), then hands the
// reads to Windows without waiting; when the program asks a status, the bytes Windows has read are put in their
// place: a plain read and a zlib piece into the destination, or into the physical pages the program's page-table
// entries name, waiting while an entry is still empty. It leaves the destination alone for every request it cannot
// carry out, and reports through a status entry, in order, what really happened.
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "inflate_vectors.inc"

static int failures = 0;
#define CHECK(cond)                                                                                                    \
    do {                                                                                                               \
        if (!(cond)) {                                                                                                 \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                                \
            ++failures;                                                                                                \
        }                                                                                                              \
    } while (0)

namespace {

// The factory IID the retail image passes (measured at its call site).
const GUID kConsoleFactoryIid = {0x62959d11, 0xd45f, 0x4884, {0xa0, 0xa3, 0xf7, 0x86, 0x2e, 0xa2, 0x43, 0xae}};
const GUID kBogusIid = {0x7f4a9c11, 0x1e2b, 0x4c3d, {0x9a, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77}};

using Vfn = long(__stdcall*)(void*, ...);

void release_com(void* object) {
    if (!object) {
        return;
    }
    auto** vtable = *reinterpret_cast<void***>(object);
    auto release = reinterpret_cast<unsigned long(__stdcall*)(void*)>(vtable[2]);
    release(object);
}

// Calls a vtable slot with up to four pointer-sized arguments.
long slot4(void* object, int index, void* a1 = nullptr, void* a2 = nullptr, void* a3 = nullptr,
           void* a4 = nullptr) {
    auto** vtable = *reinterpret_cast<void***>(object);
    using Fn = long(__stdcall*)(void*, void*, void*, void*, void*);
    return reinterpret_cast<Fn>(vtable[index])(object, a1, a2, a3, a4);
}

} // namespace

int main() {
    const HMODULE lib = LoadLibraryA("xcrdapi.dll");
    CHECK(lib != nullptr);
    if (!lib) {
        return 1;
    }
    using GetFactoryFn = long(__stdcall*)(const GUID*, void**);
    const auto get_factory = reinterpret_cast<GetFactoryFn>(GetProcAddress(lib, "DStorageGetFactory"));
    CHECK(get_factory != nullptr);
    if (!get_factory) {
        return 1;
    }

    // 1. The console IID is answered with our factory, whatever the PC has installed.
    void* factory = nullptr;
    CHECK(get_factory(&kConsoleFactoryIid, &factory) == 0);
    CHECK(factory != nullptr);
    if (!factory) {
        return 1;
    }
    // 2. A bogus IID is refused by QueryInterface, and a null output pointer by the export.
    void* bogus = reinterpret_cast<void*>(static_cast<size_t>(0x1));
    CHECK(slot4(factory, 0, const_cast<GUID*>(&kBogusIid), &bogus) == 0x80004002L);
    CHECK(get_factory(&kConsoleFactoryIid, nullptr) != 0);
    // 3. +0x40 SetStagingBufferSize answers success.
    CHECK(slot4(factory, 8, reinterpret_cast<void*>(0x2000000ull)) == 0);

    // 4. A temp file: 300 known bytes, then one zlib stream (1000 times the letter a, from the decoder's test
    //    vectors). WHIWHI_GAME_DIR points the mapper at its folder.
    wchar_t dir[MAX_PATH] = {};
    CHECK(GetTempPathW(MAX_PATH, dir) > 0);
    std::wstring folder = std::wstring(dir) + L"whiwhi_xcrdapi_test";
    CreateDirectoryW(folder.c_str(), nullptr);
    std::wstring path = folder + L"\\pkg.bin";
    unsigned char content[300] = {};
    for (int i = 0; i < 300; ++i) {
        content[i] = static_cast<unsigned char>(i * 7 + 3);
    }
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(h != INVALID_HANDLE_VALUE);
    DWORD written = 0;
    CHECK(WriteFile(h, content, sizeof(content), &written, nullptr) && written == sizeof(content));
    CHECK(WriteFile(h, kRunOfA1000, sizeof(kRunOfA1000), &written, nullptr) && written == sizeof(kRunOfA1000));
    CloseHandle(h);
    SetEnvironmentVariableW(L"WHIWHI_GAME_DIR", folder.c_str());

    // 5. +0x20 OpenFile with a relative name resolves under the game folder and returns a file object.
    void* file = nullptr;
    CHECK(slot4(factory, 4, const_cast<wchar_t*>(L"pkg.bin"), const_cast<GUID*>(&kConsoleFactoryIid), &file) == 0);
    CHECK(file != nullptr);

    // 6. +0x28 CreateStatusArray, +0x50 CreateQueue.
    void* status = nullptr;
    CHECK(slot4(factory, 5, reinterpret_cast<void*>(1), const_cast<wchar_t*>(L"q"), const_cast<GUID*>(&kBogusIid),
                &status) == 0);
    CHECK(status != nullptr);
    unsigned char qdesc[0x20] = {};
    *reinterpret_cast<unsigned long*>(qdesc + 0x08) = 0x1000 | (2ul << 16);
    void* queue = nullptr;
    CHECK(slot4(factory, 10, qdesc, const_cast<GUID*>(&kBogusIid), &queue) == 0);
    CHECK(queue != nullptr);
    if (!file || !status || !queue) {
        return 1;
    }

    // A request as the image fills it: options, destination, 0, destination bytes, file, offset, source
    // bytes, 0.
    const auto make = [&](unsigned char* request, unsigned long long options, void* destination,
                          unsigned long destination_bytes, void* from, unsigned long long offset,
                          unsigned long source_bytes) {
        std::memset(request, 0, 0x40);
        *reinterpret_cast<unsigned long long*>(request + 0x00) = options;
        *reinterpret_cast<unsigned long long*>(request + 0x08) = reinterpret_cast<unsigned long long>(destination);
        *reinterpret_cast<unsigned long*>(request + 0x18) = destination_bytes;
        *reinterpret_cast<unsigned long long*>(request + 0x20) = reinterpret_cast<unsigned long long>(from);
        *reinterpret_cast<unsigned long long*>(request + 0x28) = offset;
        *reinterpret_cast<unsigned long*>(request + 0x30) = source_bytes;
    };
    unsigned char request[0x40];
    const long kPending = static_cast<long>(0x8000000AL);
    const long kNotImplemented = static_cast<long>(0x80004001L);

    // The queue's methods in Microsoft's public order: +0x18 EnqueueRequest (slot 3), +0x20 EnqueueStatus (slot 4),
    // +0x30 Submit (slot 6). The queue holds its entries until Submit, or until more than half of its capacity is
    // filled since the last submission; they complete in order (public documentation of IDStorageQueueX).
    const auto enqueue = [&](const void* r) { return slot4(queue, 3, const_cast<void*>(r)); };
    const auto status_at = [&](unsigned long index) {
        return slot4(queue, 4, status, reinterpret_cast<void*>(static_cast<size_t>(index)));
    };
    const auto go = [&] { return slot4(queue, 6, reinterpret_cast<void*>(0x120)); };  // registers as the program's
    const auto complete = [&] { return slot4(status, 3, reinterpret_cast<void*>(0)); };
    const auto result = [&] { return slot4(status, 4, reinterpret_cast<void*>(0)); };
    // The go returns without waiting for Windows; the program asks the status until it is written, as here (at most
    // five seconds).
    const auto wait_complete = [&] {
        for (int i = 0; i < 5000 && complete() != 1; ++i) {
            Sleep(1);
        }
        return complete() == 1;
    };

    // 7. Before the queue writes it, a status entry has no result.
    CHECK(complete() == 0);
    CHECK(result() == kPending);

    // 8. A plain copy and a zlib piece are held until the go: nothing arrives at queueing, the status written after
    //    them has no result yet; after the go the bytes arrive (read by Windows) and the status says success.
    unsigned char dest[0x100];
    std::memset(dest, 0xEE, sizeof(dest));
    std::vector<unsigned char> text(1000 + 64, 0xEE);
    std::vector<unsigned char> roomy(2000, 0xEE);
    make(request, 0, dest, 0x80, file, 0x40, 0x80);
    CHECK(enqueue(request) == 0);
    std::memset(request, 0x55, sizeof(request));  // the program may reuse its request at once
    make(request, 1, text.data(), 1000, file, 300, sizeof(kRunOfA1000));
    CHECK(enqueue(request) == 0);
    make(request, 1, roomy.data(), 2000, file, 300, sizeof(kRunOfA1000));
    CHECK(enqueue(request) == 0);
    CHECK(status_at(0) == 0);
    CHECK(dest[0] == 0xEE && text[0] == 0xEE && roomy[0] == 0xEE);
    CHECK(complete() == 0);
    CHECK(go() == 0);
    CHECK(wait_complete());
    CHECK(std::memcmp(dest, content + 0x40, 0x80) == 0);
    CHECK(dest[0x80] == 0xEE && dest[0xff] == 0xEE);
    bool letters = true;
    for (int i = 0; i < 1000; ++i) {
        letters = letters && text[i] == 'a';
    }
    CHECK(letters);
    CHECK(text[1000] == 0xEE && text[1063] == 0xEE);
    CHECK(roomy[999] == 'a' && roomy[1000] == 0xEE);
    CHECK(complete() == 1);
    CHECK(result() == 0);

    // 9. Requests that are not carried out: each leaves its destination alone, and the status after them carries
    //    the first failure (the packing the library does not carry out yet).
    std::memset(dest, 0xEE, sizeof(dest));
    const auto untouched = [&] {
        for (unsigned char b : dest) {
            if (b != 0xEE) {
                return false;
            }
        }
        return true;
    };
    make(request, 0x0e, dest, 0x40, file, 0, 0x40);  // BCPack BC7: not carried out yet
    CHECK(enqueue(request) == 0);
    make(request, 0, dest, 0x40, content, 0, 0x40);  // the file is not one of the library's objects
    CHECK(enqueue(request) == 0);
    make(request, 0, reinterpret_cast<void*>(0x10), 0x10, file, 0, 0x10);  // a destination that is not memory
    CHECK(enqueue(request) == 0);
    make(request, 0, dest, 0x80, file, 0, 0x40);  // a plain copy whose sizes differ
    CHECK(enqueue(request) == 0);
    make(request, 0, dest, 0, file, 0, 0);  // nothing to do
    CHECK(enqueue(request) == 0);
    make(request, 0, dest, 0x40, file, 100000, 0x40);  // past the end of the file
    CHECK(enqueue(request) == 0);
    make(request, 0, dest, 0x40, file, 0, 0x40);
    *reinterpret_cast<unsigned long long*>(request + 0x10) = 1;  // a field that was always zero
    CHECK(enqueue(request) == 0);
    CHECK(enqueue(nullptr) == 0);  // no request at all
    std::vector<unsigned char> small(999 + 64, 0xEE);
    make(request, 1, small.data(), 999, file, 300, sizeof(kRunOfA1000));  // a zlib piece that does not fit
    CHECK(enqueue(request) == 0);
    make(request, 1, dest, 0x40, file, 0, 0x40);  // bytes that are not a zlib stream
    CHECK(enqueue(request) == 0);
    CHECK(status_at(0) == 0);
    CHECK(go() == 0);
    CHECK(wait_complete());
    CHECK(untouched());
    CHECK(small[999] == 0xEE && small[1062] == 0xEE);
    CHECK(complete() == 1);
    // The first failure is the BC7 piece: "not yet" without whiwhi_bcpack.dll beside the library, "did not unpack"
    // (the junk is no BCPack stream) with it.
    CHECK(result() == kNotImplemented || result() == static_cast<long>(0x80004005L));
    // After it, a good request gives success again.
    make(request, 0, dest, 0x80, file, 0x40, 0x80);
    CHECK(enqueue(request) == 0);
    CHECK(status_at(0) == 0);
    CHECK(go() == 0);
    CHECK(wait_complete());
    CHECK(result() == 0);
    CHECK(std::memcmp(dest, content + 0x40, 0x80) == 0);

    // 10. The automatic go: a queue of 4 places submits on its own when its Enqueue calls fill more than 2 since the
    //     last go - the third request is handed to Windows without Submit, and its bytes are there when a status
    //     written after it says so.
    {
        unsigned char small_desc[0x20] = {};
        *reinterpret_cast<unsigned long*>(small_desc + 0x08) = 4 | (2ul << 16);
        void* four = nullptr;
        CHECK(slot4(factory, 10, small_desc, const_cast<GUID*>(&kBogusIid), &four) == 0);
        if (four) {
            unsigned char a[0x10], b[0x10], c[0x10];
            std::memset(a, 0xEE, sizeof(a));
            std::memset(b, 0xEE, sizeof(b));
            std::memset(c, 0xEE, sizeof(c));
            make(request, 0, a, 0x10, file, 0, 0x10);
            CHECK(slot4(four, 3, request) == 0);
            make(request, 0, b, 0x10, file, 0x10, 0x10);
            CHECK(slot4(four, 3, request) == 0);
            CHECK(a[0] == 0xEE && b[0] == 0xEE);
            make(request, 0, c, 0x10, file, 0x20, 0x10);
            CHECK(slot4(four, 3, request) == 0);
            CHECK(slot4(four, 4, status, reinterpret_cast<void*>(0)) == 0);
            CHECK(slot4(four, 6, reinterpret_cast<void*>(0x120)) == 0);
            CHECK(wait_complete());
            CHECK(std::memcmp(a, content, 0x10) == 0 && std::memcmp(b, content + 0x10, 0x10) == 0 &&
                  std::memcmp(c, content + 0x20, 0x10) == 0);
            release_com(four);
        }
    }

    // 11. A destination named by page-table entries (option 0x200000, as the program's resource-range builder
    //     fn 0x4ffd520 sends it, with the place in the first page at +0x10): the entries are looked up at the go,
    //     so an entry the program fills after queueing and before the go counts; Windows reads the plain bytes
    //     straight into the pages, from the place on into the next page; a zlib piece is decoded into them. An entry
    //     still empty at the go: Windows reads the bytes, they wait, nothing is written and the status is not written
    //     until the program names the page; then they are placed and the status says success. The pages come from
    //     xmem.dll beside the test, as in the program's process.
    {
        const HMODULE xmem = LoadLibraryA("xmem.dll");
        CHECK(xmem != nullptr);
        using AllocateFn = int (*)(unsigned long, unsigned long long*, unsigned long long*);
        using ReserveFn = void* (*)(void*, unsigned long long, unsigned long, unsigned long, unsigned long);
        using MapFn = void* (*)(void*, unsigned long long, const unsigned long long*);
        const auto allocate =
            xmem ? reinterpret_cast<AllocateFn>(GetProcAddress(xmem, "XMemAllocatePhysicalPages")) : nullptr;
        const auto reserve = xmem ? reinterpret_cast<ReserveFn>(GetProcAddress(xmem, "XMemVirtualAlloc")) : nullptr;
        const auto map = xmem ? reinterpret_cast<MapFn>(GetProcAddress(xmem, "XMemMapPhysicalPages")) : nullptr;
        CHECK(allocate && reserve && map);
        if (allocate && reserve && map) {
            unsigned long long count = 2;
            unsigned long long pages[2] = {};
            CHECK(allocate(0x380, &count, pages) == 1);
            auto* range =
                static_cast<unsigned char*>(reserve(nullptr, 2 * 0x10000, MEM_64K_PAGES | MEM_RESERVE, 0, PAGE_READWRITE));
            CHECK(range != nullptr);
            CHECK(range && map(range, 2, pages) == range);
            if (range) {
                // The program's own table of entries, still empty when the requests are queued.
                unsigned long long entries[2] = {0, 0};
                // 0x80 plain bytes from offset 0x40, from 0x20 before the end of the first page on.
                make(request, 0x200000, entries, 0x80, file, 0x40, 0x80);
                *reinterpret_cast<unsigned long long*>(request + 0x10) = 0x10000 - 0x20;
                CHECK(enqueue(request) == 0);
                // The zlib piece, into the second page from 0x100 on.
                make(request, 0x200001, &entries[1], 1000, file, 300, sizeof(kRunOfA1000));
                *reinterpret_cast<unsigned long long*>(request + 0x10) = 0x100;
                CHECK(enqueue(request) == 0);
                CHECK(status_at(0) == 0);
                // The program maps its pages and fills its entries after queueing, before its go.
                entries[0] = pages[0];
                entries[1] = pages[1];
                CHECK(range[0x10000 - 0x20] == 0);
                CHECK(go() == 0);
                CHECK(wait_complete());
                CHECK(std::memcmp(range + 0x10000 - 0x20, content + 0x40, 0x80) == 0);
                CHECK(range[0x10000 - 0x21] == 0);
                CHECK(range[0x10000 + 0x100] == 'a' && range[0x10000 + 0x100 + 999] == 'a' &&
                      range[0x10000 + 0x100 + 1000] == 0);
                CHECK(result() == 0);
                // An entry still empty at the go: the bytes wait for the program to name its page.
                unsigned long long late[1] = {0};
                make(request, 0x200000, late, 0x10, file, 0x40, 0x10);
                CHECK(enqueue(request) == 0);
                CHECK(status_at(0) == 0);
                CHECK(go() == 0);
                for (int i = 0; i < 100; ++i) {
                    CHECK(complete() == 0);
                    Sleep(1);
                }
                CHECK(range[0] == 0);
                late[0] = pages[0];
                CHECK(wait_complete());
                CHECK(result() == 0);
                CHECK(std::memcmp(range, content + 0x40, 0x10) == 0 && range[0x10] == 0);
                // A place that is not inside a page: nothing is written, and the status says so. (The start of the
                // second page holds the end of the first request's bytes, which ran on from the first page.)
                const unsigned char second_page_before = range[0x10000];
                make(request, 0x200000, entries, 0x10, file, 0x40, 0x10);
                *reinterpret_cast<unsigned long long*>(request + 0x10) = 0x10000;
                CHECK(enqueue(request) == 0);
                CHECK(status_at(0) == 0);
                CHECK(go() == 0);
                CHECK(wait_complete());
                CHECK(result() < 0);
                CHECK(range[0x10000] == second_page_before && second_page_before == content[0x40 + 0x20]);
            }
        }
    }

    // 12. A status index outside the array is refused; a call the library does not recognise is not answered
    //     with success; a released file is no longer accepted in a request.
    CHECK(status_at(7) < 0);
    CHECK(slot4(status, 3, reinterpret_cast<void*>(7)) == 0);
    CHECK(slot4(status, 4, reinterpret_cast<void*>(7)) < 0);
    CHECK(slot4(queue, 7, dest, reinterpret_cast<void*>(3)) == kNotImplemented);
    CHECK(slot4(queue, 8) == kNotImplemented);
    release_com(file);
    make(request, 0, dest, 0x80, file, 0x40, 0x80);
    CHECK(enqueue(request) == 0);
    CHECK(status_at(0) == 0);
    CHECK(go() == 0);
    CHECK(wait_complete());
    CHECK(result() < 0);
    file = nullptr;

    release_com(status);
    release_com(queue);
    release_com(factory);
    DeleteFileW(path.c_str());
    RemoveDirectoryW(folder.c_str());

    if (failures == 0) {
        std::printf("all checks passed\n");
    }
    return failures ? 1 : 0;
}
