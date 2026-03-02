#pragma once

#include "Gfx/GfxTexture.h"
#include <wrl/client.h>
#include <d3d11_1.h>

namespace DemoParticles
{

class DX11Texture2D final : public GfxTexture2D
{
public:
    ~DX11Texture2D() override = default;
    DX11Texture2D() = default;

    // Returns SRV as void* for ImGui::Image
    void* GetNativeHandle() const override { return m_srv.Get(); }

    Microsoft::WRL::ComPtr<ID3D11Texture2D>           m_texture;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>  m_srv;
    Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> m_uav;   // only if hasUAV
};

class DX11Texture3D final : public GfxTexture3D
{
public:
    ~DX11Texture3D() override = default;
    DX11Texture3D() = default;

    Microsoft::WRL::ComPtr<ID3D11Texture3D>           m_texture;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>  m_srv;
    Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> m_uav;
};

class DX11RenderTarget final : public GfxRenderTarget
{
public:
    ~DX11RenderTarget() override = default;
    DX11RenderTarget() = default;

    Microsoft::WRL::ComPtr<ID3D11Texture2D>           m_texture;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView>    m_rtv;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>  m_srv;
};

class DX11DepthTarget final : public GfxDepthTarget
{
public:
    ~DX11DepthTarget() override = default;
    DX11DepthTarget() = default;

    Microsoft::WRL::ComPtr<ID3D11Texture2D>        m_texture;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> m_dsv;
};

} // namespace DemoParticles
