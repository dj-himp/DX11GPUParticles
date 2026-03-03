#pragma once

#include <cstdint>

namespace DemoParticles
{

// ---------------------------------------------------------------------------
// Formats

enum class GfxFormat
{
    Unknown,
    R8G8B8A8_UNORM,
    B8G8R8A8_UNORM_SRGB,
    R16G16B16A16_FLOAT,
    R32_UINT,
    R32_FLOAT,
    R32G32_FLOAT,
    R32G32B32_FLOAT,
    R32G32B32A32_FLOAT,
    D32_FLOAT,
    R8G8B8A8_UINT,
};

// ---------------------------------------------------------------------------
// Shader stages (bitmask)

enum GfxShaderStage : uint32_t
{
    GfxStage_VS  = 1 << 0,
    GfxStage_GS  = 1 << 1,
    GfxStage_PS  = 1 << 2,
    GfxStage_CS  = 1 << 3,
    GfxStage_All = 0xF,
};

// ---------------------------------------------------------------------------
// Buffer

enum class GfxBufferUsage
{
    ConstantBuffer,       // D3D11_BIND_CONSTANT_BUFFER
    StructuredReadWrite,  // structured buffer + SRV + UAV
    AppendConsume,        // structured buffer + SRV + plain UAV + append UAV (APPEND flag)
    CounterBuffer,        // structured buffer + SRV + plain UAV + counter UAV (COUNTER flag)
    IndirectArgs,         // DRAWINDIRECT_ARGS | UAV R32_UINT
    Staging,              // CPU_READ readback (for counter)
    VertexBuffer,         // D3D11_BIND_VERTEX_BUFFER, immutable (requires initialData)
    IndexBuffer,          // D3D11_BIND_INDEX_BUFFER,  immutable (requires initialData)
};

struct GfxBufferDesc
{
    uint32_t       byteWidth       = 0;
    uint32_t       structureStride = 0;   // 0 for ConstantBuffer
    GfxBufferUsage usage           = GfxBufferUsage::ConstantBuffer;
    const void*    initialData     = nullptr;
    const char*    debugName       = nullptr;
};

// ---------------------------------------------------------------------------
// Texture

struct GfxTextureDesc
{
    uint32_t  width      = 1;
    uint32_t  height     = 1;
    uint32_t  depth      = 1;       // >1 => Texture3D
    uint32_t  mipLevels  = 1;
    GfxFormat format     = GfxFormat::R8G8B8A8_UNORM;
    bool      isRenderTarget = false;
    bool      hasUAV         = false;
    const void* initialData  = nullptr;
    uint32_t    pitch        = 0;
    uint32_t    slicePitch   = 0;
};

// ---------------------------------------------------------------------------
// Render states

enum class GfxBlendPreset  { Opaque, AlphaBlend, Additive, NonPremultiplied };
enum class GfxDepthPreset  { None, Default, ReadOnly };
enum class GfxRasterPreset { CullNone, CullCCW, CullCW, Wireframe };
enum class GfxSamplerPreset{ PointWrap, PointClamp, PointBorder,
                             LinearWrap, LinearClamp, LinearBorder,
                             AnisotropicWrap, AnisotropicClamp };
enum class GfxTopology     { PointList, LineList, TriangleList };

struct GfxRenderStateDesc
{
    GfxBlendPreset  blend  = GfxBlendPreset::Opaque;
    GfxDepthPreset  depth  = GfxDepthPreset::Default;
    GfxRasterPreset raster = GfxRasterPreset::CullCCW;

    bool operator==(const GfxRenderStateDesc&) const = default;
};

} // namespace DemoParticles
