// Asks Windows' own runtime for its networking object and asks it two questions about THIS PC:
// "what is my connection" (method place +0x78) and "which local port" (+0x18). Nothing else is called.
// Local tool, not in the repository. Stays alive a few seconds so that a watcher can see connections, if any.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstring>
static const GUID kProvider = {0x37e56907,0x2f10,0x41e8,{0xb7,0x2f,0x36,0xed,0xb1,0x85,0x33,0x1a}};
static const GUID kInterface = {0xbf2346b2,0x39af,0x4658,{0xb5,0xea,0x44,0x71,0x3c,0x7e,0x83,0xb3}};
static long ask_hint(void* o, unsigned char* room) {
  __try { void** vt = *(void***)o; return ((long(__stdcall*)(void*, void*))vt[0x78 / 8])(o, room); }
  __except (1) { return (long)0xE0000001; }
}
static long ask_port(void* o, unsigned short* port) {
  __try { void** vt = *(void***)o; return ((long(__stdcall*)(void*, void*))vt[0x18 / 8])(o, port); }
  __except (1) { return (long)0xE0000001; }
}
int main() {
  HMODULE m = LoadLibraryExA("C:\\Windows\\System32\\xgameruntime.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
  if (!m) { std::printf("no runtime library\n"); return 1; }
  auto init = (long(__stdcall*)(void*, void*))GetProcAddress(m, "InitializeApiImpl");
  auto q = (long(__stdcall*)(const GUID*, const GUID*, void**))GetProcAddress(m, "QueryApiImpl");
  std::printf("pid %lu\ninit 0x%08lx\n", GetCurrentProcessId(), (unsigned long)init((void*)0x6336, (void*)0x2712));
  void* o = nullptr; long hr = q(&kProvider, &kInterface, &o);
  std::printf("networking object: 0x%08lx %s\n", (unsigned long)hr, o ? "given" : "not given"); std::fflush(stdout);
  if (!o) return 2;
  unsigned char room[64]; std::memset(room, 0xCC, sizeof(room));
  hr = ask_hint(o, room);
  std::printf("what is my connection (+0x78): 0x%08lx\n  bytes:", (unsigned long)hr);
  for (int i = 0; i < 32; ++i) std::printf(" %02x", room[i]);
  unsigned level, cost, kind; std::memcpy(&level, room, 4); std::memcpy(&cost, room + 4, 4); std::memcpy(&kind, room + 8, 4);
  std::printf("\n  first number %u, second %u, third %u, bytes at +0xc..+0xf: %u %u %u %u\n", level, cost, kind, room[12], room[13], room[14], room[15]);
  std::fflush(stdout);
  unsigned short port = 0xCCCC; hr = ask_port(o, &port);
  std::printf("which local port (+0x18): 0x%08lx, port %u\n", (unsigned long)hr, (unsigned)port); std::fflush(stdout);
  Sleep(4000);
  void** vt = *(void***)o; ((unsigned long(__stdcall*)(void*))vt[2])(o);
  std::printf("done\n");
  return 0;
}
