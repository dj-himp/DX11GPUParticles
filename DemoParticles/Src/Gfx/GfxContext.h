#pragma once

#include "GfxCommon.h"
#include <cstdint>

namespace DemoParticles
{

class GfxBuffer;
class GfxTexture2D;
class GfxTexture3D;
class GfxRenderTarget;
class GfxDepthTarget;
class GfxComputeShader;
class GfxVertexShader;
class GfxGeometryShader;
class GfxPixelShader;
class GfxRenderState;
class GfxSamplerState;

class GfxContext
{
public:
    virtual ~GfxContext() = default;

    // Barriers — no-op in DX11, mandatory in DX12.
    // Caller MUST call between compute-write and graphics-read.
    virtual void Barrier(GfxBuffer*)    = 0;
    virtual void Barrier(GfxTexture2D*) = 0;

    // Constant buffer upload + bind
    virtual void UpdateConstantBuffer(GfxBuffer*, const void* data, uint32_t size) = 0;
    virtual void BindConstantBuffer(uint32_t slot, GfxBuffer*, uint32_t stageMask) = 0;

    // Compute pipeline
    virtual void SetComputeShader(GfxComputeShader*) = 0;  // nullptr = unbind

    virtual void BindComputeSRV(uint32_t slot, GfxBuffer*)       = 0;
    virtual void BindComputeSRV(uint32_t slot, GfxTexture2D*)    = 0;
    virtual void BindComputeSRV(uint32_t slot, GfxTexture3D*)    = 0;
    virtual void BindComputeSRV(uint32_t slot, GfxRenderTarget*) = 0;  // bind RT as SRV

    // appendMode=true uses the append-UAV; initialCount is passed to OMSetRenderTargetsAndUnorderedAccessViews
    virtual void BindComputeUAV(uint32_t slot, GfxBuffer*,
                                bool appendMode = false,
                                uint32_t initialCount = UINT32_MAX) = 0;
    virtual void UnbindComputeUAV(uint32_t slot) = 0;
    virtual void UnbindComputeSRV(uint32_t slot) = 0;

    virtual void Dispatch(uint32_t x, uint32_t y, uint32_t z) = 0;
    virtual void DispatchIndirect(GfxBuffer* args, uint32_t byteOffset = 0) = 0;

    // Bitonic sort (AMD SortLib encapsulated)
    virtual void SortStructuredBuffer(GfxBuffer* sortBuffer,
                                      GfxBuffer* countBuffer,
                                      uint32_t   maxElements) = 0;

    // Counter readback (DX11: CopyStructureCount + Map)
    virtual void CopyStructureCount(GfxBuffer* dst, uint32_t dstOffset,
                                    GfxBuffer* srcUAV) = 0;
    virtual int  ReadCounter(GfxBuffer* stagingDst) = 0;

    // Graphics shaders
    virtual void SetVertexShader  (GfxVertexShader*)   = 0;
    virtual void SetGeometryShader(GfxGeometryShader*) = 0;
    virtual void SetPixelShader   (GfxPixelShader*)    = 0;

    // Graphics state
    virtual void SetRenderState(GfxRenderState*) = 0;
    virtual void SetSampler(uint32_t slot, GfxSamplerState*, uint32_t stageMask) = 0;
    virtual void SetTopology(GfxTopology) = 0;
    virtual void SetViewport(float x, float y, float w, float h) = 0;

    // Bind SRVs to VS / PS
    virtual void BindVSSRV(uint32_t slot, GfxBuffer*)       = 0;
    virtual void UnbindVSSRV(uint32_t slot)                 = 0;
    virtual void BindPSSRV(uint32_t slot, GfxTexture2D*)    = 0;
    virtual void BindPSSRV(uint32_t slot, GfxTexture3D*)    = 0;
    virtual void BindPSSRV(uint32_t slot, GfxRenderTarget*) = 0;  // bind RT as SRV in PS
    virtual void BindGSSRV(uint32_t slot, GfxBuffer*)       = 0;
    virtual void UnbindPSSRV(uint32_t slot)                 = 0;

    // Render targets
    virtual void SetRenderTargets(uint32_t count, GfxRenderTarget* const* rtvs,
                                  GfxDepthTarget* dsv = nullptr) = 0;
    virtual void SetBackBufferRenderTarget() = 0;
    virtual void ClearRenderTarget(GfxRenderTarget*, float r, float g,
                                   float b, float a) = 0;
    virtual void ClearDepth(GfxDepthTarget*, float depth = 1.0f) = 0;

    // Draw
    // Indexed mesh draw
    virtual void SetVertexBuffer(uint32_t slot, GfxBuffer*, uint32_t stride, uint32_t offset = 0) = 0;
    virtual void SetIndexBuffer(GfxBuffer*, bool is32bit = true) = 0;
    virtual void DrawIndexed(uint32_t indexCount, uint32_t startIndex = 0, int32_t baseVertex = 0) = 0;

    virtual void DrawInstanced(uint32_t vCount, uint32_t iCount,
                               uint32_t startV = 0, uint32_t startI = 0) = 0;
    virtual void DrawInstancedIndirect(GfxBuffer* args, uint32_t byteOffset = 0) = 0;

protected:
    GfxContext() = default;
};

} // namespace DemoParticles
