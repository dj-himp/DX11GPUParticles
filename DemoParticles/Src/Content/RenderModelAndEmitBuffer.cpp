#include "pch.h"
#include "RenderModelAndEmitBuffer.h"

#include "Model/ModelLoader.h"
#include "Model/Model.h"
#include "Camera/Camera.h"
#include "Common/InputManager.h"
#include "Gfx/GfxContext.h"
#include "Gfx/DX11/DX11Device.h"
#include "Gfx/DX11/DX11Shader.h"
#include "Gfx/DX11/DX11Buffer.h"

#include <stdlib.h>
#include <time.h>

using namespace DirectX;
using namespace DirectX::SimpleMath;

namespace DemoParticles
{
    RenderModelAndEmitBuffer::RenderModelAndEmitBuffer(GfxDevice* device)
        : IRenderable(device)
    {
        m_modelToEmitConstantBufferData.scaleDensity = DirectX::SimpleMath::Vector2(1.0f, 1.0f);
        m_modelToEmitConstantBufferData.offsetDensity = DirectX::SimpleMath::Vector2(0.0f, 0.0f);
        m_scaleDensity = DirectX::SimpleMath::Vector2(0.05f, 0.05f);
        m_offsetDensity = DirectX::SimpleMath::Vector2(0.0f, 0.0f);
        srand((unsigned int)time(NULL));
    }

    void RenderModelAndEmitBuffer::createDeviceDependentResources()
    {
        auto* dr = static_cast<DX11Device*>(m_gfxDevice)->GetDeviceResources();

        m_modelLoader = std::make_unique<ModelLoader>(dr);
        //m_model = m_modelLoader->load("stanford-bunny.fbx");
        //m_model = m_modelLoader->load("cube.dae");
        //m_model = m_modelLoader->load("Blender_Monkey_Suzanne.fbx");
        //m_world = Matrix::CreateScale(0.01f) * Matrix::CreateRotationX(-DirectX::XM_PI / 2.0f) * Matrix::CreateRotationY(0.0f/*DirectX::XM_PI / 2.0f*/) * Matrix::CreateRotationZ(0.0f) * Matrix::CreateTranslation(0.0f, 0.0f, 0.0f);

        //m_model = m_modelLoader->load("cat.fbx");
        //m_world = Matrix::CreateScale(1.0f) * Matrix::CreateRotationX(0.0f) * Matrix::CreateRotationY(0.0f) * Matrix::CreateRotationZ(/*DirectX::XM_PI*/0.0f) * Matrix::CreateTranslation(0.0f, 0.0f, 0.0f);

        //m_model = m_modelLoader->load("Motion_Move.DAE");
        //m_model = m_modelLoader->load("Hand_rigged.fbx");
        //m_world = Matrix::CreateScale(1.0f) * Matrix::CreateRotationX(DirectX::XM_PI) * Matrix::CreateRotationY(0.0f) * Matrix::CreateRotationZ(/*DirectX::XM_PI*/0.0f) * Matrix::CreateTranslation(0.0f, 0.0f, 0.0f);

        m_model = m_modelLoader->load("cat.dae");
        //m_model = m_modelLoader->load("testBones2.fbx");
        //m_world = Matrix::CreateScale(3.0f) * Matrix::CreateRotationX(DirectX::XM_PI) * Matrix::CreateRotationY(0.0f) * Matrix::CreateRotationZ(/*DirectX::XM_PI*/0.0f) * Matrix::CreateTranslation(0.0f, 0.0f, 0.0f);

        DX::ThrowIfFailed(
            //CreateDDSTextureFromFile(dr->GetD3DDevice(), L"soldierAHighDIFF.dds", nullptr, m_diffuseTextureSRV.GetAddressOf())
            CreateDDSTextureFromFile(dr->GetD3DDevice(), L"cat_texture_new.dds", nullptr, m_diffuseTextureSRV.GetAddressOf())
        );

        DX::ThrowIfFailed(
            CreateDDSTextureFromFile(dr->GetD3DDevice(), L"soldierAHighILUM.dds", nullptr, m_ilumTextureSRV.GetAddressOf())
        );

        m_modelVS = m_gfxDevice->CreateVertexShader();
        static_cast<DX11VertexShader*>(m_modelVS.get())->loadWithDX11Layout(L"RenderModelAndEmit_VS.cso", m_model->getInputElements());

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

        m_worldConstantBuffer = m_gfxDevice->CreateBuffer(GfxBufferDesc{
            sizeof(m_constantBufferData), 0, GfxBufferUsage::ConstantBuffer
        });

        m_modelToEmitConstantBuffer = m_gfxDevice->CreateBuffer(GfxBufferDesc{
            sizeof(m_modelToEmitConstantBufferData), 0, GfxBufferUsage::ConstantBuffer
        });

        m_skinnedConstantBuffer = m_gfxDevice->CreateBuffer(GfxBufferDesc{
            sizeof(m_skinnedConstantBufferData), 0, GfxBufferUsage::ConstantBuffer
        });

        int maxParticles = ParticlesGlobals::g_maxParticles; //TEMP
        m_particleBuffer = m_gfxDevice->CreateBuffer(GfxBufferDesc{
            (uint32_t)(sizeof(Particle) * maxParticles),
            (uint32_t)sizeof(Particle),
            GfxBufferUsage::AppendConsume
        });

        m_indirectDispatchArgsBuffer = m_gfxDevice->CreateBuffer(GfxBufferDesc{
            3 * sizeof(UINT), 0, GfxBufferUsage::IndirectArgs
        });

        //verify if this is the same number of threads in the destination shader
        m_indirectDispatchArgsConstantBufferData.nbThreadGroupX = 256.0f;

        m_indirectDispatchArgsConstantBuffer = m_gfxDevice->CreateBuffer(GfxBufferDesc{
            sizeof(m_indirectDispatchArgsConstantBufferData), 0, GfxBufferUsage::ConstantBuffer
        });

        auto* ctx = m_gfxDevice->GetContext();
        ctx->UpdateConstantBuffer(m_indirectDispatchArgsConstantBuffer.get(),
                                  &m_indirectDispatchArgsConstantBufferData,
                                  sizeof(m_indirectDispatchArgsConstantBufferData));
    }

    void RenderModelAndEmitBuffer::createWindowSizeDependentResources()
    {
    }

    void RenderModelAndEmitBuffer::releaseDeviceDependentResources()
    {
       //TO DO
    }

    void RenderModelAndEmitBuffer::update(DX::StepTimer const& timer, Camera* /*camera*/ /*= nullptr*/)
    {
        //assert(camera);

        m_constantBufferData.world = m_world.Transpose();

        float rnd = (rand() % 100) / 100.0f;
        m_modelToEmitConstantBufferData.offsetDensity = m_offsetDensity * rnd * m_scaleDensity;
        m_modelToEmitConstantBufferData.scaleDensity = m_scaleDensity;

        std::vector<Matrix> transforms = m_model->getAnimator()->getTransforms((float)timer.GetTotalSeconds());
        for (int i = 0; i < (int)transforms.size(); ++i)
        {
            m_skinnedConstantBufferData.boneTransforms[i] = transforms[i].Transpose();
        }
    }

    void RenderModelAndEmitBuffer::render()
    {
        auto* ctx = m_gfxDevice->GetContext();
        auto* rawCtx = static_cast<DX11Device*>(m_gfxDevice)->GetRawContext();

        //reset indirect dispatch args
        ctx->SetComputeShader(m_modelResetArgsCS.get());
        ctx->BindComputeUAV(0, m_indirectDispatchArgsBuffer.get());
        ctx->Dispatch(1, 1, 1);
        ctx->UnbindComputeUAV(0);
        ctx->SetComputeShader(nullptr);

        //render mesh + add particles to append buffer
        ctx->UpdateConstantBuffer(m_worldConstantBuffer.get(), &m_constantBufferData, sizeof(m_constantBufferData));
        ctx->UpdateConstantBuffer(m_modelToEmitConstantBuffer.get(), &m_modelToEmitConstantBufferData, sizeof(m_modelToEmitConstantBufferData));
        ctx->UpdateConstantBuffer(m_skinnedConstantBuffer.get(), &m_skinnedConstantBufferData, sizeof(m_skinnedConstantBufferData));

        // Graphics-pipeline UAVs (PS register u2, u3) must be bound via
        // OMSetRenderTargetsAndUnorderedAccessViews, NOT CSSetUnorderedAccessViews.
        // UAV start slot = 2, after the 1 RTV (slot 0) and leaving slot 1 unused.
        {
            auto* dr  = static_cast<DX11Device*>(m_gfxDevice)->GetDeviceResources();
            ID3D11RenderTargetView* backRTV = dr->GetRenderTargetView();
            ID3D11DepthStencilView* backDSV = dr->GetDepthStencilView();

            auto* particleDX11  = static_cast<DX11Buffer*>(m_particleBuffer.get());
            auto* indirectDX11  = static_cast<DX11Buffer*>(m_indirectDispatchArgsBuffer.get());
            ID3D11UnorderedAccessView* uavs[2] = {
                particleDX11->m_appendUAV.Get(),  // u2 — particle append
                indirectDX11->m_uav.Get()          // u3 — indirect args counter
            };
            UINT initialCounts[2] = { 0, (UINT)-1 };
            rawCtx->OMSetRenderTargetsAndUnorderedAccessViews(
                1, &backRTV, backDSV,
                2, 2, uavs, initialCounts
            );
        }

        ctx->SetVertexShader(m_modelVS.get());
        ctx->BindConstantBuffer(1, m_worldConstantBuffer.get(), GfxStage_VS);
        ctx->BindConstantBuffer(2, m_skinnedConstantBuffer.get(), GfxStage_VS);

        ctx->SetGeometryShader(m_modelGS.get());
        ctx->BindConstantBuffer(1, m_modelToEmitConstantBuffer.get(), GfxStage_GS);

        ctx->SetPixelShader(m_modelPS.get());

        auto* dx11VS = static_cast<DX11VertexShader*>(m_modelVS.get());

        for (int i = 0; i < m_model->getMeshCount(); ++i)
        {
            UINT stride = (UINT)m_model->getVertexStride();
            UINT offset = 0;
            rawCtx->IASetVertexBuffers(0, 1, m_model->getMesh(i)->getVertexBuffer().GetAddressOf(), &stride, &offset);
            rawCtx->IASetIndexBuffer(m_model->getMesh(i)->getIndexBuffer().Get(), DXGI_FORMAT_R32_UINT, 0);

            rawCtx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            rawCtx->IASetInputLayout(dx11VS->getInputLayout());

            rawCtx->RSSetState(RenderStatesHelper::CullCounterClockwise().Get());
            const float blendFactor[4] = { 0.f, 0.f, 0.f, 0.f };
            rawCtx->OMSetBlendState(RenderStatesHelper::AlphaBlend().Get(), blendFactor, 0xffffffff);
            rawCtx->OMSetDepthStencilState(RenderStatesHelper::DepthDefault().Get(), 0);

            rawCtx->PSSetSamplers(0, 1, RenderStatesHelper::LinearWrap().GetAddressOf());
            rawCtx->PSSetShaderResources(0, 1, m_diffuseTextureSRV.GetAddressOf());
            rawCtx->PSSetShaderResources(1, 1, m_ilumTextureSRV.GetAddressOf());

            rawCtx->DrawIndexed(m_model->getMesh(i)->getIndexCount(), 0, 0);

            //int count = readCounter(m_particleBuffer);
        }

        ctx->SetGeometryShader(nullptr);

        // Restore back-buffer RT and unbind the graphics-pipeline UAVs.
        // OMSetRenderTargets implicitly clears the UAV slots.
        ctx->SetBackBufferRenderTarget();

        ctx->BindConstantBuffer(4, m_indirectDispatchArgsConstantBuffer.get(), GfxStage_CS);

        //init dispatchIndirect args
        ctx->SetComputeShader(m_modelInitArgsCS.get());
        ctx->BindComputeUAV(0, m_indirectDispatchArgsBuffer.get());
        ctx->Dispatch(1, 1, 1);
        ctx->UnbindComputeUAV(0);
        ctx->SetComputeShader(nullptr);
    }


    void RenderModelAndEmitBuffer::RenderImGui(Camera* /*camera*/)
    {
        ImGui::DragFloat("Scale density", (float*)&m_scaleDensity.x, 0.01f, 0.01f, 10.0f);
        m_scaleDensity.y = m_scaleDensity.x;
        ImGui::DragFloat("Offset density", (float*)&m_offsetDensity.x, 0.01f, 0.01f, 10.0f);
        m_offsetDensity.y = m_offsetDensity.x;
        m_model->getAnimator()->setAnimationIndex(0);
    }
}
