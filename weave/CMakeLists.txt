cmake_minimum_required(VERSION 3.16)
project(whiwhi_weave LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The weave's libraries carry their own C++ runtime inside (ExCorvus, 2026-11-29: "our libraries. our runtime").
# The installation ships the Microsoft C++ runtime it was made with (14.29) beside its executable, and Windows
# gives that copy to everything in the process that asks for the shared one. The weave is built with a newer
# compiler; leaning on the installation's copy made a lock in the graphics library read address 0 (FINDINGS
# 2026-11-26). So nothing of the weave asks for the shared runtime, and the installation's copy stays the program's.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Per-thread storage block the loader lends to a loaded image, living in the EXE's own thread-local section
# (index 0 - the same slot the console gives the game, so the game's hardcoded slot-0 reads and its
# index-variable reads hit the same block).
add_library(whiwhi_seat STATIC tls_seat.cpp)
target_compile_definitions(whiwhi_seat PUBLIC WHIWHI_THREAD_BLOCK_STATIC)
target_include_directories(whiwhi_seat PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# The console's memory library, answered on a PC. An image imports it by this file name.
add_library(xmem SHARED xmem.cpp xmem_start.cpp fault_report.cpp own_process.cpp console.cpp host_libraries.cpp)
target_compile_definitions(xmem PRIVATE WHIWHI_XMEM_BUILD)
target_link_libraries(xmem PRIVATE onecore)

# The console's graphics library: the three imported entry points answered on a PC (a wrapped real D3D12
# device behind D3D12XboxCreateDevice).
add_library(d3d12_xs SHARED d3d12_xs.cpp inflate.cpp shader_container.cpp shader_program.cpp shader_walk.cpp
                            shader_dxbc.cpp)
target_compile_definitions(d3d12_xs PRIVATE WHIWHI_D3D12_XS_BUILD)
target_link_libraries(d3d12_xs PRIVATE onecore)
# The weave's stand-in under the name of AMD's Direct3D 12 driver library: it hands what AMD's Direct3D FSR asks of
# that library to the driver's own FSR 4 library, writing nothing down (amd_driver_standin.cpp). In the port only
# together with AMD's Direct3D FSR.
add_library(amd_driver_standin SHARED amd_driver_standin.cpp)
set_target_properties(amd_driver_standin PROPERTIES OUTPUT_NAME amdxc64)

# The console's texture-computer library and ray-tracing builder library, as honest skeletons.
add_library(xg_xs SHARED xg_xs.cpp)
target_compile_definitions(xg_xs PRIVATE WHIWHI_XG_XS_BUILD)
target_link_libraries(xg_xs PRIVATE onecore)


# The console's audio libraries, provided as skeletons: every imported name exists, every one of them answers
# "not provided" (a negative HRESULT, a 0 count, a null address) and says so once on stderr. No device is faked.
add_library(AcpHal SHARED acp_hal.cpp acp_chip.cpp)
target_compile_definitions(AcpHal PRIVATE WHIWHI_ACP_HAL_BUILD)
target_link_libraries(AcpHal PRIVATE onecore)
# The sound chip decodes XMA2 through FFmpeg, built separately by scripts/setup_ffmpeg.ps1 and loaded at run time.
# Only FFmpeg's headers are needed here; without them AcpHalCreate answers not implemented.
set(WHIWHI_FFMPEG_INCLUDE "$ENV{LOCALAPPDATA}/whiwhi/ffmpeg-build/install/include" CACHE PATH
    "FFmpeg headers from scripts/setup_ffmpeg.ps1")
if(EXISTS "${WHIWHI_FFMPEG_INCLUDE}/libavcodec/avcodec.h")
    target_include_directories(AcpHal PRIVATE "${WHIWHI_FFMPEG_INCLUDE}")
    target_compile_definitions(AcpHal PRIVATE WHIWHI_HAVE_FFMPEG=1)
    message(STATUS "AcpHal: FFmpeg headers from ${WHIWHI_FFMPEG_INCLUDE}")
else()
    target_compile_definitions(AcpHal PRIVATE WHIWHI_HAVE_FFMPEG=0)
    message(STATUS "AcpHal: no FFmpeg headers - no sound chip (scripts/setup_ffmpeg.ps1)")
endif()

add_library(xapu SHARED xapu.cpp)
target_compile_definitions(xapu PRIVATE WHIWHI_XAPU_BUILD)
target_link_libraries(xapu PRIVATE onecore)

# The console's audio DSP library: five entry points. A skeleton: each one logs its name and arguments once and
# answers failure, until the weave has a PC path for the APU's command channel.
add_library(chad SHARED chad.cpp)
target_compile_definitions(chad PRIVATE WHIWHI_CHAD_BUILD)

# The console's storage library: the one imported entry point (DStorageGetFactory) answered on a PC, forwarded
# to the PC's dstorage.dll when that library is installed.
add_library(xcrdapi SHARED xcrdapi.cpp inflate.cpp)
target_compile_definitions(xcrdapi PRIVATE WHIWHI_XCRDAPI_BUILD)
target_link_libraries(xcrdapi PRIVATE onecore)

# The Xbox Game Runtime: the game LoadLibrary's it and resolves Initialize/Query/Uninitialize ApiImpl.
add_library(xgameruntime SHARED xgameruntime.cpp)
target_compile_definitions(xgameruntime PRIVATE WHIWHI_XGAMERUNTIME_BUILD)
target_link_libraries(xgameruntime PRIVATE onecore)

# Weave core: image mapper, import table reader, image loader, host-library resolver, console imports, and the shader
# container readers the graphics library uses.
add_library(whiwhi_weave STATIC console.cpp fault_report.cpp host_libraries.cpp image.cpp imports.cpp loader.cpp
                               shader_container.cpp shader_dxbc.cpp shader_names.cpp shader_program.cpp shader_walk.cpp
                               inflate.cpp)
target_include_directories(whiwhi_weave PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(whiwhi_weave PUBLIC whiwhi_seat)

add_executable(list_imports tools/list_imports.cpp)
target_link_libraries(list_imports PRIVATE whiwhi_weave)

add_executable(describe_image tools/describe_image.cpp)
target_link_libraries(describe_image PRIVATE whiwhi_weave)

add_executable(connect_imports tools/connect_imports.cpp)
target_link_libraries(connect_imports PRIVATE whiwhi_weave)
add_dependencies(connect_imports xmem d3d12_xs AcpHal xapu chad xcrdapi xg_xs xgameruntime)

add_executable(boot_image tools/boot_image.cpp tools/boot_image.manifest)
target_link_libraries(boot_image PRIVATE whiwhi_weave)
add_dependencies(boot_image xmem d3d12_xs AcpHal xapu chad xcrdapi xg_xs xgameruntime)

enable_testing()


add_executable(test_image tests/test_image.cpp)
target_link_libraries(test_image PRIVATE whiwhi_weave)
add_test(NAME image COMMAND test_image)

add_executable(test_imports tests/test_imports.cpp)
target_link_libraries(test_imports PRIVATE whiwhi_weave)
add_test(NAME imports COMMAND test_imports)

add_executable(test_loader tests/test_loader.cpp)
target_link_libraries(test_loader PRIVATE whiwhi_weave)
add_test(NAME loader COMMAND test_loader)

add_executable(test_thread_storage tests/test_thread_storage.cpp)
target_link_libraries(test_thread_storage PRIVATE whiwhi_weave)
add_test(NAME thread_storage COMMAND test_thread_storage)

add_executable(test_console tests/test_console.cpp)
target_link_libraries(test_console PRIVATE whiwhi_weave)
add_dependencies(test_console xmem)
add_test(NAME console COMMAND test_console)

add_executable(test_xmem tests/test_xmem.cpp)
target_include_directories(test_xmem PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(test_xmem PRIVATE xmem)
add_test(NAME xmem COMMAND test_xmem)

add_executable(test_d3d12_xs tests/test_d3d12_xs.cpp)
add_dependencies(test_d3d12_xs d3d12_xs)
add_test(NAME d3d12_xs COMMAND test_d3d12_xs)

add_executable(test_shader_container tests/test_shader_container.cpp)
target_link_libraries(test_shader_container PRIVATE whiwhi_weave)
add_test(NAME shader_container COMMAND test_shader_container)

# The writer for a DXBC container holding a shader-model-5.1 program; the system disassembler checks it.
add_executable(test_shader_dxbc tests/test_shader_dxbc.cpp)
target_link_libraries(test_shader_dxbc PRIVATE whiwhi_weave)
add_test(NAME shader_dxbc COMMAND test_shader_dxbc)

add_executable(test_shader_walk tests/test_shader_walk.cpp)
target_link_libraries(test_shader_walk PRIVATE whiwhi_weave)
add_test(NAME shader_walk COMMAND test_shader_walk)

# The public names of the instructions the walk reads, and the groups a translator works through.
add_executable(test_shader_names tests/test_shader_names.cpp)
target_link_libraries(test_shader_names PRIVATE whiwhi_weave)
add_test(NAME shader_names COMMAND test_shader_names)

# The packed program inside a shader container, found and unpacked in memory (hand-built containers).
add_executable(test_shader_program tests/test_shader_program.cpp)
target_link_libraries(test_shader_program PRIVATE whiwhi_weave)
add_test(NAME shader_program COMMAND test_shader_program)



# The audio libraries: the built DLLs beside this test must carry every imported name and answer not-provided.
add_executable(test_acpxapu tests/test_acpxapu.cpp)
add_dependencies(test_acpxapu AcpHal xapu)
add_test(NAME acpxapu COMMAND test_acpxapu)

add_executable(test_chad tests/test_chad.cpp)
target_include_directories(test_chad PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
add_dependencies(test_chad chad)
add_test(NAME chad COMMAND test_chad $<TARGET_FILE:chad>)

add_executable(test_xcrdapi tests/test_xcrdapi.cpp)
add_dependencies(test_xcrdapi xcrdapi)
add_test(NAME xcrdapi COMMAND test_xcrdapi)

# The zlib decoder the storage library uses, tested on its own.
add_executable(test_inflate tests/test_inflate.cpp inflate.cpp)
target_include_directories(test_inflate PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
add_test(NAME inflate COMMAND test_inflate)

add_executable(test_gfx_stubs tests/test_gfx_stubs.cpp)
add_dependencies(test_gfx_stubs xg_xs xmem xgameruntime)
add_test(NAME gfx_stubs COMMAND test_gfx_stubs)

# The texture layout library: layout numbers worked out by hand, and copies in and out of made-up memory.
add_executable(test_xg tests/test_xg.cpp)
add_dependencies(test_xg xg_xs)
add_test(NAME xg COMMAND test_xg)
add_executable(test_amd_driver_standin tests/test_amd_driver_standin.cpp)
add_dependencies(test_amd_driver_standin amd_driver_standin)
add_test(NAME amd_driver_standin COMMAND test_amd_driver_standin)
