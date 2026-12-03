// Interface of the per-thread storage block (tls_seat.cpp): one block that Windows allocates for every thread,
// handed to a loaded image as its thread-local storage.
//
// Windows only gives thread-local storage to modules its own loader loaded. The block lives in the exe's own
// thread-local section (the exe is such a module), so its storage index and its per-thread blocks can be lent to
// an image the weave placed itself.
#ifndef WHIWHI_WEAVE_THREAD_BLOCK_H
#define WHIWHI_WEAVE_THREAD_BLOCK_H

#define WHIWHI_THREAD_BLOCK_BYTES 0x10000
#define WHIWHI_THREAD_BLOCK_ALIGNMENT 64
#define WHIWHI_THREAD_BLOCK_NO_INDEX 0xFFFFFFFFul

#ifdef WHIWHI_THREAD_BLOCK_BUILD
#define WHIWHI_THREAD_BLOCK_API __declspec(dllexport)
#elif defined(WHIWHI_THREAD_BLOCK_STATIC)
#define WHIWHI_THREAD_BLOCK_API
#else
#define WHIWHI_THREAD_BLOCK_API __declspec(dllimport)
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Same signature as a PE thread-storage callback.
typedef void(__stdcall* WhiwhiThreadCallback)(void* image_base, unsigned long reason, void* reserved);

typedef struct WhiwhiThreadImage {
    const void* initial_data;              // copied to the start of each thread's block
    unsigned long long initial_bytes;
    void* image_base;                      // passed to the callbacks
    const WhiwhiThreadCallback* callbacks; // null-terminated; may be null
} WhiwhiThreadImage;

// The storage index Windows assigned to the block, or WHIWHI_THREAD_BLOCK_NO_INDEX if Windows assigned none.
WHIWHI_THREAD_BLOCK_API unsigned long whiwhi_thread_block_index(void);

// The calling thread's block (WHIWHI_THREAD_BLOCK_BYTES long), or null if Windows assigned no index.
WHIWHI_THREAD_BLOCK_API void* whiwhi_thread_block(void);

// Gives the block to an image: clears the calling thread's block and copies the image's initial data into it;
// every thread that starts afterwards gets the same. Returns 0 when another image holds the block, the initial
// data does not fit, or Windows assigned no index.
WHIWHI_THREAD_BLOCK_API int whiwhi_thread_block_claim(const WhiwhiThreadImage* image);

// For a thread that already existed when the block was claimed: clears its block and copies the initial data.
WHIWHI_THREAD_BLOCK_API void whiwhi_thread_block_prepare(void);

// Calls the image's callbacks as a process start on the calling thread; from then on they are also called for
// every thread that starts or ends (the exe's own thread-storage callback hands Windows' calls on). This runs the
// image's own code.
WHIWHI_THREAD_BLOCK_API void whiwhi_thread_block_start(void);

// The image's first thread, made by the tool for the image's entry point, before it first runs. In a process
// Windows started that thread is the process's first one and gets only the process start from Windows' loader;
// the image's own start code builds its per-thread objects. So its start is not handed on; its end is, and then
// the id is forgotten (Windows gives the same id to later threads).
WHIWHI_THREAD_BLOCK_API void whiwhi_thread_block_first_thread(unsigned long thread_id);

// Takes the block back from the image. Its callbacks are not called again.
WHIWHI_THREAD_BLOCK_API void whiwhi_thread_block_release(void);

// Whether array entry 0 is pointed at the block while an image holds it (default on; the Windows console gives
// the program, the main module, storage index 0). WHIWHI_TLS_REDIRECT=0 in the environment turns it off.
WHIWHI_THREAD_BLOCK_API // Set to 1 (the default) to point array entry 0 at the zeroed upper half of the block while an image holds it;
// pass 0 to leave entry 0 alone.
void whiwhi_thread_block_set_redirect(int on);

#ifdef __cplusplus
}
#endif

#endif // WHIWHI_WEAVE_THREAD_BLOCK_H
