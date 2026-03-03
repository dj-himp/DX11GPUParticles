#include "pch.h"
#include "RenderFullscreenQuad.h"

#include "Model/Model.h"
#include "Model/ModelMesh.h"
#include "Camera/Camera.h"
#include "Gfx/GfxContext.h"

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

        const auto& elems = m_quad->getInputElements();
        m_quadVS = m_gfxDevice->CreateVertexShader();
        m_quadVS->load(L"RenderQuad_VS.cso", elems.data(), (uint32_t)elems.size());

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
        auto* ctx = m_gfxDevice->GetContext();

        ctx->UpdateConstantBuffer(m_constantBuffer.get(), &m_constantBufferData, sizeof(m_constantBufferData));

        GfxRenderStateDesc rsDesc;
        rsDesc.raster = GfxRasterPreset::CullCCW;
        rsDesc.depth  = GfxDepthPreset::None;
        rsDesc.blend  = GfxBlendPreset::Opaque;
        ctx->SetRenderState(m_gfxDevice->GetRenderState(rsDesc));

        ctx->SetVertexShader(m_quadVS.get());
        ctx->SetPixelShader(m_quadPS.get());
        ctx->BindConstantBuffer(1, m_constantBuffer.get(), GfxStage_VS);
        ctx->SetSampler(0, m_pointSamplerState, GfxStage_PS);

        if (m_textureRT)
            ctx->BindPSSRV(0, m_textureRT);

        ModelMesh& mesh = m_quad->getMesh(0);
        ctx->SetTopology(mesh.topology);
        ctx->SetVertexBuffer(0, mesh.vertexBuffer.get(), (uint32_t)m_quad->getVertexStride());
        ctx->SetIndexBuffer(mesh.indexBuffer.get(), /*is32bit=*/true);
        ctx->DrawIndexed((uint32_t)mesh.indexCount);

        ctx->UnbindPSSRV(0);
    }

    void RenderFullscreenQuad::setPosScale(const DirectX::SimpleMath::Matrix posScale)
    {
        m_posScale = posScale;
    }
}
