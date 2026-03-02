#pragma once

#include "Gfx/GfxShader.h"    // GfxRenderState, GfxSamplerState
#include "Gfx/GfxCommon.h"
#include <wrl/client.h>
#include <d3d11_1.h>
#include <unordered_map>
#include <memory>

namespace DemoParticles
{

// Concrete render state — holds the three DX11 state objects
class DX11RenderState final : public GfxRenderState
{
public:
    Microsoft::WRL::ComPtr<ID3D11BlendState>        blendState;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthState;
    Microsoft::WRL::ComPtr<ID3D11RasterizerState>   rasterState;
};

// Concrete sampler state
class DX11SamplerState final : public GfxSamplerState
{
public:
    Microsoft::WRL::ComPtr<ID3D11SamplerState> samplerState;
};

// Cache — owned by DX11Device
class DX11RenderStates
{
public:
    void Init(ID3D11Device1* device);

    GfxRenderState*  GetRenderState (const GfxRenderStateDesc& desc);
    GfxSamplerState* GetSamplerState(GfxSamplerPreset preset);

private:
    static Microsoft::WRL::ComPtr<ID3D11BlendState>
        CreateBlend(ID3D11Device1* dev, GfxBlendPreset);

    static Microsoft::WRL::ComPtr<ID3D11DepthStencilState>
        CreateDepth(ID3D11Device1* dev, GfxDepthPreset);

    static Microsoft::WRL::ComPtr<ID3D11RasterizerState>
        CreateRaster(ID3D11Device1* dev, GfxRasterPreset);

    static Microsoft::WRL::ComPtr<ID3D11SamplerState>
        CreateSampler(ID3D11Device1* dev, GfxSamplerPreset);

    ID3D11Device1* m_device = nullptr;

    struct RenderStateDescHash {
        size_t operator()(const GfxRenderStateDesc& d) const noexcept {
            size_t h = static_cast<size_t>(d.blend);
            h = h * 31 + static_cast<size_t>(d.depth);
            h = h * 31 + static_cast<size_t>(d.raster);
            return h;
        }
    };

    std::unordered_map<GfxRenderStateDesc,
                       std::unique_ptr<DX11RenderState>,
                       RenderStateDescHash> m_renderStates;

    std::unordered_map<int, std::unique_ptr<DX11SamplerState>> m_samplers;
};

} // namespace DemoParticles
