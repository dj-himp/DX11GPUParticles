#pragma once

namespace DemoParticles
{

class GfxTexture2D
{
public:
    virtual ~GfxTexture2D() = default;
    GfxTexture2D(const GfxTexture2D&) = delete;
    GfxTexture2D& operator=(const GfxTexture2D&) = delete;

    // Returns the underlying SRV pointer (as void*) for use with ImGui::Image.
    virtual void* GetNativeHandle() const { return nullptr; }

protected:
    GfxTexture2D() = default;
};

class GfxTexture3D
{
public:
    virtual ~GfxTexture3D() = default;
    GfxTexture3D(const GfxTexture3D&) = delete;
    GfxTexture3D& operator=(const GfxTexture3D&) = delete;
protected:
    GfxTexture3D() = default;
};

class GfxRenderTarget
{
public:
    virtual ~GfxRenderTarget() = default;
    GfxRenderTarget(const GfxRenderTarget&) = delete;
    GfxRenderTarget& operator=(const GfxRenderTarget&) = delete;
protected:
    GfxRenderTarget() = default;
};

class GfxDepthTarget
{
public:
    virtual ~GfxDepthTarget() = default;
    GfxDepthTarget(const GfxDepthTarget&) = delete;
    GfxDepthTarget& operator=(const GfxDepthTarget&) = delete;
protected:
    GfxDepthTarget() = default;
};

} // namespace DemoParticles
