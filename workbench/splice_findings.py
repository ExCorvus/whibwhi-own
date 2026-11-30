import io
p = r"E:\whiwhi\FINDINGS.md"
w = r"C:\Users\<user>\AppData\Local\Temp\opencode\whiwhi-work"
t = io.open(p, encoding="utf-8", newline="").read()
assert "\r\n" not in t
a = t.index("## Current state (2026-11-28, game tests 22:52 / 22:54)")
b = t.index("## 2026-11-25 - the project restarts as its own shell")
new = io.open(w + r"\current_state_1129.md", encoding="utf-8").read().replace("\r\n", "\n")
entry = io.open(w + r"\findings_entry_118.md", encoding="utf-8").read().replace("\r\n", "\n")
t = t[:a] + new.rstrip("\n") + "\n\n" + t[b:]
if not t.endswith("\n"): t += "\n"
t += entry
io.open(p, "w", encoding="utf-8", newline="").write(t)
print("ok", len(t.splitlines()))
