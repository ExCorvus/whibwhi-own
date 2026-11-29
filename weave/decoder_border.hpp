// The video decoder's border: a listener for measuring runs (WHIWHI_MEASURE=1). It changes no answer.
//
// Read in the image: at set-up it hands the installation's video decoder four of its own file functions and two
// memory functions, and it has one call that opens a video. Up to 2026-11-29 only the image's calls into the
// decoder were counted, and only file reads through the storage library; the open call was never seen. Open idea
// (ExCorvus, 2026-11-29): the image "doesn't want to read this video files, it expects them to be given from
// somewhere". So this listener counts what crosses the border in the other directions too:
//   - every call of the decoder into the image's file and memory functions (each function the image hands over is
//     handed on as a small pass-through that counts and then jumps to the image's function);
//   - every file the decoder opens through its own import from Windows, with the name and what Windows said, and
//     its reads (the two entries of the decoder library's import table are pointed at counting pass-throughs);
//   - the image's open call, with the name it asks for and what the decoder gives back;
//   - the image's own plain Windows file reads, per file.
// Nothing of the image or of the decoder's code is changed, and nothing is read from the files by the weave.
#pragma once

#include <string>

namespace whiwhi::weave {

bool decoder_border_on();

// A listening pass-through for one of the image's imports from the decoder library, or nullptr when that import
// is not listened to. `real` is the decoder's own function.
void* decoder_border_answer(const std::string& function, void* real);

// A counting pass-through for the image's own ReadFile.
void* decoder_border_read_file();

// A file the image opened itself; its plain reads are counted under this name.
void decoder_border_note_opened(void* handle, const wchar_t* path);

} // namespace whiwhi::weave
