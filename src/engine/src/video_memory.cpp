// video_memory.cpp -- see video_memory.h.
#include "video_memory.h"

#include "bgfx_host.h"

#include <bgfx/bgfx.h>

#include <algorithm>

#if defined(_WIN32)
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <d3d11_3.h>
#  include <d3d12.h>
#  include <dxgi1_4.h>
#  include <wrl/client.h>
#endif

namespace toms::next {

#if defined(_WIN32)
struct cVideoMemory::sAdapter {
    Microsoft::WRL::ComPtr<IDXGIAdapter3> m_oCard;
    uint64_t m_u64Total = 0, m_u64Own = 0;
    bool m_bShared = false;

    // The card bgfx draws with: its Direct3D device's, else the one with the maker and model bgfx names.
    void f_Find() {
        using Microsoft::WRL::ComPtr;
        ComPtr<IDXGIAdapter> l_oFound;
        if (bgfx::getRendererType() == bgfx::RendererType::Direct3D11) {
            ComPtr<IDXGIDevice> l_oDevice;
            auto* l_pD3d = static_cast<ID3D11Device*>(bgfx::getInternalData()->context);
            if (l_pD3d && SUCCEEDED(l_pD3d->QueryInterface(IID_PPV_ARGS(&l_oDevice)))) l_oDevice->GetAdapter(&l_oFound);
            D3D11_FEATURE_DATA_D3D11_OPTIONS2 l_oO{};
            if (l_pD3d && SUCCEEDED(l_pD3d->CheckFeatureSupport(D3D11_FEATURE_D3D11_OPTIONS2, &l_oO, sizeof l_oO))) m_bShared = l_oO.UnifiedMemoryArchitecture != 0;
        } else if (bgfx::getRendererType() == bgfx::RendererType::Direct3D12) {
            ComPtr<IDXGIFactory4> l_oFactory;
            auto* l_pD3d = static_cast<ID3D12Device*>(bgfx::getInternalData()->context);
            if (l_pD3d && SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&l_oFactory)))) l_oFactory->EnumAdapterByLuid(l_pD3d->GetAdapterLuid(), IID_PPV_ARGS(&l_oFound));
            D3D12_FEATURE_DATA_ARCHITECTURE l_oA{};
            if (l_pD3d && SUCCEEDED(l_pD3d->CheckFeatureSupport(D3D12_FEATURE_ARCHITECTURE, &l_oA, sizeof l_oA))) m_bShared = l_oA.UMA != 0;
        } else if (const bgfx::Caps* l_pCaps = bgfx::getCaps(); l_pCaps->deviceId != 0) {
            ComPtr<IDXGIFactory1> l_oFactory;
            ComPtr<IDXGIAdapter> l_oEach;
            if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&l_oFactory)))) return;
            for (UINT l_uI = 0; !l_oFound && SUCCEEDED(l_oFactory->EnumAdapters(l_uI, l_oEach.ReleaseAndGetAddressOf())); l_uI++) {
                DXGI_ADAPTER_DESC l_oD{};
                if (SUCCEEDED(l_oEach->GetDesc(&l_oD)) && l_oD.VendorId == l_pCaps->vendorId && l_oD.DeviceId == l_pCaps->deviceId) l_oFound = l_oEach;
            }
        }
        DXGI_ADAPTER_DESC l_oDesc{};
        if (!l_oFound || FAILED(l_oFound.As(&m_oCard)) || FAILED(l_oFound->GetDesc(&l_oDesc))) return;
        // One with little of its own (built into the processor) works in the RAM it shares
        constexpr uint64_t l_u64OwnAtLeast = 1024ull << 20;
        m_u64Total = m_u64Own = l_oDesc.DedicatedVideoMemory;
        if (m_u64Total < l_u64OwnAtLeast) m_u64Total += l_oDesc.SharedSystemMemory;
    }
};
#else
struct cVideoMemory::sAdapter {};
#endif

cVideoMemory::cVideoMemory() = default;
cVideoMemory::~cVideoMemory() = default;

const sVideoMemory& cVideoMemory::f_Read() {
    const auto l_oNow = std::chrono::steady_clock::now();
    if (!f_BgfxHostReady() || l_oNow < m_oNext) return m_oLast;
    m_oNext = l_oNow + std::chrono::milliseconds(500);
    m_oLast = sVideoMemory();
    const bgfx::Stats* l_pS = bgfx::getStats();
    if (!l_pS) return m_oLast;
    m_oLast.m_u64Textures = (uint64_t)(std::max<int64_t>(l_pS->textureMemoryUsed, 0) + std::max<int64_t>(l_pS->rtMemoryUsed, 0));
#if defined(_WIN32)
    if (!m_upAdapter) {
        m_upAdapter = std::make_unique<sAdapter>();
        m_upAdapter->f_Find();
    }
    DXGI_QUERY_VIDEO_MEMORY_INFO l_oInfo{};
    if (m_upAdapter->m_oCard && SUCCEEDED(m_upAdapter->m_oCard->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &l_oInfo))) {
        m_oLast.m_u64Used = l_oInfo.CurrentUsage;
        m_oLast.m_u64Budget = l_oInfo.Budget;
        m_oLast.m_u64Total = m_upAdapter->m_u64Total;
        m_oLast.m_u64Own = m_upAdapter->m_u64Own;
        m_oLast.m_bShared = m_upAdapter->m_bShared;
    }
#else
    if (l_pS->gpuMemoryUsed > 0 && l_pS->gpuMemoryMax > 0) {   // (bgfx: negative when it does not know)
        m_oLast.m_u64Used = (uint64_t)l_pS->gpuMemoryUsed;
        m_oLast.m_u64Budget = m_oLast.m_u64Total = (uint64_t)l_pS->gpuMemoryMax;
    }
#endif
    return m_oLast;
}

}  // namespace toms::next
