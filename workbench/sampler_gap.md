# The sampler gap - read in the weave's own code (2026-11-28 ~00:25, read only)
- Refusal "a sampler taken from a table at a place computed at run time": weave/shader_pc.cpp scalar_load (~line 1809).
  The program's shader loads one sampler (4 words) from a sampler-heap entry of its module layout (kind 6) with the
  offset in a register (not null) = the entry chosen by a number at run time.
- The translator's model: a sampler at a fixed place only (immediate offset / 16 -> fixed PC sampler register,
  pc_space = heap->fixed_index). Anything else is refused. That model is the weave's own, not the program's.
- ExCorvus (11-28): the failing ones "go into the shell part"; root cause is on the weave side, not in game logic; rules hold.
- Windows twin to measure (not built): D3D12 shader model 6.6 dynamic sampler heap indexing (SamplerDescriptorHeap[i]);
  vkd3d supports it. Not yet measured: where the register's number comes from, and whether vkd3d's answer keeps the
  console shape (way back).
- Run 00:21 (pipeline flow measurement) pending.

## 2026-11-28 ~00:40: what ExCorvus's driver offers for shaders in their own form (vulkaninfo, read only)
- RX 9070 XT: Vulkan 1.4.359, AMD proprietary driver 26.11.2 (LLPC). Full listing: Temp\opencode\vulkaninfo_full.txt.
- On the 9070 XT: VK_KHR_pipeline_binary, VK_EXT_shader_object (binary code form), VK_EXT_shader_module_identifier,
  VK_AMD_shader_info, VK_KHR_pipeline_executable_properties, VK_EXT_graphics_pipeline_library, VK_EXT_descriptor_buffer,
  VK_EXT_mutable_descriptor_type, VK_EXT_device_generated_commands.
- By their public specifications (not tested here): pipeline_binary and shader_object binaries accept only data the
  same driver handed out before (matching UUID), else refused (VK_INCOMPATIBLE_SHADER_BINARY_EXT); the format is the
  driver's own. shader_info / pipeline_executable_properties only READ what the driver made (statistics, its machine
  code as text). None names a way in for machine code made elsewhere.
- ExCorvus's aim (11-28): the program's own shaders from the installation should reach the card in their own form.
