#include "pch.h"
#include "DX11Context.h"
#include "DX11Buffer.h"
#include "DX11Texture.h"
#include "DX11Shader.h"
#include "DX11RenderStates.h"
#include "Common/SortLib.h"
#include "Common/DirectXHelper.h"

namespace DemoParticles
{

DX11Context::DX11Context(ID3D11Device1* device, ID3D11DeviceContext1* ctx)
    : m_device(device), m_ctx(ctx)
{}

DX11Context::~DX11Context() = default;

// ---------------------------------------------------------------------------
// Constant buffers

void DX11Context::UpdateConstantBuffer(GfxBuffer* buf, const void* data, uint32_t /*size*/)
{
    auto* b = static_cast<DX11Buffer*>(buf);
    m_ctx->UpdateSubresource(b->m_buffer.Get(), 0, nullptr, data, 0, 0);
}

void DX11Context::BindConstantBuffer(uint32_t slot, GfxBuffer* buf, uint32_t mask)
{
    ID3D11Buffer* raw = static_cast<DX11Buffer*>(buf)->m_buffer.Get();
    if (mask & GfxStage_CS) m_ctx->CSSetConstantBuffers(slot, 1, &raw);
    if (mask & GfxStage_VS) m_ctx->VSSetConstantBuffers(slot, 1, &raw);
    if (mask & GfxStage_GS) m_ctx->GSSetConstantBuffers(slot, 1, &raw);
    if (mask & GfxStage_PS) m_ctx->PSSetConstantBuffers(slot, 1, &raw);
}

// ---------------------------------------------------------------------------
// Compute

void DX11Context::SetComputeShader(GfxComputeShader* shader)
{
    if (shader)
        m_ctx->CSSetShader(static_cast<DX11ComputeShader*>(shader)->getShader(), nullptr, 0);
    else
        m_ctx->CSSetShader(nullptr, nullptr, 0);
}

void DX11Context::BindComputeSRV(uint32_t slot, GfxBuffer* buf)
{
    auto* raw = static_cast<DX11Buffer*>(buf)->m_srv.Get();
    m_ctx->CSSetShaderResources(slot, 1, &raw);
}

void DX11Context::BindComputeSRV(uint32_t slot, GfxTexture2D* tex)
{
    auto* raw = static_cast<DX11Texture2D*>(tex)->m_srv.Get();
    m_ctx->CSSetShaderResources(slot, 1, &raw);
}

void DX11Context::BindComputeSRV(uint32_t slot, GfxTexture3D* tex)
{
    auto* raw = static_cast<DX11Texture3D*>(tex)->m_srv.Get();
    m_ctx->CSSetShaderResources(slot, 1, &raw);
}

void DX11Context::BindComputeSRV(uint32_t slot, GfxRenderTarget* rt)
{
    auto* raw = static_cast<DX11RenderTarget*>(rt)->m_srv.Get();
    m_ctx->CSSetShaderResources(slot, 1, &raw);
}

void DX11Context::BindComputeUAV(uint32_t slot, GfxBuffer* buf, bool appendMode, uint32_t initialCount)
{
    auto* dx11 = static_cast<DX11Buffer*>(buf);
    ID3D11UnorderedAccessView* uav;
    if (appendMode)
    {
        // Prefer APPEND UAV; fall back to COUNTER UAV (CounterBuffer usage)
        uav = dx11->m_appendUAV ? dx11->m_appendUAV.Get() : dx11->m_counterUAV.Get();
    }
    else
    {
        uav = dx11->m_uav.Get();
    }
    UINT cnt = initialCount;
    m_ctx->CSSetUnorderedAccessViews(slot, 1, &uav, &cnt);
}

void DX11Context::UnbindComputeUAV(uint32_t slot)
{
    ID3D11UnorderedAccessView* nullUAV = nullptr;
    UINT cnt = 0;
    m_ctx->CSSetUnorderedAccessViews(slot, 1, &nullUAV, &cnt);
}

void DX11Context::UnbindComputeSRV(uint32_t slot)
{
    ID3D11ShaderResourceView* nullSRV = nullptr;
    m_ctx->CSSetShaderResources(slot, 1, &nullSRV);
}

void DX11Context::Dispatch(uint32_t x, uint32_t y, uint32_t z)
{
    m_ctx->Dispatch(x, y, z);
}

void DX11Context::DispatchIndirect(GfxBuffer* args, uint32_t byteOffset)
{
    m_ctx->DispatchIndirect(static_cast<DX11Buffer*>(args)->m_buffer.Get(), byteOffset);
}

// ---------------------------------------------------------------------------
// Sort

void DX11Context::SortStructuredBuffer(GfxBuffer* sortBuffer,
                                        GfxBuffer* countBuffer,
                                        uint32_t   maxElements)
{
    if (!m_sortLib)
    {
        m_sortLib = std::make_unique<SortLib>();
        m_sortLib->init(m_device, m_ctx);
    }

    auto* sortBuf  = static_cast<DX11Buffer*>(sortBuffer);
    auto* countBuf = static_cast<DX11Buffer*>(countBuffer);

    m_sortLib->run(maxElements, sortBuf->m_uav.Get(), countBuf->m_buffer.Get());
}

// ---------------------------------------------------------------------------
// Counter readback

void DX11Context::CopyStructureCount(GfxBuffer* dst, uint32_t dstOffset, GfxBuffer* srcUAV)
{
    auto* dstBuf = static_cast<DX11Buffer*>(dst);
    auto* srcBuf = static_cast<DX11Buffer*>(srcUAV);
    // CounterBuffer usage has m_counterUAV; AppendConsume has m_appendUAV
    ID3D11UnorderedAccessView* uav = srcBuf->m_counterUAV
        ? srcBuf->m_counterUAV.Get()
        : srcBuf->m_appendUAV.Get();
    m_ctx->CopyStructureCount(dstBuf->m_buffer.Get(), dstOffset, uav);
}

int DX11Context::ReadCounter(GfxBuffer* stagingDst)
{
    auto* buf = static_cast<DX11Buffer*>(stagingDst);

    D3D11_MAPPED_SUBRESOURCE mapped = {};
    DX::ThrowIfFailed(m_ctx->Map(buf->m_buffer.Get(), 0, D3D11_MAP_READ, 0, &mapped));
    int count = *static_cast<const int*>(mapped.pData);
    m_ctx->Unmap(buf->m_buffer.Get(), 0);
    return count;
}

// ---------------------------------------------------------------------------
// Graphics shaders

void DX11Context::SetVertexShader(GfxVertexShader* vs)
{
    if (vs)
    {
        auto* dx11 = static_cast<DX11VertexShader*>(vs);
        m_ctx->VSSetShader(dx11->getShader(), nullptr, 0);
        m_ctx->IASetInputLayout(dx11->getInputLayout());
    }
    else
    {
        m_ctx->VSSetShader(nullptr, nullptr, 0);
        m_ctx->IASetInputLayout(nullptr);
    }
}

void DX11Context::SetGeometryShader(GfxGeometryShader* gs)
{
    if (gs)
        m_ctx->GSSetShader(static_cast<DX11GeometryShader*>(gs)->getShader(), nullptr, 0);
    else
        m_ctx->GSSetShader(nullptr, nullptr, 0);
}

void DX11Context::SetPixelShader(GfxPixelShader* ps)
{
    if (ps)
        m_ctx->PSSetShader(static_cast<DX11PixelShader*>(ps)->getShader(), nullptr, 0);
    else
        m_ctx->PSSetShader(nullptr, nullptr, 0);
}

// ---------------------------------------------------------------------------
// Graphics state

void DX11Context::SetRenderState(GfxRenderState* rs)
{
    auto* dx11 = static_cast<DX11RenderState*>(rs);
    float blendFactor[4] = {};
    m_ctx->OMSetBlendState       (dx11->blendState.Get(),  blendFactor, 0xFFFFFFFF);
    m_ctx->OMSetDepthStencilState(dx11->depthState.Get(),  0);
    m_ctx->RSSetState            (dx11->rasterState.Get());
}

void DX11Context::SetSampler(uint32_t slot, GfxSamplerState* ss, uint32_t mask)
{
    ID3D11SamplerState* raw = static_cast<DX11SamplerState*>(ss)->samplerState.Get();
    if (mask & GfxStage_VS) m_ctx->VSSetSamplers(slot, 1, &raw);
    if (mask & GfxStage_GS) m_ctx->GSSetSamplers(slot, 1, &raw);
    if (mask & GfxStage_PS) m_ctx->PSSetSamplers(slot, 1, &raw);
    if (mask & GfxStage_CS) m_ctx->CSSetSamplers(slot, 1, &raw);
}

void DX11Context::SetTopology(GfxTopology topo)
{
    D3D11_PRIMITIVE_TOPOLOGY d;
    switch (topo)
    {
    case GfxTopology::LineList:      d = D3D11_PRIMITIVE_TOPOLOGY_LINELIST;     break;
    case GfxTopology::TriangleList:  d = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST; break;
    default:                         d = D3D11_PRIMITIVE_TOPOLOGY_POINTLIST;    break;
    }
    m_ctx->IASetPrimitiveTopology(d);
}

void DX11Context::SetViewport(float x, float y, float w, float h)
{
    D3D11_VIEWPORT vp = {};
    vp.TopLeftX = x;
    vp.TopLeftY = y;
    vp.Width    = w;
    vp.Height   = h;
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;
    m_ctx->RSSetViewports(1, &vp);
}

// ---------------------------------------------------------------------------
// SRV bindings

void DX11Context::BindVSSRV(uint32_t slot, GfxBuffer* buf)
{
    auto* raw = static_cast<DX11Buffer*>(buf)->m_srv.Get();
    m_ctx->VSSetShaderResources(slot, 1, &raw);
}

void DX11Context::UnbindVSSRV(uint32_t slot)
{
    ID3D11ShaderResourceView* nullSRV = nullptr;
    m_ctx->VSSetShaderResources(slot, 1, &nullSRV);
}

void DX11Context::BindPSSRV(uint32_t slot, GfxTexture2D* tex)
{
    auto* raw = static_cast<DX11Texture2D*>(tex)->m_srv.Get();
    m_ctx->PSSetShaderResources(slot, 1, &raw);
}

void DX11Context::BindPSSRV(uint32_t slot, GfxTexture3D* tex)
{
    auto* raw = static_cast<DX11Texture3D*>(tex)->m_srv.Get();
    m_ctx->PSSetShaderResources(slot, 1, &raw);
}

void DX11Context::BindGSSRV(uint32_t slot, GfxBuffer* buf)
{
    auto* raw = static_cast<DX11Buffer*>(buf)->m_srv.Get();
    m_ctx->GSSetShaderResources(slot, 1, &raw);
}

void DX11Context::BindPSSRV(uint32_t slot, GfxRenderTarget* rt)
{
    auto* raw = static_cast<DX11RenderTarget*>(rt)->m_srv.Get();
    m_ctx->PSSetShaderResources(slot, 1, &raw);
}

void DX11Context::UnbindPSSRV(uint32_t slot)
{
    ID3D11ShaderResourceView* nullSRV = nullptr;
    m_ctx->PSSetShaderResources(slot, 1, &nullSRV);
}

// ---------------------------------------------------------------------------
// Render targets

void DX11Context::SetRenderTargets(uint32_t count, GfxRenderTarget* const* rtvs, GfxDepthTarget* dsv)
{
    std::vector<ID3D11RenderTargetView*> rawRTVs(count, nullptr);
    for (uint32_t i = 0; i < count; ++i)
        rawRTVs[i] = static_cast<const DX11RenderTarget*>(rtvs[i])->m_rtv.Get();

    ID3D11DepthStencilView* rawDSV = dsv
        ? static_cast<DX11DepthTarget*>(dsv)->m_dsv.Get()
        : nullptr;

    m_ctx->OMSetRenderTargets(count, rawRTVs.data(), rawDSV);
}

void DX11Context::SetBackBufferRenderTarget()
{
    m_ctx->OMSetRenderTargets(1, &m_backRTV, m_backDSV);
}

void DX11Context::ClearRenderTarget(GfxRenderTarget* rt, float r, float g, float b, float a)
{
    float c[4] = { r, g, b, a };
    m_ctx->ClearRenderTargetView(static_cast<DX11RenderTarget*>(rt)->m_rtv.Get(), c);
}

void DX11Context::ClearDepth(GfxDepthTarget* dt, float depth)
{
    m_ctx->ClearDepthStencilView(
        static_cast<DX11DepthTarget*>(dt)->m_dsv.Get(),
        D3D11_CLEAR_DEPTH, depth, 0
    );
}

// ---------------------------------------------------------------------------
// Indexed mesh draw

void DX11Context::SetVertexBuffer(uint32_t slot, GfxBuffer* buf, uint32_t stride, uint32_t offset)
{
    ID3D11Buffer* raw = static_cast<DX11Buffer*>(buf)->m_buffer.Get();
    m_ctx->IASetVertexBuffers(slot, 1, &raw, &stride, &offset);
}

void DX11Context::SetIndexBuffer(GfxBuffer* buf, bool is32bit)
{
    ID3D11Buffer* raw = static_cast<DX11Buffer*>(buf)->m_buffer.Get();
    DXGI_FORMAT fmt   = is32bit ? DXGI_FORMAT_R32_UINT : DXGI_FORMAT_R16_UINT;
    m_ctx->IASetIndexBuffer(raw, fmt, 0);
}

void DX11Context::DrawIndexed(uint32_t indexCount, uint32_t startIndex, int32_t baseVertex)
{
    m_ctx->DrawIndexed(indexCount, startIndex, baseVertex);
}

// ---------------------------------------------------------------------------
// Draw

void DX11Context::DrawInstanced(uint32_t vCount, uint32_t iCount, uint32_t startV, uint32_t startI)
{
    m_ctx->DrawInstanced(vCount, iCount, startV, startI);
}

void DX11Context::DrawInstancedIndirect(GfxBuffer* args, uint32_t byteOffset)
{
    m_ctx->DrawInstancedIndirect(static_cast<DX11Buffer*>(args)->m_buffer.Get(), byteOffset);
}

// ---------------------------------------------------------------------------
// Back buffer ref update

void DX11Context::SetBackBufferRefs(ID3D11RenderTargetView* rtv,
                                     ID3D11DepthStencilView* dsv)
{
    m_backRTV = rtv;
    m_backDSV = dsv;
}

} // namespace DemoParticles
