import sys, re
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\exe_programs\s4_libraries.txt", "w")
name, va, vs, raw, rs = exe.section(".rdata")
rd = exe.data[raw:raw + rs]
name2, va2, vs2, raw2, rs2 = exe.section(".data")
dd = exe.data[raw2:raw2 + rs2]
words = ["Oodle", "zlib", "inflate ", "deflate ", "Havok", "PhysX", "mbed", "OpenSSL", "BoringSSL", "Lua", "Scaleform",
         "GFx", "ICU", "rapidjson", "flatbuffers", "protobuf", "libpng", "lz4", "LZ4", "zstd", "Opus", "opus", "vorbis",
         "Wwise", "AK::", "FMOD", "Bink", "Granny", "Euphoria", "NaturalMotion", "SpeedTree", "Simplygon", "Umbra",
         "Telemetry", "Superluminal", "Tracy", "EASTL", "absl", "fmt::", "spdlog", "Crashpad", "crashpad", "Sentry",
         "Breakpad", "avmplus", "AVM2", "Tamarin", "Coherent", "Gameface", "Noesis", "Ultralight", "V8", "Duktape",
         "QuickJS", "WebKit", "Mono", "wasm", "PlayFab", "Easy Anti", "EAC", "BattlEye", "Denuvo", "Arxan",
         "ActionScript", "flash.", "ExternalInterface", "Rage", "rage::", "RAGE", "sga", "SGA", "Sga", "grc", "Xbox",
         "XGameRuntime", "XAsync", "XTaskQueue", "HCHttp", "XCurl", "libcurl", "curl", "DirectStorage", "FidelityFX",
         "FSR", "ffx", "XeSS", "DLSS", "Bvh", "BVH", "Copyright", "copyright", "(c) ", "Version ", "version ",
         "assert", "Assert", ".cpp", ".h\0", "\\src\\", "x:\\", "X:\\", "d:\\", "D:\\", "e:\\", "E:\\", "c:\\", "C:\\",
         "profile", "Profile", "retail", "Retail", "master", "Master", "devkit", "Devkit", "dev kit", "Lockhart",
         "Anaconda", "Scarlett", "Series S", "Series X", "XboxOne", "Durango", "Orbis", "Prospero", "PS5", "Win64",
         "PC", "Steam", "Epic", "GDK", "benchmark", "Benchmark", "safe mode", "Safe Mode", "constrained",
         "suspend", "Suspend", "resume", "Resume", "ysc", "script", "Script", "#version", "main(", "fiber", "Fiber",
         "coroutine", "job", "Job", "worker", "Worker"]
for w in words:
    b = w.encode()
    for label, blob, base in ((".rdata", rd, va), (".data", dd, va2)):
        hits = [m.start() for m in re.finditer(re.escape(b), blob)]
        if not hits:
            continue
        ex = []
        for h in hits[:4]:
            s = h
            while s > 0 and 32 <= blob[s - 1] < 127 and h - s < 80:
                s -= 1
            e = h
            while e < len(blob) and 32 <= blob[e] < 127 and e - h < 80:
                e += 1
            ex.append(f"{base + s:#x} '{blob[s:e].decode('ascii', 'replace')}'")
        out.write(f"{w!r} in {label}: {len(hits)}  " + " | ".join(ex) + "\n")
out.close()
