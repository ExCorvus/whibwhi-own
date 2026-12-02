# How AMD's ray regeneration behaves, laid beside what the game does with FSR (read 2026-12-02 evening)

ExCorvus: "i think to test if it is ray regeneration we have to test how ray regeneration behaves. it is open source
and because it has barely any use so far, you aren't trained on it eithre".

So this was read, not remembered: AMD's own public page and public headers in the FSR kit that lies on the PC
(E:\third_party\fidelityfx-sdk-2.4.0, FSR SDK 2.4.0: `Kits/FidelityFX/docs/techniques/denoising.md`,
`denoisers/include/ffx_denoiser.h`, `upscalers/include/ffx_upscale.h`, `api/include/ffx_api.h`). What is public of the
ray regeneration is its page and its header; its working part comes only as AMD's signed library
(`amd_fidelityfx_denoiser_dx12.dll`), which was not opened. The other side is what the weave's logs heard the game do
with FSR (the starts of 2026-12-02, filed in `runs/`).

## How AMD says its ray regeneration behaves

- **What it is:** "a machine learning-based denoiser for ray-traced workloads". It is "decoupled": it cleans the
  noisy light in a call of its own, before the upscaler, and AMD says it "should be paired with AMD FSR 4".
- **It does not change the picture's size and does not resolve jitter:** "a standalone denoiser and does not perform
  temporal anti-aliasing or jitter resolution".
- **Its numbers:** its effect number is 0x50000. It is made with 0x50001 and dispatched with 0x50041, with one more
  description for each kind of light (0x50043 to 0x50049).
- **What it is made with:** the largest render size and which kinds of light it will be given. No output size.
- **What it is given at each dispatch:** the depth as a straight distance; motion vectors with three numbers each
  (two for the movement on the screen, one for the change in depth); a picture of the surfaces' directions with
  their roughness and a material type; a picture of the specular colour of the surfaces and one of the diffuse
  colour; the camera's two matrices and how far the camera moved; and for each kind of light one picture to clean
  and one to put the cleaned light into, both at the render size.
- **What it needs:** a Radeon RX 9000 card or later; D3D12 (the kit has no Vulkan file of it); at a render size of
  960 x 540 between 44 and 62 MB that stay, more for larger pictures.

## What the game was heard doing with FSR

- **Its numbers:** make 0x10000, one question 0x10004, dispatch 0x10001, in every start. By AMD's public header
  these are the upscaler's: "make an upscaler", "how many jitter phases", "dispatch the upscaler".
- **What it makes it with:** the largest render size 1280 x 720 **and the largest output size 1920 x 1080**, and
  the flags 0x29. By AMD's header that is: the colour is high dynamic range, the depth is inverted, and exposure is
  worked out automatically.
- **What it hands over at the dispatch:** one command list and six pictures or buffers. The console's upscaler made
  views of four pictures that are not its own: three of 1280 x 720 (one of four 16-bit numbers a pixel, one depth,
  one of two 16-bit numbers a pixel) and one of 1920 x 1080.

## Side by side

| | AMD's ray regeneration | what the game does |
| --- | --- | --- |
| the numbers of its calls | 0x50001, 0x50041 and on | 0x10000, 0x10004, 0x10001: the upscaler's |
| made with an output size | no | yes, larger than the render size |
| asks about jitter | does not resolve jitter at all | asks for the number of jitter phases |
| the picture's size | stays the same | 1280 x 720 in, 1920 x 1080 out |
| motion vectors | three numbers each | a picture of two numbers each |
| surfaces' directions, roughness, the two colours of the surfaces | needed | not handed over |
| one picture in and one out for each kind of light | needed | one colour picture in, one out |

Every point is the upscaler's and none is the ray regeneration's. So what the game calls through FSR's five functions
is an upscaler, as its numbers say.

## What this does not settle

- Whether the game's own passes (`sr_tracing`, `sr_denoising`) do inside themselves what a ray regeneration does.
  That is the program's own code, not a call to anyone, and nothing here looks at it.
- Whether the game asks for a ray regeneration later than any start has reached.
- The hunch itself, that these shaders pull agents the way FSR's did: this page cannot test that.
