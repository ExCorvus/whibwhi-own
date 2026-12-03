#include <d3dcompiler.h>
#include <cstdio>
#include <cstring>
#pragma comment(lib, "d3dcompiler.lib")
const char* src = R"(
struct V { float4 p : SV_Position; float4 t : TEXCOORD0; nointerpolation uint4 n : TEXCOORD1; };
[maxvertexcount(4)]
void main(triangle V v[3], inout TriangleStream<V> s) {
  V o;
  o = v[0]; s.Append(o);
  o = v[1]; s.Append(o);
  o.p = v[0].p + v[2].p - v[1].p; o.t = v[0].t + v[2].t - v[1].t; o.n = v[0].n; s.Append(o);
  o = v[2]; s.Append(o);
  s.RestartStrip();
}
)";
int main() {
  const char* profs[2] = {"gs_5_0", "gs_5_1"}; for (const char* prof : profs) {
    ID3DBlob *code = nullptr, *err = nullptr;
    HRESULT hr = D3DCompile(src, strlen(src), nullptr, nullptr, nullptr, "main", prof, 0, 0, &code, &err);
    if (FAILED(hr)) { printf("%s fail %s\n", prof, err ? (char*)err->GetBufferPointer() : ""); continue; }
    const unsigned char* b = (const unsigned char*)code->GetBufferPointer();
    unsigned n = *(unsigned*)(b + 28);
    printf("== %s: %u bytes, chunks:", prof, (unsigned)code->GetBufferSize());
    for (unsigned i = 0; i < n; ++i) { unsigned off = *(unsigned*)(b + 32 + 4*i); printf(" %.4s", b + off); }
    printf("\n");
    ID3DBlob* dis = nullptr;
    D3DDisassemble(b, code->GetBufferSize(), D3D_DISASM_ENABLE_INSTRUCTION_OFFSET, nullptr, &dis);
    const char* t = (const char*)dis->GetBufferPointer();
    const char* start = strstr(t, "gs_5");
    printf("%s\n", start ? start : t);
    // raw tokens of SHEX
    for (unsigned i = 0; i < n; ++i) { unsigned off = *(unsigned*)(b + 32 + 4*i); if (!memcmp(b+off, "ISGN", 4) || !memcmp(b+off, "OSG5", 4)) { unsigned len = *(unsigned*)(b+off+4); printf("%.4s:", b+off); for (unsigned k = 0; k < len; ++k) printf(" %02x", b[off+8+k]); printf("\n"); } if (!memcmp(b+off, "SHEX", 4)) { unsigned len = *(unsigned*)(b+off+4)/4; printf("tokens:"); for (unsigned k = 0; k < len; ++k) printf(" %08x", ((unsigned*)(b+off+8))[k]); printf("\n"); } }
  }
}



