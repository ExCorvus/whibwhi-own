// The input border: a listener for measuring runs (WHIWHI_MEASURE=1). It changes no answer.
//
// The image names one input function, GameInputCreate (GameInput.dll, by number 1), and Windows answers it: the
// weave only connects the two. So up to 2026-11-29 nothing was known about what crosses this border - whether the
// image sees the controller at all, as what kind of device, and whether readings come. Read in the image: it keeps
// the object GameInputCreate gives (fn 0x59258a0) and calls its methods at +0x20, +0x28, +0x30, +0x48, +0x68 and
// +0x80; it registers for devices twice (+0x48: once for kind 0x10, once for kind 0x40000, both with status filter
// 1 and enumeration kind 2) and asks for the current reading of kind 0x40000 (+0x20). Those shapes are the ones of
// the public GameInput interface (device callback, current reading, find device from id).
//
// The listener hands the image an object of its own in front of Windows' object. Every method goes on to Windows
// unchanged and is counted. For the three methods whose shape was read in the image it also writes down what was
// asked and what Windows said, and it stands in front of the image's device callback to write down each device
// Windows reports (asking Windows' device object for its description, a call the image did not make: measuring
// runs only) before handing the call on unchanged. It is no input of its own and answers nothing itself.
#pragma once

namespace whiwhi::weave {

bool input_border_on();

// The listening GameInputCreate in front of Windows' own (`real`), or `real` itself when it cannot be made.
void* input_border_answer(void* real);

} // namespace whiwhi::weave
