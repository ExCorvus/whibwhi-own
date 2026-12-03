import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\XboxGames\GTA6.Xbox.v1.0.2.1\game_scarlett_master.exe")
start = exe.read(0x6780000, 0x14000)
out = open(r"C:\Users\<user>\AppData\Local\Temp\opencode\xuser_strings.txt", "w")
i = 0
while i < len(start):
    b = start[i]
    if 0x20 <= b < 0x7f:
        j = i
        while j < len(start) and 0x20 <= start[j] < 0x7f:
            j += 1
        if j - i >= 6:
            s = start[i:j].decode("ascii")
            if any(w in s for w in ("User", "user", "sign", "Sign", "XUser", "account", "Account", "guest", "Guest")):
                out.write(f"{0x6780000 + i:#x} {s}\n")
        i = j
    else:
        i += 1
out.close()
