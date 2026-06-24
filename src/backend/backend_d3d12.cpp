#include <okn/render/backend/backend_d3d12.hpp>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <cstring>
#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

using Microsoft::WRL::ComPtr;

namespace okn::render {
namespace {

auto create_d3d12_device(const BackendCreateInfo& info, ComPtr<ID3D12Device5>& device, ComPtr<IDXGIFactory7>& factory) -> bool;
auto create_d3d12_command_queue(ID3D12Device5* device, ComPtr<ID3D12CommandQueue>& queue, ComPtr<ID3D12Fence>& fence, u64& fence_value, HANDLE& fence_event) -> bool;
auto create_d3d12_swapchain(IDXGIFactory7* factory, ID3D12Device5* device, ID3D12CommandQueue* queue, const BackendCreateInfo& info,
                            ComPtr<IDXGISwapChain4>& swapchain, std::vector<ComPtr<ID3D12Resource>>& back_buffers,
                            u32& buffer_count, u32& width, u32& height, u32& current_index) -> bool;

} // anonymous namespace

class D3D12BackendDevice::Impl {
public:
    ComPtr<ID3D12Device5> device;
    ComPtr<IDXGIFactory7> factory;
    bool valid = false;
};

D3D12BackendDevice::D3D12BackendDevice() : pimpl_(std::make_unique<Impl>()) {}
D3D12BackendDevice::~D3D12BackendDevice() = default;

auto D3D12BackendDevice::is_valid() const noexcept -> bool {
    return pimpl_->valid;
}

auto D3D12BackendDevice::render_clear_readback(f32 r, f32 g, f32 b, f32 a,
                                               u32 width, u32 height,
                                               std::vector<u8>& out_rgba) -> bool {
    out_rgba.clear();
    if (!pimpl_->valid || !pimpl_->device || width == 0 || height == 0) { return false; }
    ID3D12Device5* dev = pimpl_->device.Get();
    const DXGI_FORMAT fmt = DXGI_FORMAT_R8G8B8A8_UNORM;

    // ── command queue + fence + event ──
    ComPtr<ID3D12CommandQueue> queue;
    D3D12_COMMAND_QUEUE_DESC qdesc{};
    qdesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    if (FAILED(dev->CreateCommandQueue(&qdesc, IID_PPV_ARGS(&queue)))) { return false; }
    ComPtr<ID3D12Fence> fence;
    if (FAILED(dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)))) { return false; }
    HANDLE evt = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (evt == nullptr) { return false; }

    bool ok = false;
    do {
        // ── offscreen render target (starts in RENDER_TARGET; optimized clear = color) ──
        D3D12_HEAP_PROPERTIES default_heap{};
        default_heap.Type = D3D12_HEAP_TYPE_DEFAULT;
        D3D12_RESOURCE_DESC rt_desc{};
        rt_desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        rt_desc.Width = width;
        rt_desc.Height = height;
        rt_desc.DepthOrArraySize = 1;
        rt_desc.MipLevels = 1;
        rt_desc.Format = fmt;
        rt_desc.SampleDesc.Count = 1;
        rt_desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
        rt_desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
        D3D12_CLEAR_VALUE clear_value{};
        clear_value.Format = fmt;
        clear_value.Color[0] = r; clear_value.Color[1] = g;
        clear_value.Color[2] = b; clear_value.Color[3] = a;
        ComPtr<ID3D12Resource> rt;
        if (FAILED(dev->CreateCommittedResource(&default_heap, D3D12_HEAP_FLAG_NONE, &rt_desc,
                D3D12_RESOURCE_STATE_RENDER_TARGET, &clear_value, IID_PPV_ARGS(&rt)))) { break; }

        // ── RTV heap + view ──
        D3D12_DESCRIPTOR_HEAP_DESC rtv_heap_desc{};
        rtv_heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        rtv_heap_desc.NumDescriptors = 1;
        ComPtr<ID3D12DescriptorHeap> rtv_heap;
        if (FAILED(dev->CreateDescriptorHeap(&rtv_heap_desc, IID_PPV_ARGS(&rtv_heap)))) { break; }
        const D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtv_heap->GetCPUDescriptorHandleForHeapStart();
        dev->CreateRenderTargetView(rt.Get(), nullptr, rtv);

        // ── readback layout + buffer (D3D12 pads each row to 256 bytes) ──
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};
        UINT num_rows = 0;
        UINT64 row_bytes = 0;
        UINT64 total_bytes = 0;
        dev->GetCopyableFootprints(&rt_desc, 0, 1, 0, &footprint, &num_rows, &row_bytes, &total_bytes);

        D3D12_HEAP_PROPERTIES readback_heap{};
        readback_heap.Type = D3D12_HEAP_TYPE_READBACK;
        D3D12_RESOURCE_DESC buf_desc{};
        buf_desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        buf_desc.Width = total_bytes;
        buf_desc.Height = 1;
        buf_desc.DepthOrArraySize = 1;
        buf_desc.MipLevels = 1;
        buf_desc.Format = DXGI_FORMAT_UNKNOWN;
        buf_desc.SampleDesc.Count = 1;
        buf_desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        ComPtr<ID3D12Resource> readback;
        if (FAILED(dev->CreateCommittedResource(&readback_heap, D3D12_HEAP_FLAG_NONE, &buf_desc,
                D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&readback)))) { break; }

        // ── command allocator + list ──
        ComPtr<ID3D12CommandAllocator> alloc;
        if (FAILED(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&alloc)))) { break; }
        ComPtr<ID3D12GraphicsCommandList> cmd;
        if (FAILED(dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc.Get(), nullptr,
                IID_PPV_ARGS(&cmd)))) { break; }

        // ── record: clear -> barrier to COPY_SOURCE -> copy texture to readback ──
        const float color[4] = {r, g, b, a};
        cmd->ClearRenderTargetView(rtv, color, 0, nullptr);

        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = rt.Get();
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
        barrier.Transition.Subresource = 0;
        cmd->ResourceBarrier(1, &barrier);

        D3D12_TEXTURE_COPY_LOCATION dst{};
        dst.pResource = readback.Get();
        dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        dst.PlacedFootprint = footprint;
        D3D12_TEXTURE_COPY_LOCATION src{};
        src.pResource = rt.Get();
        src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        src.SubresourceIndex = 0;
        cmd->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
        if (FAILED(cmd->Close())) { break; }

        // ── execute + wait ──
        ID3D12CommandList* lists[] = {cmd.Get()};
        queue->ExecuteCommandLists(1, lists);
        if (FAILED(queue->Signal(fence.Get(), 1))) { break; }
        if (fence->GetCompletedValue() < 1) {
            fence->SetEventOnCompletion(1, evt);
            WaitForSingleObject(evt, INFINITE);
        }

        // ── map + un-pad rows into out_rgba ──
        void* mapped = nullptr;
        D3D12_RANGE read_range{0, static_cast<SIZE_T>(total_bytes)};
        if (FAILED(readback->Map(0, &read_range, &mapped))) { break; }
        out_rgba.resize(static_cast<std::size_t>(width) * height * 4);
        const auto* bytes = static_cast<const u8*>(mapped);
        const u32 row_pitch = footprint.Footprint.RowPitch;
        for (u32 y = 0; y < height; ++y) {
            std::memcpy(out_rgba.data() + static_cast<std::size_t>(y) * width * 4,
                        bytes + static_cast<std::size_t>(y) * row_pitch,
                        static_cast<std::size_t>(width) * 4);
        }
        const D3D12_RANGE no_write{0, 0};
        readback->Unmap(0, &no_write);
        ok = true;
    } while (false);

    CloseHandle(evt);
    return ok;
}

auto D3D12BackendDevice::render_triangle_readback(f32 r, f32 g, f32 b, f32 a,
                                                  u32 width, u32 height,
                                                  std::vector<u8>& out_rgba) -> bool {
    out_rgba.clear();
    if (!pimpl_->valid || !pimpl_->device || width == 0 || height == 0) { return false; }
    ID3D12Device5* dev = pimpl_->device.Get();
    const DXGI_FORMAT fmt = DXGI_FORMAT_R8G8B8A8_UNORM;

    // ── compile the hello-triangle shaders at runtime ──
    static const char kHLSL[] =
        "struct VSIn  { float2 pos : POSITION; float4 col : COLOR; };\n"
        "struct VSOut { float4 pos : SV_POSITION; float4 col : COLOR; };\n"
        "VSOut VSMain(VSIn i){ VSOut o; o.pos = float4(i.pos, 0, 1); o.col = i.col; return o; }\n"
        "float4 PSMain(VSOut i) : SV_TARGET { return i.col; }\n";
    ComPtr<ID3DBlob> vs, ps, err;
    if (FAILED(D3DCompile(kHLSL, sizeof(kHLSL) - 1, "tri", nullptr, nullptr, "VSMain", "vs_5_0", 0, 0, &vs, &err))) { return false; }
    if (FAILED(D3DCompile(kHLSL, sizeof(kHLSL) - 1, "tri", nullptr, nullptr, "PSMain", "ps_5_0", 0, 0, &ps, &err))) { return false; }

    // ── command queue + fence + event ──
    ComPtr<ID3D12CommandQueue> queue;
    D3D12_COMMAND_QUEUE_DESC qdesc{};
    qdesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    if (FAILED(dev->CreateCommandQueue(&qdesc, IID_PPV_ARGS(&queue)))) { return false; }
    ComPtr<ID3D12Fence> fence;
    if (FAILED(dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)))) { return false; }
    HANDLE evt = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (evt == nullptr) { return false; }

    bool ok = false;
    do {
        // ── empty root signature (input-assembler only) ──
        D3D12_ROOT_SIGNATURE_DESC rs_desc{};
        rs_desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
        ComPtr<ID3DBlob> rs_blob;
        if (FAILED(D3D12SerializeRootSignature(&rs_desc, D3D_ROOT_SIGNATURE_VERSION_1, &rs_blob, &err))) { break; }
        ComPtr<ID3D12RootSignature> root_sig;
        if (FAILED(dev->CreateRootSignature(0, rs_blob->GetBufferPointer(), rs_blob->GetBufferSize(),
                IID_PPV_ARGS(&root_sig)))) { break; }

        // ── pipeline state (input layout + shaders + RTV format) ──
        D3D12_INPUT_ELEMENT_DESC layout[] = {
            {"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
            {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 8, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        };
        D3D12_GRAPHICS_PIPELINE_STATE_DESC pso{};
        pso.pRootSignature = root_sig.Get();
        pso.VS = {vs->GetBufferPointer(), vs->GetBufferSize()};
        pso.PS = {ps->GetBufferPointer(), ps->GetBufferSize()};
        pso.InputLayout = {layout, 2};
        pso.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
        pso.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;  // winding-independent
        pso.RasterizerState.DepthClipEnable = TRUE;
        pso.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
        pso.DepthStencilState.DepthEnable = FALSE;
        pso.DepthStencilState.StencilEnable = FALSE;
        pso.SampleMask = UINT_MAX;
        pso.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        pso.NumRenderTargets = 1;
        pso.RTVFormats[0] = fmt;
        pso.SampleDesc.Count = 1;
        ComPtr<ID3D12PipelineState> pipeline;
        if (FAILED(dev->CreateGraphicsPipelineState(&pso, IID_PPV_ARGS(&pipeline)))) { break; }

        // ── vertex buffer: a triangle covering the center, all one color ──
        struct Vtx { float pos[2]; float col[4]; };
        const Vtx verts[3] = {
            {{-0.8f, -0.8f}, {r, g, b, a}},
            {{0.8f, -0.8f}, {r, g, b, a}},
            {{0.0f, 0.8f}, {r, g, b, a}},
        };
        const UINT vb_size = sizeof(verts);
        D3D12_HEAP_PROPERTIES upload_heap{};
        upload_heap.Type = D3D12_HEAP_TYPE_UPLOAD;
        D3D12_RESOURCE_DESC vb_desc{};
        vb_desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        vb_desc.Width = vb_size;
        vb_desc.Height = 1;
        vb_desc.DepthOrArraySize = 1;
        vb_desc.MipLevels = 1;
        vb_desc.Format = DXGI_FORMAT_UNKNOWN;
        vb_desc.SampleDesc.Count = 1;
        vb_desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        ComPtr<ID3D12Resource> vb;
        if (FAILED(dev->CreateCommittedResource(&upload_heap, D3D12_HEAP_FLAG_NONE, &vb_desc,
                D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&vb)))) { break; }
        void* vb_mapped = nullptr;
        const D3D12_RANGE no_read{0, 0};
        if (FAILED(vb->Map(0, &no_read, &vb_mapped))) { break; }
        std::memcpy(vb_mapped, verts, vb_size);
        vb->Unmap(0, nullptr);
        D3D12_VERTEX_BUFFER_VIEW vbv{};
        vbv.BufferLocation = vb->GetGPUVirtualAddress();
        vbv.SizeInBytes = vb_size;
        vbv.StrideInBytes = sizeof(Vtx);

        // ── offscreen render target + RTV ──
        D3D12_HEAP_PROPERTIES default_heap{};
        default_heap.Type = D3D12_HEAP_TYPE_DEFAULT;
        D3D12_RESOURCE_DESC rt_desc{};
        rt_desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        rt_desc.Width = width;
        rt_desc.Height = height;
        rt_desc.DepthOrArraySize = 1;
        rt_desc.MipLevels = 1;
        rt_desc.Format = fmt;
        rt_desc.SampleDesc.Count = 1;
        rt_desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
        D3D12_CLEAR_VALUE clear_value{};
        clear_value.Format = fmt;  // black
        ComPtr<ID3D12Resource> rt;
        if (FAILED(dev->CreateCommittedResource(&default_heap, D3D12_HEAP_FLAG_NONE, &rt_desc,
                D3D12_RESOURCE_STATE_RENDER_TARGET, &clear_value, IID_PPV_ARGS(&rt)))) { break; }
        D3D12_DESCRIPTOR_HEAP_DESC rtv_heap_desc{};
        rtv_heap_desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        rtv_heap_desc.NumDescriptors = 1;
        ComPtr<ID3D12DescriptorHeap> rtv_heap;
        if (FAILED(dev->CreateDescriptorHeap(&rtv_heap_desc, IID_PPV_ARGS(&rtv_heap)))) { break; }
        const D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtv_heap->GetCPUDescriptorHandleForHeapStart();
        dev->CreateRenderTargetView(rt.Get(), nullptr, rtv);

        // ── readback layout + buffer ──
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};
        UINT num_rows = 0;
        UINT64 row_bytes = 0;
        UINT64 total_bytes = 0;
        dev->GetCopyableFootprints(&rt_desc, 0, 1, 0, &footprint, &num_rows, &row_bytes, &total_bytes);
        D3D12_HEAP_PROPERTIES readback_heap{};
        readback_heap.Type = D3D12_HEAP_TYPE_READBACK;
        D3D12_RESOURCE_DESC buf_desc{};
        buf_desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        buf_desc.Width = total_bytes;
        buf_desc.Height = 1;
        buf_desc.DepthOrArraySize = 1;
        buf_desc.MipLevels = 1;
        buf_desc.Format = DXGI_FORMAT_UNKNOWN;
        buf_desc.SampleDesc.Count = 1;
        buf_desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        ComPtr<ID3D12Resource> readback;
        if (FAILED(dev->CreateCommittedResource(&readback_heap, D3D12_HEAP_FLAG_NONE, &buf_desc,
                D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&readback)))) { break; }

        // ── command allocator + list ──
        ComPtr<ID3D12CommandAllocator> alloc;
        if (FAILED(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&alloc)))) { break; }
        ComPtr<ID3D12GraphicsCommandList> cmd;
        if (FAILED(dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc.Get(), nullptr,
                IID_PPV_ARGS(&cmd)))) { break; }

        // ── record: clear black -> draw the triangle -> copy to readback ──
        const float black[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        cmd->ClearRenderTargetView(rtv, black, 0, nullptr);
        cmd->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
        const D3D12_VIEWPORT vp{0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height), 0.0f, 1.0f};
        const D3D12_RECT scissor{0, 0, static_cast<LONG>(width), static_cast<LONG>(height)};
        cmd->RSSetViewports(1, &vp);
        cmd->RSSetScissorRects(1, &scissor);
        cmd->SetGraphicsRootSignature(root_sig.Get());
        cmd->SetPipelineState(pipeline.Get());
        cmd->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        cmd->IASetVertexBuffers(0, 1, &vbv);
        cmd->DrawInstanced(3, 1, 0, 0);

        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = rt.Get();
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
        barrier.Transition.Subresource = 0;
        cmd->ResourceBarrier(1, &barrier);

        D3D12_TEXTURE_COPY_LOCATION dst{};
        dst.pResource = readback.Get();
        dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        dst.PlacedFootprint = footprint;
        D3D12_TEXTURE_COPY_LOCATION src{};
        src.pResource = rt.Get();
        src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        src.SubresourceIndex = 0;
        cmd->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
        if (FAILED(cmd->Close())) { break; }

        // ── execute + wait ──
        ID3D12CommandList* lists[] = {cmd.Get()};
        queue->ExecuteCommandLists(1, lists);
        if (FAILED(queue->Signal(fence.Get(), 1))) { break; }
        if (fence->GetCompletedValue() < 1) {
            fence->SetEventOnCompletion(1, evt);
            WaitForSingleObject(evt, INFINITE);
        }

        // ── map + un-pad rows ──
        void* mapped = nullptr;
        const D3D12_RANGE read_range{0, static_cast<SIZE_T>(total_bytes)};
        if (FAILED(readback->Map(0, &read_range, &mapped))) { break; }
        out_rgba.resize(static_cast<std::size_t>(width) * height * 4);
        const auto* bytes = static_cast<const u8*>(mapped);
        const u32 row_pitch = footprint.Footprint.RowPitch;
        for (u32 y = 0; y < height; ++y) {
            std::memcpy(out_rgba.data() + static_cast<std::size_t>(y) * width * 4,
                        bytes + static_cast<std::size_t>(y) * row_pitch,
                        static_cast<std::size_t>(width) * 4);
        }
        const D3D12_RANGE no_write{0, 0};
        readback->Unmap(0, &no_write);
        ok = true;
    } while (false);

    CloseHandle(evt);
    return ok;
}

class D3D12BackendQueue::Impl {
public:
    ComPtr<ID3D12CommandQueue> queue;
    ComPtr<ID3D12Fence> fence;
    u64 fence_value = 0;
    HANDLE fence_event = nullptr;
    bool valid = false;
};

D3D12BackendQueue::D3D12BackendQueue() : pimpl_(std::make_unique<Impl>()) {}
D3D12BackendQueue::~D3D12BackendQueue() {
    if (pimpl_->fence_event) {
        CloseHandle(pimpl_->fence_event);
    }
}

void D3D12BackendQueue::execute() {
    if (pimpl_->valid && pimpl_->queue) {
        pimpl_->queue->ExecuteCommandLists(0, nullptr);
    }
}

void D3D12BackendQueue::wait_idle() {
    if (!pimpl_->valid || !pimpl_->fence || !pimpl_->queue) return;
    ++pimpl_->fence_value;
    pimpl_->queue->Signal(pimpl_->fence.Get(), pimpl_->fence_value);
    if (pimpl_->fence->GetCompletedValue() < pimpl_->fence_value) {
        pimpl_->fence->SetEventOnCompletion(pimpl_->fence_value, pimpl_->fence_event);
        WaitForSingleObject(pimpl_->fence_event, INFINITE);
    }
}

class D3D12BackendSwapChain::Impl {
public:
    ComPtr<IDXGISwapChain4> swapchain;
    std::vector<ComPtr<ID3D12Resource>> back_buffers;
    u32 buffer_count = 0;
    u32 width = 0;
    u32 height = 0;
    u32 current_index = 0;
    bool valid = false;
};

D3D12BackendSwapChain::D3D12BackendSwapChain() : pimpl_(std::make_unique<Impl>()) {}
D3D12BackendSwapChain::~D3D12BackendSwapChain() = default;

auto D3D12BackendSwapChain::current_back_buffer_index() const -> u32 {
    return pimpl_->current_index;
}

void D3D12BackendSwapChain::present() {
    if (pimpl_->valid && pimpl_->swapchain) {
        pimpl_->swapchain->Present(1, 0);
        pimpl_->current_index = pimpl_->swapchain->GetCurrentBackBufferIndex();
    }
}

void D3D12BackendSwapChain::resize(u32 w, u32 h) {
    (void)w;
    (void)h;
}

auto D3D12BackendSwapChain::width() const -> u32 { return pimpl_->width; }
auto D3D12BackendSwapChain::height() const -> u32 { return pimpl_->height; }

D3D12BackendFactory::D3D12BackendFactory() = default;
D3D12BackendFactory::~D3D12BackendFactory() = default;

auto D3D12BackendFactory::create_device(const BackendCreateInfo& info) -> std::unique_ptr<IDevice> {
    auto dev = std::make_unique<D3D12BackendDevice>();
    dev->pimpl_->valid = create_d3d12_device(info, dev->pimpl_->device, dev->pimpl_->factory);
    if (!dev->pimpl_->valid) return nullptr;
    return dev;
}

auto D3D12BackendFactory::create_queue(IDevice* device) -> std::unique_ptr<ICommandQueue> {
    auto* d3d_dev = dynamic_cast<D3D12BackendDevice*>(device);
    if (!d3d_dev || !d3d_dev->is_valid()) return nullptr;
    auto q = std::make_unique<D3D12BackendQueue>();
    q->pimpl_->valid = create_d3d12_command_queue(d3d_dev->pimpl_->device.Get(), q->pimpl_->queue, q->pimpl_->fence, q->pimpl_->fence_value, q->pimpl_->fence_event);
    if (!q->pimpl_->valid) return nullptr;
    return q;
}

auto D3D12BackendFactory::create_swapchain(IDevice* device, ICommandQueue* queue, const BackendCreateInfo& info) -> std::unique_ptr<ISwapChain> {
    auto* d3d_dev = dynamic_cast<D3D12BackendDevice*>(device);
    auto* d3d_q = dynamic_cast<D3D12BackendQueue*>(queue);
    if (!d3d_dev || !d3d_q) return nullptr;
    auto sc = std::make_unique<D3D12BackendSwapChain>();
    sc->pimpl_->valid = create_d3d12_swapchain(d3d_dev->pimpl_->factory.Get(), d3d_dev->pimpl_->device.Get(),
                                                d3d_q->pimpl_->queue.Get(), info,
                                                sc->pimpl_->swapchain, sc->pimpl_->back_buffers,
                                                sc->pimpl_->buffer_count, sc->pimpl_->width, sc->pimpl_->height, sc->pimpl_->current_index);
    if (!sc->pimpl_->valid) return nullptr;
    return sc;
}

auto D3D12BackendFactory::backend_type() const noexcept -> Backend { return Backend::kD3D12; }

namespace {

auto create_d3d12_device(const BackendCreateInfo& info, ComPtr<ID3D12Device5>& device, ComPtr<IDXGIFactory7>& factory) -> bool {
    (void)info;
    if (FAILED(CreateDXGIFactory2(0, IID_PPV_ARGS(&factory)))) { return false; }

    // Prefer a hardware adapter at the D3D12 floor (FL 11_0) so any D3D12-capable
    // GPU qualifies — not just FL 12.1 parts (the old requirement, which failed on
    // most GPUs).
    ComPtr<IDXGIAdapter1> adapter;
    for (u32 i = 0; factory->EnumAdapters1(i, &adapter) != DXGI_ERROR_NOT_FOUND; ++i) {
        DXGI_ADAPTER_DESC1 desc{};
        adapter->GetDesc1(&desc);
        if ((desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) == 0 &&
            SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device)))) {
            return true;
        }
        adapter.Reset();
    }

    // Fall back to WARP (the conformant software rasterizer Windows always ships)
    // so the backend still comes up — and renders correctly — on a machine or
    // session with no usable hardware D3D12 adapter (e.g. headless CI).
    ComPtr<IDXGIAdapter1> warp;
    if (SUCCEEDED(factory->EnumWarpAdapter(IID_PPV_ARGS(&warp))) &&
        SUCCEEDED(D3D12CreateDevice(warp.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device)))) {
        return true;
    }
    return false;
}

auto create_d3d12_command_queue(ID3D12Device5* device, ComPtr<ID3D12CommandQueue>& queue, ComPtr<ID3D12Fence>& fence, u64& fence_value, HANDLE& fence_event) -> bool {
    D3D12_COMMAND_QUEUE_DESC desc{};
    desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    desc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
    desc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
    desc.NodeMask = 0;
    HRESULT hr = device->CreateCommandQueue(&desc, IID_PPV_ARGS(&queue));
    if (FAILED(hr)) return false;

    hr = device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
    if (FAILED(hr)) return false;

    fence_value = 0;
    fence_event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    return fence_event != nullptr;
}

auto create_d3d12_swapchain(IDXGIFactory7* factory, ID3D12Device5* device, ID3D12CommandQueue* queue, const BackendCreateInfo& info,
                            ComPtr<IDXGISwapChain4>& swapchain, std::vector<ComPtr<ID3D12Resource>>& back_buffers,
                            u32& buffer_count, u32& width, u32& height, u32& current_index) -> bool {
    (void)device;
    (void)back_buffers;
    u32 buf_count = info.buffer_count > 0 ? info.buffer_count : 2;
    HWND hwnd = static_cast<HWND>(info.window_handle);

    DXGI_SWAP_CHAIN_DESC1 swap_desc{};
    swap_desc.Width = info.width;
    swap_desc.Height = info.height;
    swap_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swap_desc.Stereo = FALSE;
    swap_desc.SampleDesc.Count = 1;
    swap_desc.SampleDesc.Quality = 0;
    swap_desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swap_desc.BufferCount = buf_count;
    swap_desc.Scaling = DXGI_SCALING_STRETCH;
    swap_desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    swap_desc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
    swap_desc.Flags = 0;

    ComPtr<IDXGISwapChain1> swap1;
    HRESULT hr = factory->CreateSwapChainForHwnd(queue, hwnd, &swap_desc, nullptr, nullptr, &swap1);
    if (FAILED(hr)) return false;

    hr = swap1.As(&swapchain);
    if (FAILED(hr)) return false;

    factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);

    buffer_count = buf_count;
    width = info.width;
    height = info.height;
    current_index = swapchain->GetCurrentBackBufferIndex();
    return true;
}

} // anonymous namespace

} // namespace okn::render

#endif // _WIN32
