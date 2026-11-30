"""Windows' own runtime, read as a file: which of its implementation classes answers each pair the program asks for.
Read only; nothing is loaded or called."""
import sys, struct, uuid
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image

DLL = r"C:\Windows\System32\xgameruntime.dll"
w = Image(DLL)
base = w.image_base
pairs = {
 1: ("8836fe87-edb9-4fe3-8dad-05f0d2cd5b40", "8836fe87-edb9-4fe3-8dad-05f0d2cd5b40"),
 2: ("073b7dcb-1fcf-4030-94be-e3c9eb623428", "073b7dcb-1fcf-4030-94be-e3c9eb623428"),
 3: ("01acd177-91f9-4763-a38e-ccbb55ce32e0", "01acd177-91f9-4763-a38e-ccbb55ce32e0"),
 4: ("03f0fe74-fdd9-4e5c-b630-f9339c47acc5", "35f07670-706e-4bfb-9476-090798c5ebf3"),
 5: ("3e241977-6237-41e9-8559-102c2d9983f1", "d722b373-8c4d-4692-9e51-d6ad9b37aa7d"),
 6: ("e349bd1a-fc20-4e40-b99c-4178cc6b409f", "1861cf2e-e18b-4834-a9f5-b4a4e6efb4cf"),
 7: ("973a344e-24bf-4d0f-8457-56c534892b29", "2549f142-6419-4a06-97b5-931aab7c2f34"),
 8: ("0dd112ac-7c24-448c-b92b-3960fb5bd30c", "b09d803c-2414-4a05-82c6-66dfdc9e9a44"),
 9: ("01acd177-91f9-4763-a38e-ccbb55ce32e0", "cef4fac0-7676-4a94-a119-4c43f9eb5b74"),
 10: ("a4f1aee2-4bf1-4485-b008-a7c26d52ac27", "22e672d7-b4e3-406c-bd50-8f0d25236f9e"),
 11: ("b884675d-b738-4a9c-815d-9a9a1e0c6c9b", "b884675d-b738-4a9c-815d-9a9a1e0c6c9b"),
 12: ("1b339674-328d-4283-a200-3171f18d3639", "1b339674-328d-4283-a200-3171f18d3639"),
 13: ("704c3f58-e629-4cc2-b197-30511b996fe2", "1bfff3af-f14a-40a3-8e35-9ada906593f9"),
 14: ("dfcd4649-4ff8-4043-ba07-35d607df98b0", "eaf669df-5542-4590-99a3-8dc061f837cc"),
 15: ("af406016-e850-4aa8-a88d-2f3dcb9dac7e", "0b9d556e-ab70-43f4-baa0-9999ac4cb040"),
 16: ("f4faf4d4-2d04-4fce-b3e0-474a713a3e84", "41a4e10c-5a7e-41d9-8c37-37bde62a07d6"),
 17: ("37e56907-2f10-41e8-b72f-36edb185331a", "bf2346b2-39af-4658-b5ea-44713c7e83b3"),
 18: ("0dd112ac-7c24-448c-b92b-3960fb5bd30c", "2d42fea5-e71d-4b76-97cd-c50afbb3ae5d"),
 19: ("bbfbdcc7-bfe7-409b-a5ca-edf054960b4d", "bbfbdcc7-bfe7-409b-a5ca-edf054960b4d"),
}

def file_to_rva(off):
    for name, va, vsize, raw, rawsize in w.sections:
        if raw <= off < raw + rawsize:
            return va + off - raw
    return None

# RTTI: type descriptor name -> rva of the descriptor; complete object locator -> descriptor; vtable[-1] -> COL
d = w.data
names = {}
import re
for m in re.finditer(rb"\.\?AU(S[A-Za-z]+Impl)@@\0", d):
    td = file_to_rva(m.start()) - 0x10  # name follows vftable ptr + spare
    names[td] = m.group(1).decode()
cols = {}
rd = w.section(".rdata")
for off in range(rd[3], rd[3] + rd[4] - 24, 4):
    sig, offset, cd, tdr = struct.unpack_from("<IIII", d, off)
    if sig == 1 and tdr in names:
        cols[file_to_rva(off)] = (names[tdr], offset)
vtables = {}
for off in range(rd[3], rd[3] + rd[4] - 8, 8):
    v = struct.unpack_from("<Q", d, off)[0] - base
    if v in cols:
        vtables[file_to_rva(off) + 8] = cols[v]
print("impl classes with vtables:", len(set(n for n, o in vtables.values())))

def guid_rvas(g):
    b = uuid.UUID(g).bytes_le
    out, i = [], d.find(b)
    while i >= 0:
        out.append(file_to_rva(i)); i = d.find(b, i + 1)
    return out

vt_by_rva = vtables
for n, (prov, iid) in pairs.items():
    pr, ir = guid_rvas(prov), guid_rvas(iid)
    found = set()
    for g in set(pr + ir):
        for site, fn, ins in w.rip_references(g):
            f = w.function_of(site)
            for x in w.instructions(*f):
                t = w.rip_target(x)
                if t in vt_by_rva:
                    found.add(vt_by_rva[t][0])
    print(f"pair {n:2}: provider at {[hex(x) for x in pr]} iid at {[hex(x) for x in ir]} -> {sorted(found)}")
