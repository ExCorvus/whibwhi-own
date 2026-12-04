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
// The convolution is the uniformly partitioned one in the frequency domain: each impulse response block is the
// transform of 2 x block_frames points (one block of the impulse response followed by as many zeros), kept as
// block_frames complex pairs, the first pair holding the lowest frequency (real) and the highest (real) - the
// documentation does not say how a block is packed. The worker checks, once per stream, that the program's own
// impulse response fits this packing: the first 8 blocks, turned back, must be one block of samples followed by
// zeros. A stream that fits is convolved; one that does not is answered with silence and says "not yet" in the log.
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
    unsigned blocks = 0;                  // impulse response blocks convolved (the reduction table not among them)
    std::vector<Complex> spectra;         // blocks x (block + 1): frequencies 0 .. block of each block
    std::vector<Complex> history;         // blocks x (block + 1): the transforms of the latest inputs
    unsigned newest = 0;                  // the history slot of the latest input
    std::vector<float> previous;          // the previous input block
    std::vector<Complex> work;            // 2 x block
    std::vector<Complex> sum;             // block + 1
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

// Reads the stream's impulse response into its spectra, applies the reduction table, and checks the packing.
void prepare(Stream* s) {
    const unsigned block = s->block;
    const unsigned pairs = block;               // complex pairs per impulse response block
    const unsigned floats_per_block = 2 * pairs;
    unsigned total = static_cast<unsigned>(s->raw.size() / floats_per_block);
    // The reduction table, if the last block is one.
    struct Entry {
        unsigned cutoff;
        unsigned from;
    };
    std::vector<Entry> entries;
    bool table = false;
    if (total > kNeverReduced) {
        std::uint32_t first = 0;
        std::memcpy(&first, &s->raw[static_cast<std::size_t>(total - 1) * floats_per_block], 4);
        if (first == kReductionSignature) {
            table = true;
            for (unsigned i = 1; i <= 15; ++i) {
                std::uint32_t word = 0;
                std::memcpy(&word, &s->raw[static_cast<std::size_t>(total - 1) * floats_per_block + i], 4);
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
                entries.push_back({cutoff, from});
            }
            --total;
        }
    }
    s->blocks = total;
    const std::size_t bins = static_cast<std::size_t>(block) + 1;
    s->spectra.assign(total * bins, Complex());
    bool highest_carried = false;
    for (unsigned k = 0; k < total; ++k) {
        unsigned cutoff = pairs;
        for (const Entry& e : entries) {
            if (k >= e.from) {
                cutoff = e.cutoff;
            }
        }
        const float* in = &s->raw[static_cast<std::size_t>(k) * floats_per_block];
        Complex* out = &s->spectra[k * bins];
        out[0] = Complex(in[0], 0.0f);
        out[block] = Complex(in[1], 0.0f);
        if (in[1] != 0.0f) {
            highest_carried = true;
        }
        for (unsigned j = 1; j < cutoff; ++j) {
            out[j] = Complex(in[2 * j], in[2 * j + 1]);
        }
    }
    s->raw.clear();
    s->raw.shrink_to_fit();

    // The check: the never-reduced blocks turned back must be one block of samples followed by zeros.
    const unsigned size = 2 * block;
    s->work.assign(size, Complex());
    double near_half = 0.0;
    double far_half = 0.0;
    double peak = 0.0;
    const unsigned checked = std::min(total, kNeverReduced);
    for (unsigned k = 0; k < checked; ++k) {
        const Complex* spectrum = &s->spectra[k * bins];
        for (unsigned j = 0; j <= block; ++j) {
            s->work[j] = spectrum[j];
        }
        for (unsigned j = 1; j < block; ++j) {
            s->work[size - j] = std::conj(spectrum[j]);
        }
        s->transform->run(s->work.data(), true);
        for (unsigned i = 0; i < size; ++i) {
            const double v = s->work[i].real() / size;
            (i < block ? near_half : far_half) += v * v;
            peak = std::max(peak, std::fabs(v));
        }
    }
    const double ratio = near_half > 0.0 ? far_half / near_half : 0.0;
    s->fits = near_half > 0.0 && ratio < kFitRatio;
    s->history.assign(total * bins, Complex());
    s->previous.assign(block, 0.0f);
    s->sum.assign(bins, Complex());
    s->ready = true;
    const double seconds = total * static_cast<double>(block) / kSampleRate;
    if (s->fits) {
        say("stream %lu: convolution of %u-frame blocks, mono; impulse response of %u blocks (%.2f s at 48 kHz)%s%s; "
            "its first %u blocks fit the packing (one block of samples, then zeros: %.2e of the energy in the zero "
            "half), the highest frequency %s, the largest sample %.3g - convolved",
            s->number, block, total, seconds, table ? ", a reduction table with " : "",
            table ? (std::to_string(entries.size()) + (entries.size() == 1 ? " entry" : " entries")).c_str() : "", checked, ratio,
            highest_carried ? "carried" : "not carried (0 in every block)", peak);
    } else {
        s->client->silent_streams.fetch_add(1);
        say("stream %lu: convolution of %u-frame blocks, mono; impulse response of %u blocks (%.2f s at 48 kHz); its "
            "first %u blocks do not fit the packing (%.2e of the energy in the half that should be zeros) - this "
            "stream's pages are answered with silence: not yet",
            s->number, block, total, seconds, checked, near_half > 0.0 ? ratio : 0.0);
    }
}

void convolve(Stream* s, const WhiwhiChadCommand& command) {
    const unsigned block = s->block;
    const unsigned size = 2 * block;
    const std::size_t bins = static_cast<std::size_t>(block) + 1;
    float* out = command.output;
    if (!s->fits) {
        std::memset(out, 0, sizeof(float) * block);
        return;
    }
    // This input, after the previous one, transformed into the history.
    for (unsigned i = 0; i < block; ++i) {
        s->work[i] = Complex(s->previous[i], 0.0f);
        s->work[block + i] = Complex(command.input[i], 0.0f);
        s->previous[i] = command.input[i];
    }
    s->transform->run(s->work.data(), false);
    s->newest = (s->newest + 1) % s->blocks;
    std::memcpy(&s->history[s->newest * bins], s->work.data(), sizeof(Complex) * bins);
    // The sum over the impulse response's blocks: block k meets the input of k commands ago.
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
    for (unsigned j = 0; j <= block; ++j) {
        s->work[j] = s->sum[j];
    }
    for (unsigned j = 1; j < block; ++j) {
        s->work[size - j] = std::conj(s->sum[j]);
    }
    s->transform->run(s->work.data(), true);
    const float scale = 1.0f / static_cast<float>(size);
    const float begin = command.begin_scale;
    const float step = (command.end_scale - command.begin_scale) / static_cast<float>(block);
    for (unsigned i = 0; i < block; ++i) {
        out[i] = s->work[block + i].real() * scale * (begin + step * static_cast<float>(i));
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
    if (floats < 9ull * block * 2 || floats > 16ull * 48000 * 2 || floats % (2ull * block) != 0) {
        // The console's own answer for a length outside its rule is XDSP_E_INVALID_IMPULSE_RESPONSE_LENGTH, whose
        // number the documentation does not give.
        say("XDspActivate: an impulse response of %llu floats is not whole %u-frame blocks within the documented "
            "lengths - invalid argument", floats, block);
        return kInvalidArg;
    }
    Stream* s = nullptr;
    try {
        s = new Stream{};
        s->raw.assign(p.impulse_response, p.impulse_response + floats);
        s->transform = new Transform(2 * block);
    } catch (...) {
        if (s) {
            delete s->transform;
        }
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
