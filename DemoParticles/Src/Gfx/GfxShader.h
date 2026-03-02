#pragma once

#include "GfxCommon.h"
#include <cstdint>

namespace DemoParticles
{

struct GfxInputElement
{
    const char*  semanticName;
    uint32_t     semanticIndex;
    GfxFormat    format;
    uint32_t     alignedByteOffset; // UINT32_MAX = append-aligned
};

class GfxComputeShader
{
public:
    virtual ~GfxComputeShader() = default;
    virtual void load(const std::wstring& csoPath) = 0;

    GfxComputeShader(const GfxComputeShader&) = delete;
    GfxComputeShader& operator=(const GfxComputeShader&) = delete;
protected:
    GfxComputeShader() = default;
};

class GfxVertexShader
{
public:
    virtual ~GfxVertexShader() = default;
    virtual void load(const std::wstring& csoPath,
                      const GfxInputElement* layout = nullptr,
                      uint32_t count = 0) = 0;

    GfxVertexShader(const GfxVertexShader&) = delete;
    GfxVertexShader& operator=(const GfxVertexShader&) = delete;
protected:
    GfxVertexShader() = default;
};

class GfxGeometryShader
{
public:
    virtual ~GfxGeometryShader() = default;
    virtual void load(const std::wstring& csoPath) = 0;   // empty path = no GS

    GfxGeometryShader(const GfxGeometryShader&) = delete;
    GfxGeometryShader& operator=(const GfxGeometryShader&) = delete;
protected:
    GfxGeometryShader() = default;
};

class GfxPixelShader
{
public:
    virtual ~GfxPixelShader() = default;
    virtual void load(const std::wstring& csoPath) = 0;

    GfxPixelShader(const GfxPixelShader&) = delete;
    GfxPixelShader& operator=(const GfxPixelShader&) = delete;
protected:
    GfxPixelShader() = default;
};

// Opaque handles returned by GfxDevice::GetRenderState / GetSamplerState
class GfxRenderState
{
public:
    virtual ~GfxRenderState() = default;
protected:
    GfxRenderState() = default;
};

class GfxSamplerState
{
public:
    virtual ~GfxSamplerState() = default;
protected:
    GfxSamplerState() = default;
};

} // namespace DemoParticles
