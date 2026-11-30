// Hand-made probe, outside any program of the game (local, not in the repository). Two questions:
//  A. What does the driver say it can do with VK_FORMAT_D16_UNORM_S8_UINT, set beside the depth formats vkd3d already
//     lists for its copy features?
//  B. Does the fork (d3d12_vk.dll + d3d12core.dll in the folder named) know the numbers 118, 119, 120: a texture, a
//     depth view, the two read views, a texture without the depth-target flag, a pipeline with a depth test, a clear,
//     a draw, and both parts read back?
// It shows only that the word is known. It is no proof for the weave (rule 11).
#include <windows.h>
#include <d3d12.h>
#include <d3dcompiler.h>
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static FILE* g_out = nullptr;
static void say(const char* f, ...) {
    char b[1024]; va_list a; va_start(a, f); vsnprintf(b, sizeof(b), f, a); va_end(a);
    std::printf("%s\n", b); if (g_out) { std::fprintf(g_out, "%s\n", b); std::fflush(g_out); }
}

static void part_a() {
    VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO}; ai.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ici.pApplicationInfo = &ai;
    VkInstance inst; if (vkCreateInstance(&ici, nullptr, &inst)) { say("A: no instance"); return; }
    uint32_t n = 0; vkEnumeratePhysicalDevices(inst, &n, nullptr); std::vector<VkPhysicalDevice> pds(n);
    vkEnumeratePhysicalDevices(inst, &n, pds.data()); VkPhysicalDevice pd = VK_NULL_HANDLE;
    for (auto p : pds) { VkPhysicalDeviceProperties pr; vkGetPhysicalDeviceProperties(p, &pr);
        if (pr.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU && !pd) { pd = p; say("A: device: %s", pr.deviceName); } }
    if (!pd) { say("A: no discrete device"); vkDestroyInstance(inst, nullptr); return; }
    struct F { VkFormat f; const char* name; } fs[] = {
        {VK_FORMAT_D16_UNORM, "D16_UNORM"}, {VK_FORMAT_D24_UNORM_S8_UINT, "D24_UNORM_S8_UINT"},
        {VK_FORMAT_X8_D24_UNORM_PACK32, "X8_D24_UNORM_PACK32"}, {VK_FORMAT_D32_SFLOAT, "D32_SFLOAT"},
        {VK_FORMAT_D32_SFLOAT_S8_UINT, "D32_SFLOAT_S8_UINT"}, {VK_FORMAT_D16_UNORM_S8_UINT, "D16_UNORM_S8_UINT (the new one)"}};
    for (auto& f : fs) {
        VkFormatProperties3 p3{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3};
        VkFormatProperties2 p2{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2}; p2.pNext = &p3;
        vkGetPhysicalDeviceFormatProperties2(pd, f.f, &p2);
        const VkFormatFeatureFlags2 o = p3.optimalTilingFeatures;
        auto yn = [&](VkFormatFeatureFlags2 b) { return (o & b) ? "yes" : "no"; };
        say("A: %-32s features 0x%016llx: depth target %s, sampled %s, transfer from %s, transfer to %s | copy on "
            "queues: depth/compute %s, depth/transfer %s, stencil/compute %s, stencil/transfer %s",
            f.name, (unsigned long long)o, yn(VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT),
            yn(VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT), yn(VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT),
            yn(VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT), yn(VK_FORMAT_FEATURE_2_DEPTH_COPY_ON_COMPUTE_QUEUE_BIT_KHR),
            yn(VK_FORMAT_FEATURE_2_DEPTH_COPY_ON_TRANSFER_QUEUE_BIT_KHR),
            yn(VK_FORMAT_FEATURE_2_STENCIL_COPY_ON_COMPUTE_QUEUE_BIT_KHR),
            yn(VK_FORMAT_FEATURE_2_STENCIL_COPY_ON_TRANSFER_QUEUE_BIT_KHR));
    }
    vkDestroyInstance(inst, nullptr);
}

typedef HRESULT(WINAPI* CreateDeviceFn)(IUnknown*, D3D_FEATURE_LEVEL, REFIID, void**);
typedef HRESULT(WINAPI* SerializeFn)(const D3D12_ROOT_SIGNATURE_DESC*, D3D_ROOT_SIGNATURE_VERSION, ID3DBlob**, ID3DBlob**);

static int part_b(const std::string& folder) {
    if (GetFileAttributesA((folder + "d3d12core.dll").c_str()) == INVALID_FILE_ATTRIBUTES) { say("B: d3d12core.dll is not in %s", folder.c_str()); return 3; }
    HMODULE lib = LoadLibraryExA((folder + "d3d12_vk.dll").c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!lib) { say("B: cannot load d3d12_vk.dll (error %lu)", GetLastError()); return 3; }
    auto create = (CreateDeviceFn)GetProcAddress(lib, "D3D12CreateDevice");
    auto serialize = (SerializeFn)GetProcAddress(lib, "D3D12SerializeRootSignature");
    ID3D12Device* dev = nullptr;
    HRESULT hr = create ? create(nullptr, D3D_FEATURE_LEVEL_12_1, __uuidof(ID3D12Device), (void**)&dev) : E_NOINTERFACE;
    if (FAILED(hr) || !dev) { say("B: no device: 0x%08lx", (unsigned long)hr); return 3; }
    say("B: device made through the fork");

    const DXGI_FORMAT F118 = (DXGI_FORMAT)118, F119 = (DXGI_FORMAT)119, F120 = (DXGI_FORMAT)120;
    for (int f = 116; f <= 121; ++f) {
        D3D12_FEATURE_DATA_FORMAT_SUPPORT s{(DXGI_FORMAT)f};
        hr = dev->CheckFeatureSupport(D3D12_FEATURE_FORMAT_SUPPORT, &s, sizeof(s));
        D3D12_FEATURE_DATA_FORMAT_INFO fi{(DXGI_FORMAT)f};
        HRESULT hr2 = dev->CheckFeatureSupport(D3D12_FEATURE_FORMAT_INFO, &fi, sizeof(fi));
        say("B: format %d: 'what do you support' 0x%08lx, support1 0x%08x, support2 0x%08x; 'how many planes' 0x%08lx, %u",
            f, (unsigned long)hr, (unsigned)s.Support1, (unsigned)s.Support2, (unsigned long)hr2, (unsigned)fi.PlaneCount);
    }

    D3D12_HEAP_PROPERTIES heap{}; heap.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC td{}; td.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D; td.Width = 1024; td.Height = 1024;
    td.DepthOrArraySize = 1; td.MipLevels = 1; td.Format = F118; td.SampleDesc.Count = 1;
    td.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
    D3D12_CLEAR_VALUE cv{}; cv.Format = F118; cv.DepthStencil.Depth = 1.0f; cv.DepthStencil.Stencil = 0;
    ID3D12Resource* tex = nullptr;
    hr = dev->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &td, D3D12_RESOURCE_STATE_DEPTH_WRITE, &cv,
                                      __uuidof(ID3D12Resource), (void**)&tex);
    say("B: a texture 1024 x 1024 of format 118, depth target, clear value 118: 0x%08lx%s", (unsigned long)hr, tex ? " (made)" : " (NOT made)");
    if (!tex) return 4;

    D3D12_RESOURCE_DESC plain = td; plain.Flags = D3D12_RESOURCE_FLAG_NONE;
    ID3D12Resource* tex_plain = nullptr;
    hr = dev->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &plain, D3D12_RESOURCE_STATE_COMMON, nullptr,
                                      __uuidof(ID3D12Resource), (void**)&tex_plain);
    say("B: the same texture WITHOUT the depth-target flag: 0x%08lx%s", (unsigned long)hr, tex_plain ? " (made)" : " (not made)");

    D3D12_DESCRIPTOR_HEAP_DESC dh{}; dh.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV; dh.NumDescriptors = 1;
    ID3D12DescriptorHeap* dsv_heap = nullptr; dev->CreateDescriptorHeap(&dh, __uuidof(ID3D12DescriptorHeap), (void**)&dsv_heap);
    D3D12_DESCRIPTOR_HEAP_DESC sh{}; sh.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV; sh.NumDescriptors = 4;
    ID3D12DescriptorHeap* srv_heap = nullptr; dev->CreateDescriptorHeap(&sh, __uuidof(ID3D12DescriptorHeap), (void**)&srv_heap);
    if (!dsv_heap || !srv_heap) { say("B: no descriptor heaps"); return 4; }
    D3D12_CPU_DESCRIPTOR_HANDLE dsv = dsv_heap->GetCPUDescriptorHandleForHeapStart();
    D3D12_DEPTH_STENCIL_VIEW_DESC dv{}; dv.Format = F118; dv.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
    dev->CreateDepthStencilView(tex, &dv, dsv);
    say("B: a depth view in 118: asked (the call has no answer value)");
    const UINT step = dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    D3D12_CPU_DESCRIPTOR_HANDLE srv = srv_heap->GetCPUDescriptorHandleForHeapStart();
    D3D12_SHADER_RESOURCE_VIEW_DESC sv{}; sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    sv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; sv.Texture2D.MipLevels = 1;
    sv.Format = F119; sv.Texture2D.PlaneSlice = 0; dev->CreateShaderResourceView(tex, &sv, srv);
    srv.ptr += step; sv.Format = F120; sv.Texture2D.PlaneSlice = 1; dev->CreateShaderResourceView(tex, &sv, srv);
    say("B: read views in 119 (plane 0) and 120 (plane 1) on the 118 texture: asked");
    if (tex_plain) {
        srv.ptr += step; sv.Format = F119; sv.Texture2D.PlaneSlice = 0; dev->CreateShaderResourceView(tex_plain, &sv, srv);
        srv.ptr += step; sv.Format = F120; sv.Texture2D.PlaneSlice = 1; dev->CreateShaderResourceView(tex_plain, &sv, srv);
        say("B: the same two read views on the texture without the depth-target flag: asked");
    }

    // A pipeline with depth format 118 and a depth test: a vertex shader only, one triangle over the whole target.
    static const char src[] =
        "float4 main(uint id : SV_VertexID) : SV_Position { float2 p = float2((id << 1) & 2, id & 2);"
        " return float4(p * 2.0 - 1.0, 0.5, 1.0); }";
    ID3DBlob* vs = nullptr; ID3DBlob* err = nullptr;
    hr = D3DCompile(src, sizeof(src) - 1, "probe", nullptr, nullptr, "main", "vs_5_0", 0, 0, &vs, &err);
    if (FAILED(hr) || !vs) { say("B: the vertex shader did not compile: 0x%08lx", (unsigned long)hr); return 4; }
    D3D12_ROOT_SIGNATURE_DESC rd{}; ID3DBlob* rb = nullptr;
    hr = serialize ? serialize(&rd, D3D_ROOT_SIGNATURE_VERSION_1_0, &rb, nullptr) : E_NOINTERFACE;
    ID3D12RootSignature* root = nullptr;
    if (SUCCEEDED(hr)) hr = dev->CreateRootSignature(0, rb->GetBufferPointer(), rb->GetBufferSize(), __uuidof(ID3D12RootSignature), (void**)&root);
    if (!root) { say("B: no root signature: 0x%08lx", (unsigned long)hr); return 4; }
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pd{}; pd.pRootSignature = root;
    pd.VS.pShaderBytecode = vs->GetBufferPointer(); pd.VS.BytecodeLength = vs->GetBufferSize();
    pd.SampleMask = 0xffffffff; pd.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    pd.RasterizerState.CullMode = D3D12_CULL_MODE_NONE; pd.RasterizerState.DepthClipEnable = TRUE;
    pd.DepthStencilState.DepthEnable = TRUE; pd.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
    pd.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS;
    pd.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE; pd.NumRenderTargets = 0;
    pd.DSVFormat = F118; pd.SampleDesc.Count = 1;
    ID3D12PipelineState* pso = nullptr;
    hr = dev->CreateGraphicsPipelineState(&pd, __uuidof(ID3D12PipelineState), (void**)&pso);
    say("B: a pipeline with depth format 118 and a depth test: 0x%08lx%s", (unsigned long)hr, pso ? " (made)" : " (NOT made)");

    // Footprints of the two parts, then: clear, draw, copy both parts out, read them.
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp[2]{}; UINT rows[2]{}; UINT64 row_bytes[2]{}; UINT64 total = 0;
    dev->GetCopyableFootprints(&td, 0, 2, 0, fp, rows, row_bytes, &total);
    for (int i = 0; i < 2; ++i)
        say("B: part %d as a copy: format %d, %u x %u, row pitch %u, %u rows of %llu bytes, at byte %llu", i,
            (int)fp[i].Footprint.Format, fp[i].Footprint.Width, fp[i].Footprint.Height, fp[i].Footprint.RowPitch, rows[i],
            (unsigned long long)row_bytes[i], (unsigned long long)fp[i].Offset);
    say("B: both parts together: %llu bytes", (unsigned long long)total);
    if (!pso || !total) return 4;

    D3D12_COMMAND_QUEUE_DESC qd{}; qd.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    ID3D12CommandQueue* queue = nullptr; dev->CreateCommandQueue(&qd, __uuidof(ID3D12CommandQueue), (void**)&queue);
    ID3D12CommandAllocator* alloc = nullptr; dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, __uuidof(ID3D12CommandAllocator), (void**)&alloc);
    ID3D12GraphicsCommandList* list = nullptr;
    dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, __uuidof(ID3D12GraphicsCommandList), (void**)&list);
    ID3D12Fence* fence = nullptr; dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, __uuidof(ID3D12Fence), (void**)&fence);
    D3D12_HEAP_PROPERTIES rheap{}; rheap.Type = D3D12_HEAP_TYPE_READBACK;
    D3D12_RESOURCE_DESC bd{}; bd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; bd.Width = total; bd.Height = 1;
    bd.DepthOrArraySize = 1; bd.MipLevels = 1; bd.SampleDesc.Count = 1; bd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ID3D12Resource* back = nullptr;
    dev->CreateCommittedResource(&rheap, D3D12_HEAP_FLAG_NONE, &bd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, __uuidof(ID3D12Resource), (void**)&back);
    if (!queue || !alloc || !list || !fence || !back) { say("B: no queue / list / fence / read-back buffer"); return 4; }

    list->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 1.0f, 0x5a, 0, nullptr);
    list->SetGraphicsRootSignature(root); list->SetPipelineState(pso);
    D3D12_VIEWPORT vp{0, 0, 1024, 1024, 0, 1}; D3D12_RECT sc{0, 0, 1024, 1024};
    list->RSSetViewports(1, &vp); list->RSSetScissorRects(1, &sc);
    list->OMSetRenderTargets(0, nullptr, FALSE, &dsv);
    list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    list->DrawInstanced(3, 1, 0, 0);
    D3D12_RESOURCE_BARRIER b{}; b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION; b.Transition.pResource = tex;
    b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    b.Transition.StateBefore = D3D12_RESOURCE_STATE_DEPTH_WRITE; b.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
    list->ResourceBarrier(1, &b);
    for (UINT i = 0; i < 2; ++i) {
        D3D12_TEXTURE_COPY_LOCATION from{}; from.pResource = tex; from.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX; from.SubresourceIndex = i;
        D3D12_TEXTURE_COPY_LOCATION to{}; to.pResource = back; to.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT; to.PlacedFootprint = fp[i];
        list->CopyTextureRegion(&to, 0, 0, 0, &from, nullptr);
    }
    hr = list->Close(); say("B: the list closed: 0x%08lx", (unsigned long)hr);
    ID3D12CommandList* lists[] = {list}; queue->ExecuteCommandLists(1, lists);
    queue->Signal(fence, 1);
    HANDLE ev = CreateEventA(nullptr, FALSE, FALSE, nullptr); fence->SetEventOnCompletion(1, ev);
    const DWORD w = WaitForSingleObject(ev, 20000);
    say("B: the work on the card %s; device removed reason 0x%08lx", w == WAIT_OBJECT_0 ? "finished" : "DID NOT FINISH in 20 s",
        (unsigned long)dev->GetDeviceRemovedReason());
    if (w != WAIT_OBJECT_0) return 5;
    void* p = nullptr; D3D12_RANGE all{0, (SIZE_T)total};
    if (SUCCEEDED(back->Map(0, &all, &p)) && p) {
        const unsigned char* bytes = (const unsigned char*)p;
        unsigned lo = 0xffff, hi = 0; unsigned long long differ = 0;
        const unsigned short first = *(const unsigned short*)(bytes + fp[0].Offset);
        for (UINT y = 0; y < fp[0].Footprint.Height; ++y) { const unsigned short* r = (const unsigned short*)(bytes + fp[0].Offset + (UINT64)y * fp[0].Footprint.RowPitch);
            for (UINT x = 0; x < fp[0].Footprint.Width; ++x) { if (r[x] < lo) lo = r[x]; if (r[x] > hi) hi = r[x]; if (r[x] != first) ++differ; } }
        say("B: the depth part read back: smallest 0x%04x, largest 0x%04x, %llu values differ from the first (drawn at depth 0.5 "
            "over a clear to 1.0: expected about 0x7fff or 0x8000 everywhere)", lo, hi, differ);
        unsigned slo = 0xff, shi = 0;
        for (UINT y = 0; y < fp[1].Footprint.Height; ++y) { const unsigned char* r = bytes + fp[1].Offset + (UINT64)y * fp[1].Footprint.RowPitch;
            for (UINT x = 0; x < fp[1].Footprint.Width; ++x) { if (r[x] < slo) slo = r[x]; if (r[x] > shi) shi = r[x]; } }
        say("B: the stencil part read back: smallest 0x%02x, largest 0x%02x (cleared to 0x5a: expected 0x5a everywhere)", slo, shi);
        back->Unmap(0, nullptr);
    } else say("B: the read-back buffer could not be opened");
    return 0;
}

int main(int argc, char** argv) {
    if (argc < 3) { std::printf("usage: format118_probe <folder with d3d12_vk.dll and d3d12core.dll> <result file>\n"); return 2; }
    std::string folder = argv[1]; if (!folder.empty() && folder.back() != '\\') folder += '\\';
    g_out = std::fopen(argv[2], "w");
    part_a();
    const int r = part_b(folder);
    say("probe over: %d", r);
    if (g_out) std::fclose(g_out);
    return r;
}
