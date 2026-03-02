#include "pch.h"
#include "RenderFullscreenQuad.h"

#include "Model/Model.h"
#include "Camera/Camera.h"
#include "Gfx/GfxContext.h"
#include "Gfx/DX11/DX11Device.h"    // escape: vertex/index from ModelMesh
#include "Gfx/DX11/DX11Shader.h"    // loadWithDX11Layout + raw getInputLayout

using namespace DirectX::SimpleMath;

namespace DemoParticles
{
    RenderFullscreenQuad::RenderFullscreenQuad(GfxDevice* device)
        : IRenderable(device)
    {
    }

    void RenderFullscreenQuad::createDeviceDependentResources()
    {
        m_quad = MeshFactory::getInstance().createQuad();

        m_quadVS = m_gfxDevice->CreateVertexShader();
        static_cast<DX11VertexShader*>(m_quadVS.get())
            ->loadWithDX11Layout(L"RenderQuad_VS.cso", m_quad->getInputElements());

        m_quadPS = m_gfxDevice->CreatePixelShader();
        m_quadPS->load(L"RenderQuad_PS.cso");

        GfxBufferDesc cbDesc;
        cbDesc.byteWidth = sizeof(QuadConstantBuffer);
        cbDesc.usage     = GfxBufferUsage::ConstantBuffer;
        m_constantBuffer = m_gfxDevice->CreateBuffer(cbDesc);

        m_pointSamplerState = m_gfxDevice->GetSamplerState(GfxSamplerPreset::PointClamp);
    }

    void RenderFullscreenQuad::createWindowSizeDependentResources()
    {
    }

    void RenderFullscreenQuad::releaseDeviceDependentResources()
    {
        m_constantBuffer.reset();
    }

    void RenderFullscreenQuad::update(DX::StepTimer const& /*timer*/, Camera* /*camera*/)
    {
        XMStoreFloat4x4(&m_constantBufferData.posScale, m_posScale.Transpose());
    }

    void RenderFullscreenQuad::render()
    {
        auto* ctx    = m_gfxDevice->GetContext();
        // Escape: vertex/index buffers still in ModelMesh as ComPtr<ID3D11Buffer>
        auto* rawCtx = static_cast<DX11Device*>(m_gfxDevice)->GetRawContext();

        ctx->UpdateConstantBuffer(m_constantBuffer.get(), &m_constantBufferData, sizeof(m_constantBufferData));

        UINT stride = (UINT)m_quad->getVertexStride();
        UINT offset = 0;
        rawCtx->IASetVertexBuffers(0, 1, m_quad->getMesh(0)->getVertexBuffer().GetAddressOf(), &stride, &offset);
        rawCtx->IASetIndexBuffer(m_quad->getMesh(0)->getIndexBuffer().Get(), DXGI_FORMAT_R32_UINT, 0);
        rawCtx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        rawCtx->IASetInputLayout(static_cast<DX11VertexShader*>(m_quadVS.get())->getInputLayout());

        ctx->SetVertexShader(m_quadVS.get());
        ctx->BindConstantBuffer(1, m_constantBuffer.get(), GfxStage_VS);

        GfxRenderStateDesc rsDesc;
        rsDesc.raster = GfxRasterPreset::CullCCW;
        rsDesc.depth  = GfxDepthPreset::None;
        rsDesc.blend  = GfxBlendPreset::Opaque;
        ctx->SetRenderState(m_gfxDevice->GetRenderState(rsDesc));

        ctx->SetSampler(0, m_pointSamplerState, GfxStage_PS);

        if (m_textureRT)
            ctx->BindPSSRV(0, m_textureRT);

        ctx->SetPixelShader(m_quadPS.get());

        rawCtx->DrawIndexed(m_quad->getMesh(0)->getIndexCount(), 0, 0);

        ctx->UnbindPSSRV(0);
    }

    void RenderFullscreenQuad::setPosScale(const DirectX::SimpleMath::Matrix posScale)
    {
        m_posScale = posScale;
    }
}
