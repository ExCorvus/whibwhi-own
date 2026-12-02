# Port start 22:49:34, 2026-12-02 (a measuring start)

ExCorvus started the port by her own hand, as a measuring run of its own: while the switch folder was there, the PC graphics library wrote each shader it handed to the driver onto this PC ("started, read carefully"). Whiwhi 8ae76d7, the same build as the start of 22:42.

It ended at 77.7 s with the same fault inside the graphics driver's own shader compiler (amdvlk64.dll; later than at 22:42 because of the writing). No device lost, nothing in Windows' Application log, the machine stayed up. Device slot 67 as before: 2,048 asked, 123 reached the card.

What the written shaders show (checked afterwards with Khronos' checker, outside the program): of 965 shaders 3 are not valid, all three with the same fault, and one of them is the shader the driver refused at 22:42 (the same name in both starts). In each, a typed buffer store of two values builds its vector from four, and the other two were never set: the shader names values that do not exist. Every other shader is valid.

The cause is one line in the door (the fork), not the laying-out of slot 67's pieces: FINDINGS 2026-12-02 "the door's typed buffer store".

The filed log leaves out 99528 lines that only name the files written ("Dumping blob to ..."). The written shaders stay on this PC and are not in the repository.

Files: weave-log.txt (the PC account's name replaced by <user>).
