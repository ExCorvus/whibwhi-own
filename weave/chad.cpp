// chad.dll: the Windows console's convolution reverb (XDSP). See chad.h and docs/console-libs/chad.md.
//
// What the console's hardware does (Microsoft's public XDSP documentation, docs.xbox.com, read 2026-12-03):
//   - a client is connected with one block of memory, in which every input and output page lies;
//   - a stream is activated with an impulse response given as frequency values (real and imaginary in pairs) and
//     a block size; each command gives it one block of input frames and gets back one block of output frames, the
//     input convolved with the impulse response, multiplied by a ramp from the command's begin scale towards its
//     end scale;
//   - submitting only queues the command and gives back its sequence number; the hardware works beside the
//     program and writes into the stream's status block the last command taken, the last one finished, the first
//     failed (0: none) and the result;
//   - an impulse response may end in a reduction table (a block starting with 0xFFFFACE1, then up to 15 pairs of
//     16-bit numbers: a cut-off and a block index): from that block on, the frequencies at and above the cut-off
//     are left out. The first 8 blocks are never reduced.
//
// What the program asks (its calls, docs/console-libs/chad.md): one client on its 0x60000-byte ring, 24 seconds of
// impulse response in all, at most 128 streams, mono; streams of convolution in blocks of 1024 frames, mono, with
// impulse responses of 0x23800, 0x28800 and 0x30000 floats (the starts of 2026-12-01); every command with both
// scales 1.0. The impulse responses come from the program's own files, as frequency values made before it runs: an
// impulse-response object is started from a file's chunk header and the values are copied in unchanged (fn 0x12cc4f0,
// fn 0x1046840), then handed to the reverb (fn 0x3b770). The same object could be filled through a forward Fourier
// stream in blocks of 1024 frames (fn 0x43b3920, fn 0x43b3980, fn 0x43b3cc0), but no caller of that road was found.
// So how a block of values is laid out, and how many values a block holds, is in the program's values themselves.
//
// How the weave answers it: each client has its own worker, the hardware server in its PC form, beside the
// program's flow. XDspActivate takes a copy of the impulse response; XDspSubmitCommand queues the command, writes
// last_submitted and gives back the sequence number; the worker convolves the block and then writes last_processed.
// The convolution is the uniformly partitioned one in the frequency domain. The documentation does not say how many
// values an impulse response block holds or how they are packed. Two readings fit its lengths (at least
// 9 x block_frames x 2 floats, at most 16 s x 48000 x 2): a block of 2 x block_frames values, the transform of
// block_frames frames followed by as many zeros, and a block of block_frames values, the transform of
// block_frames / 2 frames followed by as many zeros. In both, the values are complex pairs, the first pair holding
// the lowest frequency (real) and the highest (real). The worker reads the program's own impulse response both ways,
// once per stream: under the right reading its first 8 blocks, turned back, are samples followed by zeros. If there
// is a reduction table, the place where it begins also tells the block. The stream is convolved in the reading its
// values fit, in steps of that reading's frames (one or two steps per command); when the values fit neither
// reading, or both about as well, its pages are answered with silence and the log says "not yet".
// The Fourier streams (no caller of the program's forward road was found; the inverse one is not asked) and stereo
// streams (the program's client is connected for one channel) are answered "not yet" (E_NOTIMPL).
//
// The transforms are the weave's own (radix 2, no third-party code). The log lines state what happened (rule 14);
// the worker writes them, beside the program's flow (rule 13).
#include "chad.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <complex>
#include <condition_variable>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <new>
#include <string>
#include <thread>
#include <vector>

namespace {

void say(const char* format, ...) {
    char text[768];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    std::fprintf(stderr, "[chad] %s\n", text);
    std::fflush(stderr);
}

constexpr long kInvalidArg = static_cast<long>(0x80070057);
constexpr long kPointer = static_cast<long>(0x80004003);
constexpr long kOutOfMemory = static_cast<long>(0x8007000E);
constexpr long kNotYet = static_cast<long>(0x80004001);  // E_NOTIMPL: the weave's "not yet"
constexpr unsigned kClientMagic = 0x746e6c63;  // "clnt"
constexpr unsigned kStreamMagic = 0x6d727473;  // "strm"
constexpr std::uint32_t kReductionSignature = 0xFFFFACE1u;
constexpr unsigned kNeverReduced = 8;
constexpr double kSampleRate = 48000.0;
// The share of a turned-back block that may lie in its zero half and still count as fitting: a block of the
// program's own impulse response, made with single-precision floats, leaves about 1e-12 there; a highest frequency
// left out of the packing leaves about 1 / (4 x block_frames).
constexpr double kFitRatio = 1e-3;
// How many times smaller that share must be under one reading than under the other for the values to tell which
// reading is theirs. Under the right reading it is the rounding of single-precision floats (about 1e-12); under the
// other, the cut at the middle of the frequencies leaves about 1e-4 and more.
constexpr double kDecides = 100.0;

using Complex = std::complex<float>;

// A radix-2 transform of a fixed power-of-two size, forward (e^-i) or back (e^+i, unscaled).
class Transform {
public:
    explicit Transform(unsigned size) : size_(size), twiddles_(size / 2), reversed_(size) {
        unsigned bits = 0;
        while ((1u << bits) < size) {
            ++bits;
        }
        for (unsigned i = 0; i < size; ++i) {
            unsigned r = 0;
            for (unsigned b = 0; b < bits; ++b) {
                r |= ((i >> b) & 1u) << (bits - 1 - b);
            }
            reversed_[i] = r;
        }
        const double pi = 3.14159265358979323846;
        for (unsigned i = 0; i < size / 2; ++i) {
            const double angle = -2.0 * pi * i / size;
            twiddles_[i] = Complex(static_cast<float>(std::cos(angle)), static_cast<float>(std::sin(angle)));
        }
    }

    void run(Complex* data, bool back) const {
        for (unsigned i = 0; i < size_; ++i) {
            if (i < reversed_[i]) {
                std::swap(data[i], data[reversed_[i]]);
            }
        }
        for (unsigned length = 2; length <= size_; length <<= 1) {
            const unsigned half = length / 2;
            const unsigned step = size_ / length;
            for (unsigned start = 0; start < size_; start += length) {
                for (unsigned j = 0; j < half; ++j) {
                    Complex w = twiddles_[j * step];
                    if (back) {
                        w = std::conj(w);
                    }
                    const Complex a = data[start + j];
                    const Complex b = data[start + j + half] * w;
                    data[start + j] = a + b;
                    data[start + j + half] = a - b;
                }
            }
        }
    }

private:
    unsigned size_;
    std::vector<Complex> twiddles_;
    std::vector<unsigned> reversed_;
};

struct Client;

struct Stream {
    unsigned magic = kStreamMagic;
    unsigned long number = 0;
    Client* client = nullptr;
    WhiwhiChadStatus status{};
    unsigned long submitted = 0;          // written by the program's submits, under the client's lock
    bool retired = false;                 // under the client's lock
    unsigned block = 0;                   // frames per command
    std::vector<float> raw;               // the impulse response as the program gave it, until the worker reads it
    // Worker's own, after the check:
    bool ready = false;
    bool fits = false;
    unsigned partition = 0;               // frames per impulse response block in the reading that fits: one step
    unsigned blocks = 0;                  // impulse response blocks convolved (the reduction table not among them)
    std::vector<Complex> spectra;         // blocks x (partition + 1): frequencies 0 .. partition of each block
    std::vector<Complex> history;         // blocks x (partition + 1): the transforms of the latest steps of input
    unsigned newest = 0;                  // the history slot of the latest step
    std::vector<float> previous;          // the previous step's input frames (partition)
    std::vector<Complex> work;            // 2 x partition
    std::vector<Complex> sum;             // partition + 1
    Transform* transform = nullptr;
    unsigned long long answered = 0;
};

struct Job {
    Stream* stream = nullptr;
    bool check = false;                   // the stream's first job: read and check its impulse response
    unsigned long sequence = 0;
    WhiwhiChadCommand command{};
};

struct Client {
    unsigned magic = kClientMagic;
    const unsigned char* memory = nullptr;
    unsigned long memory_bytes = 0;
    unsigned long seconds = 0;
    unsigned long maximum_streams = 0;
    unsigned long maximum_channels = 0;
    std::mutex lock;
    std::condition_variable wake;
    std::condition_variable idle;
    std::deque<Job> jobs;
    Stream* working = nullptr;            // the stream whose job the worker is doing, under the lock
    bool stopping = false;
    std::thread worker;
    std::atomic<unsigned long long> pages{0};
    std::atomic<unsigned long> silent_streams{0};
    unsigned long streams = 0;            // under the lock
};

std::atomic<unsigned long> g_streams{0};

bool inside(const Client* client, const void* pointer, unsigned long bytes) {
    const auto* p = static_cast<const unsigned char*>(pointer);
    return p && (reinterpret_cast<std::uintptr_t>(p) & 15u) == 0 && p >= client->memory &&
           p + bytes <= client->memory + client->memory_bytes;
}

// One reading of the impulse response: blocks of 2 x partition values, each the transform of 2 x partition points
// (partition frames, then as many zeros), the first pair the lowest and the highest frequency.
struct Reading {
    unsigned partition = 0;               // frames per block
    unsigned values = 0;                  // values per block: 2 x partition
    unsigned total = 0;                   // blocks, the reduction table among them
    unsigned checked = 0;                 // blocks turned back for the check
    bool usable = false;                  // the impulse response is whole blocks of this reading
    bool table = false;                   // its last block begins with the reduction table's signature
    double near_half = 0.0;               // energy of the turned-back blocks in their sample halves
    double far_half = 0.0;                // ... and in their zero halves
    double peak = 0.0;                    // the largest turned-back sample

    double ratio() const { return near_half > 0.0 ? far_half / near_half : 0.0; }
    bool fits() const { return usable && near_half > 0.0 && far_half / near_half < kFitRatio; }
};

// One block's values as the frequencies 0 .. partition of the transform of 2 x partition points. Frequencies at and
// above `kept` are left out (the reduction table); the first pair (the lowest and the highest) is always taken.
void unpack(const float* in, unsigned partition, unsigned kept, Complex* out) {
    out[0] = Complex(in[0], 0.0f);
    out[partition] = Complex(in[1], 0.0f);
    const unsigned end = std::min(kept, partition);
    for (unsigned j = 1; j < end; ++j) {
        out[j] = Complex(in[2 * j], in[2 * j + 1]);
    }
}

// Reads the impulse response as blocks of 2 x partition values and turns its first blocks back.
Reading evaluate(const std::vector<float>& raw, unsigned partition) {
    Reading r;
    r.partition = partition;
    r.values = 2 * partition;
    if (raw.empty() || raw.size() % r.values != 0) {
        return r;
    }
    r.usable = true;
    r.total = static_cast<unsigned>(raw.size() / r.values);
    if (r.total > kNeverReduced) {
        std::uint32_t first = 0;
        std::memcpy(&first, &raw[static_cast<std::size_t>(r.total - 1) * r.values], 4);
        r.table = first == kReductionSignature;
    }
    r.checked = std::min(r.total - (r.table ? 1u : 0u), kNeverReduced);
    const unsigned size = 2 * partition;
    const Transform transform(size);
    std::vector<Complex> work(size);
    for (unsigned k = 0; k < r.checked; ++k) {
        std::fill(work.begin(), work.end(), Complex());
        unpack(&raw[static_cast<std::size_t>(k) * r.values], partition, partition, work.data());
        for (unsigned j = 1; j < partition; ++j) {
            work[size - j] = std::conj(work[j]);
        }
        transform.run(work.data(), true);
        for (unsigned i = 0; i < size; ++i) {
            const double v = work[i].real() / size;
            (i < partition ? r.near_half : r.far_half) += v * v;
            r.peak = std::max(r.peak, std::fabs(v));
        }
    }
    return r;
}

std::string describe(const Reading& r) {
    char text[200];
    if (!r.usable) {
        std::snprintf(text, sizeof(text), "as blocks of %u values (%u frames each): not whole blocks", r.values,
                      r.partition);
    } else {
        std::snprintf(text, sizeof(text), "as blocks of %u values (%u frames each): %u blocks%s, %.2e of the energy "
                      "of the first %u turned back in their zero halves", r.values, r.partition, r.total,
                      r.table ? " with a reduction table" : "", r.near_half > 0.0 ? r.ratio() : 0.0, r.checked);
    }
    return text;
}

// Reads the stream's impulse response in the reading its values fit, applies the reduction table, and says so.
void prepare(Stream* s) {
    const unsigned block = s->block;
    const Reading wide = evaluate(s->raw, block);
    const Reading narrow = evaluate(s->raw, block / 2);
    const Reading* chosen = nullptr;
    const char* why = "";
    if (wide.table != narrow.table) {
        const Reading& r = wide.table ? wide : narrow;
        if (r.fits()) {
            chosen = &r;
            why = "its reduction table begins where a block of one reading begins, and its values fit that reading";
        } else {
            why = "its reduction table begins where a block of one reading begins, but its values do not fit that "
                  "reading";
        }
    } else if (wide.fits() && narrow.fits()) {
        if (wide.ratio() * kDecides <= narrow.ratio()) {
            chosen = &wide;
        } else if (narrow.ratio() * kDecides <= wide.ratio()) {
            chosen = &narrow;
        }
        why = chosen ? "its values fit one reading far better than the other"
                     : "its values fit both readings about as well, so they do not tell which is theirs";
    } else if (wide.fits() || narrow.fits()) {
        chosen = wide.fits() ? &wide : &narrow;
        why = "its values fit one reading only";
    } else {
        why = "its values fit neither reading";
    }
    const std::string as_wide = describe(wide);
    const std::string as_narrow = describe(narrow);
    if (!chosen) {
        s->raw.clear();
        s->raw.shrink_to_fit();
        s->fits = false;
        s->ready = true;
        s->client->silent_streams.fetch_add(1);
        say("stream %lu: convolution of %u-frame blocks, mono; its impulse response read %s; read %s; %s - this "
            "stream's pages are answered with silence: not yet", s->number, block, as_wide.c_str(),
            as_narrow.c_str(), why);
        return;
    }

    // The reduction table: entries of a cut-off and the block it holds from; one counts only if its block comes
    // after the block of the entry before it.
    const unsigned partition = chosen->partition;
    const unsigned values = chosen->values;
    unsigned total = chosen->total;
    struct Entry {
        unsigned cutoff;
        unsigned from;
    };
    std::vector<Entry> entries;
    if (chosen->table) {
        const float* table = &s->raw[static_cast<std::size_t>(total - 1) * values];
        for (unsigned i = 1; i <= 15; ++i) {
            std::uint32_t word = 0;
            std::memcpy(&word, &table[i], 4);
            const unsigned cutoff = word & 0xffffu;
            const unsigned from = word >> 16;
            if (cutoff == 0 && from == 0) {
                break;
            }
            if (cutoff < 16 || cutoff % 16 != 0 || cutoff > block || from < kNeverReduced) {
                say("stream %lu: reduction entry %u (cut-off %u, from block %u) is outside the documented rule; "
                    "left out", s->number, i, cutoff, from);
                continue;
            }
            if (!entries.empty() && from <= entries.back().from) {
                continue;
            }
            entries.push_back({cutoff, from});
        }
        --total;
    }
    s->partition = partition;
    s->blocks = total;
    const std::size_t bins = static_cast<std::size_t>(partition) + 1;
    s->spectra.assign(total * bins, Complex());
    bool highest_carried = false;
    for (unsigned k = 0; k < total; ++k) {
        unsigned kept = partition;
        for (const Entry& e : entries) {
            if (k >= e.from) {
                kept = e.cutoff;
            }
        }
        const float* in = &s->raw[static_cast<std::size_t>(k) * values];
        unpack(in, partition, kept, &s->spectra[k * bins]);
        if (in[1] != 0.0f) {
            highest_carried = true;
        }
    }
    s->raw.clear();
    s->raw.shrink_to_fit();
    s->transform = new Transform(2 * partition);
    s->work.assign(2 * partition, Complex());
    s->history.assign(total * bins, Complex());
    s->previous.assign(partition, 0.0f);
    s->sum.assign(bins, Complex());
    s->fits = true;
    s->ready = true;
    const double seconds = total * static_cast<double>(partition) / kSampleRate;
    std::string reduction;
    if (chosen->table) {
        reduction = ", a reduction table with " + std::to_string(entries.size()) +
                    (entries.size() == 1 ? " entry" : " entries");
    }
    say("stream %lu: convolution of %u-frame blocks, mono; its impulse response read %s; read %s; %s - read as "
        "blocks of %u values: %u blocks of %u frames (%.2f s at 48 kHz)%s, the highest frequency %s, the largest "
        "sample %.3g; convolved in %u step(s) of %u frames per command", s->number, block, as_wide.c_str(),
        as_narrow.c_str(), why, values, total, partition, seconds, reduction.c_str(),
        highest_carried ? "carried" : "not carried (0 in every block)", chosen->peak, block / partition, partition);
}

void convolve(Stream* s, const WhiwhiChadCommand& command) {
    const unsigned block = s->block;
    float* out = command.output;
    if (!s->fits) {
        std::memset(out, 0, sizeof(float) * block);
        return;
    }
    const unsigned partition = s->partition;
    const unsigned size = 2 * partition;
    const std::size_t bins = static_cast<std::size_t>(partition) + 1;
    const float scale = 1.0f / static_cast<float>(size);
    const float begin = command.begin_scale;
    const float step = (command.end_scale - command.begin_scale) / static_cast<float>(block);
    for (unsigned at = 0; at < block; at += partition) {
        // This step's input, after the previous step's, transformed into the history.
        const float* in = command.input + at;
        for (unsigned i = 0; i < partition; ++i) {
            s->work[i] = Complex(s->previous[i], 0.0f);
            s->work[partition + i] = Complex(in[i], 0.0f);
            s->previous[i] = in[i];
        }
        s->transform->run(s->work.data(), false);
        s->newest = (s->newest + 1) % s->blocks;
        std::memcpy(&s->history[s->newest * bins], s->work.data(), sizeof(Complex) * bins);
        // The sum over the impulse response's blocks: block k meets the input of k steps ago.
        std::fill(s->sum.begin(), s->sum.end(), Complex());
        for (unsigned k = 0; k < s->blocks; ++k) {
            const unsigned slot = (s->newest + s->blocks - k) % s->blocks;
            const Complex* x = &s->history[slot * bins];
            const Complex* h = &s->spectra[k * bins];
            Complex* y = s->sum.data();
            for (std::size_t j = 0; j < bins; ++j) {
                y[j] += x[j] * h[j];
            }
        }
        for (unsigned j = 0; j <= partition; ++j) {
            s->work[j] = s->sum[j];
        }
        for (unsigned j = 1; j < partition; ++j) {
            s->work[size - j] = std::conj(s->sum[j]);
        }
        s->transform->run(s->work.data(), true);
        for (unsigned i = 0; i < partition; ++i) {
            const unsigned frame = at + i;
            out[frame] = s->work[partition + i].real() * scale * (begin + step * static_cast<float>(frame));
        }
    }
}

void work(Client* client) {
    for (;;) {
        Job job;
        {
            std::unique_lock<std::mutex> guard(client->lock);
            client->wake.wait(guard, [client] { return client->stopping || !client->jobs.empty(); });
            if (client->jobs.empty()) {
                return;
            }
            job = client->jobs.front();
            client->jobs.pop_front();
            client->working = job.stream;
        }
        Stream* s = job.stream;
        if (job.check) {
            try {
                prepare(s);
            } catch (const std::bad_alloc&) {
                s->fits = false;
                s->ready = true;
                client->silent_streams.fetch_add(1);
                say("stream %lu: no memory for its impulse response - its pages are answered with silence: not yet",
                    s->number);
            }
        } else {
            convolve(s, job.command);
            InterlockedExchange(reinterpret_cast<volatile LONG*>(&s->status.last_processed),
                                static_cast<LONG>(job.sequence));
            ++s->answered;
            const unsigned long long pages = ++client->pages;
            if (s->answered == 1) {
                say("stream %lu: its first page answered (command 1, scales %.3f to %.3f)", s->number,
                    static_cast<double>(job.command.begin_scale), static_cast<double>(job.command.end_scale));
            }
            if (pages == 100 || pages == 10000 || pages == 1000000) {
                say("%llu pages answered so far", pages);
            }
        }
        {
            std::lock_guard<std::mutex> guard(client->lock);
            client->working = nullptr;
        }
        client->idle.notify_all();
    }
}

} // namespace

// The exports are called from a program that was not built with this compiler's runtime. Nothing leaves these
// bodies as an exception.

extern "C" {

long __stdcall XDspConnectWithMaximumStreamLimit(float* memory, unsigned long memory_bytes,
                                                 unsigned long impulse_response_seconds, unsigned long maximum_streams,
                                                 unsigned long maximum_channels, void** client) {
    if (!client || !memory) {
        say("XDspConnectWithMaximumStreamLimit: no memory or no place for the client handle - invalid argument");
        return kInvalidArg;
    }
    if (memory_bytes < 64 * 1024 || memory_bytes > 500ul * 1024 * 1024 || maximum_channels < 1 ||
        maximum_channels > 2 || maximum_streams > 256 || impulse_response_seconds > 128) {
        say("XDspConnectWithMaximumStreamLimit(memory %p, 0x%lx bytes, %lu s, %lu streams, %lu channels): outside "
            "the documented limits - invalid argument", static_cast<void*>(memory), memory_bytes,
            impulse_response_seconds, maximum_streams, maximum_channels);
        return kInvalidArg;
    }
    Client* c = nullptr;
    try {
        c = new Client{};
        c->memory = reinterpret_cast<const unsigned char*>(memory);
        c->memory_bytes = memory_bytes;
        c->seconds = impulse_response_seconds;
        c->maximum_streams = maximum_streams;
        c->maximum_channels = maximum_channels;
        c->worker = std::thread(work, c);
    } catch (...) {
        delete c;
        say("XDspConnectWithMaximumStreamLimit: no memory or no thread for the client - out of memory");
        return kOutOfMemory;
    }
    *client = c;
    say("XDspConnectWithMaximumStreamLimit(memory %p, 0x%lx bytes, %lu s of impulse response, %lu streams, %lu "
        "channel(s)): client connected, its worker running beside the program", static_cast<void*>(memory),
        memory_bytes, impulse_response_seconds, maximum_streams, maximum_channels);
    return 0;
}

long __stdcall XDspActivate(void* client, const WhiwhiChadActivation* parameters, WhiwhiChadStatus** status,
                            void** stream) {
    auto* c = static_cast<Client*>(client);
    if (!c || c->magic != kClientMagic) {
        say("XDspActivate(client %p): not a client of this library - invalid argument", client);
        return kInvalidArg;
    }
    if (!parameters || !status || !stream) {
        return kPointer;
    }
    WhiwhiChadActivation p{};
    std::memcpy(&p, parameters, sizeof(p));
    if (p.type == WHIWHI_CHAD_FORWARD_FOURIER || p.type == WHIWHI_CHAD_INVERSE_FOURIER ||
        (p.type == WHIWHI_CHAD_CONVOLUTION && p.channels == 2)) {
        say("XDspActivate: %s - not yet", p.type == WHIWHI_CHAD_CONVOLUTION ? "a stereo convolution" :
                                          p.type == WHIWHI_CHAD_FORWARD_FOURIER ? "a forward Fourier stream" :
                                                                                   "an inverse Fourier stream");
        return kNotYet;
    }
    const unsigned block = p.block_frames;
    const unsigned long long floats = p.impulse_response_floats;
    if (p.type != WHIWHI_CHAD_CONVOLUTION || p.channels != 1 || p.options != 0 || (block != 512 && block != 1024) ||
        !p.impulse_response) {
        say("XDspActivate(type %u, options 0x%x, %u frames, %u channel(s), %u floats, impulse response %p): "
            "outside the documented values - invalid argument", p.type, p.options, block, p.channels,
            p.impulse_response_floats, static_cast<const void*>(p.impulse_response));
        return kInvalidArg;
    }
    if (floats < 9ull * block * 2 || floats > 16ull * 48000 * 2 || floats % block != 0) {
        // The console's own answer for a length outside its rule is XDSP_E_INVALID_IMPULSE_RESPONSE_LENGTH, whose
        // number the documentation does not give. Whole blocks of block_frames values are whole blocks in at
        // least one of the two readings (prepare).
        say("XDspActivate: an impulse response of %llu floats is not whole blocks of %u values within the "
            "documented lengths - invalid argument", floats, block);
        return kInvalidArg;
    }
    Stream* s = nullptr;
    try {
        s = new Stream{};
        s->raw.assign(p.impulse_response, p.impulse_response + floats);
    } catch (...) {
        delete s;
        say("XDspActivate: no memory for an impulse response of %llu floats - out of memory", floats);
        return kOutOfMemory;
    }
    s->client = c;
    s->block = block;
    s->number = ++g_streams;
    {
        std::lock_guard<std::mutex> guard(c->lock);
        ++c->streams;
        Job job;
        job.stream = s;
        job.check = true;
        c->jobs.push_back(job);
    }
    c->wake.notify_one();
    *status = &s->status;
    *stream = s;
    return 0;
}

long __stdcall XDspSubmitCommand(void* stream, const WhiwhiChadCommand* command, unsigned long* sequence) {
    auto* s = static_cast<Stream*>(stream);
    if (!s || s->magic != kStreamMagic || !command || !sequence) {
        return kInvalidArg;
    }
    Client* c = s->client;
    const unsigned long bytes = sizeof(float) * s->block;
    if (!inside(c, command->input, bytes) || !inside(c, command->output, bytes)) {
        say("XDspSubmitCommand(stream %lu): a page outside the client's memory or not 16-byte aligned (in %p, out "
            "%p) - invalid argument", s->number, static_cast<const void*>(command->input),
            static_cast<void*>(command->output));
        return kInvalidArg;
    }
    unsigned long number = 0;
    {
        std::lock_guard<std::mutex> guard(c->lock);
        if (s->retired) {
            return kInvalidArg;
        }
        number = ++s->submitted;
        Job job;
        job.stream = s;
        job.sequence = number;
        job.command = *command;
        c->jobs.push_back(job);
        InterlockedExchange(reinterpret_cast<volatile LONG*>(&s->status.last_submitted), static_cast<LONG>(number));
    }
    c->wake.notify_one();
    *sequence = number;
    return 0;
}

long __stdcall XDspDeactivate(void* stream) {
    auto* s = static_cast<Stream*>(stream);
    if (!s || s->magic != kStreamMagic) {
        return kInvalidArg;
    }
    Client* c = s->client;
    std::unique_lock<std::mutex> guard(c->lock);
    if (s->retired) {
        return 0;
    }
    // Commands not begun are dropped; the one being worked on is finished first.
    s->retired = true;
    for (auto it = c->jobs.begin(); it != c->jobs.end();) {
        it = it->stream == s ? c->jobs.erase(it) : it + 1;
    }
    c->idle.wait(guard, [c, s] { return c->working != s; });
    --c->streams;
    // The stream object stays: the program may still read its status block. Its buffers go.
    s->spectra = {};
    s->history = {};
    s->raw = {};
    delete s->transform;
    s->transform = nullptr;
    return 0;
}

long __stdcall XDspDisconnect(void* client) {
    auto* c = static_cast<Client*>(client);
    if (!c || c->magic != kClientMagic) {
        return kInvalidArg;
    }
    {
        std::lock_guard<std::mutex> guard(c->lock);
        c->stopping = true;
    }
    c->wake.notify_all();
    if (c->worker.joinable()) {
        c->worker.join();
    }
    say("XDspDisconnect: client disconnected (%lu stream(s) started in all, %llu pages answered, %lu stream(s) "
        "answered with silence)", g_streams.load(), c->pages.load(), c->silent_streams.load());
    c->magic = 0;
    return 0;
}

} // extern "C"
