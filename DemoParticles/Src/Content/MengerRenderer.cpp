#include "pch.h"
#include "MengerRenderer.h"

#include "Model/MeshFactory.h"
#include "Model/Model.h"
#include "Model/ModelMesh.h"
#include "Camera/Camera.h"
#include "Gfx/GfxContext.h"

using namespace DirectX::SimpleMath;

namespace DemoParticles
{
    MengerRenderer::MengerRenderer(GfxDevice* device)
        : IRenderable(device)
    {
    }

    void MengerRenderer::createDeviceDependentResources()
    {
        m_quad = MeshFactory::getInstance().createQuad();

        const auto& elems = m_quad->getInputElements();
        m_mengerShaderVS = m_gfxDevice->CreateVertexShader();
        m_mengerShaderVS->load(L"RenderMenger_VS.cso", elems.data(), (uint32_t)elems.size());

        m_mengerShaderPS = m_gfxDevice->CreatePixelShader();
        m_mengerShaderPS->load(L"RenderMenger_PS.cso");
    }

    void MengerRenderer::createWindowSizeDependentResources()
    {
    }

    void MengerRenderer::releaseDeviceDependentResources()
    {
    }

    void MengerRenderer::update(DX::StepTimer const& /*timer*/, Camera* /*camera*/)
    {
    }

    void MengerRenderer::render()
    {
        auto* ctx = m_gfxDevice->GetContext();

        GfxRenderStateDesc rs;
        rs.blend  = GfxBlendPreset::Opaque;
        rs.depth  = GfxDepthPreset::None;
        rs.raster = GfxRasterPreset::CullNone;
        ctx->SetRenderState(m_gfxDevice->GetRenderState(rs));

        ctx->SetVertexShader(m_mengerShaderVS.get());
        ctx->SetPixelShader(m_mengerShaderPS.get());

        ModelMesh& mesh = m_quad->getMesh(0);
        ctx->SetTopology(mesh.topology);
        ctx->SetVertexBuffer(0, mesh.vertexBuffer.get(), (uint32_t)m_quad->getVertexStride());
        ctx->SetIndexBuffer(mesh.indexBuffer.get(), /*is32bit=*/true);
        ctx->DrawIndexed((uint32_t)mesh.indexCount);
    }
}
