#include "pch.h"
#include "DebugRenderer.h"

#include "Model/MeshFactory.h"
#include "Model/Model.h"
#include "Model/ModelMesh.h"
#include "Camera/Camera.h"
#include "Gfx/GfxDevice.h"
#include "Gfx/GfxContext.h"

using namespace DirectX::SimpleMath;

namespace DemoParticles
{
    DebugRenderer& DebugRenderer::instance()
    {
        static DebugRenderer instance = DebugRenderer();
        return instance;
    }

    void DebugRenderer::release()
    {
        throw std::logic_error("The method or operation is not implemented.");
    }

    void DebugRenderer::createDeviceDependentResources()
    {
        const auto& elems = MeshFactory::getInstance().getVertexElements();

        m_debugVS = m_gfxDevice->CreateVertexShader();
        m_debugVS->load(L"RenderDebugColor_VS.cso", elems.data(), (uint32_t)elems.size());

        m_debugPS = m_gfxDevice->CreatePixelShader();
        m_debugPS->load(L"RenderDebugColor_PS.cso");

        GfxBufferDesc cbDesc;
        cbDesc.byteWidth = sizeof(WorldConstantBuffer);
        cbDesc.usage     = GfxBufferUsage::ConstantBuffer;
        m_constantBuffer = m_gfxDevice->CreateBuffer(cbDesc);
    }

    void DebugRenderer::createWindowSizeDependentResources()
    {
    }

    void DebugRenderer::releaseDeviceDependentResources()
    {
    }

    void DebugRenderer::update(DX::StepTimer const& /*timer*/, Camera* /*camera*/ /*= nullptr*/)
    {
    }

    void DebugRenderer::render()
    {
        for (auto& debugModel : m_models)
        {
            m_constantBufferData.world = debugModel.m_world.Transpose();
            renderDebugModel(debugModel);
        }
    }

    DebugRenderer::DebugRenderer()
    {
    }

    void DebugRenderer::renderDebugModel(DebugModel& debugModel)
    {
        auto* ctx = m_gfxDevice->GetContext();

        ctx->UpdateConstantBuffer(m_constantBuffer.get(), &m_constantBufferData, sizeof(m_constantBufferData));

        GfxRenderStateDesc rs;
        rs.blend  = GfxBlendPreset::Opaque;
        rs.depth  = GfxDepthPreset::None;
        rs.raster = GfxRasterPreset::CullNone;
        ctx->SetRenderState(m_gfxDevice->GetRenderState(rs));

        ctx->SetVertexShader(m_debugVS.get());
        ctx->SetPixelShader(m_debugPS.get());
        ctx->BindConstantBuffer(1, m_constantBuffer.get(), GfxStage_VS);

        for (size_t i = 0; i < debugModel.m_model->getMeshCount(); ++i)
        {
            ModelMesh& mesh = debugModel.m_model->getMesh(i);
            ctx->SetTopology(mesh.topology);
            ctx->SetVertexBuffer(0, mesh.vertexBuffer.get(), (uint32_t)debugModel.m_model->getVertexStride());
            ctx->SetIndexBuffer(mesh.indexBuffer.get(), /*is32bit=*/true);
            ctx->DrawIndexed((uint32_t)mesh.indexCount);
        }
    }

    void DebugRenderer::pushBackModel(std::unique_ptr<Model> model, DirectX::SimpleMath::Matrix world /*= DirectX::SimpleMath::Matrix::Identity*/)
    {
        m_models.emplace_back(std::move(model), world);
    }

} // namespace DemoParticles
