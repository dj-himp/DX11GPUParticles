#include "pch.h"
#include "DX11RenderStates.h"
#include "Common/DirectXHelper.h"

namespace DemoParticles
{

void DX11RenderStates::Init(ID3D11Device1* device)
{
    m_device = device;
}

GfxRenderState* DX11RenderStates::GetRenderState(const GfxRenderStateDesc& desc)
{
    auto it = m_renderStates.find(desc);
    if (it != m_renderStates.end())
        return it->second.get();

    auto rs = std::make_unique<DX11RenderState>();
    rs->blendState  = CreateBlend (m_device, desc.blend);
    rs->depthState  = CreateDepth (m_device, desc.depth);
    rs->rasterState = CreateRaster(m_device, desc.raster);

    auto* ptr = rs.get();
    m_renderStates.emplace(desc, std::move(rs));
    return ptr;
}

GfxSamplerState* DX11RenderStates::GetSamplerState(GfxSamplerPreset preset)
{
    int key = static_cast<int>(preset);
    auto it = m_samplers.find(key);
    if (it != m_samplers.end())
        return it->second.get();

    auto ss = std::make_unique<DX11SamplerState>();
    ss->samplerState = CreateSampler(m_device, preset);

    auto* ptr = ss.get();
    m_samplers.emplace(key, std::move(ss));
    return ptr;
}

// ---------------------------------------------------------------------------
// Private factory helpers

Microsoft::WRL::ComPtr<ID3D11BlendState>
DX11RenderStates::CreateBlend(ID3D11Device1* dev, GfxBlendPreset preset)
{
    D3D11_BLEND_DESC desc = {};
    desc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

    switch (preset)
    {
    case GfxBlendPreset::AlphaBlend:
        desc.RenderTarget[0].BlendEnable    = TRUE;
        desc.RenderTarget[0].SrcBlend       = D3D11_BLEND_ONE;
        desc.RenderTarget[0].DestBlend      = D3D11_BLEND_INV_SRC_ALPHA;
        desc.RenderTarget[0].BlendOp        = D3D11_BLEND_OP_ADD;
        desc.RenderTarget[0].SrcBlendAlpha  = D3D11_BLEND_ONE;
        desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
        desc.RenderTarget[0].BlendOpAlpha   = D3D11_BLEND_OP_ADD;
        break;

    case GfxBlendPreset::Additive:
        desc.RenderTarget[0].BlendEnable    = TRUE;
        desc.RenderTarget[0].SrcBlend       = D3D11_BLEND_SRC_ALPHA;
        desc.RenderTarget[0].DestBlend      = D3D11_BLEND_ONE;
        desc.RenderTarget[0].BlendOp        = D3D11_BLEND_OP_ADD;
        desc.RenderTarget[0].SrcBlendAlpha  = D3D11_BLEND_ZERO;
        desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
        desc.RenderTarget[0].BlendOpAlpha   = D3D11_BLEND_OP_ADD;
        break;

    case GfxBlendPreset::NonPremultiplied:
        desc.RenderTarget[0].BlendEnable    = TRUE;
        desc.RenderTarget[0].SrcBlend       = D3D11_BLEND_SRC_ALPHA;
        desc.RenderTarget[0].DestBlend      = D3D11_BLEND_INV_SRC_ALPHA;
        desc.RenderTarget[0].BlendOp        = D3D11_BLEND_OP_ADD;
        desc.RenderTarget[0].SrcBlendAlpha  = D3D11_BLEND_SRC_ALPHA;
        desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
        desc.RenderTarget[0].BlendOpAlpha   = D3D11_BLEND_OP_ADD;
        break;

    default: // Opaque
        break;
    }

    Microsoft::WRL::ComPtr<ID3D11BlendState> state;
    DX::ThrowIfFailed(dev->CreateBlendState(&desc, state.GetAddressOf()));
    return state;
}

Microsoft::WRL::ComPtr<ID3D11DepthStencilState>
DX11RenderStates::CreateDepth(ID3D11Device1* dev, GfxDepthPreset preset)
{
    D3D11_DEPTH_STENCIL_DESC desc = {};

    switch (preset)
    {
    case GfxDepthPreset::None:
        desc.DepthEnable    = FALSE;
        desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        desc.DepthFunc      = D3D11_COMPARISON_LESS_EQUAL;
        break;

    case GfxDepthPreset::ReadOnly:
        desc.DepthEnable    = TRUE;
        desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        desc.DepthFunc      = D3D11_COMPARISON_LESS_EQUAL;
        break;

    default: // Default
        desc.DepthEnable    = TRUE;
        desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
        desc.DepthFunc      = D3D11_COMPARISON_LESS_EQUAL;
        break;
    }

    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> state;
    DX::ThrowIfFailed(dev->CreateDepthStencilState(&desc, state.GetAddressOf()));
    return state;
}

Microsoft::WRL::ComPtr<ID3D11RasterizerState>
DX11RenderStates::CreateRaster(ID3D11Device1* dev, GfxRasterPreset preset)
{
    D3D11_RASTERIZER_DESC desc = {};
    desc.FillMode              = D3D11_FILL_SOLID;
    desc.DepthClipEnable       = TRUE;
    desc.MultisampleEnable     = TRUE;

    switch (preset)
    {
    case GfxRasterPreset::CullNone:
        desc.CullMode = D3D11_CULL_NONE;
        break;
    case GfxRasterPreset::CullCW:
        desc.CullMode = D3D11_CULL_FRONT;
        break;
    case GfxRasterPreset::Wireframe:
        desc.FillMode = D3D11_FILL_WIREFRAME;
        desc.CullMode = D3D11_CULL_NONE;
        break;
    default: // CullCCW
        desc.CullMode = D3D11_CULL_BACK;
        break;
    }

    Microsoft::WRL::ComPtr<ID3D11RasterizerState> state;
    DX::ThrowIfFailed(dev->CreateRasterizerState(&desc, state.GetAddressOf()));
    return state;
}

Microsoft::WRL::ComPtr<ID3D11SamplerState>
DX11RenderStates::CreateSampler(ID3D11Device1* dev, GfxSamplerPreset preset)
{
    D3D11_SAMPLER_DESC desc = {};
    desc.MaxAnisotropy  = 1;
    desc.ComparisonFunc = D3D11_COMPARISON_NEVER;
    desc.MinLOD         = 0;
    desc.MaxLOD         = D3D11_FLOAT32_MAX;

    switch (preset)
    {
    case GfxSamplerPreset::PointClamp:
        desc.Filter   = D3D11_FILTER_MIN_MAG_MIP_POINT;
        desc.AddressU = desc.AddressV = desc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        break;
    case GfxSamplerPreset::PointBorder:
        desc.Filter   = D3D11_FILTER_MIN_MAG_MIP_POINT;
        desc.AddressU = desc.AddressV = desc.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
        break;
    case GfxSamplerPreset::LinearWrap:
        desc.Filter   = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        desc.AddressU = desc.AddressV = desc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
        break;
    case GfxSamplerPreset::LinearClamp:
        desc.Filter   = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        desc.AddressU = desc.AddressV = desc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        break;
    case GfxSamplerPreset::LinearBorder:
        desc.Filter   = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        desc.AddressU = desc.AddressV = desc.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
        break;
    case GfxSamplerPreset::AnisotropicWrap:
        desc.Filter        = D3D11_FILTER_ANISOTROPIC;
        desc.MaxAnisotropy = 16;
        desc.AddressU = desc.AddressV = desc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
        break;
    case GfxSamplerPreset::AnisotropicClamp:
        desc.Filter        = D3D11_FILTER_ANISOTROPIC;
        desc.MaxAnisotropy = 16;
        desc.AddressU = desc.AddressV = desc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        break;
    default: // PointWrap
        desc.Filter   = D3D11_FILTER_MIN_MAG_MIP_POINT;
        desc.AddressU = desc.AddressV = desc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
        break;
    }

    Microsoft::WRL::ComPtr<ID3D11SamplerState> state;
    DX::ThrowIfFailed(dev->CreateSamplerState(&desc, state.GetAddressOf()));
    return state;
}

} // namespace DemoParticles
