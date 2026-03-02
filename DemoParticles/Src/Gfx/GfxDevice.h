#pragma once

#include "GfxCommon.h"
#include "GfxBuffer.h"
#include "GfxTexture.h"
#include "GfxShader.h"
#include "GfxContext.h"
#include <memory>
#include <cstdint>

// Win32 forward decl
struct HWND__;
using HWND = HWND__*;

namespace DemoParticles
{

// Callback interface for device lost / restored events
class IGfxDeviceNotify
{
public:
    virtual void OnDeviceLost()     = 0;
    virtual void OnDeviceRestored() = 0;
protected:
    ~IGfxDeviceNotify() = default;
};

class GfxDevice
{
public:
    virtual ~GfxDevice() = default;

    // -----------------------------------------------------------------------
    // Lifecycle

    virtual void Init(HWND, int width, int height)   = 0;
    virtual bool WindowSizeChanged(int w, int h)     = 0;
    virtual void Present()                           = 0;
    virtual void RegisterNotify(IGfxDeviceNotify*)   = 0;
    virtual GfxContext* GetContext()                 = 0;
    virtual uint32_t GetWidth()  const               = 0;
    virtual uint32_t GetHeight() const               = 0;

    // -----------------------------------------------------------------------
    // Resource creation

    virtual std::unique_ptr<GfxBuffer>       CreateBuffer(const GfxBufferDesc&)          = 0;
    virtual std::unique_ptr<GfxTexture2D>    CreateTexture2D(const GfxTextureDesc&)       = 0;
    virtual std::unique_ptr<GfxTexture3D>    CreateTexture3D(const GfxTextureDesc&)       = 0;
    virtual std::unique_ptr<GfxRenderTarget> CreateRenderTarget(uint32_t w, uint32_t h,
                                                                 GfxFormat fmt)           = 0;
    virtual std::unique_ptr<GfxDepthTarget>  CreateDepthTarget(uint32_t w, uint32_t h)   = 0;
    virtual std::unique_ptr<GfxTexture2D>    LoadTextureDDS(const std::wstring& path)     = 0;

    // -----------------------------------------------------------------------
    // Shader creation

    virtual std::unique_ptr<GfxComputeShader>  CreateComputeShader()  = 0;
    virtual std::unique_ptr<GfxVertexShader>   CreateVertexShader()   = 0;
    virtual std::unique_ptr<GfxGeometryShader> CreateGeometryShader() = 0;
    virtual std::unique_ptr<GfxPixelShader>    CreatePixelShader()    = 0;

    // -----------------------------------------------------------------------
    // Pipeline state cache (stable pointers, owned by device)

    virtual GfxRenderState*  GetRenderState (const GfxRenderStateDesc&) = 0;
    virtual GfxSamplerState* GetSamplerState(GfxSamplerPreset)          = 0;

    // -----------------------------------------------------------------------
    // Back-buffer access

    virtual GfxRenderTarget* GetBackBufferRenderTarget() = 0;
    virtual GfxDepthTarget*  GetBackBufferDepthTarget()  = 0;

protected:
    GfxDevice() = default;
};

} // namespace DemoParticles
