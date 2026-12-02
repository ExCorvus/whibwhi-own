# What AMD's own documentation says about FSR 4 and its interface, held against the port (2026-12-03; a reading, nothing built)

ExCorvus: "before we go ahead, a lot of these things will be AMD related, can you dive into openGPU and do research about how everything works. a lot of the things we need might already be answered".

**What was read.** AMD's published documentation and public headers, in the copy of the AMD FSR SDK 2.4.0 ("Redstone") that lies on this PC (`E:\third_party\fidelityfx-sdk-2.4.0`). They are the pages GPUOpen publishes for this kit: the kit's front page, "What's new", the page on the interface (`ffx-api.md`), the pages on FSR Upscaling 4 (`super-resolution-ml.md`), on ray regeneration (`denoising.md`) and on radiance caching, and the headers `ffx_api.h`, `ffx_api_types.h`, `ffx_upscale.h` and `vk/ffx_api_vk.h`. Documentation and public interface only; nothing inside FSR was opened (rule 14). Nothing of it is copied here beyond names and single sentences.

This page states what those pages say and what the port's logs show next to it. It is a record, not a list of things to do.

## 1. Which FSR this is

- The kit names its ML upscaler "AMD FSR Upscaling 4.1.2". That is the name the library beside the port's program gave itself (port start of 2026-12-03 00:33).
- "What's new in 2.4.0" says of FSR Upscaling 4.1.2: "Vulkan support at feature parity with DX12 version". So FSR 4 on Vulkan is AMD's own supported way; no Direct3D device of its own is needed.
- FSR 4 "requires integration using the AMD FSR API and use of the signed binary distribution". The port uses AMD's signed libraries and that interface.
- Hardware: an AMD 7000 series discrete or 9000 series card or later; 2.4.0 adds the RX 6000 series. The card here is a 9000 series card.

## 2. The game's three calls, in AMD's public numbers

| What the port's log shows | AMD's public name |
|---|---|
| create, description 0x10000 | the upscaler's create description |
| in its chain, 0x1000b | the upscaler's *version* description: "the version of the API the application was built against"; needed since SDK 2.1 |
| create flags 0x29 | high dynamic range colour (0x1), inverted depth (0x8), automatic exposure (0x20) |
| query 0x10004 | "get jitter phase count" |
| dispatch 0x10001 | the upscaler's dispatch |

So the game was built against SDK 2.1 or later and says which version; which version it names was never looked at. It does not set the flag for FSR's own checker (0x80).

## 3. What a dispatch names

Seven places for pictures, in this order: colour, depth, motion vectors, exposure, reactive, transparency and composition, output. Then numbers: the jitter offset, the motion vector scale, the render size and the upscale size, sharpening, the frame time in milliseconds, pre-exposure, a reset mark, the camera's near and far and its vertical angle, a scale to metres, and flags.

- With automatic exposure set, the exposure picture may be left out. The port's log shows six pictures with an object behind them at the first dispatch, which fits seven places with one left empty. Which of the six is which was not established.
- FSR 4 "no longer requires" the reactive and the transparency pictures; they may still be given. There is a public question that returns which pictures are required and which optional for the context as made.
- Colour is expected in linear colour space, depth as one float, motion vectors as two floats in the range of the picture's width and height (or scaled to it by the motion vector scale). Everything at render resolution except motion vectors is expected with jitter.

## 4. The state the pictures are expected in

The page says: Direct3D 12 programs should put every input into the state "non pixel shader resource" before the dispatch; "Vulkan applications should transition those images to VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL".

The port stands between the two here. The game speaks Direct3D and names Direct3D states; FSR is the Vulkan one and expects a Vulkan layout. What layout a picture is actually in underneath, at the moment it is handed over, is decided by the port's graphics library. That was never looked at, and the logs do not say it.

## 5. How a Vulkan program describes a picture to FSR

On Direct3D the helper reads a picture's description off the picture itself. On Vulkan the program has to say it: the format in FSR's own numbers, and what the picture is used as (a depth target, a stencil target, writable), because a Vulkan picture cannot be asked.

In the port the game fills these descriptions on the Windows console's side, and the weave passes them on as they are, changing only the object. They were never held against what the Vulkan helper would have written.

## 6. Two things FSR offers for exactly the port's question

- **Its own checker.** With the create flag for debug checking, FSR "will output textual warning messages" about the inputs of a dispatch, and a program can give it a function to receive them. The page says this works with the release signed libraries too. Its examples are sentences about depth settings and a frame time given in the wrong unit.
- **Its debug view.** With a dispatch flag, FSR paints its motion vectors and its blend factor onto the upscaled picture.

## 7. Where FSR sits in a frame

After the game's own lighting and its denoisers, before tone mapping, bloom, depth of field and motion blur. The page lists "denoisers (shadow, reflections)" among the work done before it.

## 8. Ray regeneration and radiance caching

- "AMD FSR Ray Regeneration" 1.2.1 is an ML denoiser. Its requirements: an RX 9000 series card or later, "DirectX 12 + Shader Model 6.6". The kit's known issues say Vulkan is "currently not supported" for it and for radiance caching.
- The record already has that the game asks for neither (FINDINGS 2026-12-02, "ray regeneration beside the game's FSR"); its own tracing and denoising are effects it loads itself.

## 9. Smaller points

- Since SDK 2.0 the effects are split: a small loader library and one library for each kind of effect. The loader looks for the effect libraries beside the program and, since 2.4.0, beside itself.
- A program may choose which version a context uses, but only with numbers a version question returned, never fixed ones.

## What this does not answer

- What is in the six pictures at the first dispatch.
- Whether the list with FSR's dispatch on it is ever carried out on the card.
- What loses the device.
