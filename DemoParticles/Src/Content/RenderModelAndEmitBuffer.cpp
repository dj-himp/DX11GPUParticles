#include "pch.h"
#include "RenderModelAndEmitBuffer.h"

#include "Model/ModelLoader.h"
#include "Model/Model.h"
#include "Model/ModelMesh.h"
#include "Model/ModelSkeleton.h"
#include "Camera/Camera.h"
#include "Common/InputManager.h"
#include "Gfx/GfxContext.h"
#include "Gfx/DX11/DX11Device.h"   // escape hatch: OMSetRenderTargetsAndUnorderedAccessViews
#include "Gfx/DX11/DX11Buffer.h"   // escape hatch: UAV pointers

#include <stdlib.h>
#include <time.h>

using namespace DirectX;
using namespace DirectX::SimpleMath;

namespace DemoParticles
{

RenderModelAndEmitBuffer::RenderModelAndEmitBuffer(GfxDevice* device)
    : IRenderable(device)
{
    m_modelToEmitConstantBufferData.scaleDensity  = Vector2(1.0f, 1.0f);
    m_modelToEmitConstantBufferData.offsetDensity = Vector2(0.0f, 0.0f);
    m_scaleDensity  = Vector2(0.05f, 0.05f);
    m_offsetDensity = Vector2(0.0f,  0.0f);
    srand((unsigned int)time(NULL));
}

void RenderModelAndEmitBuffer::createDeviceDependentResources()
{
    m_modelLoader = std::make_unique<ModelLoader>(m_gfxDevice);
    m_model = m_modelLoader->load("cat.dae");

    m_diffuseTexture = m_gfxDevice->LoadTextureDDS(L"cat_texture_new.dds");
    m_ilumTexture    = m_gfxDevice->LoadTextureDDS(L"soldierAHighILUM.dds");

    m_modelVS = m_gfxDevice->CreateVertexShader();
    m_modelVS->load(L"RenderModelAndEmit_VS.cso",
                    m_model->getInputElements().data(),
                    (uint32_t)m_model->getInputElements().size());

    m_modelPS = m_gfxDevice->CreatePixelShader();
    m_modelPS->load(L"RenderModelAndEmit_PS.cso");

    m_modelGS = m_gfxDevice->CreateGeometryShader();
    m_modelGS->load(L"RenderModelAndEmit_GS.cso");

    m_modelResetArgsCS = m_gfxDevice->CreateComputeShader();
    m_modelResetArgsCS->load(L"ResetIndirectComputeArgs1D_CS.cso");

    m_modelInitArgsCS = m_gfxDevice->CreateComputeShader();
    m_modelInitArgsCS->load(L"InitIndirectComputeArgs1D_CS.cso");

    m_modelEmitCS = m_gfxDevice->CreateComputeShader();
    m_modelEmitCS->load(L"EmitParticlesFromAppendBuffer_CS.cso");

    m_worldConstantBuffer = m_gfxDevice->CreateBuffer({
        sizeof(m_constantBufferData), 0, GfxBufferUsage::ConstantBuffer
    });
    m_modelToEmitConstantBuffer = m_gfxDevice->CreateBuffer({
        sizeof(m_modelToEmitConstantBufferData), 0, GfxBufferUsage::ConstantBuffer
    });
    m_skinnedConstantBuffer = m_gfxDevice->CreateBuffer({
        sizeof(m_skinnedConstantBufferData), 0, GfxBufferUsage::ConstantBuffer
    });

    int maxParticles = ParticlesGlobals::g_maxParticles;
    m_particleBuffer = m_gfxDevice->CreateBuffer({
        (uint32_t)(sizeof(Particle) * maxParticles),
        (uint32_t)sizeof(Particle),
        GfxBufferUsage::AppendConsume
    });

    m_indirectDispatchArgsBuffer = m_gfxDevice->CreateBuffer({
        3 * sizeof(UINT), 0, GfxBufferUsage::IndirectArgs
    });

    m_indirectDispatchArgsConstantBufferData.nbThreadGroupX = 256.0f;
    m_indirectDispatchArgsConstantBuffer = m_gfxDevice->CreateBuffer({
        sizeof(m_indirectDispatchArgsConstantBufferData), 0, GfxBufferUsage::ConstantBuffer
    });

    auto* ctx = m_gfxDevice->GetContext();
    ctx->UpdateConstantBuffer(m_indirectDispatchArgsConstantBuffer.get(),
                              &m_indirectDispatchArgsConstantBufferData,
                              sizeof(m_indirectDispatchArgsConstantBufferData));
}

void RenderModelAndEmitBuffer::update(DX::StepTimer const& timer, Camera* /*camera*/)
{
    m_constantBufferData.world = m_world.Transpose();

    float rnd = (rand() % 100) / 100.0f;
    m_modelToEmitConstantBufferData.offsetDensity = m_offsetDensity * rnd * m_scaleDensity;
    m_modelToEmitConstantBufferData.scaleDensity  = m_scaleDensity;

    if (m_model->isAnimated() && m_model->getSkeleton())
    {
        const auto& t = m_model->getSkeleton()->getTransforms((float)timer.GetTotalSeconds());
        for (int i = 0; i < (int)t.size() && i < 96; ++i)
            m_skinnedConstantBufferData.boneTransforms[i] = t[i].Transpose();
    }
}

void RenderModelAndEmitBuffer::render()
{
    auto* ctx    = m_gfxDevice->GetContext();
    auto* rawCtx = static_cast<DX11Device*>(m_gfxDevice)->GetRawContext();

    // Reset indirect dispatch args.
    ctx->SetComputeShader(m_modelResetArgsCS.get());
    ctx->BindComputeUAV(0, m_indirectDispatchArgsBuffer.get());
    ctx->Dispatch(1, 1, 1);
    ctx->UnbindComputeUAV(0);
    ctx->SetComputeShader(nullptr);

    // Upload CBs.
    ctx->UpdateConstantBuffer(m_worldConstantBuffer.get(),       &m_constantBufferData,             sizeof(m_constantBufferData));
    ctx->UpdateConstantBuffer(m_modelToEmitConstantBuffer.get(), &m_modelToEmitConstantBufferData,  sizeof(m_modelToEmitConstantBufferData));
    ctx->UpdateConstantBuffer(m_skinnedConstantBuffer.get(),     &m_skinnedConstantBufferData,      sizeof(m_skinnedConstantBufferData));

    // Graphics-pipeline UAVs (PS register u2, u3) must be bound via
    // OMSetRenderTargetsAndUnorderedAccessViews — no GfxContext equivalent.
    {
        auto* dr      = static_cast<DX11Device*>(m_gfxDevice)->GetDeviceResources();
        ID3D11RenderTargetView* backRTV = dr->GetRenderTargetView();
        ID3D11DepthStencilView* backDSV = dr->GetDepthStencilView();

        auto* particleDX11 = static_cast<DX11Buffer*>(m_particleBuffer.get());
        auto* indirectDX11 = static_cast<DX11Buffer*>(m_indirectDispatchArgsBuffer.get());
        ID3D11UnorderedAccessView* uavs[2] = {
            particleDX11->m_appendUAV.Get(),  // u2 — particle append
            indirectDX11->m_uav.Get()          // u3 — indirect args counter
        };
        UINT initialCounts[2] = { 0, (UINT)-1 };
        rawCtx->OMSetRenderTargetsAndUnorderedAccessViews(
            1, &backRTV, backDSV,
            2, 2, uavs, initialCounts);
    }

    // Bind shaders and CBs.
    ctx->SetVertexShader(m_modelVS.get());
    ctx->BindConstantBuffer(1, m_worldConstantBuffer.get(),      GfxStage_VS);
    ctx->BindConstantBuffer(2, m_skinnedConstantBuffer.get(),    GfxStage_VS);

    ctx->SetGeometryShader(m_modelGS.get());
    ctx->BindConstantBuffer(1, m_modelToEmitConstantBuffer.get(), GfxStage_GS);

    ctx->SetPixelShader(m_modelPS.get());

    GfxRenderStateDesc rsDesc;
    rsDesc.blend  = GfxBlendPreset::AlphaBlend;
    rsDesc.depth  = GfxDepthPreset::Default;
    rsDesc.raster = GfxRasterPreset::CullCCW;
    ctx->SetRenderState(m_gfxDevice->GetRenderState(rsDesc));

    ctx->SetSampler(0, m_gfxDevice->GetSamplerState(GfxSamplerPreset::LinearWrap), GfxStage_PS);
    ctx->BindPSSRV(0, m_diffuseTexture.get());
    ctx->BindPSSRV(1, m_ilumTexture.get());

    for (size_t i = 0; i < m_model->getMeshCount(); ++i)
    {
        ModelMesh& mesh = m_model->getMesh(i);
        ctx->SetVertexBuffer(0, mesh.vertexBuffer.get(), (uint32_t)m_model->getVertexStride());
        ctx->SetIndexBuffer(mesh.indexBuffer.get(), /*is32bit=*/true);
        ctx->SetTopology(GfxTopology::TriangleList);
        ctx->DrawIndexed((uint32_t)mesh.indexCount);
    }

    ctx->SetGeometryShader(nullptr);

    // Restore back-buffer RT; implicitly unbinds graphics-pipeline UAVs.
    ctx->SetBackBufferRenderTarget();

    ctx->BindConstantBuffer(4, m_indirectDispatchArgsConstantBuffer.get(), GfxStage_CS);

    // Init dispatchIndirect args from particle append-buffer count.
    ctx->SetComputeShader(m_modelInitArgsCS.get());
    ctx->BindComputeUAV(0, m_indirectDispatchArgsBuffer.get());
    ctx->Dispatch(1, 1, 1);
    ctx->UnbindComputeUAV(0);
    ctx->SetComputeShader(nullptr);
}

void RenderModelAndEmitBuffer::RenderImGui(Camera* /*camera*/)
{
    ImGui::DragFloat("Scale density",  (float*)&m_scaleDensity.x,  0.01f, 0.01f, 10.0f);
    m_scaleDensity.y = m_scaleDensity.x;
    ImGui::DragFloat("Offset density", (float*)&m_offsetDensity.x, 0.01f, 0.01f, 10.0f);
    m_offsetDensity.y = m_offsetDensity.x;

    if (m_model->getSkeleton())
        m_model->getSkeleton()->setAnimation(0);
}

} // namespace DemoParticles
