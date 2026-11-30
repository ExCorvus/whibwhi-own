import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\whiwhi-alpha\game\game_scarlett_master.exe")
for start, end in [(0x4ffd8c0, 0x4ffd920), (0x4da2350, 0x4da23b0)]:
    print(f"== {start:#x}..{end:#x}")
    for ins in exe.instructions(start, end):
        print(exe.text(ins))
