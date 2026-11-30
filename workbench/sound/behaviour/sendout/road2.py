# Read-only. The send-out road and the sound: (1) for each road function, direct reach (calls + tail jumps, depth 6);
# (2) which reached functions name a sound global, or call the program's OS semaphore wrappers; (3) up-chains of the
# road's entry functions (who calls them, through direct calls; where none, where their address is stored).
import os, sys, struct, collections
os.chdir(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, "..")
from rd import exe, import_slots
from capstone.x86 import X86_OP_IMM, X86_OP_MEM, X86_REG_RIP

ROAD = {
    0x2481e90: "submission thread (E0, statistics, slot 35, E2 wait, PresentX)",
    0x2482660: "frame lists to slot 35", 0x24826a0: "statistics (slot 81)", 0x247ab10: "SetFrameIntervalX/Schedule",
    0x2482780: "present record mode check", 0x24827c0: "before present", 0x24828b0: "after present",
    0xa1c290: "timing-table marker", 0x1f6330: "push to submission ring", 0xcd7320: "present push (waits 0x75e0e78)",
    0xcd72b0: "present push wrapper", 0x24846d0: "frame end", 0x2484180: "frame begin", 0x24844d0: "begin push",
    0x2483f40: "frame begin caller", 0x9ef0f0: "timing-table event step", 0x24845b0: "E0 wait (mode 2)",
    0x50bb280: "list batch push", 0x1f6130: "list chain push", 0x607530: "list chain push 2",
    0x2478440: "graphics set-up (starts the thread)", 0x2490080: "re-schedule event 2", 0x248b3f0: "waits 'presented'", 0x23cefe0: "render thread round", 0xc9e5e0: "frame end caller", 0x2ef0e0: "video step",
}
SOUND_GLOBALS = {0xa924088: "sound engine pointer", 0xaa31c34: "audio clock ms", 0xaa31c38: "audio seconds",
                 0xaa31c3c: "beat count copy", 0x9ae9950: "bus table", 0x9aea320: "sound sem A",
                 0x9aea328: "sound sem B", 0x9ae9948: "video sound ring", 0xaa414f8: "audio timer wait",
                 0xaa41500: "audio timer release", 0x9ae98a8: "sound area slot", 0x9ae8960: "xapu client"}
SEM = {0x4daa220: "ReleaseSemaphore wrapper", 0x2a1be0: "WaitForSingleObject loop", 0x5e13840: "bus half set-up",
       0x43a6b40: "beat three-beat hand-back", 0x6d8da0: "the beat", 0x1e95040: "sound thread",
       0x25a57b0: "audioFrameTimer", 0x1d1b800: "bus register", 0x4e52b30: "bus half set-up 2", 0x59c2710: "bus user A", 0x5a9fc40: "bus user B", 0x5ccabb0: "bus user C"}

def bounds(f):
    b = exe.function_of(f)
    return b if b else (f, f + 0x80)

cache = {}
def scan(f):
    if f in cache:
        return cache[f]
    b, e = bounds(f)
    calls, globs, imps, objcalls = [], set(), set(), 0
    for i in exe.instructions(b, min(e, b + 0x6000)):
        t = exe.rip_target(i)
        if t is not None:
            if t in SOUND_GLOBALS:
                globs.add(t)
            imp = import_slots().get(t)
            if imp:
                imps.add(imp[1])
        if i.mnemonic in ("call", "jmp") and i.operands:
            op = i.operands[0]
            if op.type == X86_OP_IMM and not (b <= op.imm < e):
                calls.append(op.imm)
            elif op.type == X86_OP_MEM and op.mem.base != X86_REG_RIP:
                objcalls += 1
    cache[f] = (calls, globs, imps, objcalls)
    return cache[f]

out = open("road2.txt", "w", encoding="utf-8")
for root, name in ROAD.items():
    seen, frontier, depthof = {root}, [root], {root: 0}
    for d in range(1, 7):
        nxt = []
        for g in frontier:
            for c in scan(g)[0]:
                fc = exe.function_of(c)
                c0 = fc[0] if fc else c
                if c0 not in seen:
                    seen.add(c0); depthof[c0] = d; nxt.append(c0)
        frontier = nxt
        if len(seen) > 3000:
            break
    hits = []
    objc = 0
    waits = collections.Counter()
    for g in seen:
        calls, globs, imps, oc = scan(g)
        objc += oc
        for x in globs:
            hits.append(f"{g:#x} (depth {depthof[g]}) names {x:#x} {SOUND_GLOBALS[x]}")
        if g in SEM:
            hits.append(f"{g:#x} (depth {depthof[g]}) is {SEM[g]}")
        for w in imps:
            if w in ("WaitForSingleObject", "WaitForMultipleObjects", "ReleaseSemaphore", "SetEvent", "Sleep"):
                waits[w] += 1
    out.write(f"== {root:#x} {name}: reaches {len(seen)} functions (direct, depth 6); calls through objects inside "
              f"them: {objc}\n")
    out.write(f"   OS waits/signals imported directly in them: {dict(waits)}\n")
    for h in sorted(hits):
        out.write(f"   SOUND: {h}\n")
    if not hits:
        out.write("   no sound global, no sound semaphore function reached\n")
out.close()
print("ok")
