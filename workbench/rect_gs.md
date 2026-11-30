# Rectangle answer (in progress, paused 2026-11-28 ~13:50 for the theory documents)

Measured run 13:26 (wants.txt): one draw site 0xbff06, 1,193 draws, ALL held; topology set from 0x325c0: 0x4 x1200
then 0x11 x1200 -> each picture = one rectangle draw; pipeline is an ordinary triangle pipeline (only types 19
logged as unusual), only the draw-time topology is 0x11. Fourth corner = v0 + v2 - v1 (FINDINGS 2026-11-27,
corners (-1,1),(-1,-1),(1,-1)). ExCorvus: "we need to make our weave answer correctly" (approved).

Plan: at slot 86 (w_device_stream_pipeline, d3d12_xs.cpp ~4307) keep a self-contained copy of each made stream
(input layout + names deep-copied; VS/PS point to cached translated containers). On a draw while 0x11 is set
(pipeline_ready ~1763, w_list_topology ~1737): variant = same stream + GS subobject (type 4, D3D12_SHADER_BYTECODE),
cached per pipeline; SetPipelineState(variant), IASetPrimitiveTopology(TRIANGLELIST), draw, SetPipelineState(P).
GS built from the VS container's OSGN: strip v0, v1, v3(=v0+v2-v1; integer components copied from v0), v2; cut.

fxc gs_5_1 reference (Temp gsref.cpp/gsref.txt): chunks RDEF ISGN OSG5 SHEX STAT; version 0x00020051.
Tokens: dcl_input_siv 05000061 002010f2 00000003 <reg> <sv>; dcl_input 0400005f 002010f2 00000003 <reg>;
dcl_temps 02000068 n; dcl_inputprimitive triangle 0100185d; dcl_stream m0 0300008f 00110000 00000000;
dcl_outputtopology trianglestrip 0100285c; dcl_output_siv 04000067 001020f2 <reg> <sv>; dcl_output 03000065
001020f2 <reg>; dcl_maxout 0200005e 00000004; mov o,v[i][r] 06000036 001020f2 <r> 00201e46 <i> <r>;
add r0, v[2][r], v[0][r] 09000000 001000f2 00000000 00201e46 2 r 00201e46 0 r; neg operand 80201e46 00000041 i r;
emit_stream m0 03000075 00110000 00000000; cut_stream 03000076 00110000 00000000; ret 0100003e.
(mask field in operand tokens: 0x00f0 = xyzw write mask; use element masks.)
ISGN element 24 B, rw byte = mask (0x0f). OSG5: count, 8, then 28-B elements: stream(0), name offset, semantic
index, system value, component type, register, mask, rw 0, pad 2; names after elements; offsets from chunk start.
