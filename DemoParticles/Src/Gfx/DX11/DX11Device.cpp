#include "pch.h"
#include "DX11Device.h"
#include "DX11Context.h"
#include "DX11Buffer.h"
#include "DX11Texture.h"
#include "DX11Shader.h"
#include "Common/DeviceResources.h"
#include "Common/DirectXHelper.h"

#include <DDSTextureLoader.h>   // DirectXTK

namespace DemoParticles
{

// ---------------------------------------------------------------------------
// Format helpers (shared by Device and Context)

static DXGI_FORMAT ToDXGIFormat(GfxFormat fmt)
{
    switch (fmt)
    {
    case GfxFormat::R8G8B8A8_UNORM:         return DXGI_FORMAT_R8G8B8A8_UNORM;
    case GfxFormat::B8G8R8A8_UNORM_SRGB:    return DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
    case GfxFormat::R16G16B16A16_FLOAT:     return DXGI_FORMAT_R16G16B16A16_FLOAT;
    case GfxFormat::R32_UINT:               return DXGI_FORMAT_R32_UINT;
    case GfxFormat::R32_FLOAT:              return DXGI_FORMAT_R32_FLOAT;
    case GfxFormat::R32G32_FLOAT:           return DXGI_FORMAT_R32G32_FLOAT;
    case GfxFormat::R32G32B32_FLOAT:        return DXGI_FORMAT_R32G32B32_FLOAT;
    case GfxFormat::R32G32B32A32_FLOAT:     return DXGI_FORMAT_R32G32B32A32_FLOAT;
    case GfxFormat::D32_FLOAT:              return DXGI_FORMAT_D32_FLOAT;
    default:                                return DXGI_FORMAT_UNKNOWN;
    }
}

// ---------------------------------------------------------------------------
// DX11Device

DX11Device::DX11Device()
{
    m_dr = std::make_unique<DX::DeviceResources>(
        DXGI_FORMAT_B8G8R8A8_UNORM_SRGB,
        DXGI_FORMAT_D32_FLOAT,
        2,
        D3D_FEATURE_LEVEL_11_1,
        DX::DeviceResources::c_FlipPresent | DX::DeviceResources::c_AllowTearing
    );
    m_dr->RegisterDeviceNotify(this);
}

DX11Device::~DX11Device() = default;

void DX11Device::Init(HWND window, int width, int height)
{
    m_dr->SetWindow(window, width, height);
    m_dr->CreateDeviceResources();
    m_dr->CreateWindowSizeDependentResources();

    m_context = std::make_unique<DX11Context>(m_dr->GetD3DDevice(),
                                              m_dr->GetD3DDeviceContext());
    m_renderStates.Init(m_dr->GetD3DDevice());

    RebuildBackBufferWrappers();
}

bool DX11Device::WindowSizeChanged(int w, int h)
{
    bool changed = m_dr->WindowSizeChanged(w, h);
    if (changed)
        RebuildBackBufferWrappers();
    return changed;
}

void DX11Device::Present()
{
    m_dr->Present();
}

void DX11Device::RegisterNotify(IGfxDeviceNotify* notify)
{
    m_notify = notify;
}

GfxContext* DX11Device::GetContext()
{
    return m_context.get();
}

uint32_t DX11Device::GetWidth()  const { return m_dr->GetOutputWidth(); }
uint32_t DX11Device::GetHeight() const { return m_dr->GetOutputHeight(); }

// ---------------------------------------------------------------------------
// IDeviceNotify forwarding

void DX11Device::OnDeviceLost()
{
    m_backBufferRT.reset();
    m_backBufferDS.reset();
    if (m_notify) m_notify->OnDeviceLost();
}

void DX11Device::OnDeviceRestored()
{
    RebuildBackBufferWrappers();
    m_renderStates.Init(m_dr->GetD3DDevice());
    if (m_notify) m_notify->OnDeviceRestored();
}

// ---------------------------------------------------------------------------
// Buffer creation

std::unique_ptr<GfxBuffer> DX11Device::CreateBuffer(const GfxBufferDesc& desc)
{
    auto buf = std::make_unique<DX11Buffer>();
    ID3D11Device1* dev = m_dr->GetD3DDevice();

    D3D11_BUFFER_DESC d = {};
    d.ByteWidth = desc.byteWidth;
    d.StructureByteStride = desc.structureStride;

    switch (desc.usage)
    {
    case GfxBufferUsage::ConstantBuffer:
        d.Usage          = D3D11_USAGE_DEFAULT;
        d.BindFlags      = D3D11_BIND_CONSTANT_BUFFER;
        break;

    case GfxBufferUsage::StructuredReadWrite:
        d.Usage          = D3D11_USAGE_DEFAULT;
        d.BindFlags      = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;
        d.MiscFlags      = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
        break;

    case GfxBufferUsage::AppendConsume:
    case GfxBufferUsage::CounterBuffer:
        d.Usage          = D3D11_USAGE_DEFAULT;
        d.BindFlags      = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;
        d.MiscFlags      = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
        break;

    case GfxBufferUsage::IndirectArgs:
        d.Usage          = D3D11_USAGE_DEFAULT;
        d.BindFlags      = D3D11_BIND_UNORDERED_ACCESS;
        d.MiscFlags      = D3D11_RESOURCE_MISC_DRAWINDIRECT_ARGS;
        break;

    case GfxBufferUsage::Staging:
        d.Usage          = D3D11_USAGE_STAGING;
        d.BindFlags      = 0;
        d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        break;

    case GfxBufferUsage::VertexBuffer:
        d.Usage     = D3D11_USAGE_IMMUTABLE;
        d.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        break;

    case GfxBufferUsage::IndexBuffer:
        d.Usage     = D3D11_USAGE_IMMUTABLE;
        d.BindFlags = D3D11_BIND_INDEX_BUFFER;
        break;
    }

    D3D11_SUBRESOURCE_DATA initData = {};
    D3D11_SUBRESOURCE_DATA* pInit = nullptr;
    if (desc.initialData)
    {
        initData.pSysMem = desc.initialData;
        pInit = &initData;
    }

    DX::ThrowIfFailed(dev->CreateBuffer(&d, pInit, buf->m_buffer.GetAddressOf()));

    if (desc.debugName)
    {
        buf->m_buffer->SetPrivateData(WKPDID_D3DDebugObjectName,
            (UINT)strlen(desc.debugName), desc.debugName);
    }

    // Create views based on usage
    if (desc.usage == GfxBufferUsage::StructuredReadWrite ||
        desc.usage == GfxBufferUsage::AppendConsume     ||
        desc.usage == GfxBufferUsage::CounterBuffer)
    {
        D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.ViewDimension        = D3D11_SRV_DIMENSION_BUFFER;
        srvDesc.Buffer.FirstElement  = 0;
        srvDesc.Buffer.NumElements   = desc.byteWidth / desc.structureStride;
        srvDesc.Format               = DXGI_FORMAT_UNKNOWN;

        DX::ThrowIfFailed(dev->CreateShaderResourceView(
            buf->m_buffer.Get(), &srvDesc, buf->m_srv.GetAddressOf()));

        // Plain UAV
        D3D11_UNORDERED_ACCESS_VIEW_DESC uavDesc = {};
        uavDesc.ViewDimension       = D3D11_UAV_DIMENSION_BUFFER;
        uavDesc.Buffer.FirstElement = 0;
        uavDesc.Buffer.NumElements  = desc.byteWidth / desc.structureStride;
        uavDesc.Format              = DXGI_FORMAT_UNKNOWN;

        DX::ThrowIfFailed(dev->CreateUnorderedAccessView(
            buf->m_buffer.Get(), &uavDesc, buf->m_uav.GetAddressOf()));

        if (desc.usage == GfxBufferUsage::AppendConsume)
        {
            // Append UAV — for AppendStructuredBuffer / ConsumeStructuredBuffer in HLSL
            D3D11_UNORDERED_ACCESS_VIEW_DESC appendDesc = uavDesc;
            appendDesc.Buffer.Flags = D3D11_BUFFER_UAV_FLAG_APPEND;
            DX::ThrowIfFailed(dev->CreateUnorderedAccessView(
                buf->m_buffer.Get(), &appendDesc, buf->m_appendUAV.GetAddressOf()));
        }
        else if (desc.usage == GfxBufferUsage::CounterBuffer)
        {
            // Counter UAV — for RWStructuredBuffer with IncrementCounter() in HLSL
            D3D11_UNORDERED_ACCESS_VIEW_DESC counterDesc = uavDesc;
            counterDesc.Buffer.Flags = D3D11_BUFFER_UAV_FLAG_COUNTER;
            DX::ThrowIfFailed(dev->CreateUnorderedAccessView(
                buf->m_buffer.Get(), &counterDesc, buf->m_counterUAV.GetAddressOf()));
        }
    }
    else if (desc.usage == GfxBufferUsage::IndirectArgs)
    {
        D3D11_UNORDERED_ACCESS_VIEW_DESC uavDesc = {};
        uavDesc.ViewDimension       = D3D11_UAV_DIMENSION_BUFFER;
        uavDesc.Buffer.FirstElement = 0;
        uavDesc.Buffer.NumElements  = desc.byteWidth / sizeof(UINT);
        uavDesc.Format = DXGI_FORMAT_R32_UINT;

        DX::ThrowIfFailed(dev->CreateUnorderedAccessView(
            buf->m_buffer.Get(), &uavDesc, buf->m_uav.GetAddressOf()));
    }

    return buf;
}

// ---------------------------------------------------------------------------
// Texture creation

std::unique_ptr<GfxTexture2D> DX11Device::CreateTexture2D(const GfxTextureDesc& desc)
{
    auto tex = std::make_unique<DX11Texture2D>();
    ID3D11Device1* dev = m_dr->GetD3DDevice();

    DXGI_FORMAT fmt = ToDXGIFormat(desc.format);

    D3D11_TEXTURE2D_DESC td = {};
    td.Width      = desc.width;
    td.Height     = desc.height;
    td.MipLevels  = desc.mipLevels;
    td.ArraySize  = 1;
    td.Format     = fmt;
    td.SampleDesc = { 1, 0 };
    td.Usage      = D3D11_USAGE_DEFAULT;
    td.BindFlags  = D3D11_BIND_SHADER_RESOURCE;
    if (desc.isRenderTarget) td.BindFlags |= D3D11_BIND_RENDER_TARGET;
    if (desc.hasUAV)         td.BindFlags |= D3D11_BIND_UNORDERED_ACCESS;

    DX::ThrowIfFailed(dev->CreateTexture2D(&td, nullptr, tex->m_texture.GetAddressOf()));

    D3D11_SHADER_RESOURCE_VIEW_DESC srv = {};
    srv.Format                    = fmt;
    srv.ViewDimension             = D3D11_SRV_DIMENSION_TEXTURE2D;
    srv.Texture2D.MostDetailedMip = 0;
    srv.Texture2D.MipLevels       = desc.mipLevels;

    DX::ThrowIfFailed(dev->CreateShaderResourceView(
        tex->m_texture.Get(), &srv, tex->m_srv.GetAddressOf()));

    if (desc.hasUAV)
    {
        D3D11_UNORDERED_ACCESS_VIEW_DESC uav = {};
        uav.Format             = fmt;
        uav.ViewDimension      = D3D11_UAV_DIMENSION_TEXTURE2D;
        uav.Texture2D.MipSlice = 0;
        DX::ThrowIfFailed(dev->CreateUnorderedAccessView(
            tex->m_texture.Get(), &uav, tex->m_uav.GetAddressOf()));
    }

    return tex;
}

std::unique_ptr<GfxTexture3D> DX11Device::CreateTexture3D(const GfxTextureDesc& desc)
{
    auto tex = std::make_unique<DX11Texture3D>();
    ID3D11Device1* dev = m_dr->GetD3DDevice();

    DXGI_FORMAT fmt = ToDXGIFormat(desc.format);

    D3D11_TEXTURE3D_DESC td = {};
    td.Width     = desc.width;
    td.Height    = desc.height;
    td.Depth     = desc.depth;
    td.MipLevels = desc.mipLevels;
    td.Format    = fmt;
    td.Usage     = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    if (desc.hasUAV) td.BindFlags |= D3D11_BIND_UNORDERED_ACCESS;

    D3D11_SUBRESOURCE_DATA initData = {};
    D3D11_SUBRESOURCE_DATA* pInit = nullptr;
    if (desc.initialData)
    {
        initData.pSysMem          = desc.initialData;
        initData.SysMemPitch      = desc.pitch;
        initData.SysMemSlicePitch = desc.slicePitch;
        pInit = &initData;
    }

    DX::ThrowIfFailed(dev->CreateTexture3D(&td, pInit, tex->m_texture.GetAddressOf()));

    D3D11_SHADER_RESOURCE_VIEW_DESC srv = {};
    srv.Format                     = fmt;
    srv.ViewDimension              = D3D11_SRV_DIMENSION_TEXTURE3D;
    srv.Texture3D.MostDetailedMip  = 0;
    srv.Texture3D.MipLevels        = desc.mipLevels;
    DX::ThrowIfFailed(dev->CreateShaderResourceView(
        tex->m_texture.Get(), &srv, tex->m_srv.GetAddressOf()));

    return tex;
}

std::unique_ptr<GfxRenderTarget> DX11Device::CreateRenderTarget(uint32_t w, uint32_t h, GfxFormat fmt)
{
    auto rt = std::make_unique<DX11RenderTarget>();
    ID3D11Device1* dev = m_dr->GetD3DDevice();
    DXGI_FORMAT dxfmt  = ToDXGIFormat(fmt);

    D3D11_TEXTURE2D_DESC td = {};
    td.Width      = w;
    td.Height     = h;
    td.MipLevels  = 1;
    td.ArraySize  = 1;
    td.Format     = dxfmt;
    td.SampleDesc = { 1, 0 };
    td.Usage      = D3D11_USAGE_DEFAULT;
    td.BindFlags  = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    DX::ThrowIfFailed(dev->CreateTexture2D(&td, nullptr, rt->m_texture.GetAddressOf()));

    D3D11_RENDER_TARGET_VIEW_DESC rtvDesc = {};
    rtvDesc.Format             = dxfmt;
    rtvDesc.ViewDimension      = D3D11_RTV_DIMENSION_TEXTURE2D;
    rtvDesc.Texture2D.MipSlice = 0;
    DX::ThrowIfFailed(dev->CreateRenderTargetView(
        rt->m_texture.Get(), &rtvDesc, rt->m_rtv.GetAddressOf()));

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
    srvDesc.Format                    = dxfmt;
    srvDesc.ViewDimension             = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MostDetailedMip = 0;
    srvDesc.Texture2D.MipLevels       = 1;
    DX::ThrowIfFailed(dev->CreateShaderResourceView(
        rt->m_texture.Get(), &srvDesc, rt->m_srv.GetAddressOf()));

    return rt;
}

std::unique_ptr<GfxDepthTarget> DX11Device::CreateDepthTarget(uint32_t w, uint32_t h)
{
    auto dt = std::make_unique<DX11DepthTarget>();
    ID3D11Device1* dev = m_dr->GetD3DDevice();

    D3D11_TEXTURE2D_DESC td = {};
    td.Width      = w;
    td.Height     = h;
    td.MipLevels  = 1;
    td.ArraySize  = 1;
    td.Format     = DXGI_FORMAT_D32_FLOAT;
    td.SampleDesc = { 1, 0 };
    td.Usage      = D3D11_USAGE_DEFAULT;
    td.BindFlags  = D3D11_BIND_DEPTH_STENCIL;
    DX::ThrowIfFailed(dev->CreateTexture2D(&td, nullptr, dt->m_texture.GetAddressOf()));

    D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc = {};
    dsvDesc.Format             = DXGI_FORMAT_D32_FLOAT;
    dsvDesc.ViewDimension      = D3D11_DSV_DIMENSION_TEXTURE2D;
    dsvDesc.Texture2D.MipSlice = 0;
    DX::ThrowIfFailed(dev->CreateDepthStencilView(
        dt->m_texture.Get(), &dsvDesc, dt->m_dsv.GetAddressOf()));

    return dt;
}

std::unique_ptr<GfxTexture2D> DX11Device::LoadTextureDDS(const std::wstring& path)
{
    auto tex = std::make_unique<DX11Texture2D>();
    ID3D11Device1* dev = m_dr->GetD3DDevice();

    Microsoft::WRL::ComPtr<ID3D11Resource> resource;
    DX::ThrowIfFailed(
        DirectX::CreateDDSTextureFromFile(
            dev, path.c_str(),
            resource.GetAddressOf(),
            tex->m_srv.GetAddressOf()
        )
    );
    resource.As(&tex->m_texture);
    return tex;
}

// ---------------------------------------------------------------------------
// Shader creation

std::unique_ptr<GfxComputeShader>  DX11Device::CreateComputeShader()
{ return std::make_unique<DX11ComputeShader>(m_dr->GetD3DDevice()); }

std::unique_ptr<GfxVertexShader>   DX11Device::CreateVertexShader()
{ return std::make_unique<DX11VertexShader>(m_dr->GetD3DDevice()); }

std::unique_ptr<GfxGeometryShader> DX11Device::CreateGeometryShader()
{ return std::make_unique<DX11GeometryShader>(m_dr->GetD3DDevice()); }

std::unique_ptr<GfxPixelShader>    DX11Device::CreatePixelShader()
{ return std::make_unique<DX11PixelShader>(m_dr->GetD3DDevice()); }

// ---------------------------------------------------------------------------
// State cache

GfxRenderState*  DX11Device::GetRenderState (const GfxRenderStateDesc& d)
{ return m_renderStates.GetRenderState(d); }

GfxSamplerState* DX11Device::GetSamplerState(GfxSamplerPreset p)
{ return m_renderStates.GetSamplerState(p); }

// ---------------------------------------------------------------------------
// Back buffer

GfxRenderTarget* DX11Device::GetBackBufferRenderTarget()
{ return m_backBufferRT.get(); }

GfxDepthTarget*  DX11Device::GetBackBufferDepthTarget()
{ return m_backBufferDS.get(); }

void DX11Device::RebuildBackBufferWrappers()
{
    // Back-buffer RT — wrap the existing DeviceResources views (not owned)
    m_backBufferRT = std::make_unique<DX11RenderTarget>();
    // m_texture left null — back buffer texture managed by swapchain
    m_backBufferRT->m_rtv.Attach(m_dr->GetRenderTargetView());
    m_backBufferRT->m_rtv->AddRef();  // AddRef because Attach takes ownership

    m_backBufferDS = std::make_unique<DX11DepthTarget>();
    m_backBufferDS->m_dsv.Attach(m_dr->GetDepthStencilView());
    m_backBufferDS->m_dsv->AddRef();

    if (m_context)
    {
        m_context->SetBackBufferRefs(m_dr->GetRenderTargetView(),
                                     m_dr->GetDepthStencilView());
    }
}

// ---------------------------------------------------------------------------
// Escape hatches

ID3D11Device1*        DX11Device::GetRawDevice()       const { return m_dr->GetD3DDevice(); }
ID3D11DeviceContext1* DX11Device::GetRawContext()      const { return m_dr->GetD3DDeviceContext(); }
DX::DeviceResources*  DX11Device::GetDeviceResources() const { return m_dr.get(); }

} // namespace DemoParticles
