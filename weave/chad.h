// Interface of our chad.dll: the Windows console's convolution reverb (XDSP), answered on a PC.
//
// A console program imports five functions by name from "chad.dll". They are the XDSP functions of Microsoft's
// public documentation of the Xbox Series X|S audio hardware (docs.xbox.com, "XDSP overview" and the XDspAudio
// reference, read 2026-12-03): the hardware's convolution reverb, which also offers forward and inverse Fourier
// transforms. A client is connected with one block of memory for its input and output pages; each stream is
// activated with one impulse response (given as frequency values) and convolves one block of samples per command;
// the hardware works beside the program and says in the stream's status block which command it has finished.
// Every function's result is an HRESULT: 0 is success.
//
// The layouts below are the documented ones. The program's own calls match them (docs/console-libs/chad.md): its
// activation description is 0x1c bytes (the pointer directly after the five numbers), its command 32 bytes.
// chad.cpp says how the weave answers them.

#ifndef WHIWHI_WEAVE_CHAD_H
#define WHIWHI_WEAVE_CHAD_H

#ifdef WHIWHI_CHAD_BUILD
#define WHIWHI_CHAD_API __declspec(dllexport)
#else
#define WHIWHI_CHAD_API __declspec(dllimport)
#endif

// What a stream does for its whole life (XDspProcessType).
enum WhiwhiChadProcessType {
    WHIWHI_CHAD_NONE = 0,
    WHIWHI_CHAD_CONVOLUTION = 1,
    WHIWHI_CHAD_FORWARD_FOURIER = 2,
    WHIWHI_CHAD_INVERSE_FOURIER = 3,
};

// Activation options (XDspActivationOptions), flags.
enum WhiwhiChadOptions {
    WHIWHI_CHAD_DEINTERLEAVED = 2,             // two channels only: input and output deinterleaved
    WHIWHI_CHAD_POLAR = 4,                     // Fourier streams only: polar instead of Cartesian
    WHIWHI_CHAD_STEREO_IMPULSE_RESPONSE = 8,   // two channels only: one impulse response per channel
};

#pragma pack(push, 4)
// XDspActivationParameters: 0x1c bytes, as the program hands it over.
typedef struct WhiwhiChadActivation {
    unsigned type;                     // WhiwhiChadProcessType
    unsigned options;                  // WhiwhiChadOptions
    unsigned block_frames;             // frames per command; convolution 512 or 1024
    unsigned channels;                 // 1 or 2 for convolution
    unsigned impulse_response_floats;  // length of the impulse response in floats (two per complex value)
    const float* impulse_response;     // the impulse response as frequency values, real and imaginary in pairs
} WhiwhiChadActivation;
#pragma pack(pop)

// XDspCommand: 32 bytes, one block.
typedef struct WhiwhiChadCommand {
    float begin_scale;                 // the output block is multiplied by a ramp from begin_scale ...
    float end_scale;                   // ... towards end_scale (convolution only; both 1.0 in the program's calls)
    const float* input;                // block_frames frames in, inside the client's memory, 16-byte aligned
    float* output;                     // block_frames frames out, inside the client's memory, 16-byte aligned
    const float* block_multiplier;     // forward Fourier streams only; 0 in the program's calls
} WhiwhiChadCommand;

// XDspStatus: what the hardware says about one stream. The program reads it while it waits.
typedef struct WhiwhiChadStatus {
    volatile unsigned long last_submitted;  // the last command taken by XDspSubmitCommand
    volatile unsigned long last_processed;  // the last command finished, its output ready
    volatile unsigned long first_failed;    // 0: none failed
    volatile long result;                   // 0, or the failure
} WhiwhiChadStatus;

#ifdef __cplusplus
static_assert(sizeof(WhiwhiChadActivation) == 0x1c, "the program's activation description is 0x1c bytes");
static_assert(sizeof(WhiwhiChadCommand) == 32, "the program's command is 32 bytes");
static_assert(sizeof(WhiwhiChadStatus) == 16, "the status block is four 32-bit words");
extern "C" {
#endif

// Connects a client (XDspConnectWithMaximumStreamLimit). `memory` and `memory_bytes`: the client's block for the
// input and output pages (the program's 0x60000-byte ring); `impulse_response_seconds`: the impulse responses of
// all its streams together, in seconds (24 or 30 in the program); `maximum_streams` (128 in the program);
// `maximum_channels` 1 or 2 (1 in the program); `client`: where the client handle goes.
WHIWHI_CHAD_API long __stdcall XDspConnectWithMaximumStreamLimit(float* memory, unsigned long memory_bytes,
                                                                unsigned long impulse_response_seconds,
                                                                unsigned long maximum_streams,
                                                                unsigned long maximum_channels, void** client);

// Activates a stream (XDspActivate): its parameters, where the pointer to its status block goes, where its handle
// goes. The impulse response is taken during the call; the program may free it afterwards.
WHIWHI_CHAD_API long __stdcall XDspActivate(void* client, const WhiwhiChadActivation* parameters,
                                            WhiwhiChadStatus** status, void** stream);

// Queues one command (XDspSubmitCommand) and gives back its sequence number (1 for a stream's first). The work is
// done beside the program; the status block's last_processed says when the output page is ready.
WHIWHI_CHAD_API long __stdcall XDspSubmitCommand(void* stream, const WhiwhiChadCommand* command,
                                                 unsigned long* sequence);

// Deactivates a stream (XDspDeactivate). The program ignores the result.
WHIWHI_CHAD_API long __stdcall XDspDeactivate(void* stream);

// Disconnects a client (XDspDisconnect). The program ignores the result.
WHIWHI_CHAD_API long __stdcall XDspDisconnect(void* client);

#ifdef __cplusplus
}
#endif

#endif // WHIWHI_WEAVE_CHAD_H
