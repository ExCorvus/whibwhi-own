"""Makes the PC device the way the port's weave makes it and asks it what the console's device creation block can
switch on (FINDINGS 2026-12-04, "the device's creation block, tested"): the highest feature level and shader model,
ray tracing, mesh and amplification shaders, and each condition of feature level 12_2 as the graphics library counts
it; and the step between two places of each heap type the program asks for at its start, 0 to 4 (FINDINGS 2026-12-04,
"the step of a heap of type 4"). Nothing is drawn or dispatched; nothing of the game is loaded or read.

    python measure/device_caps.py "<the port's folder>"
    python measure/device_caps.py --windows

The port's folder holds the graphics library the weave loads: d3d12_vk.dll (the fork's d3d12.dll, renamed) and
d3d12core.dll (docs/BUILD-AND-RUN.md). With --windows the same questions go to Windows' own Direct3D 12 and the
card's own D3D12 driver instead, for comparison (FINDINGS 2026-12-04, "why the port's device says 12_1"); the port's
folder is then not named at all, so the weave's stand-in amdxc64.dll cannot be loaded. Needs the PC's graphics card.
This is not a check of FINDINGS with "same" lines: it prints the device's answers, which belong to the PC and its
driver, and it reads no file of the game, so run_all.py and the game test do not run it.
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
kernel.GetModuleHandleW.argtypes = [wintypes.LPCWSTR]
kernel.GetModuleHandleW.restype = c_void_p
kernel.GetModuleFileNameW.argtypes = [c_void_p, wintypes.LPWSTR, wintypes.DWORD]
if WINDOWS:
    PORT = None
    loader = ctypes.WinDLL(os.path.join(os.environ["SystemRoot"], "System32", "d3d12.dll"))
else:
    PORT = os.path.abspath(sys.argv[1])
    # As the weave sets them (weave/d3d12_xs.cpp); the pipeline cache turned off, so nothing is written anywhere.
    os.environ["VKD3D_CONFIG"] = "no_default_heap_robustness,fault"
    os.environ["VKD3D_SHADER_CACHE_PATH"] = "0"
    # d3d12_vk.dll opens d3d12core.dll by name: the port's folder is searched before the system folder.
    kernel.SetDllDirectoryW(PORT)
    os.add_dll_directory(PORT)
    loader = ctypes.WinDLL(os.path.join(PORT, "d3d12_vk.dll"))


class GUID(ctypes.Structure):
    _fields_ = [("a", ctypes.c_uint32), ("b", ctypes.c_uint16), ("c", ctypes.c_uint16), ("d", ctypes.c_ubyte * 8)]


def guid(text):
    u = uuid.UUID(text)
    g = GUID(u.fields[0], u.fields[1], u.fields[2])
    for i, byte in enumerate(u.bytes[8:]):
        g.d[i] = byte
    return g


def loaded_from(name):
    handle = kernel.GetModuleHandleW(name)
    if not handle:
        return None
    path = ctypes.create_unicode_buffer(520)
    kernel.GetModuleFileNameW(handle, path, 520)
    return path.value


create = loader.D3D12CreateDevice
create.restype = c_long
create.argtypes = [c_void_p, c_int, POINTER(GUID), POINTER(c_void_p)]
device = c_void_p()
hr = create(None, 0xC100, byref(guid("189819f1-1db6-4b57-be54-1821339b85f7")), byref(device))  # 12_1, as the weave
print(f"{'Windows' + chr(39) + ' own Direct3D 12' if WINDOWS else 'the port' + chr(39) + 's graphics library'}: the device, "
      f"asked at feature level 12_1 as the weave asks: {hr & 0xFFFFFFFF:#010x}{'' if device.value else ' (no device)'}")
core = loaded_from("d3d12core.dll")
if WINDOWS:
    print(f"d3d12core.dll: {core}; the card's D3D12 driver: {loaded_from('amdxc64.dll')}")
else:
    ours = bool(core) and os.path.dirname(core).lower() == PORT.lower()
    print(f"d3d12core.dll: {core} ({'the port' + chr(39) + 's' if ours else 'NOT the port' + chr(39) + 's'})")
if hr < 0 or not device.value:
    sys.exit(1)

methods = ctypes.cast(device, POINTER(POINTER(c_void_p)))[0]
check = ctypes.WINFUNCTYPE(c_long, c_void_p, c_int, c_void_p, c_uint)(methods[13])  # CheckFeatureSupport
release = ctypes.WINFUNCTYPE(c_uint, c_void_p)(methods[2])


def ask(feature, data):
    return check(device, feature, byref(data), ctypes.sizeof(data)) & 0xFFFFFFFF


def fields(*names):
    return [(name, c_int) for name in names]


class FeatureLevels(ctypes.Structure):
    _fields_ = [("count", c_uint), ("levels", POINTER(c_int)), ("highest", c_int)]


class ShaderModel(ctypes.Structure):
    _fields_ = fields("highest")


class Options(ctypes.Structure):  # D3D12_FEATURE_D3D12_OPTIONS (0)
    _fields_ = fields("double_ops", "logic_op", "min_precision", "tiled_tier", "binding_tier", "ps_stencil_ref",
                      "typed_uav_more", "rovs", "conservative_tier", "va_bits", "swizzle64k", "cross_node",
                      "cross_adapter", "vp_rt_index_without_gs", "heap_tier")


class Options1(ctypes.Structure):  # (8)
    _fields_ = fields("wave_ops", "lanes_min", "lanes_max", "lanes_total", "expanded_compute", "int64_ops")


class Options2(ctypes.Structure):  # (18)
    _fields_ = fields("depth_bounds", "sample_positions_tier")


class Options3(ctypes.Structure):  # (21)
    _fields_ = fields("copy_queue_timestamps", "casting_fully_typed", "write_buffer_immediate", "view_instancing_tier",
                      "barycentrics")


class Options5(ctypes.Structure):  # (27)
    _fields_ = fields("srv_only_tiled_tier3", "render_passes_tier", "raytracing_tier")


class Options6(ctypes.Structure):  # (30)
    _fields_ = fields("more_shading_rates", "per_primitive_rate_vp", "shading_rate_tier", "rate_tile", "background")


class Options7(ctypes.Structure):  # (32)
    _fields_ = fields("mesh_tier", "sampler_feedback_tier")


wanted = (c_int * 5)(0xB000, 0xB100, 0xC000, 0xC100, 0xC200)
levels = FeatureLevels(5, wanted, 0)
ask(2, levels)
level_names = {0xB000: "11_0", 0xB100: "11_1", 0xC000: "12_0", 0xC100: "12_1", 0xC200: "12_2"}
print(f"highest feature level: {level_names.get(levels.highest, hex(levels.highest))} "
      "(geometry and tessellation shaders belong to every level from 11_0)")

model = ShaderModel()
for top in (0x69, 0x68, 0x67, 0x66, 0x65):
    model.highest = top
    if ask(7, model) == 0:
        break
print(f"highest shader model: {model.highest >> 4}.{model.highest & 0xF}")

o, o1, o2, o3, o5, o6, o7 = Options(), Options1(), Options2(), Options3(), Options5(), Options6(), Options7()
for feature, data in ((0, o), (8, o1), (18, o2), (21, o3), (27, o5), (30, o6), (32, o7)):
    ask(feature, data)
print(f"ray tracing tier: {o5.raytracing_tier} (10 is 1.0, 11 is 1.1)")
print(f"mesh and amplification shader tier: {o7.mesh_tier} (10 is tier 1)")

# The conditions for 12_2 as the port's graphics library counts them (libs/vkd3d/device.c,
# d3d12_device_caps_init_feature_level); asked of Windows' own runtime too, for comparison.
conditions = [
    ("shader model 6.5", model.highest >= 0x65),
    ("viewport and render-target index from any stage without GS emulation", o.vp_rt_index_without_gs),
    ("wave operations", o1.wave_ops),
    ("64-bit integer operations", o1.int64_ops),
    ("depth bounds test", o2.depth_bounds),
    ("copy queue timestamps", o3.copy_queue_timestamps),
    ("casting fully typed formats", o3.casting_fully_typed),
    (f"resource binding tier 3 (given {o.binding_tier})", o.binding_tier >= 3),
    (f"conservative rasterization tier 3 (given {o.conservative_tier})", o.conservative_tier >= 3),
    (f"tiled resources tier 3 (given {o.tiled_tier})", o.tiled_tier >= 3),
    ("ray tracing 1.1", o5.raytracing_tier >= 11),
    (f"variable shading rate tier 2 (given {o6.shading_rate_tier})", o6.shading_rate_tier >= 2),
    ("mesh shader tier 1", o7.mesh_tier >= 10),
    (f"sampler feedback tier 0.9 (given {o7.sampler_feedback_tier / 100:.1f})", o7.sampler_feedback_tier >= 90),
]
for name, given in conditions:
    print(f"  12_2 needs {name}: {'given' if given else 'NOT GIVEN'}")

# The program asks the step between two places of a heap (device slot 15, GetDescriptorHandleIncrementSize) for the
# heap types 0 to 4 in a row at its start. The public heap types end at 3 (3 is the depth-stencil views' heap).
step = ctypes.WINFUNCTYPE(c_uint, c_void_p, c_int)(methods[15])
for heap_type in range(5):
    print(f"the step between two places of a heap of type {heap_type}: {step(device, heap_type)} bytes")
release(device)
