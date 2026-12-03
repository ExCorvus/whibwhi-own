// Test of the texture layout library (no GPU, no game data): made-up descriptions, the layout block's numbers
// worked out by hand, and copies in and out of made-up texture memory.
#include <cstdio>
#include <cstring>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

static int failures = 0;
#define CHECK(...)                                                                                                     \
    do {                                                                                                               \
        if (!(__VA_ARGS__)) {                                                                                          \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #__VA_ARGS__);                                         \
            ++failures;                                                                                                \
        }                                                                                                              \
    } while (0)

namespace {

struct Description {  // the 0x38 bytes the game fills
    unsigned type;
    unsigned not_written_04;
    unsigned long long alignment;
    unsigned long long width;
    unsigned height;
    unsigned short depth_or_array;
    unsigned short mips;
    unsigned format;
    unsigned samples;
    unsigned sample_quality;
    unsigned layout;
    unsigned flags;
    unsigned not_written_34;
};

Description describe(unsigned type, unsigned long long width, unsigned height, unsigned short depth_or_array,
                     unsigned short mips, unsigned format) {
    Description d{};
    d.type = type;
    d.width = width;
    d.height = height;
    d.depth_or_array = depth_or_array;
    d.mips = mips;
    d.format = format;
    return d;
}

unsigned long long at64(const unsigned char* block, std::size_t offset) {
    unsigned long long value = 0;
    std::memcpy(&value, block + offset, sizeof(value));
    return value;
}

unsigned at32(const unsigned char* block, std::size_t offset) {
    unsigned value = 0;
    std::memcpy(&value, block + offset, sizeof(value));
    return value;
}

constexpr std::size_t kBlock = 0x6c8;
constexpr std::size_t kStart = 0x38;
constexpr std::size_t kRecord = 0x70;

// Calls the method at `offset` in the object's method table.
template <typename Result, typename... Arguments>
Result call(void* object, std::size_t offset, Arguments... arguments) {
    void** table = *static_cast<void***>(object);
    return reinterpret_cast<Result (*)(void*, Arguments...)>(table[offset / 8])(object, arguments...);
}

} // namespace

int main() {
    CHECK(sizeof(Description) == 0x38);
    const HMODULE xg = LoadLibraryA("xg_xs.dll");
    CHECK(xg != nullptr);
    if (!xg) {
        return 1;
    }
    const auto create = reinterpret_cast<long (*)(const Description*, void**)>(
        GetProcAddress(xg, "XGCreateTextureComputer"));
    const auto suggest = reinterpret_cast<long (*)(const Description*, unsigned, unsigned*)>(
        GetProcAddress(xg, "XGSuggestSwizzleMode"));
    const auto counts = reinterpret_cast<void (*)(unsigned long long*, unsigned long long*)>(
        GetProcAddress(xg, "whiwhi_xg_counts"));
    const auto bits = reinterpret_cast<unsigned (*)(unsigned)>(GetProcAddress(xg, "whiwhi_xg_bits_per_pixel"));
    const auto layout = reinterpret_cast<int (*)(const Description*, void*)>(GetProcAddress(xg, "whiwhi_xg_layout"));
    CHECK(create && suggest && counts && bits && layout);
    if (!(create && suggest && counts && bits && layout)) {
        return 1;
    }

    // Sizes per pixel from the public format list; codes outside it are not answered.
    CHECK(bits(28) == 32 && bits(61) == 8 && bits(2) == 128 && bits(10) == 64 && bits(56) == 16);
    CHECK(bits(71) == 4 && bits(77) == 8 && bits(80) == 4 && bits(83) == 8 && bits(98) == 8);
    CHECK(bits(0) == 0 && bits(66) == 0 && bits(100) == 0 && bits(0x79) == 0);
// The console's 118 to 120: 16 bits, from the program's own table (measure/texture_formats.py).
CHECK(bits(0x76) == 16 && bits(0x77) == 16 && bits(0x78) == 16 && bits(0x75) == 0);
    CHECK(bits(0x73) == 16 && bits(0x74) == 0);

    // Depth with stencil (19 to 22): the view keeps its 64 bits a pixel, the memory is two planes - 32-bit depth, then
    // 8-bit stencil - each in its own arrangement (here rows). 3840 x 2160, one mip: 33,177,600 + 8,294,400 bytes;
    // plane 0, what the program can name, is the depth plane: rows of 15,360 bytes.
    {
        const auto total = reinterpret_cast<unsigned long long (*)(const Description*)>(
            GetProcAddress(xg, "whiwhi_xg_total_bytes"));
        CHECK(total != nullptr);
        CHECK(bits(19) == 64 && bits(20) == 64);
        const Description depth = describe(3, 3840, 2160, 1, 1, 19);
        CHECK(total && total(&depth) == 3840ull * 2160 * 4 + 3840ull * 2160 * 1);
        std::vector<unsigned char> block(kBlock, 0);
        CHECK(layout(&depth, block.data()) == 1);
        CHECK(at64(block.data(), 0x10) == 3840ull * 2160 * 4);
        CHECK(at32(block.data() + kStart, 0x1c) == 3840u * 4);
        // A colour format of the same 64 bits keeps one plane.
        const Description colour = describe(3, 3840, 2160, 1, 1, 10);
        CHECK(total && total(&colour) == 3840ull * 2160 * 8);
    }

    // 64 x 32, 3 mips, 4 bytes per pixel, 2 array slices: mips of 8192, 2048 and 512 bytes.
    {
        const Description d = describe(3, 64, 32, 2, 3, 28);
        std::vector<unsigned char> block(kBlock, 0xcc);
        CHECK(layout(&d, block.data()) == 1);
        CHECK(at64(block.data(), 0x10) == 8192 + 2048 + 512);
        const unsigned long long sizes[3] = {8192, 2048, 512};
        const unsigned long long offsets[3] = {0, 8192, 8192 + 2048};
        const unsigned rows[3] = {256, 128, 64};
        for (int m = 0; m < 3; ++m) {
            const unsigned char* record = block.data() + kStart + m * kRecord;
            CHECK(at64(record, 0x00) == sizes[m]);
            CHECK(at64(record, 0x08) == offsets[m]);
            CHECK(at64(record, 0x10) == sizes[m]);
            CHECK(at32(record, 0x1c) == rows[m]);
            CHECK(at64(record, 0x28) == sizes[m]);
            CHECK(at32(record, 0x34) == rows[m]);
            CHECK(at64(record, 0x18) == (static_cast<unsigned long long>(rows[m]) << 32));  // +0x18 itself is zero
            CHECK(at64(record, 0x20) == 0 && at32(record, 0x30) == 0 && at64(record, 0x38) == 0);
        }
        // Nothing is written past the last mip or into the unread part of the start.
        CHECK(at64(block.data(), 0x00) == 0 && at64(block.data(), 0x08) == 0 && at64(block.data(), 0x18) == 0);
        bool rest_zero = true;
        for (std::size_t i = kStart + 3 * kRecord; i < kBlock; ++i) {
            rest_zero = rest_zero && block[i] == 0;
        }
        CHECK(rest_zero);

        // The same block comes from the object, and the object copies each subresource to its place.
        void* object = nullptr;
        CHECK(create(&d, &object) == 0);
        CHECK(object != nullptr);
        if (object) {
            std::vector<unsigned char> from_object(kBlock, 0x11);
            CHECK(call<long, void*>(object, 0x10, static_cast<void*>(from_object.data())) == 0);
            CHECK(from_object == block);
            CHECK(call<long, void*>(object, 0x10, static_cast<void*>(nullptr)) != 0);

            const std::size_t stride = 8192 + 2048 + 512;
            std::vector<unsigned char> texture(2 * stride + 64, 0xee);
            std::vector<unsigned char> source(8192);
            for (std::size_t i = 0; i < source.size(); ++i) {
                source[i] = static_cast<unsigned char>(i * 7 + 1);
            }
            // Slice 1, mip 1 is subresource 1 * 3 + 1 = 4: 2048 bytes at stride + 8192.
            CHECK(call<long, void*, unsigned, unsigned, const void*, unsigned, unsigned>(
                      object, 0x40, static_cast<void*>(texture.data()), 0u, 4u,
                      static_cast<const void*>(source.data()), 128u, 2048u) == 0);
            CHECK(std::memcmp(texture.data() + stride + 8192, source.data(), 2048) == 0);
            CHECK(texture[stride + 8192 - 1] == 0xee && texture[stride + 8192 + 2048] == 0xee);
            // And back out again.
            std::vector<unsigned char> out(2048 + 16, 0x33);
            CHECK(call<long, void*, unsigned, unsigned, unsigned, const void*, unsigned, unsigned>(
                      object, 0x48, static_cast<void*>(out.data()), 0u, 4u, 0u,
                      static_cast<const void*>(texture.data()), 128u, 2048u) == 0);
            CHECK(std::memcmp(out.data(), source.data(), 2048) == 0 && out[2048] == 0x33);

            // Refusals change nothing: a wrong row size, a subresource past the end, another plane, memory that
            // is not there, the unexplained argument not 0.
            std::vector<unsigned char> before = texture;
            CHECK(call<long, void*, unsigned, unsigned, const void*, unsigned, unsigned>(
                      object, 0x40, static_cast<void*>(texture.data()), 0u, 4u,
                      static_cast<const void*>(source.data()), 256u, 2048u) != 0);
            CHECK(call<long, void*, unsigned, unsigned, const void*, unsigned, unsigned>(
                      object, 0x40, static_cast<void*>(texture.data()), 0u, 6u,
                      static_cast<const void*>(source.data()), 256u, 8192u) != 0);
            CHECK(call<long, void*, unsigned, unsigned, const void*, unsigned, unsigned>(
                      object, 0x40, static_cast<void*>(texture.data()), 1u, 0u,
                      static_cast<const void*>(source.data()), 256u, 8192u) != 0);
            CHECK(call<long, void*, unsigned, unsigned, const void*, unsigned, unsigned>(
                      object, 0x40, static_cast<void*>(nullptr), 0u, 0u, static_cast<const void*>(source.data()),
                      256u, 8192u) != 0);
            CHECK(call<long, void*, unsigned, unsigned, const void*, unsigned, unsigned>(
                      object, 0x40, static_cast<void*>(texture.data()), 0u, 0u,
                      reinterpret_cast<const void*>(static_cast<size_t>(0x10000)), 256u, 8192u) != 0);
            CHECK(call<long, void*, unsigned, unsigned, unsigned, const void*, unsigned, unsigned>(
                      object, 0x48, static_cast<void*>(out.data()), 0u, 4u, 1u,
                      static_cast<const void*>(texture.data()), 128u, 2048u) != 0);
            CHECK(texture == before);

            // Methods that are not understood answer "not implemented".
            CHECK(call<long, void*, void*, void*>(object, 0x50, static_cast<void*>(nullptr),
                                                  static_cast<void*>(nullptr),
                                                  static_cast<void*>(nullptr)) == static_cast<long>(0x80004001L));
            CHECK(call<long, void*, void*, void*>(object, 0x00, static_cast<void*>(nullptr),
                                                  static_cast<void*>(nullptr),
                                                  static_cast<void*>(nullptr)) == static_cast<long>(0x80004001L));
            CHECK(call<long>(object, 0x08) == 0);
        }
    }

    // A block-compressed texture: 10 x 6, 2 mips, 8 bytes per 4 x 4 block (4 bits per pixel). Sides round up
    // to 12 x 8, then (5 x 3 ->) 8 x 4: 48 and 16 bytes; a row of blocks is 24 and 16 bytes.
    {
        const Description d = describe(3, 10, 6, 1, 2, 71);
        std::vector<unsigned char> block(kBlock, 0xcc);
        CHECK(layout(&d, block.data()) == 1);
        CHECK(at64(block.data(), 0x10) == 64);
        CHECK(at64(block.data() + kStart, 0x00) == 48 && at32(block.data() + kStart, 0x34) == 24);
        CHECK(at64(block.data() + kStart + kRecord, 0x00) == 16 && at64(block.data() + kStart + kRecord, 0x08) == 48);
        CHECK(at32(block.data() + kStart + kRecord, 0x34) == 16);
    }

    // A volume: 8 x 8 x 4, 2 mips, 1 byte per pixel: 256 bytes (4 slices of 64), then 4 x 4 x 2 = 32 (2 of 16).
    {
        const Description d = describe(4, 8, 8, 4, 2, 61);
        std::vector<unsigned char> block(kBlock, 0xcc);
        CHECK(layout(&d, block.data()) == 1);
        CHECK(at64(block.data(), 0x10) == 288);
        CHECK(at64(block.data() + kStart, 0x00) == 256 && at64(block.data() + kStart, 0x28) == 64);
        CHECK(at64(block.data() + kStart + kRecord, 0x00) == 32 && at64(block.data() + kStart + kRecord, 0x28) == 16);
        CHECK(at64(block.data() + kStart + kRecord, 0x08) == 256);
    }

    // One-dimensional: the height is taken as 1 whatever the field holds.
    {
        const Description d = describe(2, 100, 77, 1, 1, 61);
        std::vector<unsigned char> block(kBlock, 0xcc);
        CHECK(layout(&d, block.data()) == 1);
        CHECK(at64(block.data(), 0x10) == 100);
    }

    // What is not answered: a format outside the public list, no mips, too many mips, a shape that is not a
    // texture, a side of 0. The block is left alone and the place for the object is cleared.
    {
        const Description bad[] = {describe(3, 64, 32, 1, 1, 0x79), describe(3, 64, 32, 1, 0, 28),
                                   describe(3, 64, 32, 1, 16, 28),  describe(1, 64, 32, 1, 1, 28),
                                   describe(3, 0, 32, 1, 1, 28),    describe(3, 64, 0, 1, 1, 28)};
        for (const Description& d : bad) {
            std::vector<unsigned char> block(kBlock, 0xcc);
            CHECK(layout(&d, block.data()) == 0);
            CHECK(block[0] == 0xcc && block[kBlock - 1] == 0xcc);
            void* object = reinterpret_cast<void*>(static_cast<size_t>(0xdeadbeef));
            CHECK(create(&d, &object) != 0);
            CHECK(object == nullptr);
        }
        void* object = reinterpret_cast<void*>(static_cast<size_t>(0xdeadbeef));
        CHECK(create(nullptr, &object) != 0 && object == nullptr);
        const Description good = describe(3, 64, 32, 1, 1, 28);
        CHECK(create(&good, nullptr) != 0);
    }

    // The mode question is answered with the image's own number for plain rows, whatever lay in the field.
    {
        Description d = describe(3, 64, 32, 1, 1, 28);
        d.layout = 0x1234;
        CHECK(suggest(&d, 0, &d.layout) == 0);
        CHECK(d.layout == 0x100);
        CHECK(suggest(&d, 0, nullptr) != 0);
        unsigned long long creates = 0, suggestions = 0;
        counts(&creates, &suggestions);
        CHECK(creates == 9 && suggestions == 2);
    }

    // A description that leaves the arrangement to the device (layout field 0): the Windows console's device's
    // choice, asked of AMD's chooser through whiwhi_xg_device_layout, and the size of what it chooses. 512 x 512 BC1
    // with 10 mips: 64 KiB blocks, display type, with the address swizzle (mode 26, layout 0x11a), 3 blocks. 32 x 32
    // BC7 with 6 mips: one 4 KiB block (mode 22). A screen-sized four-channel half-float render target: 64 KiB
    // render type (mode 27). Three 32-bit channels lie in rows only.
    {
        const auto device_layout = reinterpret_cast<unsigned (*)(const Description*)>(
            GetProcAddress(xg, "whiwhi_xg_device_layout"));
        const auto total = reinterpret_cast<unsigned long long (*)(const Description*)>(
            GetProcAddress(xg, "whiwhi_xg_total_bytes"));
        CHECK(device_layout && total);
        if (device_layout && total) {
            Description big = describe(3, 512, 512, 1, 10, 71);
            CHECK(device_layout(&big) == 0x11a);
            big.layout = device_layout(&big);
            CHECK(total(&big) == 0x30000);
            Description small = describe(3, 32, 32, 1, 6, 98);
            CHECK(device_layout(&small) == 0x116);
            small.layout = device_layout(&small);
            CHECK(total(&small) == 0x1000);
            Description target = describe(3, 1920, 1080, 1, 1, 10);
            target.flags = 1;
            CHECK(device_layout(&target) == 0x11b);
            Description three = describe(3, 64, 64, 1, 1, 6);
            CHECK(device_layout(&three) == 0x100);
            // A compressed texture one block high is tiled too, never rows: 256 x 4 BC6H, one level, is four 4 KiB
            // blocks (the stop of 2026-12-01 14:06 asked one page of it); 4 x 4 BC7 one block. A line stays in rows.
            Description strip = describe(3, 256, 4, 1, 1, 95);
            CHECK(device_layout(&strip) == 0x116);
            strip.layout = device_layout(&strip);
            CHECK(total(&strip) == 0x4000);
            Description one_block = describe(3, 4, 4, 1, 1, 98);
            CHECK(device_layout(&one_block) == 0x116);
            Description line = describe(2, 128, 1, 1, 1, 65);
            CHECK(device_layout(&line) == 0x100);
            // AMD's Balanced mode (opt4space): 256 x 256 BC1, one level, is 32 KiB in 4 KiB blocks, as the archive's
            // piece of 8 pages at the stop of 2026-12-01 14:47; with 7 levels it stays in 64 KiB blocks.
            Description level = describe(3, 256, 256, 1, 1, 71);
            CHECK(device_layout(&level) == 0x116);
            level.layout = device_layout(&level);
            CHECK(total(&level) == 0x8000);
            Description chain = describe(3, 256, 256, 1, 7, 71);
            CHECK(device_layout(&chain) == 0x11a);
        }
    }

    // A texture the program streams in 64 KiB tiles (layout number 0x10a, which it writes itself): 512 x 512, BC1
    // (8 bytes per 4 x 4 block), 10 mips. Laid by AMD's address library beside the weave for the console GPU's
    // generation: blocks of 128 x 64 elements (512 x 256 pixels); only level 0 has tiles of its own (1 x 2), the
    // levels from 1 on lie in the tail, which is the slice's first tile; 3 tiles in all.
    {
        Description d = describe(3, 512, 512, 1, 10, 71);
        d.layout = 0x10a;
        const auto total = reinterpret_cast<unsigned long long (*)(const Description*)>(
            GetProcAddress(xg, "whiwhi_xg_total_bytes"));
        const auto alignment = reinterpret_cast<unsigned long long (*)(const Description*)>(
            GetProcAddress(xg, "whiwhi_xg_alignment"));
        CHECK(total && alignment);
        CHECK(total && total(&d) == 0x30000);
        CHECK(alignment && alignment(&d) == 0x10000);
        // A description the address library does not lay in its mode (a line of 128 pixels in mode 5) keeps rows.
        Description line = describe(2, 128, 1, 1, 1, 28);
        line.layout = 0x105;
        CHECK(total && total(&line) == 512);
        CHECK(alignment && alignment(&line) == 0);
        void* object = nullptr;
        CHECK(create(&d, &object) == 0);
        CHECK(object != nullptr);
        if (object) {
            unsigned all = 0, room = 16;
            unsigned shape[3] = {};
            unsigned char packed[12];
            unsigned char records[16 * 12];
            std::memset(packed, 0xcc, sizeof(packed));
            std::memset(records, 0xcc, sizeof(records));
            CHECK(call<long, unsigned*, unsigned char*, unsigned*, unsigned*, unsigned, unsigned char*>(
                      object, 0x50, &all, packed, shape, &room, 0u, records) == 0);
            CHECK(all == 3);
            CHECK(packed[0] == 1 && packed[1] == 9 && packed[2] == 0 && packed[3] == 0);
            CHECK(at32(packed, 4) == 1 && at32(packed, 8) == 0);
            CHECK(shape[0] == 512 && shape[1] == 256 && shape[2] == 1);
            CHECK(room == 10);
            unsigned short down = 0, layers = 0;
            std::memcpy(&down, records + 4, 2);
            std::memcpy(&layers, records + 6, 2);
            CHECK(at32(records, 0) == 1 && down == 2 && layers == 1 && at32(records, 8) == 1);
            for (int i = 1; i < 10; ++i) {
                CHECK(at32(records + i * 12, 0) == 0 && at32(records + i * 12, 4) == 0 &&
                      at32(records + i * 12, 8) == 0xffffffffu);
            }
            CHECK(records[10 * 12] == 0xcc);  // nothing past the records written

            // The layout block: the slice is 3 tiles; level 0 starts at 64 KiB and takes 128 KiB; level 1 lies in
            // the tail, at 32 KiB.
            std::vector<unsigned char> block(kBlock, 0xcc);
            CHECK(call<long, void*>(object, 0x10, static_cast<void*>(block.data())) == 0);
            CHECK(at64(block.data(), 0x10) == 0x30000);
            CHECK(at64(block.data() + kStart, 0x00) == 0x20000 && at64(block.data() + kStart, 0x08) == 0x10000);
            CHECK(at64(block.data() + kStart + kRecord, 0x08) == 0x8000);

            // Rows into the arrangement and out again: level 2, 32 x 32 blocks of 8 bytes. In the arrangement the
            // rows do not lie one after the other.
            std::vector<unsigned char> texture(0x30000, 0);
            std::vector<unsigned char> rows(32 * 32 * 8), back(32 * 32 * 8, 0x55);
            for (std::size_t i = 0; i < rows.size(); ++i) {
                rows[i] = static_cast<unsigned char>(i * 13 + 5);
            }
            CHECK(call<long, void*, unsigned, unsigned, const void*, unsigned, unsigned>(
                      object, 0x40, static_cast<void*>(texture.data()), 0u, 2u,
                      static_cast<const void*>(rows.data()), 256u, 8192u) == 0);
            CHECK(std::memcmp(texture.data() + 0x4000, rows.data(), rows.size()) != 0);
            CHECK(call<long, void*, unsigned, unsigned, unsigned, const void*, unsigned, unsigned>(
                      object, 0x48, static_cast<void*>(back.data()), 0u, 2u, 0u,
                      static_cast<const void*>(texture.data()), 256u, 8192u) == 0);
            CHECK(back == rows);
            // +0x30, the texel's place: in the arrangement, the 8 bytes at the place named for every texel of level 2
            // are its block's, as the copy put them (a texel lies in its 4 x 4 block); the bit position is 0.
            {
                bool all_there = true;
                unsigned bit = 77;
                for (unsigned y = 0; y < 128; y += 3) {
                    for (unsigned long long x = 0; x < 128; x += 5) {
                        const unsigned long long place =
                            call<unsigned long long, unsigned, unsigned, unsigned long long, unsigned, unsigned, unsigned,
                                 unsigned*>(object, 0x30, 0u, 2u, x, y, 0u, 0u, &bit);
                        const std::size_t from = (y / 4) * 256 + static_cast<std::size_t>(x / 4) * 8;
                        if (place + 8 > texture.size() || std::memcmp(texture.data() + place, rows.data() + from, 8) != 0) {
                            all_there = false;
                        }
                    }
                }
                CHECK(all_there);
                CHECK(bit == 0);
            }
            // Rows narrower than the level are not taken.
            CHECK(call<long, void*, unsigned, unsigned, const void*, unsigned, unsigned>(
                      object, 0x40, static_cast<void*>(texture.data()), 0u, 2u,
                      static_cast<const void*>(rows.data()), 128u, 8192u) != 0);
            CHECK(call<long>(object, 0x08) == 0);
        }
    }

    // +0x30 on a texture in rows, shaped as the program's table of curves (128 x 4, format 11: four 16-bit values a
    // texel, 1,024 bytes a row): texel 5 of row 2 lies at byte 2 * 1024 + 5 * 8. A level the texture does not have is
    // answered 0, said in the log.
    {
        Description curves = describe(3, 128, 4, 1, 1, 11);
        curves.layout = 0x100;
        void* object = nullptr;
        CHECK(create(&curves, &object) == 0 && object != nullptr);
        if (object) {
            using Place = unsigned long long;
            CHECK((call<Place, unsigned, unsigned, unsigned long long, unsigned, unsigned, unsigned, unsigned*>(
                      object, 0x30, 0u, 0u, 5ull, 2u, 0u, 0u, nullptr)) == 2 * 1024 + 5 * 8);
            CHECK((call<Place, unsigned, unsigned, unsigned long long, unsigned, unsigned, unsigned, unsigned*>(
                      object, 0x30, 0u, 0u, 127ull, 3u, 0u, 0u, nullptr)) == 3 * 1024 + 127 * 8);
            CHECK((call<Place, unsigned, unsigned, unsigned long long, unsigned, unsigned, unsigned, unsigned*>(
                      object, 0x30, 0u, 1u, 0ull, 0u, 0u, 0u, nullptr)) == 0);
            CHECK(call<long>(object, 0x08) == 0);
        }
    }

    if (failures == 0) {
        std::printf("all checks passed\n");
    }
    return failures ? 1 : 0;
}
