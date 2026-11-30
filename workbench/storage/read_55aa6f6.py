import sys
sys.path.insert(0, r"E:\whiwhi\measure")
from pe_image import Image
exe = Image(r"C:\whiwhi-alpha\game\game_scarlett_master.exe")
for ins in exe.instructions(0x55aa6a0, 0x55aa780):
    print(exe.text(ins))
