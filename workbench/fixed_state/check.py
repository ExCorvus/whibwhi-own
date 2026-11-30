import pickle
from regs import regs, decode
blocks = pickle.load(open("blocks.pkl", "rb"))
cand = {0x58: ["SPI_PS_INPUT_ENA"], 0x5c: ["SPI_PS_IN_CONTROL"], 0x68: ["DB_SHADER_CONTROL"], 0x70: ["SPI_SHADER_COL_FORMAT"],
        0x74: ["PA_SC_MODE_CNTL_1"], 0x78: ["CB_TARGET_MASK"], 0x7c: ["CB_COLOR_CONTROL"], 0x84: ["SPI_VS_OUT_CONFIG"],
        0x90: ["SPI_SHADER_POS_FORMAT"], 0x98: ["PA_CL_VS_OUT_CNTL"], 0x9c: ["PA_SU_SC_MODE_CNTL"],
        0xa0: ["PA_CL_CLIP_CNTL", "VGT_SHADER_STAGES_EN", "PA_SC_MODE_CNTL_0", "PA_SC_AA_CONFIG", "PA_SU_VTX_CNTL", "PA_CL_VTE_CNTL"],
        0xb8: ["DB_DEPTH_CONTROL"], 0xbc: ["DB_STENCIL_CONTROL"], 0xc0: ["DB_STENCILREFMASK"], 0xc4: ["DB_STENCILREFMASK_BF"],
        0xcc: ["CB_SHADER_MASK"], 0xd0: ["CB_BLEND0_CONTROL"], 0xf4: ["SX_PS_DOWNCONVERT"], 0xf8: ["SX_BLEND_OPT_EPSILON"],
        0xfc: ["SX_BLEND_OPT_CONTROL"], 0x100: ["SX_MRT0_BLEND_OPT"], 0x170: ["SPI_PS_INPUT_CNTL_0"], 0x174: ["SPI_PS_INPUT_CNTL_0"],
        0x64: ["PA_SC_AA_CONFIG", "PA_SC_MODE_CNTL_0"], 0x6c: ["PA_SC_MODE_CNTL_0", "DB_EQAA", "PA_SC_AA_CONFIG"], 0x60: ["SPI_INTERP_CONTROL_0", "SPI_BARYC_CNTL"],
        0x128: ["DB_RENDER_OVERRIDE", "GE_NGG_SUBGRP_CNTL", "VGT_GS_ONCHIP_CNTL", "PA_SC_BINNER_CNTL_0", "DB_DFSM_CONTROL"],
        0x120: ["PA_SC_BINNER_CNTL_0", "DB_EQAA", "VGT_GS_ONCHIP_CNTL"], 0x138: ["VGT_REUSE_OFF", "PA_SC_BINNER_CNTL_1"], 0x148: ["GE_CNTL", "VGT_TF_PARAM"]}
out = open("decode_388_396.txt", "w")
for sz in (388, 396):
    for off in sorted(cand):
        vals = blocks[sz].get(off)
        if not vals: continue
        for r in cand[off]:
            if r not in regs: out.write(f"{sz} +{off:#05x} {r}: not in the public tables\n"); continue
            bad = 0; lines = []
            for v, c in vals[:8]:
                d = decode(r, int(v, 16)); bad += "outside" in d
                lines.append(f"      {v} ({'all' if c < 0 else c}): {d or '(all fields zero)'}")
            out.write(f"{sz} +{off:#05x} as {r}: {len(vals)} value(s) seen, {bad} of the first {min(8, len(vals))} leave bits outside the public fields\n" + "\n".join(lines) + "\n")
out.close()
import re
for line in open("decode_388_396.txt"):
    if re.match(r"^\d", line): print(line.rstrip())
