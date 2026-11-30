import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from dxil_bitcode import containers
data = open(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\XboxBvhBuilder.dll", "rb").read()
rows = []
for c in containers(data):
    m = c.module()
    r = m.function_records
    total = sum(r.values())
    st = c.stage_and_threads()
    names = sorted(n for n in m.declared)
    rows.append((total, c.size, r.get(34, 0), r.get(44, 0), r.get(20, 0), r.get(11, 0), st[3], names))
rows.sort()
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\builder_small.txt", "w")
out.write("records  size  calls stores loads branches threads  declared functions\n")
for t, size, calls, stores, loads, br, th, names in rows:
    out.write(f"{t:6d} {size:6d} {calls:5d} {stores:5d} {loads:5d} {br:5d}  {th}  {', '.join(names)}\n")
out.close()
for l in open(r"C:\Users\<user>\AppData\Local\Temp\opencode\builder_small.txt").read().splitlines()[:16]:
    print(l[:230])
print("...")
print("largest:", rows[-1][:6])
