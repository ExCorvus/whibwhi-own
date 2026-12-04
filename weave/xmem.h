// Interface of our xmem.dll: the console's memory library, answered on a PC.
//
// A console image imports these functions by name from "xmem.dll". The signatures are read off how an image
// calls them; the flag values are the ones the public Windows SDK header (winnt.h) names: MEM_64K_PAGES,
// MEM_LARGE_PAGES, MEM_RESERVE_PLACEHOLDER, MEM_REPLACE_PLACEHOLDER and the PAGE_GRAPHICS_* protections.
//
// The console's memory library is Windows' own memory calls with the console's words on them (ExCorvus,
// 2026-12-03: "the console is windows"; "Straight into Windows"). Each call goes into the Windows call it is.
// The library keeps only what Windows has no word for: the program's page numbers, and the ranges those pages
// are mapped into with the protection the program named for them.
//
// Physical pages are 64 KiB pages of pagefile-backed memory (no file on disk). A page is named by a 64-bit
// entry: non-zero, low four bits clear. Entry 0 means "no page".
#ifndef WHIWHI_WEAVE_XMEM_H
#define WHIWHI_WEAVE_XMEM_H

#ifdef WHIWHI_XMEM_BUILD
#define WHIWHI_XMEM_API __declspec(dllexport)
#else
#define WHIWHI_XMEM_API __declspec(dllimport)
#endif

#define WHIWHI_XMEM_PAGE_BYTES 0x10000ull

#ifdef __cplusplus
extern "C" {
#endif

// ---- The console's functions ------------------------------------------------------------------------------

// Reserves or commits address space, through Windows' VirtualAlloc2. Answered combinations (anything else returns
// null):
//   address null, MEM_RESERVE | MEM_RESERVE_PLACEHOLDER              a Windows placeholder range
//   address given, MEM_64K_PAGES | MEM_RESERVE | MEM_REPLACE_PLACEHOLDER
//                                                                    turns one Windows placeholder (as Windows
//                                                                    reports it) into a range for pages
//   address null, MEM_64K_PAGES | MEM_RESERVE                        a range for physical pages
//   address null, MEM_64K_PAGES or MEM_LARGE_PAGES, with MEM_COMMIT  committed memory (64 KiB or 2 MiB aligned)
// Windows is given the access part of `protect` (no access, read-only, read-write) and its caching bits. The
// graphics bits are not among the bits Windows' VirtualAlloc takes: for a range for pages the whole protection
// is kept with the range; `attributes` is not among VirtualAlloc's arguments.
WHIWHI_XMEM_API void* XMemVirtualAlloc(void* address, unsigned long long size, unsigned long type,
                                       unsigned long attributes, unsigned long protect);

// Hands out *count physical pages, writing one entry per page. All or nothing: returns 1 with *count
// unchanged, or 0 with *count set to 0. The pages read as zero.
WHIWHI_XMEM_API int XMemAllocatePhysicalPages(unsigned long flags, unsigned long long* count,
                                              unsigned long long* entries);

// Takes pages back. A page that is still mapped stays in place until its last mapping goes.
WHIWHI_XMEM_API int XMemFreePhysicalPages(unsigned long long count, const unsigned long long* entries);

// Maps `count` pages at consecutive 64 KiB steps from `address`, inside one range for pages. An entry of 0, or
// a null `entries`, unmaps. Returns `address`, or null if an argument is not valid (nothing is changed then).
WHIWHI_XMEM_API void* XMemMapPhysicalPages(void* address, unsigned long long count,
                                           const unsigned long long* entries);

// The same for a list of separate addresses. A later item for the same address wins. Returns 1 or 0.
WHIWHI_XMEM_API int XMemMapPhysicalPagesScatter(void* const* addresses, unsigned long long count,
                                                const unsigned long long* entries);

// XMemAllocDefault is the allocation itself: Windows' committed memory, zero-filled, aligned to 64 KiB, freed by
// Windows (XMemFreeDefault). `attributes` is not among the arguments Windows' allocation takes; its layout is not
// known beyond what the image's own routines read from it.
//
// XMemAlloc and XMemFree go through the image's allocation routines when the image has them (see
// whiwhi_xmem_set_allocation_hooks below), and are the same as the Default pair when it has not. An image
// exports its two routines as the data symbol __XMemAllocationHooks__; its routines decide per request and end
// in XMemAllocDefault / XMemFreeDefault. That the console's library calls those routines from XMemAlloc and
// XMemFree is inferred from the export's name and from how the image's routines are built, not read from the
// console's library.
WHIWHI_XMEM_API void* XMemAlloc(unsigned long long size, unsigned long long attributes);
WHIWHI_XMEM_API void XMemFree(void* pointer, unsigned long long attributes);
WHIWHI_XMEM_API void* XMemAllocDefault(unsigned long long size, unsigned long long attributes);
WHIWHI_XMEM_API void XMemFreeDefault(void* pointer, unsigned long long attributes);

// XMemGetWorkingSetStatistics writes four 64-bit byte counts, game limit, game used, tools limit, tools used
// (ExCorvus, 2026-12-03), mapped against this PC: game limit and game used are the RAM the game can have and the RAM
// it holds; tools limit and tools used are the card's own memory Windows gives it and what it uses of that. Nothing
// is written past the four.
// XMemIsToolsMemAvailable answers yes only when it is true: Windows gives the process more of the card's own memory
// (tools limit) than it uses now (tools used). XMemTransferMemory is answered with the PC's own numbers.
WHIWHI_XMEM_API int XMemGetWorkingSetStatistics(unsigned long flags, void* statistics);
WHIWHI_XMEM_API int XMemIsToolsMemAvailable(void);
WHIWHI_XMEM_API int XMemTransferMemory(unsigned long kind, unsigned long long bytes);

// The query some shipped console libraries import (XboxBvhBuilder.dll asks for it): Windows' VirtualQuery.
WHIWHI_XMEM_API unsigned long long XMemVirtualQuery(const void* address, void* buffer, unsigned long long length);

// ---- For the weave ----------------------------------------------------------------------------------------

// Stands in for the image's VirtualFree import: an image frees what XMemVirtualAlloc gave it with VirtualFree.
// A range for pages is released here (size 0 or the range's size: its views and its placeholders). Everything
// else is Windows' VirtualFree; a release with the allocation's own size, which the image passes where Windows
// wants 0, is given to Windows as 0 when Windows reports that size for the allocation.
WHIWHI_XMEM_API int __stdcall whiwhi_xmem_virtual_free(void* address, unsigned long long size, unsigned long type);

// The image's allocation routines (the two it exports in __XMemAllocationHooks__). From then on XMemAlloc and
// XMemFree call them. Pass two nulls to go back to the plain allocation; one null clears both.
typedef void* (*WhiwhiXmemAllocRoutine)(unsigned long long size, unsigned long long attributes);
typedef void (*WhiwhiXmemFreeRoutine)(void* pointer, unsigned long long attributes);
WHIWHI_XMEM_API void whiwhi_xmem_set_allocation_hooks(WhiwhiXmemAllocRoutine alloc,
                                                       WhiwhiXmemFreeRoutine free_routine);

// The ranges for pages, with the protection the program named for each (graphics bits included).
typedef struct WhiwhiXmemPageRange {
    void* base;
    unsigned long long bytes;
    unsigned long protect; // as given to XMemVirtualAlloc
} WhiwhiXmemPageRange;

// Copies up to `capacity` ranges, lowest address first, and returns how many ranges there are.
WHIWHI_XMEM_API unsigned long long whiwhi_xmem_page_ranges(WhiwhiXmemPageRange* out, unsigned long long capacity);

// Writes `count` bytes into physical pages as the console's storage engine does when a request names its
// destination by the program's page-table entries (xcrdapi.dll; docs/console-libs/xcrdapi-dstorage.md): `entries`
// are consecutive entries in the form XMemAllocatePhysicalPages hands out (the program keeps them in its own page
// table), the first page is written from `place` on, and the bytes go on into the next page at its start. The
// pages are written through their own memory, so every range they are mapped into shows the bytes. All or
// nothing: returns 1, or 0 with nothing written when an entry names no page that is handed out or `place` is not
// inside a page.
WHIWHI_XMEM_API int __stdcall whiwhi_xmem_write_pages(const unsigned long long* entries, unsigned long long place,
                                                      const void* bytes, unsigned long long count);

// Where the physical pages named by `count` consecutive entries lie in this library's own memory, so that a reader
// (the storage library) can put file bytes straight into them: `memory[i]` is the start of the 64 KiB page entry i
// names, valid while the page is handed out or mapped. The pages count as written. All or nothing: returns 1, or 0
// with nothing given when an entry names no page that is handed out.
WHIWHI_XMEM_API int __stdcall whiwhi_xmem_page_memory(const unsigned long long* entries, unsigned long long count,
                                                      void** memory);

#ifdef __cplusplus
}
#endif

#endif // WHIWHI_WEAVE_XMEM_H
