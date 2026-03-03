#pragma once

#include "Gfx/GfxContext.h"
#include <wrl/client.h>
#include <d3d11_1.h>
#include <memory>

namespace DemoParticles
{
    class SortLib;

    class DX11Context final : public GfxContext
    {
    public:
        explicit DX11Context(ID3D11Device1* device, ID3D11DeviceContext1* ctx);
        ~DX11Context() override;

        void Barrier(GfxBuffer*)    override { /* no-op DX11 */ }
        void Barrier(GfxTexture2D*) override { /* no-op DX11 */ }

        void UpdateConstantBuffer(GfxBuffer*, const void* data, uint32_t size) override;
        void BindConstantBuffer(uint32_t slot, GfxBuffer*, uint32_t stageMask) override;

        void SetComputeShader(GfxComputeShader*) override;

        void BindComputeSRV(uint32_t slot, GfxBuffer*)       override;
        void BindComputeSRV(uint32_t slot, GfxTexture2D*)    override;
        void BindComputeSRV(uint32_t slot, GfxTexture3D*)    override;
        void BindComputeSRV(uint32_t slot, GfxRenderTarget*) override;
        void BindComputeUAV(uint32_t slot, GfxBuffer*,
                            bool appendMode = false,
                            uint32_t initialCount = UINT32_MAX) override;
        void UnbindComputeUAV(uint32_t slot) override;
        void UnbindComputeSRV(uint32_t slot) override;

        void Dispatch(uint32_t x, uint32_t y, uint32_t z) override;
        void DispatchIndirect(GfxBuffer* args, uint32_t byteOffset = 0) override;

        void SortStructuredBuffer(GfxBuffer* sortBuffer,
                                  GfxBuffer* countBuffer,
                                  uint32_t   maxElements) override;

        void CopyStructureCount(GfxBuffer* dst, uint32_t dstOffset,
                                GfxBuffer* srcUAV) override;
        int  ReadCounter(GfxBuffer* stagingDst) override;

        void SetVertexShader  (GfxVertexShader*)   override;
        void SetGeometryShader(GfxGeometryShader*) override;
        void SetPixelShader   (GfxPixelShader*)    override;

        void SetRenderState(GfxRenderState*) override;
        void SetSampler(uint32_t slot, GfxSamplerState*, uint32_t stageMask) override;
        void SetTopology(GfxTopology) override;
        void SetViewport(float x, float y, float w, float h) override;

        void BindVSSRV(uint32_t slot, GfxBuffer*)       override;
        void UnbindVSSRV(uint32_t slot)                 override;
        void BindPSSRV(uint32_t slot, GfxTexture2D*)    override;
        void BindPSSRV(uint32_t slot, GfxTexture3D*)    override;
        void BindPSSRV(uint32_t slot, GfxRenderTarget*) override;
        void BindGSSRV(uint32_t slot, GfxBuffer*)       override;
        void UnbindPSSRV(uint32_t slot)                 override;

        void SetRenderTargets(uint32_t count, GfxRenderTarget* const* rtvs,
                              GfxDepthTarget* dsv = nullptr) override;
        void SetBackBufferRenderTarget() override;
        void ClearRenderTarget(GfxRenderTarget*, float r, float g,
                               float b, float a) override;
        void ClearDepth(GfxDepthTarget*, float depth = 1.0f) override;

        void SetVertexBuffer(uint32_t slot, GfxBuffer*, uint32_t stride, uint32_t offset = 0) override;
        void SetIndexBuffer(GfxBuffer*, bool is32bit = true) override;
        void DrawIndexed(uint32_t indexCount, uint32_t startIndex = 0, int32_t baseVertex = 0) override;

        void DrawInstanced(uint32_t vCount, uint32_t iCount,
                           uint32_t startV = 0, uint32_t startI = 0) override;
        void DrawInstancedIndirect(GfxBuffer* args, uint32_t byteOffset = 0) override;

        // Called by DX11Device when back buffer changes
        void SetBackBufferRefs(ID3D11RenderTargetView* rtv,
                               ID3D11DepthStencilView* dsv);

    private:
        ID3D11Device1*        m_device;
        ID3D11DeviceContext1* m_ctx;

        // Back-buffer refs (not owned)
        ID3D11RenderTargetView* m_backRTV = nullptr;
        ID3D11DepthStencilView* m_backDSV = nullptr;

        // SortLib (lazy init on first SortStructuredBuffer call)
        std::unique_ptr<SortLib> m_sortLib;
    };

} // namespace DemoParticles
