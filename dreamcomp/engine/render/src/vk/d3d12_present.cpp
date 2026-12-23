// Windows presentation through Direct3D 12 (dreamcomp); see dxgi_present.h.
#include "dream/render/vk/dxgi_present.h"

#include "dream/render/vk/context.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <vulkan/vulkan_win32.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace dream::render::vk {
namespace {

template <typename T>
void release(T*& p) {
    if (p) {
        p->Release();
        p = nullptr;
    }
}

std::string hr_text(const char* what, HRESULT hr) {
    char buf[96];
    std::snprintf(buf, sizeof buf, "%s failed (0x%08lx)", what, static_cast<unsigned long>(hr));
    return buf;
}

constexpr DXGI_FORMAT kFormat = DXGI_FORMAT_B8G8R8A8_UNORM;
constexpr std::uint32_t kImages = 2;   // one per frame in flight (Window's kFramesInFlight)
constexpr std::uint32_t kBuffers = 3;  // Present waits for the display once they are all in use, as with Vulkan

class D3d12Presenter final : public DxgiPresenter {
public:
    Context* ctx = nullptr;
    HWND hwnd = nullptr;
    ID3D12Device* device = nullptr;
    ID3D12CommandQueue* queue = nullptr;
    ID3D12GraphicsCommandList* list = nullptr;
    ID3D12Fence* fence = nullptr;
    HANDLE event = nullptr;
    IDXGISwapChain3* swapchain = nullptr;
    UINT swap_flags = 0;
    bool tearing = false;
    std::string adapter;
    PFN_vkGetMemoryWin32HandlePropertiesKHR get_handle_props = nullptr;
    std::uint64_t fence_value = 0;
    std::uint64_t presents = 0;

    struct Shared {
        ID3D12Resource* texture = nullptr;
        ID3D12CommandAllocator* allocator = nullptr;
        HANDLE handle = nullptr;
        VkImage image = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        std::uint64_t used_until = 0;  // the fence value after which D3D12 no longer reads it
    };
    std::vector<Shared> shared;

    ~D3d12Presenter() override {
        if (presents)
            std::printf("d3d12: %llu presents\n", static_cast<unsigned long long>(presents));
        release_images();
        release(swapchain);
        release(list);
        release(fence);
        if (event) CloseHandle(event);
        release(queue);
        release(device);
    }

    void wait_for(std::uint64_t value) {
        if (!fence || fence->GetCompletedValue() >= value) return;
        if (SUCCEEDED(fence->SetEventOnCompletion(value, event))) WaitForSingleObject(event, 1000);
    }
    void wait_idle() {
        if (queue && fence && SUCCEEDED(queue->Signal(fence, ++fence_value))) wait_for(fence_value);
    }

    void release_images() override {
        wait_idle();
        VkDevice dev = ctx->device();
        for (auto& s : shared) {
            if (s.image) vkDestroyImage(dev, s.image, nullptr);
            if (s.memory) vkFreeMemory(dev, s.memory, nullptr);
            if (s.handle) CloseHandle(s.handle);
            release(s.allocator);
            release(s.texture);
        }
        shared.clear();
        images_.clear();
    }

    bool init(std::string& error);
    bool resize(std::uint32_t width, std::uint32_t height, std::string& error) override;
    // Vulkan may draw into image i again once D3D12's copy of it is done.
    const void* submit_chain(std::uint32_t i) override {
        if (i < shared.size()) wait_for(shared[i].used_until);
        return nullptr;
    }
    const void* read_chain(std::uint32_t) override { return nullptr; }
    bool present(std::uint32_t i, Mode mode, VkFence rendered) override;
    std::uint64_t skipped() const noexcept override { return 0; }
    int queue_depth() const noexcept override { return 0; }
    bool paces_itself() const noexcept override { return true; }
    std::string description() const override {
        return "Direct3D 12 on " + adapter + (tearing ? " (tearing allowed)" : "");
    }
};

bool D3d12Presenter::init(std::string& error) {
    get_handle_props = reinterpret_cast<PFN_vkGetMemoryWin32HandlePropertiesKHR>(
        vkGetDeviceProcAddr(ctx->device(), "vkGetMemoryWin32HandlePropertiesKHR"));
    if (!get_handle_props) {
        error = "vkGetMemoryWin32HandlePropertiesKHR missing";
        return false;
    }
    // Loaded here, so that the program still starts where there is no Direct3D 12.
    HMODULE dll = LoadLibraryW(L"d3d12.dll");
    const auto create_device =
        dll ? reinterpret_cast<PFN_D3D12_CREATE_DEVICE>(reinterpret_cast<void*>(GetProcAddress(dll, "D3D12CreateDevice")))
            : nullptr;
    if (!create_device) {
        error = "no d3d12.dll";
        return false;
    }
    // The textures can only be shared on one adapter: the one Vulkan renders with, matched by LUID.
    VkPhysicalDeviceIDProperties id{};
    id.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES;
    VkPhysicalDeviceProperties2 props{};
    props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    props.pNext = &id;
    vkGetPhysicalDeviceProperties2(ctx->physical_device(), &props);
    if (!id.deviceLUIDValid) {
        error = "the Vulkan device has no LUID";
        return false;
    }
    LUID luid;
    std::memcpy(&luid, id.deviceLUID, sizeof luid);

    IDXGIFactory4* factory = nullptr;
    HRESULT hr = CreateDXGIFactory2(0, __uuidof(IDXGIFactory4), reinterpret_cast<void**>(&factory));
    if (FAILED(hr)) {
        error = hr_text("CreateDXGIFactory2", hr);
        return false;
    }
    struct Factory {  // released on every way out
        IDXGIFactory4*& f;
        ~Factory() { release(f); }
    } factory_guard{factory};
    IDXGIAdapter1* a = nullptr;
    hr = factory->EnumAdapterByLuid(luid, __uuidof(IDXGIAdapter1), reinterpret_cast<void**>(&a));
    if (FAILED(hr)) {
        error = hr_text("EnumAdapterByLuid", hr);
        return false;
    }
    DXGI_ADAPTER_DESC1 ad{};
    a->GetDesc1(&ad);
    char name[128] = {};
    WideCharToMultiByte(CP_UTF8, 0, ad.Description, -1, name, sizeof name - 1, nullptr, nullptr);
    adapter = name;
    hr = create_device(a, D3D_FEATURE_LEVEL_11_0, __uuidof(ID3D12Device), reinterpret_cast<void**>(&device));
    release(a);
    if (FAILED(hr)) {
        error = hr_text("D3D12CreateDevice", hr);
        return false;
    }
    D3D12_COMMAND_QUEUE_DESC qd{};
    qd.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    hr = device->CreateCommandQueue(&qd, __uuidof(ID3D12CommandQueue), reinterpret_cast<void**>(&queue));
    if (SUCCEEDED(hr))
        hr = device->CreateFence(0, D3D12_FENCE_FLAG_NONE, __uuidof(ID3D12Fence), reinterpret_cast<void**>(&fence));
    event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (FAILED(hr) || !event) {
        error = hr_text("creating the D3D12 queue", hr);
        return false;
    }

    IDXGIFactory5* f5 = nullptr;
    if (SUCCEEDED(factory->QueryInterface(__uuidof(IDXGIFactory5), reinterpret_cast<void**>(&f5)))) {
        BOOL allow = FALSE;
        if (SUCCEEDED(f5->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &allow, sizeof allow)))
            tearing = allow == TRUE;
        release(f5);
    }
    RECT rc{};
    GetClientRect(hwnd, &rc);
    DXGI_SWAP_CHAIN_DESC1 d{};
    d.Width = static_cast<UINT>(std::max<LONG>(1, rc.right - rc.left));
    d.Height = static_cast<UINT>(std::max<LONG>(1, rc.bottom - rc.top));
    d.Format = kFormat;
    d.SampleDesc.Count = 1;
    d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    d.BufferCount = kBuffers;
    d.Scaling = DXGI_SCALING_NONE;
    d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    d.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
    swap_flags = tearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0u;
    d.Flags = swap_flags;
    IDXGISwapChain1* sc1 = nullptr;
    hr = factory->CreateSwapChainForHwnd(queue, hwnd, &d, nullptr, nullptr, &sc1);
    if (FAILED(hr)) {
        error = hr_text("CreateSwapChainForHwnd", hr);
        return false;
    }
    // The window handles Alt+Enter itself (borderless fullscreen).
    factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_WINDOW_CHANGES);
    hr = sc1->QueryInterface(__uuidof(IDXGISwapChain3), reinterpret_cast<void**>(&swapchain));
    release(sc1);
    if (FAILED(hr)) {
        error = hr_text("IDXGISwapChain3", hr);
        return false;
    }
    return true;
}

bool D3d12Presenter::resize(std::uint32_t width, std::uint32_t height, std::string& error) {
    release_images();  // waits for the GPU, which ResizeBuffers needs
    HRESULT hr = swapchain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, swap_flags);
    if (FAILED(hr)) {
        error = hr_text("ResizeBuffers", hr);
        return false;
    }
    VkDevice dev = ctx->device();
    shared.resize(kImages);
    for (auto& s : shared) {
        D3D12_HEAP_PROPERTIES hp{};
        hp.Type = D3D12_HEAP_TYPE_DEFAULT;
        D3D12_RESOURCE_DESC rd{};
        rd.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        rd.Width = width;
        rd.Height = height;
        rd.DepthOrArraySize = 1;
        rd.MipLevels = 1;
        rd.Format = kFormat;
        rd.SampleDesc.Count = 1;
        // Simultaneous access: the texture stays in the COMMON state and may be written by another API.
        rd.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET | D3D12_RESOURCE_FLAG_ALLOW_SIMULTANEOUS_ACCESS;
        hr = device->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_SHARED, &rd, D3D12_RESOURCE_STATE_COMMON, nullptr,
                                             __uuidof(ID3D12Resource), reinterpret_cast<void**>(&s.texture));
        if (SUCCEEDED(hr)) hr = device->CreateSharedHandle(s.texture, nullptr, GENERIC_ALL, nullptr, &s.handle);
        if (SUCCEEDED(hr))
            hr = device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, __uuidof(ID3D12CommandAllocator),
                                                reinterpret_cast<void**>(&s.allocator));
        if (SUCCEEDED(hr) && !list) {
            hr = device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, s.allocator, nullptr,
                                           __uuidof(ID3D12GraphicsCommandList), reinterpret_cast<void**>(&list));
            if (SUCCEEDED(hr)) list->Close();
        }
        if (FAILED(hr)) {
            error = hr_text("creating the shared D3D12 texture", hr);
            return false;
        }

        // The Vulkan side: an image over the same memory.
        VkExternalMemoryImageCreateInfo ext{};
        ext.sType = VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_IMAGE_CREATE_INFO;
        ext.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_D3D12_RESOURCE_BIT;
        VkImageCreateInfo ici{};
        ici.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        ici.pNext = &ext;
        ici.imageType = VK_IMAGE_TYPE_2D;
        ici.format = VK_FORMAT_B8G8R8A8_UNORM;
        ici.extent = {width, height, 1};
        ici.mipLevels = 1;
        ici.arrayLayers = 1;
        ici.samples = VK_SAMPLE_COUNT_1_BIT;
        ici.tiling = VK_IMAGE_TILING_OPTIMAL;
        ici.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        ici.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        if (vkCreateImage(dev, &ici, nullptr, &s.image) != VK_SUCCESS) {
            error = "vkCreateImage (shared with D3D12)";
            return false;
        }
        VkMemoryWin32HandlePropertiesKHR whp{};
        whp.sType = VK_STRUCTURE_TYPE_MEMORY_WIN32_HANDLE_PROPERTIES_KHR;
        VkMemoryRequirements req{};
        vkGetImageMemoryRequirements(dev, s.image, &req);
        std::uint32_t bits = req.memoryTypeBits;
        if (get_handle_props(dev, VK_EXTERNAL_MEMORY_HANDLE_TYPE_D3D12_RESOURCE_BIT, s.handle, &whp) == VK_SUCCESS &&
            (bits & whp.memoryTypeBits))
            bits &= whp.memoryTypeBits;
        VkPhysicalDeviceMemoryProperties mp{};
        vkGetPhysicalDeviceMemoryProperties(ctx->physical_device(), &mp);
        std::uint32_t type = UINT32_MAX;
        for (const VkMemoryPropertyFlags want : {VkMemoryPropertyFlags(VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT), VkMemoryPropertyFlags(0)})
            for (std::uint32_t t = 0; t < mp.memoryTypeCount && type == UINT32_MAX; ++t)
                if ((bits & (1u << t)) && (mp.memoryTypes[t].propertyFlags & want) == want) type = t;
        if (type == UINT32_MAX) {
            error = "no memory type can import the shared texture";
            return false;
        }
        VkMemoryDedicatedAllocateInfo ded{};
        ded.sType = VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO;
        ded.image = s.image;
        VkImportMemoryWin32HandleInfoKHR imp{};
        imp.sType = VK_STRUCTURE_TYPE_IMPORT_MEMORY_WIN32_HANDLE_INFO_KHR;
        imp.pNext = &ded;
        imp.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_D3D12_RESOURCE_BIT;
        imp.handle = s.handle;
        VkMemoryAllocateInfo mai{};
        mai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        mai.pNext = &imp;
        mai.allocationSize = req.size;
        mai.memoryTypeIndex = type;
        if (vkAllocateMemory(dev, &mai, nullptr, &s.memory) != VK_SUCCESS ||
            vkBindImageMemory(dev, s.image, s.memory, 0) != VK_SUCCESS) {
            error = "importing the shared D3D12 texture into Vulkan";
            return false;
        }
        images_.push_back(s.image);
    }
    return true;
}

bool D3d12Presenter::present(std::uint32_t i, Mode mode, VkFence rendered) {
    if (i >= shared.size()) return false;
    auto& s = shared[i];
    // The hand-over is a wait here: a fence shared between the two APIs is not offered everywhere.
    if (vkWaitForFences(ctx->device(), 1, &rendered, VK_TRUE, 1000000000ull) != VK_SUCCESS) return false;
    wait_for(s.used_until);
    ID3D12Resource* back = nullptr;
    HRESULT hr = swapchain->GetBuffer(swapchain->GetCurrentBackBufferIndex(), __uuidof(ID3D12Resource),
                                      reinterpret_cast<void**>(&back));
    if (FAILED(hr)) return false;
    s.allocator->Reset();
    list->Reset(s.allocator, nullptr);
    D3D12_RESOURCE_BARRIER b{};
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource = back;
    b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    b.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
    b.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
    list->ResourceBarrier(1, &b);
    list->CopyResource(back, s.texture);
    std::swap(b.Transition.StateBefore, b.Transition.StateAfter);
    list->ResourceBarrier(1, &b);
    hr = list->Close();
    release(back);
    if (FAILED(hr)) return false;
    ID3D12CommandList* lists[] = {list};
    queue->ExecuteCommandLists(1, lists);
    const UINT interval = mode == Mode::Queued ? 1u : 0u;
    const UINT flags = (mode == Mode::Tearing && tearing) ? DXGI_PRESENT_ALLOW_TEARING : 0u;
    hr = swapchain->Present(interval, flags);
    queue->Signal(fence, ++fence_value);
    s.used_until = fence_value;
    ++presents;
    return SUCCEEDED(hr);
}

}  // namespace

std::unique_ptr<DxgiPresenter> DxgiPresenter::create_d3d12(Context& ctx, void* hwnd, std::string& error) {
    if (!ctx.caps().win32_memory) {
        error = "the Vulkan device lacks VK_KHR_external_memory_win32";
        return nullptr;
    }
    auto self = std::make_unique<D3d12Presenter>();
    self->ctx = &ctx;
    self->hwnd = static_cast<HWND>(hwnd);
    if (!self->init(error)) return nullptr;
    return self;
}

}  // namespace dream::render::vk

#else

namespace dream::render::vk {
std::unique_ptr<DxgiPresenter> DxgiPresenter::create_d3d12(Context&, void*, std::string& error) {
    error = "Direct3D 12 exists only on Windows";
    return nullptr;
}
}  // namespace dream::render::vk

#endif
