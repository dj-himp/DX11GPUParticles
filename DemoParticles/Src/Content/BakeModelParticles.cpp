#include "pch.h"
#include "BakeModelParticles.h"

#include "Model/ModelLoader.h"
#include "Model/Model.h"
#include "Model/ModelMesh.h"
#include "Camera/Camera.h"
#include "Gfx/GfxContext.h"

using namespace DirectX;
using namespace DirectX::SimpleMath;

namespace DemoParticles
{
    BakeModelParticles::BakeModelParticles(GfxDevice* device)
        : IRenderable(device)
    {
    }

    void BakeModelParticles::createDeviceDependentResources()
    {
        m_modelLoader = std::make_unique<ModelLoader>(m_gfxDevice);
        m_model = m_modelLoader->load("TrexByJoel3d.fbx");

        m_bakeVS = m_gfxDevice->CreateVertexShader();
        m_bakeVS->load(L"BakeObjectParticles_VS.cso",
                       m_model->getInputElements().data(),
                       (uint32_t)m_model->getInputElements().size());

        m_bakePS = m_gfxDevice->CreatePixelShader();
        m_bakePS->load(L"BakeObjectParticles_PS.cso");

        GfxBufferDesc cbDesc;
        cbDesc.byteWidth = sizeof(WorldConstantBuffer);
        cbDesc.usage     = GfxBufferUsage::ConstantBuffer;
        m_constantBuffer = m_gfxDevice->CreateBuffer(cbDesc);

        m_world = Matrix::CreateScale(0.1f)
                * Matrix::CreateRotationZ(DirectX::XM_PI)
                * Matrix::CreateTranslation(0.0f, 0.0f, 0.0f);
    }

    void BakeModelParticles::createWindowSizeDependentResources()
    {
    }

    void BakeModelParticles::releaseDeviceDependentResources()
    {
        m_constantBuffer.reset();
    }

    void BakeModelParticles::update(DX::StepTimer const& /*timer*/, Camera* /*camera*/)
    {
        m_constantBufferData.world = m_world.Transpose();
    }

    void BakeModelParticles::render()
    {
        auto* ctx = m_gfxDevice->GetContext();

        ctx->UpdateConstantBuffer(m_constantBuffer.get(), &m_constantBufferData, sizeof(m_constantBufferData));

        GfxRenderStateDesc rs;
        rs.blend  = GfxBlendPreset::Opaque;
        rs.depth  = GfxDepthPreset::Default;
        rs.raster = GfxRasterPreset::CullNone;
        ctx->SetRenderState(m_gfxDevice->GetRenderState(rs));

        ctx->SetVertexShader(m_bakeVS.get());
        ctx->BindConstantBuffer(1, m_constantBuffer.get(), GfxStage_VS);
        ctx->SetPixelShader(m_bakePS.get());
        ctx->SetTopology(GfxTopology::TriangleList);

        for (size_t i = 0; i < m_model->getMeshCount(); ++i)
        {
            ModelMesh& mesh = m_model->getMesh(i);
            ctx->SetVertexBuffer(0, mesh.vertexBuffer.get(), (uint32_t)m_model->getVertexStride());
            ctx->SetIndexBuffer(mesh.indexBuffer.get(), /*is32bit=*/true);
            ctx->DrawIndexed((uint32_t)mesh.indexCount);
        }
    }
}
