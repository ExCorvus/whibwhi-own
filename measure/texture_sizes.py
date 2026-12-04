"""Asks a PC device how much memory textures like the program's need, the question the program asks the console's
device at device slot 25 (GetResourceAllocationInfo): the program's screen surfaces and textures with the public
usage bits they carry (render target, depth, unordered access) and without them. On Windows' own Direct3D 12 the
answer is the card's driver's own: what it adds for a render target or a depth target beside the picture itself
(FINDINGS 2026-12-04, "the textures' flag bits"). Nothing is created, drawn or dispatched; nothing of the game is
loaded or read.

    python measure/texture_sizes.py --windows
    python measure/texture_sizes.py "<the port's folder>"

The port's folder holds the graphics library the weave loads (d3d12_vk.dll and d3d12core.dll, as for
measure/device_caps.py). Needs the PC's graphics card. The answers belong to the PC and its driver, so this prints
them instead of checking FINDINGS; run_all.py and the game test do not run it.
"""
import ctypes
import os
import sys
import uuid
from ctypes import POINTER, byref, c_int, c_long, c_uint, c_void_p, wintypes

WINDOWS = len(sys.argv) == 2 and sys.argv[1] == "--windows"
if len(sys.argv) != 2 or not (WINDOWS or os.path.isfile(os.path.join(sys.argv[1], "d3d12_vk.dll"))):
    print(__doc__)
    sys.exit(2)

kernel = ctypes.WinDLL("kernel32", use_last_error=True)
kernel.SetDllDirectoryW.argtypes = [wintypes.LPCWSTR]
if WINDOWS:
    loader = ctypes.WinDLL(os.path.join(os.environ["SystemRoot"], "System32", "d3d12.dll"))
else:
    port = os.path.abspath(sys.argv[1])
    os.environ["VKD3D_CONFIG"] = "no_default_heap_robustness,fault"
    os.environ["VKD3D_SHADER_CACHE_PATH"] = "0"
    kernel.SetDllDirectoryW(port)
    os.add_dll_directory(port)
    loader = ctypes.WinDLL(os.path.join(port, "d3d12_vk.dll"))


class GUID(ctypes.Structure):
    _fields_ = [("a", ctypes.c_uint32), ("b", ctypes.c_uint16), ("c", ctypes.c_uint16), ("d", ctypes.c_ubyte * 8)]


def guid(text):
    u = uuid.UUID(text)
    g = GUID(u.fields[0], u.fields[1], u.fields[2])
    for i, byte in enumerate(u.bytes[8:]):
        g.d[i] = byte
    return g


class Desc(ctypes.Structure):  # D3D12_RESOURCE_DESC
    _fields_ = [("dimension", c_int), ("alignment", ctypes.c_uint64), ("width", ctypes.c_uint64),
                ("height", c_uint), ("depth", ctypes.c_uint16), ("mips", ctypes.c_uint16), ("format", c_int),
                ("samples", c_uint), ("quality", c_uint), ("layout", c_int), ("flags", c_int)]


class Info(ctypes.Structure):  # D3D12_RESOURCE_ALLOCATION_INFO
    _fields_ = [("size", ctypes.c_uint64), ("alignment", ctypes.c_uint64)]


create = loader.D3D12CreateDevice
create.restype = c_long
create.argtypes = [c_void_p, c_int, POINTER(GUID), POINTER(c_void_p)]
device = c_void_p()
hr = create(None, 0xC100, byref(guid("189819f1-1db6-4b57-be54-1821339b85f7")), byref(device))
print(f"{'Windows' + chr(39) + ' own Direct3D 12' if WINDOWS else 'the port' + chr(39) + 's graphics library'}: "
      f"the device {hr & 0xFFFFFFFF:#010x}")
if hr < 0 or not device.value:
    sys.exit(1)
methods = ctypes.cast(device, POINTER(POINTER(c_void_p)))[0]
# GetResourceAllocationInfo (slot 25) returns a structure: the place for it is the first argument after the device.
allocation = ctypes.WINFUNCTYPE(c_void_p, c_void_p, POINTER(Info), c_uint, c_uint, POINTER(Desc))(methods[25])
release = ctypes.WINFUNCTYPE(c_uint, c_void_p)(methods[2])

USE = {0: "-", 1: "RT", 2: "DS", 4: "UAV", 5: "RT+UAV", 6: "DS+UAV"}
asks = [
    # (what, width, height, format, public usage bits)
    ("the 4K screen surface (R8G8B8A8_UNORM)", 3840, 2160, 28, 5),
    ("the 4K screen surface (R8G8B8A8_UNORM)", 3840, 2160, 28, 1),
    ("the 4K screen surface (R8G8B8A8_UNORM)", 3840, 2160, 28, 4),
    ("the 4K screen surface (R8G8B8A8_UNORM)", 3840, 2160, 28, 0),
    ("the 1080p screen surface (R8G8B8A8_UNORM)", 1920, 1080, 28, 5),
    ("the 1080p screen surface (R8G8B8A8_UNORM)", 1920, 1080, 28, 0),
    ("a 4K render target (R16G16B16A16_FLOAT)", 3840, 2160, 10, 1),
    ("a 4K render target (R16G16B16A16_FLOAT)", 3840, 2160, 10, 0),
    ("a 4K depth target (D32_FLOAT)", 3840, 2160, 40, 2),
    ("a 4K depth target (R32_TYPELESS)", 3840, 2160, 39, 0),
    ("a block-compressed texture (BC7_UNORM)", 2048, 2048, 98, 0),
]
for what, w, h, fmt, use in asks:
    d = Desc(3, 0, w, h, 1, 1, fmt, 1, 0, 0, use)
    info = Info()
    allocation(device, byref(info), 0, 1, byref(d))
    plain = w * h * (8 if fmt == 10 else 4)
    print(f"{what:44} {USE[use]:7} {info.size:>12,} bytes, alignment {info.alignment:#x}"
          f"  (the picture alone in rows: {plain:,})" if fmt != 98 else
          f"{what:44} {USE[use]:7} {info.size:>12,} bytes, alignment {info.alignment:#x}")
release(device)
