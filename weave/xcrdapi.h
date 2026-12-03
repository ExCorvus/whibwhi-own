// Interface of our XCRDAPI.dll: the console's storage library, answered on a PC.
//
// A console image imports exactly one function from "XCRDAPI.dll" - DStorageGetFactory - and reaches the whole
// DirectStorage file layer through the object it returns. The interface the image asks for is the console
// DirectStorage factory: its own IID, and two places of its table differ from Microsoft's DirectStorage for Windows
// (see docs/console-libs/xcrdapi-dstorage.md).
//
// Since 2026-12-03 Microsoft's DirectStorage for Windows answers (dstorage.dll and dstoragecore.dll beside the
// program, from Microsoft's package Microsoft.Direct3D.DirectStorage): the program's files and status arrays are
// Microsoft's own objects, its factory and queues are Microsoft's seen through a thin table that says the console's
// differences in Microsoft's words, and the console hardware's part (zlib, BCPack, writes into physical pages) is done
// in Microsoft's place for a program's own decoding. Without Microsoft's library beside the program the call answers
// E_PENDING ("not yet").
#ifndef WHIWHI_WEAVE_XCRDAPI_H
#define WHIWHI_WEAVE_XCRDAPI_H

#ifdef WHIWHI_XCRDAPI_BUILD
#define WHIWHI_XCRDAPI_API __declspec(dllexport)
#else
#define WHIWHI_XCRDAPI_API __declspec(dllimport)
#endif

#include <guiddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Returns the process-wide DirectStorage factory. `riid` is the factory interface asked for; the image passes
// the console factory IID {62959d11-d45f-4884-a0a3-f7862ea243ae} (measured at its call site, RVA 0x1d8e4db in
// the retail image), which is not the PC IID_IDStorageFactory {6924ea0c-c3cd-4826-b10a-f64f4ed927c1}; any other
// name is answered by Microsoft's own DStorageGetFactory. *factory receives the object, or null on failure.
WHIWHI_XCRDAPI_API long __stdcall DStorageGetFactory(const GUID* riid, void** factory);

#ifdef __cplusplus
}
#endif

#endif // WHIWHI_WEAVE_XCRDAPI_H