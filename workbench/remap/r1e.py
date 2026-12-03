import sys
import numpy as np
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
stubs = {0x44aad1:'GetThreadPriority',0x1662578:'CreateMutexA',0x1726331:'GetTickCount64',0x1919bc1:'WS2 #18',0x19f59e1:'strtok_s',0x22162f1:'_mkgmtime64',0x22187a1:'SuspendThread',0x221956a:'GetCurrentThreadStackLimits',0x247a661:'DefWindowProcA',0x257f2b7:'realloc',0x526aa06:'ReleaseMutex',0x55e4f3d:'_lock_file',0x55e4f5d:'_unlock_file',0x56346b5:'LocalFree',0x56a1f98:'InitializeSListHead',0x5f40460:'__C_specific_handler',0x5f404f0:'__std_terminate',0x5f405e0:'calloc'}
va, b = exe._code()
rel = (b[1:-3].astype(np.int64) | (b[2:-2].astype(np.int64)<<8) | (b[3:-1].astype(np.int64)<<16) | (b[4:].astype(np.int64)<<24))
rel = np.where(rel >= 1<<31, rel-(1<<32), rel)
site = np.arange(len(rel), dtype=np.int64) + va
dest = site + 5 + rel
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\remap\r1e_last18_calls.txt", "w")
for s, n in stubs.items():
    h = np.nonzero(((b[:-4]==0xE8)|(b[:-4]==0xE9)) & (dest == s - 1))[0]
    f = exe.function_of(s - 1); s = s - 1
    line = f"{n}: stub {s:#x} inside fn {hex(f[0]) if f else None}; byte matches of call/jmp to it: {len(h)} e.g. {[hex(va+x) for x in h[:4].tolist()]}"
    print(line); out.write(line + "\n")

