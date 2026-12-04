// Interface of our xg_xs.dll: the console's texture layout library, answered on a PC.
//
// A console image imports two functions by name from "xg_xs.dll". Their argument lists are read off the image's
// own call sites (docs/console-libs/xg-xs.md): both take a pointer to a texture description the image builds.
//
// The console library says how a texture's bytes lie in the console GPU's tiled memory, and copies between that
// and plain rows. Its answer depends on the arrangement the description names (its layout number):
// - 0x100 + one of AMD's block modes (0x101 to 0x11f; the program writes 0x10a itself for the textures it streams
//   in 64 KiB tiles, and 0x105 is the archive textures'): the Windows console's own arrangement, as AMD's public
//   address library lays it for the console GPU's generation (whiwhi_addr.dll beside this library, built on the PC
//   by scripts\setup_addrlib.ps1; weave\addr_bridge.h). Since 2026-11-30, by ExCorvus's word. A description the
//   address library does not lay (that shape in that mode, an element that is not 1, 2, 4, 8 or 16 bytes, more
//   than one sample per pixel, or the library not beside this one) keeps the rows it had before, and the log says
//   why.
// - 0 or 0x100 (rows; the answer XGSuggestSwizzleMode gives): tightly packed, row after row, mip after mip, slice
//   after slice - the same arithmetic the image uses for its own untiled data.
#ifndef WHIWHI_WEAVE_XG_XS_H
#define WHIWHI_WEAVE_XG_XS_H

#ifdef WHIWHI_XG_XS_BUILD
#define WHIWHI_XG_XS_API __declspec(dllexport)
#else
#define WHIWHI_XG_XS_API __declspec(dllimport)
#endif

#ifdef __cplusplus
extern "C" {
#endif

// The description as the image fills it (measured; offsets +0x04 and +0x34 are not written by the image).
// It is the image's resource description: the same block, from the same builder, is what the image hands to the
// graphics device when it asks how much memory a texture needs (measured), and field for field it has the shape
// of the public D3D12_RESOURCE_DESC.
typedef struct WhiwhiXgDescription {
    unsigned type;                 // +0x00  2 = one-dimensional, 3 = two-dimensional, 4 = volume
    unsigned not_written_04;       // +0x04
    unsigned long long alignment;  // +0x08  0, or 0x1000 when the image asks for a small texture's alignment
    unsigned long long width;      // +0x10
    unsigned height;               // +0x18
    unsigned short depth_or_array; // +0x1c
    unsigned short mips;           // +0x1e
    unsigned format;               // +0x20  format code; the public DXGI_FORMAT numbers up to 99
    unsigned samples;              // +0x24  samples per pixel: 1, 2, 4, 8 or 16
    unsigned sample_quality;       // +0x28
    unsigned layout;               // +0x2c  the arrangement's number: 0x100 + a swizzle mode of AMD's public address
                                   //        library (0x100 rows, 0x105 the archive textures'), written by the image
                                   //        or by XGSuggestSwizzleMode
    unsigned flags;                // +0x30  the public resource flags plus bits the public list does not name
    unsigned not_written_34;       // +0x34
} WhiwhiXgDescription;

#define WHIWHI_XG_LAYOUT_BYTES 0x6c8u  // the block the image hands to the layout method
#define WHIWHI_XG_MAX_MIPS 15u

// Creates the object that knows a texture's layout. Two arguments (measured at all four call sites). Answered
// for one-, two- and three-dimensional textures in a format whose size per pixel the public DXGI format list
// gives (for a block mode: whose element is 1, 2, 4, 8 or 16 bytes and that AMD's library lays); anything else is
// refused with *object set to null.
//
// The object is used through its method table. Offsets the image calls (measured), and what this library does:
//   +0x08 (object)                          gives the object back
//   +0x10 (object, block)                   fills the 0x6c8-byte layout block: the fields the image reads, the
//                                           rest zero (see whiwhi_xg_layout)
//   +0x40 (object, texture memory, 0, subresource, rows, bytes per row, bytes per two-dimensional slice)
//                                           copies one mip of one slice from plain rows into the texture memory
//                                           (for a block mode: puts each element at its place in the arrangement)
//   +0x48 (object, rows, 0, subresource, 0, texture memory, bytes per row, bytes per two-dimensional slice)
//                                           copies one mip of one slice out of the texture memory
//   +0x50 (object, tiles in all, packed-mip record, tile shape, number of records (in: room, out: written),
//          first subresource, records)      the texture's 64 KiB tiles, in the shape of the public
//                                           ID3D12Device::GetResourceTiling (read off the image's caller, fn
//                                           0x3441f0, which passes exactly those seven): tiles in all; the levels
//                                           with tiles of their own and the levels packed into the tail; the
//                                           tile's shape in pixels; per subresource its width, height and depth in
//                                           tiles and its first tile. Answered for a block mode with 64 KiB
//                                           blocks; for any other arrangement logged and refused
// Every other offset is logged and refused.
WHIWHI_XG_XS_API long XGCreateTextureComputer(const WhiwhiXgDescription* description, void** object);

// "You choose the arrangement": the image passes the description, 0, and the address of the description's own
// layout field, whenever a texture's own record leaves the choice to the library (nearly every texture the image
// makes itself). Answered 0x100 - the image's own number for plain rows, which is what a PC's graphics card takes.
// (Until 2026-11-29 this was refused with nothing written; the image then kept whatever lay in the field before.)
WHIWHI_XG_XS_API long XGSuggestSwizzleMode(const WhiwhiXgDescription* description, unsigned second,
                                           unsigned* mode);

// How many calls of each function there were so far.
WHIWHI_XG_XS_API void whiwhi_xg_counts(unsigned long long* creates, unsigned long long* suggestions);

// Bits per pixel of a format code from the public DXGI format list, or 0 for a code this library does not
// answer for. Block-compressed formats have 4 or 8.
WHIWHI_XG_XS_API unsigned whiwhi_xg_bits_per_pixel(unsigned format);

// Fills a 0x6c8-byte layout block for a description exactly as the object's layout method does. Returns 1, or 0
// with the block untouched when the description is not answered.
//
// The block is a 0x38-byte start followed by 15 records of 0x70 bytes, one per mip (measured from how the image
// reads it). Written, with where each is known from:
//   start  +0x10  bytes of one array slice (all its mips)              image multiplies it by the slice number
//   record +0x00  bytes of the mip                                     image uses it as the mip's size
//   record +0x08  where the mip starts inside a slice                  image adds it to the slice's start
//   record +0x10  bytes of one two-dimensional slice of the mip        inferred: the image hands it out next to
//   record +0x1c  bytes of one row                                     a mapped pointer, like a depth and row pitch
//   record +0x28  bytes of one two-dimensional slice of the mip        image compares it with its own number
//   record +0x34  bytes of one row                                     image compares it with its own number
// Everything else in the block is zero: the image was not seen to read it, and what the console writes there is
// not known. For block-compressed formats a "row" is a row of 4 x 4 blocks. For a block mode the numbers are AMD's:
// the slice's bytes with its tail, each mip's place in the slice, and its rows and bytes as laid out in blocks
// (padded to whole blocks; a mip in the tail with the size the library gives it there).
WHIWHI_XG_XS_API int whiwhi_xg_layout(const WhiwhiXgDescription* description, void* block);

// Bytes the whole texture takes in this library's layout: every mip of every array slice, times the samples per
// pixel. 0 for a description that is not answered. The graphics library answers the image's "how much memory
// does this texture need" with this number, so that the memory the image sets aside is the memory this layout
// fills.
WHIWHI_XG_XS_API unsigned long long whiwhi_xg_total_bytes(const WhiwhiXgDescription* description);

// Where the texture has to start in that layout: the block's size for a block mode (AMD's library names it), 0 for
// rows (no alignment of the layout's own) and for a description that is not answered.
WHIWHI_XG_XS_API unsigned long long whiwhi_xg_alignment(const WhiwhiXgDescription* description);

// The arrangement the Windows console's graphics device chooses for a texture whose description leaves it open
// (layout field 0, the public "layout unknown"), as a layout number (0x100 + AMD's swizzle mode; 0x100 is rows):
// AMD's public address library's own chooser, asked with the texture's shape, format and use. 0 when it cannot be
// asked: a format this library has no size for, a texture of several samples, or no address library beside it.
WHIWHI_XG_XS_API unsigned whiwhi_xg_device_layout(const WhiwhiXgDescription* description);

#ifdef __cplusplus
}
#endif

#endif // WHIWHI_WEAVE_XG_XS_H
