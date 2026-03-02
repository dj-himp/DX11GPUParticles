#pragma once

#include "Gfx/GfxDevice.h"
#include "DX11RenderStates.h"
#include "DX11Texture.h"
#include <memory>
#include <string>

// Forward declarations — keeps DeviceResources out of this header
namespace DX { class DeviceResources; }
struct HWND__;

namespace DemoParticles
{
    class DX11Context;

    class DX11Device final : public GfxDevice, public DX::IDeviceNotify
    {
    public:
        DX11Device();
        ~DX11Device() override;

        // -----------------------------------------------------------------------
        // GfxDevice

        void Init(HWND window, int width, int height) override;
        bool WindowSizeChanged(int w, int h)          override;
        void Present()                                override;
        void RegisterNotify(IGfxDeviceNotify*)        override;
        GfxContext* GetContext()                      override;
        uint32_t GetWidth()  const                    override;
        uint32_t GetHeight() const                    override;

        std::unique_ptr<GfxBuffer>       CreateBuffer(const GfxBufferDesc&)          override;
        std::unique_ptr<GfxTexture2D>    CreateTexture2D(const GfxTextureDesc&)       override;
        std::unique_ptr<GfxTexture3D>    CreateTexture3D(const GfxTextureDesc&)       override;
        std::unique_ptr<GfxRenderTarget> CreateRenderTarget(uint32_t w, uint32_t h,
                                                             GfxFormat fmt)           override;
        std::unique_ptr<GfxDepthTarget>  CreateDepthTarget(uint32_t w, uint32_t h)   override;
        std::unique_ptr<GfxTexture2D>    LoadTextureDDS(const std::wstring& path)     override;

        std::unique_ptr<GfxComputeShader>  CreateComputeShader()  override;
        std::unique_ptr<GfxVertexShader>   CreateVertexShader()   override;
        std::unique_ptr<GfxGeometryShader> CreateGeometryShader() override;
        std::unique_ptr<GfxPixelShader>    CreatePixelShader()    override;

        GfxRenderState*  GetRenderState (const GfxRenderStateDesc&) override;
        GfxSamplerState* GetSamplerState(GfxSamplerPreset)          override;

        GfxRenderTarget* GetBackBufferRenderTarget() override;
        GfxDepthTarget*  GetBackBufferDepthTarget()  override;

        // -----------------------------------------------------------------------
        // IDeviceNotify (internal, forwards to IGfxDeviceNotify)

        void OnDeviceLost()     override;
        void OnDeviceRestored() override;

        // -----------------------------------------------------------------------
        // Escape hatches for non-migrated code (ImGui, GpuProfiler, MeshFactory, etc.)

        ID3D11Device1*        GetRawDevice()        const;
        ID3D11DeviceContext1* GetRawContext()        const;
        DX::DeviceResources*  GetDeviceResources()  const;

    private:
        std::unique_ptr<DX::DeviceResources> m_dr;
        std::unique_ptr<DX11Context>         m_context;
        DX11RenderStates                     m_renderStates;
        IGfxDeviceNotify*                    m_notify = nullptr;

        // Back-buffer wrappers (rebuilt on window resize / device restore)
        std::unique_ptr<DX11RenderTarget>    m_backBufferRT;
        std::unique_ptr<DX11DepthTarget>     m_backBufferDS;

        void RebuildBackBufferWrappers();
    };

} // namespace DemoParticles
