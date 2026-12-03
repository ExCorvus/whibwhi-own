// Unit tests for the storage library (no GPU, no game data): the built xcrdapi.dll beside this test must export
// DStorageGetFactory and answer the console factory identifier with Microsoft's DirectStorage for Windows, whose
// dstorage.dll and dstoragecore.dll lie beside the test (build.cmd copies them there from WHIWHI_DSTORAGE_DIR). The
// program's files and status arrays are Microsoft's objects; its requests, in the console's record, are read by
// Microsoft: a plain read and a zlib piece into memory, and into the physical pages the program's page-table entries
// name (xmem.dll beside the test), waiting while an entry is still empty. A request whose part the library cannot carry
// out leaves its destination alone, and the status says so.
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

// The program's names (measured at its call sites).
const GUID kConsoleFactoryIid = {0x62959d11, 0xd45f, 0x4884, {0xa0, 0xa3, 0xf7, 0x86, 0x2e, 0xa2, 0x43, 0xae}};
const GUID kConsoleFileIid = {0x43704f9f, 0x27c6, 0x4a9f, {0x88, 0x15, 0xd1, 0x65, 0x27, 0x89, 0x4d, 0xf4}};
const GUID kConsoleStatusArrayIid = {0x8627f744, 0xcd66, 0x52d7, {0x1b, 0x3f, 0xad, 0xfd, 0xa6, 0xe2, 0x70, 0x90}};
const GUID kConsoleQueueIid = {0x3c02cb0c, 0xc050, 0x4195, {0x99, 0xa1, 0xa1, 0xce, 0x94, 0xba, 0x33, 0xc5}};
const GUID kBogusIid = {0x7f4a9c11, 0x1e2b, 0x4c3d, {0x9a, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77}};

void release_com(void* object) {
    if (!object) {
        return;
    }
    auto** vtable = *reinterpret_cast<void***>(object);
    reinterpret_cast<unsigned long(__stdcall*)(void*)>(vtable[2])(object);
}

// Calls a table place with up to four pointer-sized arguments.
long long slot4(void* object, int index, void* a1 = nullptr, void* a2 = nullptr, void* a3 = nullptr,
                void* a4 = nullptr) {
    auto** vtable = *reinterpret_cast<void***>(object);
    using Fn = long long(__stdcall*)(void*, void*, void*, void*, void*);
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

    // 1. The console's name is answered with Microsoft's DirectStorage beside the test.
    void* factory = nullptr;
    const long got = get_factory(&kConsoleFactoryIid, &factory);
    if (got == static_cast<long>(0x8000000AL)) {
        std::printf("FAIL: Microsoft's dstorage.dll and dstoragecore.dll are not beside the test (build.cmd copies them "
                    "from WHIWHI_DSTORAGE_DIR)\n");
        return 1;
    }
    CHECK(got == 0);
    CHECK(factory != nullptr);
    if (!factory) {
        return 1;
    }
    // 2. A name neither side knows is answered "no such interface"; a null output pointer is refused.
    void* bogus = reinterpret_cast<void*>(static_cast<size_t>(0x1));
    CHECK(static_cast<long>(slot4(factory, 0, const_cast<GUID*>(&kBogusIid), &bogus)) == 0x80004002L);
    CHECK(get_factory(&kConsoleFactoryIid, nullptr) != 0);
    // 3. +0x40, the console's place of the staging size: Microsoft's SetStagingBufferSize, 32 MiB as the program asks.
    CHECK(static_cast<long>(slot4(factory, 8, reinterpret_cast<void*>(0x2000000ull))) == 0);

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

    // 5. +0x20 OpenFile with the console's file name: a name under the game folder, opened by Microsoft.
    void* file = nullptr;
    CHECK(slot4(factory, 4, const_cast<wchar_t*>(L"G:\\pkg.bin"), const_cast<GUID*>(&kConsoleFileIid), &file) == 0);
    CHECK(file != nullptr);

    // 6. +0x28 CreateStatusArray and +0x50 CreateQueue with the console's names; the description's last field is 1.
    void* status = nullptr;
    CHECK(slot4(factory, 5, reinterpret_cast<void*>(1), const_cast<char*>("fiDeviceDirectStorage"),
                const_cast<GUID*>(&kConsoleStatusArrayIid), &status) == 0);
    CHECK(status != nullptr);
    unsigned char qdesc[0x20] = {};
    *reinterpret_cast<unsigned short*>(qdesc + 0x08) = 0x13f;
    qdesc[0x0a] = 2;
    *reinterpret_cast<const char**>(qdesc + 0x10) = "fiDeviceDirectStorage";
    *reinterpret_cast<unsigned long long*>(qdesc + 0x18) = 1;
    void* queue = nullptr;
    CHECK(slot4(factory, 10, qdesc, const_cast<GUID*>(&kConsoleQueueIid), &queue) == 0);
    CHECK(queue != nullptr);
    if (!file || !status || !queue) {
        return 1;
    }

    // A request as the image fills it: options, destination, 0, destination bytes, file, offset, source bytes, 0.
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

    // The queue's places as the program uses them: +0x18 EnqueueRequest (3), +0x20 EnqueueStatus (4), +0x30 Submit (6);
    // the status array's: IsComplete (3, a bool), GetHResult (4).
    const auto enqueue = [&](const void* r) { slot4(queue, 3, const_cast<void*>(r)); };
    const auto status_at = [&](unsigned long index) {
        slot4(queue, 4, status, reinterpret_cast<void*>(static_cast<size_t>(index)));
    };
    const auto go = [&] { slot4(queue, 6); };
    const auto complete = [&] { return (slot4(status, 3, reinterpret_cast<void*>(0)) & 0xFF) != 0; };
    const auto result = [&] { return static_cast<long>(slot4(status, 4, reinterpret_cast<void*>(0))); };
    const auto wait_complete = [&] {
        for (int i = 0; i < 5000 && !complete(); ++i) {
            Sleep(1);
        }
        return complete();
    };

    // 7. A plain read into memory and a zlib piece into memory, then their status: both in place, success.
    unsigned char dest[0x90] = {};
    std::vector<unsigned char> dest2(1016, 0);
    make(request, 0, dest, 0x80, file, 0x40, 0x80);
    enqueue(request);
    make(request, 1, dest2.data(), 1000, file, 300, sizeof(kRunOfA1000));
    enqueue(request);
    status_at(0);
    go();
    CHECK(wait_complete());
    CHECK(result() == 0);
    CHECK(std::memcmp(dest, content + 0x40, 0x80) == 0 && dest[0x80] == 0);
    CHECK(dest2[0] == 'a' && dest2[999] == 'a' && dest2[1000] == 0);

    // 8. Bytes that are not a zlib stream: nothing is written, and the status says it failed.
    unsigned char dest3[0x40] = {};
    make(request, 1, dest3, 0x40, file, 0, 0x40);
    enqueue(request);
    status_at(0);
    go();
    CHECK(wait_complete());
    CHECK(result() < 0);
    CHECK(dest3[0] == 0 && dest3[0x3f] == 0);

    // 9. A part of the console's hardware not carried out yet (a swizzle mode): nothing is written, the status says so.
    make(request, 1ull << 5, dest3, 0x40, file, 0, 0x40);
    enqueue(request);
    status_at(0);
    go();
    CHECK(wait_complete());
    CHECK(result() < 0);
    CHECK(dest3[0] == 0);

    // 10. Destinations named by page-table entries (option 0x200000, the place in the first page at +0x10). The pages
    //     come from xmem.dll beside the test, as in the program's process.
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
                // a. Pages named when the request comes: Microsoft reads the plain bytes straight into them, from 0x20
                //    before the end of the first page on into the second.
                unsigned long long named[2] = {pages[0], pages[1]};
                make(request, 0x200000, named, 0x80, file, 0x40, 0x80);
                *reinterpret_cast<unsigned long long*>(request + 0x10) = 0x10000 - 0x20;
                enqueue(request);
                status_at(0);
                go();
                CHECK(wait_complete());
                CHECK(result() == 0);
                CHECK(std::memcmp(range + 0x10000 - 0x20, content + 0x40, 0x80) == 0);
                CHECK(range[0x10000 - 0x21] == 0 && range[0x10000 + 0x60] == 0);
                // b. Entries the program fills after enqueueing: the bytes go to the pages the entries name when the
                //    bytes are there; a zlib piece is decoded into the second page from 0x100 on.
                unsigned long long entries[2] = {0, 0};
                make(request, 0x200000, entries, 0x10, file, 0x40, 0x10);
                *reinterpret_cast<unsigned long long*>(request + 0x10) = 0x200;
                enqueue(request);
                make(request, 0x200001, &entries[1], 1000, file, 300, sizeof(kRunOfA1000));
                *reinterpret_cast<unsigned long long*>(request + 0x10) = 0x100;
                enqueue(request);
                status_at(0);
                entries[0] = pages[0];
                entries[1] = pages[1];
                go();
                CHECK(wait_complete());
                CHECK(result() == 0);
                CHECK(std::memcmp(range + 0x200, content + 0x40, 0x10) == 0 && range[0x210] == 0);
                CHECK(range[0x10000 + 0x100] == 'a' && range[0x10000 + 0x100 + 999] == 'a' &&
                      range[0x10000 + 0x100 + 1000] == 0);
                // c. An entry still empty when the bytes are there: they wait for the program to name its page.
                unsigned long long late[1] = {0};
                make(request, 0x200000, late, 0x10, file, 0x40, 0x10);
                enqueue(request);
                status_at(0);
                go();
                for (int i = 0; i < 100; ++i) {
                    CHECK(!complete());
                    Sleep(1);
                }
                CHECK(range[0] == 0);
                late[0] = pages[0];
                CHECK(wait_complete());
                CHECK(result() == 0);
                CHECK(std::memcmp(range, content + 0x40, 0x10) == 0 && range[0x10] == 0);
                // d. A place that is not inside a page: nothing is written, and the status says so.
                const unsigned char second_page_before = range[0x10000];
                make(request, 0x200000, named, 0x10, file, 0x40, 0x10);
                *reinterpret_cast<unsigned long long*>(request + 0x10) = 0x10000;
                enqueue(request);
                status_at(0);
                go();
                CHECK(wait_complete());
                CHECK(result() < 0);
                CHECK(range[0x10000] == second_page_before);
            }
        }
    }

    release_com(file);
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
