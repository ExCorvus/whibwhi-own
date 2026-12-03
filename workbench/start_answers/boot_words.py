import re, sys, collections
p = r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe"
data = open(p, "rb").read()
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\start_answers\boot_words.txt", "w", encoding="utf-8")
words = [rb"skipToIIS", rb"IIS", rb"[Bb]oot[A-Za-z_]*", rb"[Ss]tartup[A-Za-z_\.]*", rb"[Ll]anding[A-Za-z_]*", rb"[Ii]ntro[A-Za-z_]*", rb"[Ll]egal[A-Za-z_]*", rb"[Ss]plash[A-Za-z_]*", rb"[Ff]rontend[A-Za-z_]*", rb"[Ff]ront[Ee]nd[A-Za-z_]*", rb"\.ysc", rb"\.sco", rb"script_rel", rb"main_persistent", rb"[Ee]ngagement[A-Za-z_]*", rb"[Pp]ress[A-Za-z_ ]*"]
strings = set(m.group(0) for m in re.finditer(rb"[\x20-\x7e]{4,120}", data))
for w in words:
    rx = re.compile(w)
    hit = sorted(s.decode("ascii") for s in strings if rx.search(s))
    out.write(f"\n== {w.decode()} : {len(hit)} different texts\n")
    for s in hit[:400]:
        out.write(s + "\n")
out.close()
print("strings", len(strings))
