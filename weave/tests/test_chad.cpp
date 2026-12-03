// Tests for chad.dll, the convolution reverb (no game data, no GPU, no audio device; made-up impulse responses whose
// answer is known, so no proof with the program, AGENTS.md "Build"): the five exports by their names; a client and
// streams as the documentation describes them; a page convolved with an impulse response that reaches across
// blocks, given as the frequency values of the documented packing (made here by a direct transform of our own, not
// the library's); the ramp of a command's two scales; the status block (last submitted, last processed, none
// failed); the reduction table at the end of an impulse response; an impulse response that does not fit the
// packing answered with silence; "not yet" for what the program does not ask; invalid arguments refused without
// writing.
#include "chad.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <utility>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                                                                    \
    do {                                                                                                               \
        if (!(cond)) {                                                                                                 \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                                \
            ++failures;                                                                                                \
        }                                                                                                              \
    } while (0)

using Activate = long(__stdcall*)(void*, const WhiwhiChadActivation*, WhiwhiChadStatus**, void**);
using Connect = long(__stdcall*)(float*, unsigned long, unsigned long, unsigned long, unsigned long, void**);
using Deactivate = long(__stdcall*)(void*);
using Disconnect = long(__stdcall*)(void*);
using Submit = long(__stdcall*)(void*, const WhiwhiChadCommand*, unsigned long*);

constexpr unsigned kBlock = 1024;
constexpr long kNotYet = static_cast<long>(0x80004001);
constexpr double kPi = 3.14159265358979323846;

// One impulse response block as the documented packing holds it: the transform of 2 x kBlock points (the block's
// samples, then zeros), kBlock complex pairs, the first pair the lowest and the highest frequency. A direct
// transform over the block's non-zero samples.
static void pack_block(const std::vector<std::pair<unsigned, double>>& samples, float* out) {
    for (unsigned j = 0; j <= kBlock; ++j) {
        double re = 0.0;
        double im = 0.0;
        for (const auto& s : samples) {
            const double angle = -2.0 * kPi * j * s.first / (2.0 * kBlock);
            re += s.second * std::cos(angle);
            im += s.second * std::sin(angle);
        }
        if (j == 0) {
            out[0] = static_cast<float>(re);
        } else if (j == kBlock) {
            out[1] = static_cast<float>(re);
        } else {
            out[2 * j] = static_cast<float>(re);
            out[2 * j + 1] = static_cast<float>(im);
        }
    }
}

// An impulse response of `blocks` blocks from (sample index, value) pairs.
static std::vector<float> impulse_response(unsigned blocks, const std::vector<std::pair<unsigned, double>>& samples) {
    std::vector<float> ir(static_cast<std::size_t>(blocks) * 2 * kBlock, 0.0f);
    for (unsigned k = 0; k < blocks; ++k) {
        std::vector<std::pair<unsigned, double>> in_block;
        for (const auto& s : samples) {
            if (s.first / kBlock == k) {
                in_block.push_back({s.first % kBlock, s.second});
            }
        }
        pack_block(in_block, &ir[static_cast<std::size_t>(k) * 2 * kBlock]);
    }
    return ir;
}

static bool wait_for(const WhiwhiChadStatus* status, unsigned long sequence) {
    for (int i = 0; i < 4000; ++i) {
        if (status->last_processed == sequence) {
            return true;
        }
        Sleep(1);
    }
    return false;
}

struct Run {
    Submit submit;
    float* in;
    float* out;
};

// Submits `count` blocks to a stream (the first holding `first`, the rest silence), waits for each, and returns
// all output frames.
static std::vector<float> play(const Run& run, void* stream, WhiwhiChadStatus* status, unsigned count,
                               const std::vector<float>& first, float begin = 1.0f, float end = 1.0f) {
    std::vector<float> all;
    for (unsigned b = 0; b < count; ++b) {
        for (unsigned i = 0; i < kBlock; ++i) {
            run.in[i] = b == 0 ? first[i] : 0.0f;
        }
        WhiwhiChadCommand command{begin, end, run.in, run.out, nullptr};
        unsigned long sequence = 0;
        CHECK(run.submit(stream, &command, &sequence) == 0);
        CHECK(status->last_submitted == sequence);
        CHECK(wait_for(status, sequence));
        CHECK(status->first_failed == 0 && status->result == 0);
        all.insert(all.end(), run.out, run.out + kBlock);
    }
    return all;
}

static double largest(const std::vector<float>& frames, std::size_t from, std::size_t to) {
    double m = 0.0;
    for (std::size_t i = from; i < to && i < frames.size(); ++i) {
        m = std::fmax(m, std::fabs(frames[i]));
    }
    return m;
}

int main(int argc, char** argv) {
    const char* path = argc > 1 ? argv[1] : "chad.dll";
    const HMODULE lib = LoadLibraryA(path);
    if (!lib) {
        std::printf("FAIL could not load %s (error %lu)\n", path, GetLastError());
        return 1;
    }
    const auto activate = reinterpret_cast<Activate>(GetProcAddress(lib, "XDspActivate"));
    const auto connect = reinterpret_cast<Connect>(GetProcAddress(lib, "XDspConnectWithMaximumStreamLimit"));
    const auto deactivate = reinterpret_cast<Deactivate>(GetProcAddress(lib, "XDspDeactivate"));
    const auto disconnect = reinterpret_cast<Disconnect>(GetProcAddress(lib, "XDspDisconnect"));
    const auto submit = reinterpret_cast<Submit>(GetProcAddress(lib, "XDspSubmitCommand"));
    CHECK(activate && connect && deactivate && disconnect && submit);
    if (!activate || !connect || !deactivate || !disconnect || !submit) {
        std::printf("FAIL %s does not export all five entry points\n", path);
        return 1;
    }

    // The client's memory, as the program gives its ring: input page at +0, output page at +0x1000.
    const unsigned long bytes = 0x10000;
    auto* memory = static_cast<float*>(_aligned_malloc(bytes, 64));
    std::memset(memory, 0, bytes);
    Run run{submit, memory, memory + 0x1000 / sizeof(float)};

    void* client = nullptr;
    CHECK(connect(nullptr, bytes, 24, 128, 1, &client) != 0 && client == nullptr);
    CHECK(connect(memory, bytes, 24, 128, 1, nullptr) != 0);
    CHECK(connect(memory, bytes, 24, 128, 3, &client) != 0 && client == nullptr);
    CHECK(connect(memory, bytes, 24, 128, 1, &client) == 0 && client != nullptr);

    std::vector<float> impulse(kBlock, 0.0f);
    impulse[10] = 1.0f;

    // 1. An impulse response with taps in block 0, block 1 and block 8: 0.5 at 0, 0.25 at 1500, 0.125 at 8199.
    {
        std::vector<float> ir = impulse_response(9, {{0, 0.5}, {1500, 0.25}, {8 * kBlock + 7, 0.125}});
        WhiwhiChadActivation p{WHIWHI_CHAD_CONVOLUTION, 0, kBlock, 1, static_cast<unsigned>(ir.size()), ir.data()};
        WhiwhiChadStatus* status = nullptr;
        void* stream = nullptr;
        CHECK(activate(client, &p, &status, &stream) == 0 && status && stream);
        std::fill(ir.begin(), ir.end(), 12345.0f);  // the program may free it after the call
        const std::vector<float> out = play(run, stream, status, 10, impulse);
        CHECK(std::fabs(out[10] - 0.5f) < 1e-4);
        CHECK(std::fabs(out[1510] - 0.25f) < 1e-4);
        CHECK(std::fabs(out[8 * kBlock + 17] - 0.125f) < 1e-4);
        double rest = 0.0;
        for (std::size_t i = 0; i < out.size(); ++i) {
            if (i != 10 && i != 1510 && i != 8 * kBlock + 17) {
                rest = std::fmax(rest, std::fabs(out[i]));
            }
        }
        CHECK(rest < 1e-4);
        CHECK(status->last_processed == 10 && status->last_submitted == 10);
        CHECK(deactivate(stream) == 0);
    }

    // 2. The ramp: a plain impulse response, a block of ones, scales 0 to 1.
    {
        std::vector<float> ir = impulse_response(9, {{0, 1.0}});
        WhiwhiChadActivation p{WHIWHI_CHAD_CONVOLUTION, 0, kBlock, 1, static_cast<unsigned>(ir.size()), ir.data()};
        WhiwhiChadStatus* status = nullptr;
        void* stream = nullptr;
        CHECK(activate(client, &p, &status, &stream) == 0);
        const std::vector<float> out = play(run, stream, status, 1, std::vector<float>(kBlock, 1.0f), 0.0f, 1.0f);
        CHECK(std::fabs(out[0]) < 1e-4);
        CHECK(std::fabs(out[512] - 0.5f) < 1e-4);
        CHECK(std::fabs(out[1023] - 1023.0f / 1024.0f) < 1e-4);
        CHECK(deactivate(stream) == 0);
    }

    // 3. The reduction table: block 8 holds only frequency 500; a table (cut-off 16 from block 8 on) leaves it
    //    out. Without the table the same block is heard.
    for (int with_table = 1; with_table >= 0; --with_table) {
        const unsigned blocks = with_table ? 10 : 9;
        std::vector<float> ir = impulse_response(blocks, {{0, 1.0}});
        float* block8 = &ir[8 * 2 * kBlock];
        std::fill(block8, block8 + 2 * kBlock, 0.0f);
        block8[2 * 500] = 1.0f;
        if (with_table) {
            float* table = &ir[9 * 2 * kBlock];
            std::fill(table, table + 2 * kBlock, 0.0f);
            const std::uint32_t signature = 0xFFFFACE1u;
            const std::uint32_t entry = 16u | (8u << 16);
            std::memcpy(&table[0], &signature, 4);
            std::memcpy(&table[1], &entry, 4);
        }
        WhiwhiChadActivation p{WHIWHI_CHAD_CONVOLUTION, 0, kBlock, 1, static_cast<unsigned>(ir.size()), ir.data()};
        WhiwhiChadStatus* status = nullptr;
        void* stream = nullptr;
        CHECK(activate(client, &p, &status, &stream) == 0);
        std::vector<float> first(kBlock, 0.0f);
        first[0] = 1.0f;
        const std::vector<float> out = play(run, stream, status, 9, first);
        CHECK(std::fabs(out[0] - 1.0f) < 1e-4);
        if (with_table) {
            CHECK(largest(out, 8 * kBlock, 9 * kBlock) < 1e-6);
        } else {
            CHECK(largest(out, 8 * kBlock, 9 * kBlock) > 1e-4);
        }
        CHECK(deactivate(stream) == 0);
    }

    // 4. An impulse response that does not fit the packing (its block 0 turned back fills both halves): silence.
    {
        std::vector<float> ir(9 * 2 * kBlock, 0.0f);
        ir[2 * 500] = 1.0f;
        WhiwhiChadActivation p{WHIWHI_CHAD_CONVOLUTION, 0, kBlock, 1, static_cast<unsigned>(ir.size()), ir.data()};
        WhiwhiChadStatus* status = nullptr;
        void* stream = nullptr;
        CHECK(activate(client, &p, &status, &stream) == 0);
        const std::vector<float> out = play(run, stream, status, 2, impulse);
        CHECK(largest(out, 0, out.size()) == 0.0);
        CHECK(deactivate(stream) == 0);
    }

    // 5. Not asked by the program: "not yet". Outside the documented values: refused, nothing written.
    {
        std::vector<float> ir = impulse_response(9, {{0, 1.0}});
        WhiwhiChadStatus* status = nullptr;
        void* stream = nullptr;
        WhiwhiChadActivation fourier{WHIWHI_CHAD_FORWARD_FOURIER, 0, kBlock, 1, 0, nullptr};
        CHECK(activate(client, &fourier, &status, &stream) == kNotYet);
        WhiwhiChadActivation stereo{WHIWHI_CHAD_CONVOLUTION, 0, kBlock, 2, static_cast<unsigned>(ir.size()), ir.data()};
        CHECK(activate(client, &stereo, &status, &stream) == kNotYet);
        WhiwhiChadActivation short_ir{WHIWHI_CHAD_CONVOLUTION, 0, kBlock, 1, 8 * 2 * kBlock, ir.data()};
        CHECK(activate(client, &short_ir, &status, &stream) != 0);
        WhiwhiChadActivation odd_block{WHIWHI_CHAD_CONVOLUTION, 0, 256, 1, static_cast<unsigned>(ir.size()), ir.data()};
        CHECK(activate(client, &odd_block, &status, &stream) != 0);
        CHECK(activate(nullptr, &short_ir, &status, &stream) != 0);
        CHECK(status == nullptr && stream == nullptr);

        WhiwhiChadActivation p{WHIWHI_CHAD_CONVOLUTION, 0, kBlock, 1, static_cast<unsigned>(ir.size()), ir.data()};
        CHECK(activate(client, &p, &status, &stream) == 0);
        std::vector<float> outside(kBlock + 16, 0.0f);
        WhiwhiChadCommand command{1.0f, 1.0f, outside.data(), run.out, nullptr};
        unsigned long untouched = 0;
        CHECK(submit(stream, &command, &untouched) != 0);
        CHECK(submit(nullptr, &command, &untouched) != 0);
        CHECK(submit(memory, &command, &untouched) != 0);
        CHECK(untouched == 0);
        CHECK(deactivate(stream) == 0);
        CHECK(deactivate(nullptr) != 0);
        CHECK(disconnect(nullptr) != 0);
    }

    CHECK(disconnect(client) == 0);
    _aligned_free(memory);
    FreeLibrary(lib);
    if (failures == 0) {
        std::printf("test_chad: all checks passed (a client, streams, pages convolved across blocks, the ramp, the "
                    "status block, the reduction table, silence for a packing that does not fit, not yet, refusals)\n");
    }
    return failures == 0 ? 0 : 1;
}
