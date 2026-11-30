// Wakes Windows' own runtime in one of several ways and asks it for the five parts it refuses inside the program's
// process (and two it gives there). Only QueryApiImpl; no method of any part is called. One way per process.
// Local tool, not in the repository. Nothing of the game.
//   start_probe simple            InitializeApiImpl(0x6336, 0x2712)
//   start_probe ex2 <flags hex>   InitializeApiImplEx2(0x633600002712, 0x65f400001edd, flags, null)
//   start_probe weave ...         the same, but the weave's xgameruntime.dll is loaded first and wakes the runtime
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
struct P { const char* n; GUID a, b; };
static const P kPairs[] = {
 {"base object       ", {0x073b7dcb,0x1fcf,0x4030,{0x94,0xbe,0xe3,0xc9,0xeb,0x62,0x34,0x28}}, {0x073b7dcb,0x1fcf,0x4030,{0x94,0xbe,0xe3,0xc9,0xeb,0x62,0x34,0x28}}},
 {"system            ", {0xe349bd1a,0xfc20,0x4e40,{0xb9,0x9c,0x41,0x78,0xcc,0x6b,0x40,0x9f}}, {0x1861cf2e,0xe18b,0x4834,{0xa9,0xf5,0xb4,0xa4,0xe6,0xef,0xb4,0xcf}}},
 {"title's interface ", {0x973a344e,0x24bf,0x4d0f,{0x84,0x57,0x56,0xc5,0x34,0x89,0x2b,0x29}}, {0x2549f142,0x6419,0x4a06,{0x97,0xb5,0x93,0x1a,0xab,0x7c,0x2f,0x34}}},
 {"PACKAGE           ", {0xaf406016,0xe850,0x4aa8,{0xa8,0x8d,0x2f,0x3d,0xcb,0x9d,0xac,0x7e}}, {0x0b9d556e,0xab70,0x43f4,{0xba,0xa0,0x99,0x99,0xac,0x4c,0xb0,0x40}}},
 {"DISPLAY MODE      ", {0x03f0fe74,0xfdd9,0x4e5c,{0xb6,0x30,0xf9,0x33,0x9c,0x47,0xac,0xc5}}, {0x35f07670,0x706e,0x4bfb,{0x94,0x76,0x09,0x07,0x98,0xc5,0xeb,0xf3}}},
 {"SPEECH            ", {0x3e241977,0x6237,0x41e9,{0x85,0x59,0x10,0x2c,0x2d,0x99,0x83,0xf1}}, {0xd722b373,0x8c4d,0x4692,{0x9e,0x51,0xd6,0xad,0x9b,0x37,0xaa,0x7d}}},
 {"PERMANENT STORAGE ", {0xf4faf4d4,0x2d04,0x4fce,{0xb3,0xe0,0x47,0x4a,0x71,0x3a,0x3e,0x84}}, {0x41a4e10c,0x5a7e,0x41d9,{0x8c,0x37,0x37,0xbd,0xe6,0x2a,0x07,0xd6}}},
 {"NETWORK           ", {0x37e56907,0x2f10,0x41e8,{0xb7,0x2f,0x36,0xed,0xb1,0x85,0x33,0x1a}}, {0xbf2346b2,0x39af,0x4658,{0xb5,0xea,0x44,0x71,0x3c,0x7e,0x83,0xb3}}},
};
int main(int argc, char** argv) {
  int at = 1;
  bool weave = false;
  if (argc > at && !std::strcmp(argv[at], "weave")) { weave = true; ++at; }
  const char* how = argc > at ? argv[at] : "simple";
  const unsigned long long flags = (argc > at + 1) ? std::strtoull(argv[at + 1], nullptr, 16) : 0;
  HMODULE starter = nullptr;
  if (weave) {
    starter = LoadLibraryExA("E:\\whiwhi\\weave\\build\\xgameruntime.dll", nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!starter) { std::printf("the weave's runtime library does not load (%lu)\n", GetLastError()); return 2; }
  }
  HMODULE m = LoadLibraryExA("C:\\Windows\\System32\\xgameruntime.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
  if (!m) { std::printf("Windows' runtime does not load\n"); return 1; }
  if (!starter) starter = m;
  long hr = 0;
  if (!std::strcmp(how, "simple")) {
    auto init = (long(__stdcall*)(void*, void*))GetProcAddress(starter, "InitializeApiImpl");
    hr = init ? init((void*)0x6336, (void*)0x2712) : -1;
    std::printf("%sstart: the simple one (0x6336, 0x2712) -> 0x%08lx\n", weave ? "the weave's library loaded first; " : "", (unsigned long)hr);
  } else {
    auto init = (long(__stdcall*)(void*, void*, void*, void*))GetProcAddress(starter, "InitializeApiImplEx2");
    hr = init ? init((void*)0x633600002712ull, (void*)0x65f400001eddull, (void*)flags, nullptr) : -1;
    std::printf("%sstart: the long one, flag word 0x%llx, no pointer -> 0x%08lx\n", weave ? "the weave's library loaded first; " : "", flags, (unsigned long)hr);
  }
  std::fflush(stdout);
  auto q = (long(__stdcall*)(const GUID*, const GUID*, void**))GetProcAddress(m, "QueryApiImpl");
  for (const P& p : kPairs) {
    void* o = nullptr;
    const long r = q(&p.a, &p.b, &o);
    std::printf("  %s 0x%08lx %s\n", p.n, (unsigned long)r, o ? "given" : "NOT given");
    if (o) { void** vt = *(void***)o; ((unsigned long(__stdcall*)(void*))vt[2])(o); }
  }
  std::fflush(stdout);
  return 0;
}
