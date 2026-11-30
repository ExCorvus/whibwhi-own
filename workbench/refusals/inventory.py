# Inventory of every place where the weave (or the PC's D3D12 layer) says no, answers with something of its own, or
# keeps a copy, in the port start of 2026-11-30 01:35 and the two runs of the game test of 01:31. Read only.
# Local tool in WORK, not in the repository.
import json, re, struct

WORK = r"C:\Users\<user>\AppData\Local\Temp\opencode\whiwhi-work"
GT = r"C:\Users\<user>\AppData\Local\whiwhi\game-tests"
LOGS = {
    "port": (WORK + r"\port_test\port-20261130-013527\run.err", 0x7FF61DC50000),
    "boot1": (GT + r"\run-20261130-013117\run.err", 0x140000000),
    "boot2": (GT + r"\run-20261130-013142\run.err", 0x140000000),
}
EXE = r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe"
with open(EXE, "rb") as f:
    head = f.read(4096)
pe = struct.unpack_from("<I", head, 0x3C)[0]
SIZE_OF_IMAGE = struct.unpack_from("<I", head, pe + 24 + 56)[0]

# (id, family, short name, regex). Order matters only for the report numbering.
ITEMS = [
    ("N1", "network", "getaddrinfo refused", r"\[offline\] WS2_32\.dll!getaddrinfo refused"),
    ("N2", "network", "HCInitialize refused", r"\[offline\] libHttpClient\.GDK\.dll!HCInitialize refused"),
    ("N3", "network", "socket refused", r"\[offline\] WS2_32\.dll!socket refused"),
    ("N4", "network", "WinHttpOpen refused", r"\[offline\] WINHTTP\.dll!WinHttpOpen refused"),
    ("R1", "runtime", "provider {b884675d} answered E_NOINTERFACE", r"QueryApiImpl: provider \{b884675d.*E_NOINTERFACE"),
    ("R2", "runtime", "a save container that is not there (no call back)", r"XGameSave: container '.*' asked for - not there"),
    ("R3", "runtime", "a save piece that is not there (0x80830008)", r"XGameSave: read: .*0x80830008"),
    ("R4", "runtime", "the network part: the weave's own object in front of Windows' own", r"XNetworking: the weave.s own object|the network part: method \+0x(40|48|50|58|60|68|70)\b|80072efd"),
    ("C132", "command list", "method slot 132 not provided", r"command list: method slot 132 \(offset 0x420\) called - not provided"),
    ("C131", "command list", "method slot 131 not provided", r"command list: method slot 131 \(offset 0x418\) called - not provided"),
    ("C146", "command list", "method slot 146 not provided", r"command list: method slot 146 \(offset 0x490\) called - not provided"),
    ("C142", "command list", "method slot 142 not provided", r"command list: method slot 142 \(offset 0x470\) called - not provided"),
    ("C126", "command list", "method slot 126 not provided", r"command list: method slot 126 \(offset 0x3f0\) called - not provided"),
    ("C75", "command list", "method slot 75 not provided", r"command list: method slot 75 \(offset 0x258\) called - not provided"),
    ("C74", "command list", "method slot 74 not provided", r"command list: method slot 74 \(offset 0x250\) called - not provided"),
    ("C72", "command list", "method slot 72 not provided", r"command list: method slot 72 \(offset 0x240\) called - not provided"),
    ("C71", "command list", "method slot 71 not provided", r"command list: method slot 71 \(offset 0x238\) called - not provided"),
    ("C70", "command list", "method slot 70 not provided", r"command list: method slot 70 \(offset 0x230\) called - not provided"),
    ("C48", "command list", "method slot 48 not provided", r"command list: method slot 48 \(offset 0x180\) called - not provided"),
    ("C47", "command list", "method slot 47 not provided", r"command list: method slot 47 \(offset 0x178\) called - not provided"),
    ("C44", "command list", "method slot 44 not provided", r"command list: method slot 44 \(offset 0x160\) called - not provided"),
    ("Cxx", "command list", "any other command list slot not provided", r"command list: method slot (?!(132|131|146|142|126|75|74|72|71|70|48|47|44) )\d+ .*not provided"),
    ("V67", "device", "device method slot 67 not provided", r"device: method slot 67 \(offset 0x218\) called - not provided"),
    ("V57", "device", "device method slot 57 not provided", r"device: method slot 57 \(offset 0x1c8\) called - not provided"),
    ("Vxx", "device", "any other device slot not provided", r"device: method slot (?!(67|57) )\d+ .*not provided"),
    ("V62", "device", "a compute pipeline of the program's own shader - not covered yet", r"device slot 62 .*a compute pipeline of a console shader .*not covered yet"),
    ("V62t", "device", "the program's own compute shader handed unchanged to the PC device as a test", r"device slot 62: a console compute shader .*handed unchanged to the PC device, as a test only"),
    ("VNOPSO", "command list", "a dispatch with no pipeline set - NOT DRAWN", r"a dispatch asked with no pipeline state set"),
    ("V41", "device", "a command signature of a type the PC device does not have - kept as a description", r"device slot 41: command signature with argument type \d+ .*a type the PC device does not have"),
    ("V70b", "device", "a buffer view not on whole elements - no view made", r"device slot 70: the buffer at .*no view made"),
    ("V48", "device", "queue description: numbers not understood, not applied", r"device slot 48: description .*not understood and not applied"),
    ("V73", "device", "command list description: numbers not understood, not applied", r"device slot 73: description .*not understood and not applied"),
    ("V133f", "device", "resource flag bits that are console-only - not applied", r"resource flag bits 0x[0-9a-f]+ are console-only"),
    ("A9", "command allocator", "the program's function for command memory - kept on record, never called", r"command allocator slot 9: .*never called"),
    ("Q35", "queue", "submit: frame token and last argument not used", r"queue slot 35: .*not used"),
    ("Q31", "queue", "page mappings recorded, nothing reads them", r"CopyPageMappingsBatchX: recorded"),
    ("VCVM", "device", "ConfigureVirtualMemoryX answered success (the driver manages)", r"D3D12ConfigureVirtualMemoryX"),
    ("V14", "device", "a descriptor heap's memory held by the memory library in no region", r"device slot 14: the heap.s address .*held by the memory library in no region"),
    ("V25", "device", "a texture's size given in the weave's untiled layout", r"device slot 25: .*in the weave's untiled layout"),
    ("V127", "device", "a drawing surface made on the PC and its memory also asked of XMemAlloc (held twice)", r"device slot 127: a real PC surface was created and wrapped; .*asked of XMemAlloc"),
    ("PRES", "present", "the program's surface copied into a swap chain at every present", r"copied into it at every present|copied and presented to the window"),
    ("FRAME", "present", "the frame clock is the weave's own", r"SetFrameIntervalX"),
    ("S30", "storage", "storage queue method +0x30 not recognised", r"\[xcrdapi\] queue method \+0x30 .*not recognised"),
    ("Sxx", "storage", "any other storage method not recognised", r"\[xcrdapi\] .*not recognised(?<!\+0x30)"),
    ("SSTG", "storage", "SetStagingBufferSize answered success (no staging buffer)", r"SetStagingBufferSize"),
    ("SFAC", "storage", "the storage factory is the weave's own", r"DStorageGetFactory"),
    ("TSWZ", "textures", "XGSuggestSwizzleMode answered rows (0x100)", r"XGSuggestSwizzleMode .*answered 0x100"),
    ("TX50", "textures", "the texture object's method +0x50 not provided", r"\[xg_xs\] the texture object's method at offset 0x50"),
    ("TXxx", "textures", "any other XG method not provided", r"\[xg_xs\] .*not provided(?!.*offset 0x50)"),
    ("TF4", "textures", "file texture views of type 4 not answered", r"\[file textures\].*a texture of type 4|device slot 70: a texture view \(block A type 4\) - not answered"),
    ("TFARR", "textures", "file texture views of arrays and cubes not answered", r"\[file textures\].*slices \(arrays and cubes were not proven\)"),
    ("TFLEV", "textures", "a file texture whose levels are counted differently - not answered", r"\[file textures\].*levels the address library and the PC device count differently"),
    ("TFCOPY", "textures", "file textures made as PC textures (rows on the PC's card)", r"\[file textures\] so far: .*PC texture\(s\) made"),
    ("TDUAV", "textures", "a depth texture marked writable by compute - made as depth only", r"marked 'depth target' and 'writable by compute'"),
    ("TUAV0", "textures", "a writable view of that depth texture - made of no resource", r"A WRITABLE VIEW IS ASKED of a depth texture"),
    ("TIMP", "textures", "the driver did not take over the program's memory for a texture in rows - a PC texture instead", r"the driver did not take over memory|the PC device refused the texture in rows"),
    ("TSTAND", "textures", "a real PC texture stands for the one the program placed (a copy)", r"a real PC texture stands for the one the image placed"),
    ("TLAY", "textures", "a console tiling number - the PC texture gets its own layout", r"texture layout number 0x[0-9a-f]+ is a console tiling number"),
    ("TMAP", "textures", "Map refused for a texture whose pixels are not in the program's memory", r"resource: Map asked .*refused"),
    ("PTOPO", "pipelines", "a pipeline description names primitive topology type 19", r"primitive topology type 19"),
    ("PIPE", "pipelines", "a reason a pipeline was not made (one item per reason, below)", r"a new reason a pipeline was not made"),
    ("K1", "PC D3D12 layer", "shared fences not supported - a regular fence; fence flags ignored", r"Shared fences not supported|d3d12_fence_init: Ignoring flags"),
    ("K2", "PC D3D12 layer", "descriptor handle size of an unknown heap type", r"get_descriptor_handle_increment_size: Unhandled type"),
    ("K3", "PC D3D12 layer", "root signature flags ignored", r"Ignoring root signature flags"),
    ("K4", "PC D3D12 layer", "a buffer larger than the PC's largest buffer", r"exceeds maxBufferSize"),
    ("Kxx", "PC D3D12 layer", "any other err/fixme/warn of the PC D3D12 layer", r"^[0-9a-f]{3,5}:(err|fixme|warn):(?!.*(Shared fences|Ignoring flags|Unhandled type|Ignoring root signature|exceeds maxBufferSize|did not take over|TotalLaneCount))"),
    ("WIN", "window", "the program's window made as on the console: no frame", r"\[window\] the program.s window"),
    ("FAULT", "fault", "the access fault that ends the run", r"\[fault\] exception"),
]

BROAD = re.compile(r"(?i)refus|instead|not provided|not implemented|E_NOINTERFACE|not answered|could not|no such|in no region|"
                   r"unanswered|did not take|cannot|not done|NOT DRAWN|not made|not applied|not used|never called|nothing reads|"
                   r"not covered|not recognised|not understood|no view made|answered success|of its own|stands for|kept as|"
                   r"its own layout|not there|copied|fixme|:err:|:warn:|fault|exception")
RET = re.compile(r"returns to (?:0x)?([0-9A-Fa-f]{9,16})")

def norm(s):
    s = re.sub(r"0x[0-9a-fA-F]+", "#", s)
    s = re.sub(r"\b[0-9A-Fa-f]{12,16}\b", "#", s)
    return re.sub(r"\d+(\.\d+)?", "#", s)

data = {}
uncovered = {}
pipe_reasons = {}
for name, (path, base) in LOGS.items():
    with open(path, encoding="utf-8", errors="replace") as f:
        lines = f.read().splitlines()
    for n, line in enumerate(lines, 1):
        hit = False
        for iid, fam, short, rx in ITEMS:
            if re.search(rx, line):
                hit = True
                d = data.setdefault(iid, {})
                e = d.setdefault(name, {"count": 0, "first": n, "first_line": line, "returns": {}, "variants": {}})
                e["count"] += 1
                for m in RET.finditer(line):
                    a = int(m.group(1), 16)
                    off = a - base
                    key = ("image+%#x" % off) if 0 <= off < SIZE_OF_IMAGE else ("outside the image %#x" % a)
                    e["returns"][key] = e["returns"].get(key, 0) + 1
                v = norm(line)[:200]
                if len(e["variants"]) < 6 or v in e["variants"]:
                    e["variants"][v] = e["variants"].get(v, 0) + 1
                if iid == "PIPE":
                    m = re.search(r"a new reason a pipeline was not made: (.*)$", line)
                    r = norm(m.group(1)) if m else "?"
                    pr = pipe_reasons.setdefault(r, {})
                    pe_ = pr.setdefault(name, {"count": 0, "first": n, "first_line": line})
                    pe_["count"] += 1
                break
        if not hit and BROAD.search(line):
            k = norm(line)[:120]
            u = uncovered.setdefault(k, {})
            u.setdefault(name, [0, n, line])
            u[name][0] += 1

# Pipelines: each refused pipeline line names its reason and where it returns to.
PIPELINE_LINE = re.compile(r"device slot 86 #\d+: .*-> 0x[0-9a-f]+: (.*?); \d+ made, \d+ not so far(?: \(returns to (?:0x)?([0-9A-Fa-f]{9,16})\))?")
pipe_returns = {}
for name, (path, base) in LOGS.items():
    with open(path, encoding="utf-8", errors="replace") as f:
        for n, line in enumerate(f, 1):
            m = PIPELINE_LINE.search(line)
            if not m:
                continue
            r = norm(m.group(1))
            d = pipe_returns.setdefault(r, {}).setdefault(name, {"count": 0, "returns": {}})
            d["count"] += 1
            if m.group(2):
                off = int(m.group(2), 16) - base
                key = ("image+%#x" % off) if 0 <= off < SIZE_OF_IMAGE else ("outside %#x" % int(m.group(2), 16))
                d["returns"][key] = d["returns"].get(key, 0) + 1

out = []
out.append("# Inventory: every place where the weave says no, answers with something of its own, or keeps a copy")
out.append("")
out.append("Runs: port = the port start of 2026-11-30 01:35 (by ExCorvus's hand); boot1 / boot2 = the two runs of the game")
out.append("test of 01:31 (boot tool, plain and measuring). Counts are lines in each run's log. 'image+' = place in the")
out.append("program file (port base 0x7FF61DC50000, boot base 0x140000000). SizeOfImage %#x." % SIZE_OF_IMAGE)
out.append("")
for iid, fam, short, rx in ITEMS:
    d = data.get(iid, {})
    counts = " / ".join("%s %d" % (k, d[k]["count"] if k in d else 0) for k in LOGS)
    out.append("## %s  [%s]  %s" % (iid, fam, short))
    out.append("counts: " + counts)
    for k in LOGS:
        if k in d:
            e = d[k]
            out.append("  %s first at line %d: %s" % (k, e["first"], e["first_line"].replace("<user>", "<user>")[:400]))
            if e["returns"]:
                out.append("    returns: " + ", ".join("%s x%d" % (a, c) for a, c in sorted(e["returns"].items())))
            if len(e["variants"]) > 1:
                for v, c in list(e["variants"].items())[:6]:
                    out.append("    variant x%d: %s" % (c, v.replace("<user>", "<user>")))
    out.append("")
out.append("## Pipeline reasons (each one an item P..), from 'a new reason' lines and the per-pipeline lines")
pnum = 0
pipe_items = []
for r in sorted(set(list(pipe_reasons) + list(pipe_returns))):
    pnum += 1
    pid = "P%02d" % pnum
    pipe_items.append((pid, r))
    a = pipe_reasons.get(r, {})
    b = pipe_returns.get(r, {})
    out.append("### %s  %s" % (pid, r))
    out.append("  'new reason' lines: " + " / ".join("%s %d" % (k, a[k]["count"] if k in a else 0) for k in LOGS) +
               "; refused pipeline lines: " + " / ".join("%s %d" % (k, b[k]["count"] if k in b else 0) for k in LOGS))
    for k in LOGS:
        if k in a:
            out.append("  %s first at line %d" % (k, a[k]["first"]))
        if k in b and b[k]["returns"]:
            out.append("    %s returns: %s" % (k, ", ".join("%s x%d" % (x, c) for x, c in sorted(b[k]["returns"].items()))))
out.append("")
out.append("## Lines that look like a no but belong to no item (to check by hand)")
for k, u in sorted(uncovered.items(), key=lambda kv: -sum(v[0] for v in kv[1].values())):
    out.append("- " + " / ".join("%s %d (line %d)" % (n, v[0], v[1]) for n, v in u.items()) + ": " +
               list(u.values())[0][2].replace("<user>", "<user>")[:230])
with open(WORK + r"\refusals\INVENTORY.md", "w", encoding="utf-8", newline="\n") as f:
    f.write("\n".join(out) + "\n")
with open(WORK + r"\refusals\items.json", "w", encoding="utf-8") as f:
    json.dump({"items": [(i, fa, s) for i, fa, s, _ in ITEMS], "data": data, "pipe_items": pipe_items,
               "pipe_reasons": pipe_reasons, "pipe_returns": pipe_returns}, f, indent=1)
print("items:", len(ITEMS), "pipeline reasons:", len(pipe_items), "uncovered kinds:", len(uncovered))
