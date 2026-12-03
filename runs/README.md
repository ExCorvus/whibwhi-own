# Runs

The files of the program's runs on ExCorvus's PC, one folder each, as they were written: the weave's own log, and
where the program wrote one, its own crash note. The PC account's name in paths is replaced by `<user>`; the crash
note's "SharedId" value is taken out. Memory dumps are not here: they hold the game's memory. What each run showed is
in [FINDINGS.md](../FINDINGS.md) under its date.

| folder | what it was |
|---|---|
| `2026-11-30-0106-port` | ExCorvus's port start; fell at image+0x13360a3 on the window thread after a refused Map (frame 39) |
| `2026-11-30-0135-port` | ExCorvus's port start, with the shader store; the same place (frame 40) |
| `2026-11-30-0359-port` | ExCorvus's port start with both fixes: about 49,500 pipelines, no stop, nothing of the program on the screen |
| `2026-11-30-0455-boot-tool`, `-0457-`, `-0500-` | three boot-tool runs of the night (FINDINGS, "three night runs") |
| `2026-11-30-1014-port` | ExCorvus's port start with the night's fixes: almost two hours without a stop |
| `2026-11-30-1503-agent-port` | started by the agent with ExCorvus's word: six minutes without a stop until the agent ended it |
| `2026-11-30-1550-agent-port` to `-1600-` | four more starts by the agent: the same in every refusal |
| `2026-11-30-1611-agent-port-measuring` | a measuring start by the agent: the pictures read back held one value, 0 |
| `2026-11-30-1650-port` | ExCorvus's port start: the first sound stream and the video's first pictures, two faults |
| `2026-11-30-1919-port` | ExCorvus's port start with the rules rewritten and the weave attached: stopped at image+0x4ffd879 |
| `2026-11-30-2015-port` | ExCorvus's port start: she heard the A button and the intro music; stopped at the same check |
| `2026-11-30-2016-port` | ExCorvus's second start of that evening (20:15:57), the same build: the same stop and the same request |
| `2026-11-30-2125-port` | ExCorvus's port start at 21:25, before the texture answer: stopped at the same check (frame 171) |
| `2026-11-30-2230-port` | ExCorvus's port start with the texture answer: no stop; more than 2,048 frames until she closed it; no picture |
| `2026-12-01-0002-port` | ExCorvus's port start with the door: more than 2,048 calculating shaders asked, none made yet (the door's reasons in the log); no picture |
| `2026-12-01-0013-port` | ExCorvus's second start with the same build: the same count; opened and closed again |
| `2026-12-01-0024-port` | ExCorvus's port start: sixteen calculating shaders on the graphics card, the first ever; about nine minutes, more than 8,192 frames; no picture |
| `2026-12-01-0036-port` | ExCorvus's port start with the setup words: 107 of the first 2,048 calculating shaders made; one rectangle draw a frame, one or two held jobs; no picture |
| `2026-12-01-0057-port` | ExCorvus's port start with the door's analysis and the frame's jobs named: three calculating shaders run by the frames, one held in nearly every frame (a volume of 33 x 33 x 33) |
| `2026-12-01-0155-port` | ExCorvus's port start with 16-bit image reads, the lens's new eye and FSR by the driver: the cube shader runs in every frame; no FSR call; the lens made no copy (wrong submit way); no picture |
| `2026-12-01-0200-port` | ExCorvus's port start with the lens copying: the program stopped after 65 s, a write at address 0 at image+0x3259358 on a job thread (its crash note) |
| `2026-12-01-0203-port` | ExCorvus's port start with the lens's window: the cube written (59 % of its bytes not zero) but shown black; everything else copied all zero |
| `2026-12-01-0213-port` | ExCorvus's port start with the brightened lens: the cube holds red, green, blue and alpha from 0 to 1, the same at every copy |
| `2026-12-01-0222-port` | ExCorvus's port start with the door's layers: "now it flatlined" - the program fell in its start-up inside dxil-spirv's structurizer, at a loop with two ways in (its crash note) |
| `2026-12-01-0226-port` | ExCorvus's port start, the same build again: the same fall after 12 s (its crash note) |
| `2026-12-01-0250-port` | ExCorvus's port start with the front doors: no fall, through the start-up, the cube shader in every frame; black |
| `2026-12-01-0309-port` | ExCorvus's port start with the buffers named by their address answered by Windows' library: "no paint" |
| `2026-12-01-0331-port` | ExCorvus's short port start to collect a log, with the follow: twelve archive textures copied empty were filled a moment later and copied again |
| `2026-12-01-0345-port` | ExCorvus's port start with the archive's volumes, stacks and cubes answered: black; six readings of the program's picture of the game still refused |
| `2026-12-01-0418-port` | ExCorvus's port start with the program's textures readable in every format of their size: black; the frames' three calculating jobs all of the 64-lane kind |
| `2026-12-01-0447-port` | ExCorvus's port start with the rectangle look: the rectangle draws into a 3840 x 2160 picture the program placed; no view noted in its table |
| `2026-12-01-0458-port` | ExCorvus's port start, played for a minute: at some point the background of the press-A screen; the surface shown is never the rectangle's picture |
| `2026-12-01-0515-port` | ExCorvus's port start with one picture for one memory: no picture; nothing attached (the step was taken out again) |
| `2026-12-01-1343-port` | ExCorvus's port start as a Series S with depth and stencil in two planes: past the texture pool, the intro heard, not seen; two planes presented, one shown |
| `2026-12-01-1355-port` | ExCorvus's port start as a Series S with the planes laid: the settings screen seen and chosen; then a write at address 0 at image+0x3259358 after the weave refused a Map |
| `2026-12-01-1406-port` | ExCorvus's port start as a Series S with the placed textures answered: the press-A prompt, settings and loading screen seen, the intro empty; stopped at image+0x4ffd879 at loading |
| `2026-12-01-1428-port` | ExCorvus's port start as a Series S with rows never chosen for a tiled texture: further into loading, stopped at image+0x4ffd879 (64 KiB asked of a 32 KiB texture) |
| `2026-12-01-1435-port` | ExCorvus's port start as a Series S with the balanced flag: fell 21 s in, right after the press-A prompt, a read at image+0x27d954 |
| `2026-12-01-1442-port` | ExCorvus's port start as a Series S without the balanced flag, the flat-scratch base the driver's: the same fall at image+0x27d954 after the press-A prompt |
| `2026-12-01-1447-port` | ExCorvus's port start with the save drive emptied: past the press-A prompt to loading, 59.5 s, stopped at image+0x4ffd879 (64 KiB asked of a 32 KiB piece); the lens shows pictures with content |
| `2026-12-01-1455-port` | ExCorvus's port start with AMD's balanced mode and the crash files moved: past loading into the first mission, 108 s, frame 1733; fell on the texel place answered "not implemented" |
| `2026-12-01-1507-port` | ExCorvus's port start with the texel place answered: 80 s, first mission, people and vehicles in the world; ended on the ray-tracing library's 40-bit address check |
| `2026-12-01-1517-port` | ExCorvus's port start with the program's memory below 1 TiB: the first FSR dispatch, then the driver refused the memory at the low addresses and TIMED OUT |
| `2026-12-01-1540-port` | ExCorvus's port start with the door answering the flat-scratch base: 131 s, frame 1028, first mission; ended on the ray-tracing library's 40-bit address check; intro video empty |
| `2026-12-01-1542-port` | ExCorvus's second port start of the same build: 81 s, frame 1055, first mission; the same 40-bit check; intro video empty |
| `2026-12-01-1603-port` | ExCorvus's port start with views of the video's layers naming them: intro still empty; 82 s, frame 903, the 40-bit check |
| `2026-12-01-1609-port` | ExCorvus's port start with plane 1 over plane 0: ended at 6 s, before the intro |
| `2026-12-01-1612-port` | ExCorvus's port start with the planes swapped: intro still empty; 79 s, frame 964, the 40-bit check |
| `2026-12-01-1630-port` | Agent's start (her word), HDR on: the program changed its planes; press-A screen one flat colour; closed |
| `2026-12-01-1641-port` | Agent's start: the rectangle's table places hold vertex-like numbers; closed |
| `2026-12-01-1643-port` | Agent's start: where the rectangle's table lies in the large heap; closed |
| `2026-12-01-1657-port` | Agent's start: the rectangle's table read again after the hand-over, unchanged; closed |
| `2026-12-01-1710-port` | Agent's start with the lens: 136 pictures the shaders write, all zero but one colour volume; closed |
| `2026-12-01-1720-port` | Agent's start: the door runs both lane forms in AMD's form; 168 of 2048 made, 188 reached the card; closed |
| `2026-12-01-1726-port` | Agent's start: the program window was not in front at its first picture (the log window was); the program stopped at about 8 s, after its first present; closed by the script |
| `2026-12-01-1727-port` | Agent's start: the same: the program window not in front at its first picture, stopped at about 8 s; closed by the script |
| `2026-12-01-1728-port` | Agent's start: the program window brought to the front again whenever another took its place: ran normally; the door names what the unnamed user registers are used for (952 shaders); 90 s, closed by the script |
| `2026-12-01-1741-port` | Agent's start: the door reads the fixed samplers' table in s0:s1; the unnamed-register reason 808 -> 160; closed |
| `2026-12-01-1754-port` | Agent's start: buffers read by element number; 237 of 2048 made, 279 reached the card; closed |
| `2026-12-01-1804-port` | Agent's start: scalar registers 102 to 105 read as ordinary registers; 236 of 2048 made, 280 reached the card; closed |
| `2026-12-01-1807-port` | Agent's start: the door's extra words on the untraced loads (taken out again); the log window in front at the first picture; the pictures stopped at about 9 s; closed |
| `2026-12-01-1807b-port` | Agent's start: the same; the pictures stopped at about 8 s; closed |
| `2026-12-01-1811-port` | Agent's start: the heap step (withdrawn); the program in front, the pictures still stopped at about 9 s, cause not known; closed |
| `2026-12-01-1813-port` | Agent's start: the door's extra words again, as a test; the log window in front; stopped at about 9 s; closed |
| `2026-12-01-1814-port` | Agent's start: the heap step again (withdrawn); the log window in front; stopped at about 9 s; closed |
| `2026-12-01-1815-port` | Agent's start: the pipeline cache set aside as a test; the log window in front; stopped after the first present; shows nothing about the cache; closed |
| `2026-12-01-1816-port` | Agent's start: the same; closed |
| `2026-12-01-1816b-port` | Agent's start: the start script changed (log window first); the log window still in front; closed |
| `2026-12-01-1817-port` | Agent's start: the start script changed (program brought to the front); the log window still in front; closed |
| `2026-12-01-1818-port` | Agent's start: the log window as a plain console window; that window in front; closed |
| `2026-12-01-1818b-port` | Agent's start: the log window asked to open minimized; still in front; closed. Afterwards everything taken back to the state of 18:04 |
| `2026-12-01-1829-port` | ExCorvus's port start, back at the state of 18:04: "it was as it was when i left"; 237 of 2048 made, 280 reached the card; ended on the XboxBvhBuilder exception |
| `2026-12-01-1850-port` | ExCorvus's port start, the state of 18:04; its shaders from the cache (the door counted 0 made); the XboxBvhBuilder exception |
| `2026-12-01-1902-port` | ExCorvus's port start with the resource heap taken by number; 237 of 2048 made, the heap's plain reads "not yet"; the XboxBvhBuilder exception |
| `2026-12-01-1934-port` | ExCorvus's port start, the same build: "it looked the same"; the XboxBvhBuilder exception |
| `2026-12-01-1946-port` | ExCorvus's port start: the storage reads turned down named by file (BCPack from ttdb_graphics, empty pages from the props, maps, interiors and graphics texture databases); the XboxBvhBuilder exception |
| `2026-12-01-1955-port` | ExCorvus's port start, played until it stopped by itself: the door named 16 shaders by brightness weights (a check too loose), none with the video's numbers; the XboxBvhBuilder exception |
| `2026-12-01-2004-port` | ExCorvus's port start with constants read through the heap: 240 of 2048 made, the same shaders now stop at plain buffer reads through the heap; the XboxBvhBuilder exception |
| `2026-12-01-2017-port` | ExCorvus's port start, the longest so far: the rows behind the page record answered, 50,089 of 65,536 views; the XboxBvhBuilder exception |
| `2026-12-01-2024-port` | ExCorvus's port start: AMD's arrangement in ordinary memory, none of its bytes to read; the planes' order a rule of the weave's own; the XboxBvhBuilder exception |
| `2026-12-01-2048-port` | ExCorvus's port start: the storage queue holds until the go, Windows' I/O ring reads; zlib pieces still find empty page entries at the go; the XboxBvhBuilder exception |
| `2026-12-01-2055-port` | ExCorvus's port start: the storage tally, cut off at the log's line length; BCPack across the texture databases; the XboxBvhBuilder exception |
| `2026-12-01-2115-port` | ExCorvus's port start: BCPack unpacked (about 800 pieces, none failed; one BC6H not yet); about 2,000 reads into pages find their entry empty at the go; the XboxBvhBuilder exception |
| `2026-12-01-2137-port` | ExCorvus's port start: the go that does not wait; reads wait for their pages and none waits a second; the intro's loading list; the XboxBvhBuilder exception |
| `2026-12-01-2148-port` | ExCorvus's port start: every read that waited for its page placed after the program named it; the XboxBvhBuilder exception |
| `2026-12-01-2158-port` | ExCorvus's port start with the memory below 1 TiB again: the audio heap found no room below 4 GiB, the program stopped in its start |
| `2026-12-01-2159-port` | ExCorvus's port start: no XboxBvhBuilder exception, no driver refusal; the library's upload memory (command list slot 148) answered not implemented |
| `2026-12-01-2213-port` | ExCorvus's port start: the upload memory handed out, the audio heap's room; after the upscaler's first dispatch the driver refused the program's memory, out of device memory, DRIVER RESET |
| `2026-12-01-2302-port` | ExCorvus's port start, the installation's own FSR and the lens off: the upscaler called device slot 76, answered not implemented, and threw; the program stopped in Game Init |
| `2026-12-01-2302b-port` | ExCorvus's port start, the same again: device slot 76 not implemented, the upscaler threw, Game Init |
| `2026-12-01-2311-port` | ExCorvus's port start with device slot 76 answered: the upscaler's 21 resources made, Game Running 1:40, frame 961; ended by a write at 0 in vkd3d's descriptor heap, called by the upscaler on a bare vkd3d heap |
| `2026-12-01-2337-port` | ExCorvus's port start with kept objects kept as wrappers: the same end as 23:11, the upscaler on a bare vkd3d heap; frame 903 |
| `2026-12-02-0003-port` | ExCorvus's port start with AMD's D3D12 FSR of the SDK: stopped in its make, a read at 0x18 inside amdxc64.dll, the AMD D3D12 driver's extension; Game Init |
| `2026-12-02-0008-port` | ExCorvus's port start with AMD's Vulkan FSR as the one agent: make, ask and the first dispatch answered; after it the driver refused 256 MiB windows of the program's write-combined memory (invalid external handle); no device loss; ended in the program's own code at 128 s, frame 890 |
| `2026-12-02-0033-port` | ExCorvus's port start with AMD's D3D12 loader in front of the game's own FSR: make and ask went through to the game's upscaler, answered 0; at its first dispatch the bare vkd3d heap again; frame 883 |
| `2026-12-02-0042-port` | ExCorvus's port start with list slot 53 answered: the clear ran twice on the PC list; then the same bare vkd3d heap at the game FSR's first dispatch |
| `2026-12-02-0057-port` | ExCorvus's port start with FSR's shaders kept as FSR gave them: FFX_FSR4_PASS_0 to _15 named, slot 11 written down; then the same bare heap |
| `2026-12-02-0119-port` | ExCorvus's port start with FSR's passes answered ok: 29 passes, every ok? answered; no other word; the same bare heap after the two clears |
| `2026-12-02-0128-port` | ExCorvus's port start: the game's FSR past the bare heap for the first time, passes set and asked to shine, two dispatches; then memory refusals, failed submissions, DEVICE LOST; 2:02, frame 1007 |
| `2026-12-02-0141-port` | ExCorvus's port start with the memory passing as one: no refusal; the longest run (2:21); right after the game FSR's first dispatch the device lost (vr -4), DRIVER FAILURE |
| `2026-12-02-0209-port`, `-0211-port`, `-0212-port` | ExCorvus's three port starts with Vulkan's validation layer on: each stopped at 1.4 s inside the layer, in the installation's own C++ runtime (msvcp140) |
| `2026-12-02-0221-port` | ExCorvus's port start with the shader check: device lost again right after the game FSR's first dispatch (197 s); all 1008 shaders handed to the driver valid |
| `2026-12-02-0234-port` | ExCorvus's port start under AMD's Developer Panel with Crash Analysis: AMD's Vulkan driver stopped at 3.3 s while vkd3d made its device |
| `2026-12-02-0304-port` | ExCorvus's port start with the game's FSR reached directly: device lost again at about the same time, with no FSR pass made before it |
| `2026-12-02-0332-port` | ExCorvus's port start with FSR's passes on the door's road: device lost again after 137 s with no FSR in the log, then the program stopped at 198 s |
| `2026-12-02-0344-port` | ExCorvus's port start backtracked, still as a Series X: device lost after 122 s, no FSR |
| `2026-12-02-0356-port` | ExCorvus's port start as a Series S again: the picture is back (her eyes); FSR's first dispatch at 161 s, the device lost right after |
| `2026-12-02-0422-port` | ExCorvus's port start with list slot 80 carried out: the ray-tracing library sent it several times, then the device was lost |
| `2026-12-02-1131-port` | ExCorvus's port start as a Series S: the longest yet (3:10, frame 2235); the device lost after the ray-tracing library's dispatches and a held indirect execution |
| `2026-12-02-1236-port` | ExCorvus's port start with the program's page table handed to the driver: the view made on the card, no lost device; the program stopped at 140 s (a read at 0xe6) |
| `2026-12-02-1320-port` | ExCorvus's port start: FSR's first dispatch at 150 s, the ray-tracing library's work right after, then the device lost; no driver reset in Windows' log |
| `2026-12-02-1405-port` | ExCorvus's port start on the weave of 12:31 ("it ran for sooo long"): no device lost, no FSR dispatch; the program stopped at 157 s (a read at 0xbb03bff8) |
| `2026-12-02-1448-port` | ExCorvus's port start with the card addresses passed on as they are: FSR's constants passed on, list slots 132 and 131 taken; the device still lost right after the ray-tracing library's work, before FSR's first dispatch |
| `2026-12-02-1519-port` | ExCorvus's port start with device slot 49 taken as a hint to the console's driver: FSR's first dispatch at 150.8 s, then the ray-tracing library's eight dispatches, then the device lost |
| `2026-12-02-1530-port` | ExCorvus's port start with Windows' own answer "HDR not switched on": both planes plain, the driver hint still given; the device lost after the ray-tracing library's eight dispatches, the driver failed (Windows: LiveKernelEvent 141) |
| `2026-12-02-1554-port` | The agent's one start at ExCorvus's word: ten minutes at the account prompt, no device lost, no loading (A comes from the controller); FSR's own pictures and buffers by the names FSR gives them |
| `2026-12-02-1627-port` | The agent's one start with an A press from Windows' injected controller: the press did not arrive, the program stayed at its account prompt; no device lost |
| `2026-12-02-1800-port` | ExCorvus's port start with A pressed by her and the weave listening to FSR: all 29 of FSR's passes say what they declare, 20 ask to shine; a fault of the program's own at image+0x40206 while FSR makes its passes; the driver failed (Windows: LiveKernelEvent 141) |
| `2026-12-02-1815-port` | ExCorvus's port start with the weave listening at FSR's copies: at its creation FSR opens four buffers to write them itself, the last of 131,072 bytes right after its InitializerBuffer; no FSR dispatch; the device lost after the ray-tracing library's eight dispatches, the driver failed (Windows: LiveKernelEvent 141) |
| `2026-12-02-1832-port` | ExCorvus's short port start with device slot 67's own method: 2,048 requests of the program between 11.7 s and 20.8 s, every code read to its end, no note read, none by FSR; closed before the loading, the driver untouched |
| `2026-12-02-1837-port` | ExCorvus's short port start with the pieces beside slot 67's code written as numbers: the form of a calculating program's note (six header words, two records per resource) and of the two small pieces; closed before the loading |
| `2026-12-02-1847-port` | ExCorvus's short port start with the note reader taught the calculating programs' form: 329 of 2,048 notes read, 765 of another variant, 953 with root constants; closed before the loading |
| `2026-12-02-1851-port` | ExCorvus's port start with the heart's pace counted: 187.5 questions to the sound chip a second, steady from the first second through the loading, one every 256 samples; no device lost |
| `2026-12-02-1858-port` | ExCorvus's short port start with the headers of the notes slot 67's reader refuses: the form with one record more (0x8440) and the record of root constants; closed at the account prompt |
| `2026-12-02-1903-port` | ExCorvus's short port start with the note reader taught both refused forms: code and note read in all 2,048 requests of device slot 67; closed at the account prompt |
| `2026-12-02-1929-port` | ExCorvus's port start with FSR's passes laid out for the door: the log ends at 155 s in the loading, before FSR makes its passes; no fault, no device lost |
| `2026-12-02-1941-port` | ExCorvus's port start with AMD's Vulkan FSR as the game's FSR again: make and ask answered with success at 23.5 s; ended at the account prompt before the first dispatch; no device lost |
| `2026-12-02-1947-port` | ExCorvus's port start through the loading with AMD's Vulkan FSR: make and ask answered, no dispatch asked before the stop; the device lost directly after the ray-tracing library's eight dispatches, the driver failed (Windows: LiveKernelEvent 141) |
| `2026-12-02-2021-port` | ExCorvus's port start to the loading screen with the door's notes and the evening's measurements out of the program's calls: no note file written, the log half as long, the pipelines made anew once (FSR made at 74 s); no fault, no device lost |
| `2026-12-02-2056-port` | ExCorvus's port start through the loading with the ray-tracing library's dispatches read as threads: all of them parts of a thread group (groups of 32 and 64), more than 2,048 held; the device lost directly after them all the same, the driver failed (Windows: LiveKernelEvent 141) |
| `2026-12-02-2213-port` | ExCorvus's port start through the loading with list slot 80 translating the call (threads into the thread groups that hold them, nothing held): the device lost directly after the ray-tracing library's dispatches all the same, the driver failed (Windows: LiveKernelEvent 141) |
| `2026-12-02-2229-port` | ExCorvus's port start with the shadow pictures' numbers face, closed at about 76 s in the loading: the pictures made with their face, their writable views are views of it; no switch of use seen yet; no fault, no device lost |
| `2026-12-02-2242-port` | ExCorvus's port start with device slot 67 making the program's compute pipelines: 123 of 2,048 reached the card, then at 26 s a fault inside the graphics driver's own shader compiler (amdvlk64.dll); no device lost, the machine stayed up |
| `2026-12-02-2249-port` | ExCorvus's measuring start with the PC graphics library writing each shader it hands to the driver: the same fault in the driver's shader compiler; 3 of 965 shaders not valid, all by one fault in the door's typed buffer store |
| `2026-12-02-2257-port` | ExCorvus's port start with the door's typed buffer store corrected: no fault at 26 s any more; slot 67 made 123 of 2,048 pipelines; the door made 289 of 4,096 shaders in all, most refused for a user register its table does not name; at 198 s the device lost after FSR's first dispatch and the ray-tracing library's, the driver failed |
| `2026-12-02-2321-port` | ExCorvus's port start with slot 67's first table in the form of the program's own: the door's refusal for an unnamed user register down from 1,351 to 274 of 4,096; slot 67 still makes 123 of 2,048, the rest now stop at the setup word's thread numbers; ExCorvus heard music for a second or two; at 154 s the device lost, the driver failed |
| `2026-12-02-2332-port` | ExCorvus's measuring start with the pair check: in none of 1,992 pairs is slot 67's code the same as the container's; the descriptions were not compared (a fault of the measuring); closed before the end of the loading, no fault, no device lost |
| `2026-12-02-2344-port` | ExCorvus's measuring start with the corrected pair check: slot 67's code and the container's are the same shader written out twice (thread group the same in all 1,992, the code in none, a few instructions apart); the note's count of root constants is not the count; stopped before the end of the loading, no fault, no device lost |
| `2026-12-02-2351-port` | ExCorvus's port start with root constants counted by the root signature: slot 67 makes 132 of 2,048 pipelines (123 before); the door's largest reason is now a thread number its setup words do not give it, 1,051 of 4,096; closed in the loading, no fault, no device lost |
| `2026-12-03-0003-port` | ExCorvus's port start with the door's layers on the vector side: the refusal for a thread number gone from the door's ten largest (1,051 before); 302 of 4,096 shaders made; the shaders now stop at descriptors from more than one table place, the heap only read, samplers from no table, a scalar register the door does not carry; the device lost at the end of the loading, the driver failed |
| `2026-12-03-0033-port` | ExCorvus's port start with the one question to FSR: the library beside the program names itself "4.1.2", so the game's FSR in the port is FSR 4; the device lost at the end of the loading, the driver failed |
| `2026-12-03-0047-port` | ExCorvus's start with the look at FSR's pictures set: the log ends at 93 s in the loading, before the game's first FSR dispatch, so the look had no moment to work in and no lens opened; no fault, no device lost |
| `2026-12-03-0118-port` | ExCorvus's port start with AMD's Direct3D FSR and the weave's stand-in under the driver library's name: the game's "make FSR" comes back with success for the first time on this road; the driver's own FSR 4 library answers the stand-in; FSR names itself "3.1.6", not 4; one interface nobody has described was asked for and refused; no fault, no device lost |
| `2026-12-03-0138-port` | ExCorvus's start with the lens's eye set: the eye was on but never took a round and no lens opened; the eye hears of a calculating job only from a pipeline with the door's fingerprint, and the pipelines of device slot 67 carry none; no fault, no device lost |
| `2026-12-03-0151-port` | ExCorvus's start with the lens's eye hearing slot 67's jobs: the lens opened, "all 0"; 26 rounds from 66.5 s, 132 pictures shown, 125 all zero, the only one with content the colour cube; no fault, no device lost |
| `2026-12-03-0222-port` | ExCorvus's start with the look at the video manager: every link holds; the intro (RSG_STINGER) is known at 16.5 s, asked for by 35.5 s, waits 36 s for one streamed thing, and is held as playing from 72.5 s to about 88 s, then let go; its picture does not come; no fault, no device lost |
| `2026-12-03-0235-port` | ExCorvus's start with the video look reading the layers: from 73.4 s every byte looked at in all nine layers is not zero and changes at every look, so the video library writes real frames into them; no view of a layer was asked by address (the other road for a view is not watched); no fault, no device lost |
| `2026-12-03-0244-port` | ExCorvus's start with the lens on the video's layers: "IT WORKED"; the card holds the intro's frames (every copy from 72.8 s on 100% not zero and new each round), each layer was asked one view by the texture itself; no fault, no device lost |
| `2026-12-03-0304-port` | ExCorvus's start with the video look writing the drawing pipelines answered "no": none at all in the first 39 s of the playing intro (67.4 s to 106.4 s), so the intro's draw is not left out for a pipeline asked again in every frame; the look could not tell the requests apart; the program faulted itself at 210 s (a write at 0 at image+0x23cf683), no device lost |
| `2026-12-03-0317-port` | ExCorvus's start with the video look reading the screen surfaces: "it's still black"; the two large surfaces (plane 1) read empty up to 62 s and full and solid from 68.4 s on while the intro is held as playing (a still bright picture to 81 s, dark to 98 s, bright and changing from 100.5 s), the two small ones (plane 0) empty and fully transparent throughout; no fault, no device lost |
| `2026-12-03-0327-port` | ExCorvus's start with the planes laid from inside out: "it's stil black"; while the intro is held as playing the large plane holds a solid picture with brightest value 17 of 255, the small plane is empty, so the black is what the large plane holds and is not lost in the laying; no fault, no device lost |
| `2026-12-03-0331-port` | ExCorvus's start with no measuring switch set (the video look off): "ok it wasn't that" - black as before, so the look is not what keeps the intro off the screen; no fault, no device lost |
| `2026-12-03-1030-port` | ExCorvus's start while the switch for the drawing shaders was being built: the libraries of 03:31, nothing of the switch in it; what she saw is not said; the log ends at 120.7 s with no fault and no device lost |
| `2026-12-03-1034-port` | ExCorvus's first start with the switch (drawing shaders through the door): "picture is completly gone"; device slot 86 at request 54,582: 21,812 pipelines on the card, 32,768 held; the door at 65,536 shaders: 39,429 written, 26,107 stopped, 25,795 of them at one buffer access (MUBUF opcode 14); no rectangle draw reached a rectangle pipeline; no fault, no device lost |
| `2026-12-03-1040-port` | ExCorvus's second start with the switch, before the door read a constant buffer by element number: as at 10:34 (21,814 pipelines on the card, 32,768 held); the graphics library's cache of 10:34 used, the second present 45 beats after the first; no fault, no device lost |
| `2026-12-03-1049-port` | ExCorvus's start with the door reading a constant buffer by element number: "i have still no picutre"; 50,205 pipelines on the card, 4,096 held (2,930 of them marked 24 and turned down by the graphics library); the first rectangle pipeline asked at the first draw and held, the reason not in the log; no fault, no device lost |
| `2026-12-03-1102-port` | ExCorvus's ordinary start before the measuring one: as at 10:49 (50,205 pipelines on the card, 4,096 held, no rectangle draw passed on); no fault, no device lost |
| `2026-12-03-1103-port` | ExCorvus's measuring start, so that the door writes where each shader's reading stops: 50,259 pipelines on the card, 8,192 held; 1,521 different drawing shaders seen by the door, 1,296 stopped, 1,172 of them at five kinds of place; no fault, no device lost |
| `2026-12-03-1118-port` | ExCorvus's measuring start run all the way, with the door's two lines saying what wrote and what reads: **the device was lost at about 269 s** directly after the ray-tracing library's dispatches (LiveKernelEvent 141), the known place; 50,266 pipelines on the card, 16,384 held; the first rectangle draw on the door's road passed on shortly before |
| `2026-12-03-1149-port` | ExCorvus's start with the heaps not sorted and FSR given the card's own answer: "the video is still gone"; FSR's make came back and the library named itself "4.1.2" (before "3.1.6"), no error line of FSR's; no dispatch in 113 s; no fault, no device lost |
| `2026-12-03-1205-port` | ExCorvus's start with the video look's switch set: the frames' flag stays 0 and 0 all the start, the active upscaler is there from 35.4 s, the watchdog has one scope open until about 32 s and no pause, kick or stop; no dispatch of FSR's; of the driver's 15 matrix kinds the fifteenth found no room; the calls of the start not answered in full listed in order; no fault, no device lost |
| `2026-12-03-1220-port` | ExCorvus's start with her own value afmf3dev = 1 in the AMD driver's settings, the port unchanged: the same lines as 12:05; nothing different seen; no fault, no device lost |
| `2026-12-03-1222-port` | the same again, run to 173 s: the same lines as 12:05; nothing different seen; no fault, no device lost |
| `2026-12-03-1255-port` | ExCorvus's measuring start with the list of the texture proof's kind: 663 such textures from the archives, most with bytes ("they are there"); the video plays 142.2 to 159.2 s; of 86 pictures the program's shaders write, copied back from the card, 85 are all zero ("what is missing is the color"); no fault, no device lost |
| `2026-12-03-1319-port` | ExCorvus's start with the mode of the third view-drawer in the video look: mode 0, 1 at 12.3 s, 2 at 35.3 s and 2 to the end; mode 5 (the one that draws a view with FSR) never seen; the first answers not full at 11.9 s (device slot 67); no fault, no device lost |
| `2026-12-03-1347-port` | ExCorvus's start to press A and let the intro play: the same as 13:19 - mode 2 from 35.4 s to the end, mode 5 never seen, FSR made and never asked for a frame; the first answers not full at 11.8 s (device slot 67); no fault, no device lost |
| `2026-12-03-1404-port` | ExCorvus's start with the look at what leaving mode 2 waits for: the two flags that ask to leave stay 0 for the whole start, mode 2 from 36.9 s to the end; from about 91 s a flood of "Cannot deduce pipeline type" lines; no fault, no device lost |
| `2026-12-03-1416-port` | ExCorvus's start with the look at the event that should end mode 2: its byte 0x98f84aa is 0 and it never asks; the event's end is never played; mode 2 from 93.4 s to the end; FSR never asked for a frame; no fault, no device lost |
| `2026-12-03-1432-port` | ExCorvus's start with the look at the named screens: mode 2 is left for the first time (mode 0 at 160.5 s, the colour event's end has asked); a fault at 161.8 s inside AMD's Vulkan driver library; mode 5 not seen |
| `2026-12-03-1439-port` | started and watched by the agent: black, then an even dark grey where the A prompt and the intro should be (the video playing from 72.4 s), then the loading pictures from about 83 s; mode 0 at 168.6 s; a fault in AMD's Vulkan driver library at 172.4 s and the device lost |
| `2026-12-03-1450-port` | started and watched by the agent, stopped at about 90 s: the mode never switches even for a moment (only 2 after 34.3 s); the grey is not the colour event's cover (its colour white, then black at 89.3 s); the one refused drawing pipeline is asked thousands of times a second just before the intro |
| `2026-12-03-1626-port` | started and watched by the agent with the door that follows a 64-bit move of a literal word: the sampler stops at 13 s are gone (35 to 0); device slot 67's shaders now stop at a lane permute across 16 lanes; black through about 1:30; log ends at about 3 min 26 s, no fault recorded |
| `2026-12-03-1643-port` | started by the agent with the door that writes the lane permute: slot 67's first 32 shaders on the card at 12.3 s; its next stop at 12.4 s is a vector compare (opcode 143); a fault inside AMD's shader compiler library at 16:43:36, 13 s in |
| `2026-12-03-1648-port` | started by the agent with the shader check: all 1,989 shaders handed to the driver valid; slot 67's first 32 on the card at 12.0 s, its next stop at 12.1 s the vector compare (opcode 143); a loading picture at about 3 min; a fault inside Windows' ntdll.dll at 210.5 s |
| `2026-12-03-1713-port` | started and watched by the agent with the door that reads the 16-bit class test: slot 67's stop at 12.1 s gone, its first "not yet" now at 36.5 s with no door line naming where; a loading artwork at about 3 min; a fault inside Windows' ntdll.dll at 197.9 s, same offset as 16:48 |
