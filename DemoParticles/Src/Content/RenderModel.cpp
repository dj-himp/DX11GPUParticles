#include "pch.h"
#include "RenderModel.h"

#include "Model/ModelLoader.h"
#include "Model/Model.h"
#include "Model/ModelMesh.h"
#include "Model/ModelSkeleton.h"
#include "Camera/Camera.h"

using namespace DirectX::SimpleMath;

namespace DemoParticles
{

RenderModel::RenderModel(GfxDevice* device)
    : IRenderable(device)
{}

void RenderModel::createDeviceDependentResources()
{
    m_modelLoader = std::make_unique<ModelLoader>(m_gfxDevice);
    m_model       = m_modelLoader->load("cat.dae");

    m_modelVS = m_gfxDevice->CreateVertexShader();
    m_modelVS->load(L"RenderModel_VS.cso",
                    m_model->getInputElements().data(),
                    (uint32_t)m_model->getInputElements().size());

    m_modelPS = m_gfxDevice->CreatePixelShader();
    m_modelPS->load(L"RenderModel_PS.cso");

    m_worldCB = m_gfxDevice->CreateBuffer({
        sizeof(WorldConstantBuffer), 0, GfxBufferUsage::ConstantBuffer
    });
    m_skinnedCB = m_gfxDevice->CreateBuffer({
        sizeof(SkinnedConstantBuffer), 0, GfxBufferUsage::ConstantBuffer
    });

    m_world = Matrix::Identity;
}

void RenderModel::update(DX::StepTimer const& timer, Camera* /*camera*/)
{
    m_worldData.world = m_world.Transpose();

    if (m_model->isAnimated() && m_model->getSkeleton())
    {
        const auto& t = m_model->getSkeleton()->getTransforms((float)timer.GetTotalSeconds());
        for (int i = 0; i < (int)t.size() && i < 96; ++i)
            m_skinnedData.boneTransforms[i] = t[i].Transpose();
    }
}

void RenderModel::render()
{
    auto* ctx = m_gfxDevice->GetContext();

    ctx->UpdateConstantBuffer(m_worldCB.get(),   &m_worldData,   sizeof(m_worldData));
    ctx->UpdateConstantBuffer(m_skinnedCB.get(), &m_skinnedData, sizeof(m_skinnedData));

    GfxRenderStateDesc rs;
    rs.blend  = GfxBlendPreset::Opaque;
    rs.depth  = GfxDepthPreset::Default;
    rs.raster = GfxRasterPreset::CullCW;
    ctx->SetRenderState(m_gfxDevice->GetRenderState(rs));

    ctx->SetVertexShader(m_modelVS.get());
    ctx->SetPixelShader(m_modelPS.get());
    ctx->SetGeometryShader(nullptr);
    ctx->BindConstantBuffer(1, m_worldCB.get(),   GfxStage_VS);
    ctx->BindConstantBuffer(2, m_skinnedCB.get(), GfxStage_VS);
    ctx->SetTopology(GfxTopology::TriangleList);

    for (size_t i = 0; i < m_model->getMeshCount(); ++i)
    {
        ModelMesh& mesh = m_model->getMesh(i);
        ctx->SetVertexBuffer(0, mesh.vertexBuffer.get(), (uint32_t)m_model->getVertexStride());
        ctx->SetIndexBuffer(mesh.indexBuffer.get(), /*is32bit=*/true);
        ctx->DrawIndexed((uint32_t)mesh.indexCount);
    }
}

void RenderModel::RenderImGui(Camera* /*camera*/)
{
    ImGui::DragInt("Animation index", &m_animIndex, 1.0f, 0,
                   m_model && m_model->getSkeleton()
                       ? (int)m_model->getSkeleton()->getAnimationCount() - 1 : 0);

    if (m_model && m_model->getSkeleton())
        m_model->getSkeleton()->setAnimation(m_animIndex);
}

} // namespace DemoParticles
