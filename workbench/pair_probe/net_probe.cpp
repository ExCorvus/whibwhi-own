// Asks Windows' own runtime for the networking pair only (the one the weave still answers "no such interface"), and names each object by the
// type name Windows' library carries for its method table. No method is called. Local tool, not in the repository.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
struct P { const char* n; GUID a, b; };
static const P kPairs[] = {
 {"networking", {0x37e56907,0x2f10,0x41e8,{0xb7,0x2f,0x36,0xed,0xb1,0x85,0x33,0x1a}}, {0xbf2346b2,0x39af,0x4658,{0xb5,0xea,0x44,0x71,0x3c,0x7e,0x83,0xb3}}},
};
static void name(HMODULE m, void** vt) {
  __try { const unsigned char* col = (const unsigned char*)vt[-1]; unsigned td = *(const unsigned*)(col + 12);
          std::printf(" type %s", (const char*)m + td + 16); } __except (1) { std::printf(" (no type name)"); }
}
int main() {
  HMODULE m = LoadLibraryExA("C:\\Windows\\System32\\xgameruntime.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
  if (!m) return 1;
  auto init = (long(__stdcall*)(void*, void*))GetProcAddress(m, "InitializeApiImpl");
  auto q = (long(__stdcall*)(const GUID*, const GUID*, void**))GetProcAddress(m, "QueryApiImpl");
  std::printf("init 0x%08lx\n", init((void*)0x6336, (void*)0x2712));
  for (const P& p : kPairs) {
    void* o = nullptr; long hr = q(&p.a, &p.b, &o);
    std::printf("%s: 0x%08lx", p.n, (unsigned long)hr);
    if (o) {
      void** vt = *(void***)o;
      std::printf(" vtable rva 0x%llx", (unsigned long long)((char*)vt - (char*)m)); std::fflush(stdout);
      name(m, vt);
      ((unsigned long(__stdcall*)(void*))vt[2])(o);
    }
    std::printf("\n");
  }
  return 0;
}


