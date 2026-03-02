#include "pch.h"
#include "SceneMenger.h"

#include "Camera/CameraControllerFPS.h"
#include "Camera/Camera.h"
#include "Content/MengerRenderer.h"
#include "Content/BakeModelParticles.h"
#include "Content/RenderFullscreenQuad.h"
#include "Content/RenderParticles.h"
#include "Content/RenderModel.h"
#include "Common/InputManager.h"
#include "Gfx/GfxContext.h"
#include "Gfx/DX11/DX11Device.h"    // escape hatch — baking viewport + RT save/restore
#include "Gfx/DX11/DX11Texture.h"   // escape hatch — access DX11RenderTarget::m_rtv

using namespace DirectX;
using namespace DirectX::SimpleMath;

namespace DemoParticles
{
    SceneMenger::SceneMenger(GfxDevice* device)
        : IScene(device)
    {
        //m_mengerRenderer = std::make_unique<MengerRenderer>(m_gfxDevice);
        //m_bakeModelParticles = std::make_unique<BakeModelParticles>(m_gfxDevice);
        m_fullScreenQuad  = std::make_unique<RenderFullscreenQuad>(m_gfxDevice);
        m_renderParticles = std::make_unique<RenderParticles>(m_gfxDevice);
        m_renderModel     = std::make_unique<RenderModel>(m_gfxDevice);
    }

    SceneMenger::~SceneMenger()
    {
    }

    void SceneMenger::createDeviceDependentResources()
    {
        float width  = 1024.0f;
        float height = 720.0f;

        // Raw D3D11_VIEWPORT struct (escape: needed for OMSetRenderTargets path in render())
        m_bakingViewport = { 0.0f, 0.0f, width, height, 0.0f, 1.0f };

        m_rtBakePositions = m_gfxDevice->CreateRenderTarget((uint32_t)width, (uint32_t)height,
                                                             GfxFormat::R16G16B16A16_FLOAT);
        m_rtBakeNormals   = m_gfxDevice->CreateRenderTarget((uint32_t)width, (uint32_t)height,
                                                             GfxFormat::R16G16B16A16_FLOAT);

        m_computePackParticle = m_gfxDevice->CreateComputeShader();
        m_computePackParticle->load(L"PackParticles_CS.cso");

        // Scene constant buffer (slot 0, all stages)
        GfxBufferDesc sceneDesc;
        sceneDesc.byteWidth = sizeof(m_sceneConstantBufferData);
        sceneDesc.usage     = GfxBufferUsage::ConstantBuffer;
        m_sceneConstantBuffer = m_gfxDevice->CreateBuffer(sceneDesc);

        // Baking setup
        m_maxBakeBufferSize = (int)(width * height);

        // Backed particle buffer — RWStructuredBuffer + IncrementCounter in PackParticles_CS
        GfxBufferDesc backedDesc;
        backedDesc.byteWidth       = sizeof(BackedParticle) * m_maxBakeBufferSize;
        backedDesc.structureStride = sizeof(BackedParticle);
        backedDesc.usage           = GfxBufferUsage::CounterBuffer;
        m_backedBuffer = m_gfxDevice->CreateBuffer(backedDesc);

        // Indirect compute args buffer (3 × UINT, written as RWBuffer<uint> in shader)
        GfxBufferDesc indirectDesc;
        indirectDesc.byteWidth = 3 * sizeof(UINT);
        indirectDesc.usage     = GfxBufferUsage::IndirectArgs;
        m_indirectComputeArgsBuffer = m_gfxDevice->CreateBuffer(indirectDesc);

        // Constant buffer for InitIndirectComputeArgs1D_CS
        GfxBufferDesc initArgsCBDesc;
        initArgsCBDesc.byteWidth = sizeof(InitIndirectComputeArgs1DConstantBuffer);
        initArgsCBDesc.usage     = GfxBufferUsage::ConstantBuffer;
        m_indirectComputeConstantBuffer = m_gfxDevice->CreateBuffer(initArgsCBDesc);

        m_initIndirectComputeArgsShader = m_gfxDevice->CreateComputeShader();
        m_initIndirectComputeArgsShader->load(L"InitIndirectComputeArgs1D_CS.cso");

        // Pass baked buffers to RenderParticles (non-owning raw pointers)
        m_renderParticles->setBakedIndirectArgs(m_indirectComputeArgsBuffer.get());
        m_renderParticles->setBakedParticleBuffer(m_backedBuffer.get());

        //m_mengerRenderer->createDeviceDependentResources();
        //m_bakeModelParticles->createDeviceDependentResources();
        m_fullScreenQuad->createDeviceDependentResources();
        m_renderParticles->createDeviceDependentResources();
        m_renderModel->createDeviceDependentResources();
    }

    void SceneMenger::createWindowSizeDependentResources()
    {
        Matrix posScale = Matrix::CreateTranslation(0.0f, 0.0f, 0.0f)
                        * Matrix::CreateScale(0.5f, 0.5f, 1.0f);
        m_fullScreenQuad->setPosScale(posScale);

        //m_mengerRenderer->createWindowSizeDependentResources();
        //m_bakeModelParticles->createWindowSizeDependentResources();
        m_fullScreenQuad->createWindowSizeDependentResources();
        m_renderParticles->createWindowSizeDependentResources();
        m_renderModel->createWindowSizeDependentResources();
    }

    void SceneMenger::releaseDeviceDependentResources()
    {
        //m_mengerRenderer->releaseDeviceDependentResources();
    }

    void SceneMenger::update(DX::StepTimer const& timer, Camera* camera /*= nullptr*/)
    {
        m_sceneConstantBufferData.view       = camera->getView().Transpose();
        m_sceneConstantBufferData.projection = camera->getProjection().Transpose();
        Matrix viewProj = camera->getView() * camera->getProjection();
        m_sceneConstantBufferData.viewProj   = viewProj.Transpose();

        std::vector<Vector3> corners = camera->getFrustrumCorners();
        m_sceneConstantBufferData.frustumCorner[0] = DX::toVector4(corners[4]);
        m_sceneConstantBufferData.frustumCorner[1] = DX::toVector4(corners[5]);
        m_sceneConstantBufferData.frustumCorner[2] = DX::toVector4(corners[6]);
        m_sceneConstantBufferData.frustumCorner[3] = DX::toVector4(corners[7]);

        m_sceneConstantBufferData.camPosition  = DX::toVector4(camera->getPosition());
        m_sceneConstantBufferData.camDirection = DX::toVector4(camera->getForward());

        Vector4 sunDirection = Vector4(0.5f, -0.5f, -0.5f, 1.0f);
        sunDirection.Normalize();
        m_sceneConstantBufferData.sunDirection    = sunDirection;
        m_sceneConstantBufferData.sunColor        = Vector4(1.0f, 0.6f, 0.05f, 3.0f);
        m_sceneConstantBufferData.sunSpecColor    = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
        m_sceneConstantBufferData.sceneAmbientPower = 0.1f;

        m_sceneConstantBufferData.time    = (float)timer.GetTotalSeconds();
        m_sceneConstantBufferData.rngSeed = (float)std::rand();

        static bool started = true;
        if (InputManager::isKeyDown(Keyboard::B)) started = true;
        if (InputManager::isKeyDown(Keyboard::C)) started = false;
        m_sceneConstantBufferData.dt = started ? (float)timer.GetElapsedSeconds() : 0.0f;

        //m_mengerRenderer->update(timer, camera);
        //m_bakeModelParticles->update(timer);
        m_fullScreenQuad->update(timer);
        m_renderParticles->update(timer, camera);
        m_renderModel->update(timer, camera);
    }

    void SceneMenger::render()
    {
        auto* ctx    = m_gfxDevice->GetContext();
        // Escape hatch for baking viewport + RT save/restore (GfxContext has no GetRenderTargets)
        auto* rawCtx = static_cast<DX11Device*>(m_gfxDevice)->GetRawContext();

        ctx->UpdateConstantBuffer(m_sceneConstantBuffer.get(),
                                  &m_sceneConstantBufferData,
                                  sizeof(m_sceneConstantBufferData));
        ctx->BindConstantBuffer(0, m_sceneConstantBuffer.get(), GfxStage_All);

        if (!m_bakingDone)
        {
            // Save currently bound render targets
            const int nbRT = 2;
            ID3D11RenderTargetView* previousRTs[nbRT] = {};
            ID3D11DepthStencilView* previousDS        = nullptr;
            rawCtx->OMGetRenderTargets(nbRT, previousRTs, &previousDS);

            // Bind bake render targets (escape: DX11RenderTarget::m_rtv)
            auto* posRT  = static_cast<DX11RenderTarget*>(m_rtBakePositions.get());
            auto* normRT = static_cast<DX11RenderTarget*>(m_rtBakeNormals.get());
            ID3D11RenderTargetView* bakeRTVs[2] = { posRT->m_rtv.Get(), normRT->m_rtv.Get() };
            rawCtx->OMSetRenderTargets(2, bakeRTVs, nullptr);
            rawCtx->RSSetViewports(1, &m_bakingViewport);

            static const float transparent[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
            rawCtx->ClearRenderTargetView(bakeRTVs[0], transparent);
            rawCtx->ClearRenderTargetView(bakeRTVs[1], transparent);

            //m_bakeModelParticles->render();

            // Restore screen viewport + previous render targets
            D3D11_VIEWPORT screenViewport =
                static_cast<DX11Device*>(m_gfxDevice)->GetDeviceResources()->GetScreenViewport();
            rawCtx->RSSetViewports(1, &screenViewport);
            rawCtx->OMSetRenderTargets(nbRT, previousRTs, previousDS);

            // OMGetRenderTargets AddRefs — release to balance
            for (auto* rtv : previousRTs) if (rtv) rtv->Release();
            if (previousDS) previousDS->Release();

            // Pack baked positions/normals into the structured counter buffer
            ctx->BindComputeSRV(0, m_rtBakePositions.get());
            ctx->BindComputeSRV(1, m_rtBakeNormals.get());
            // appendMode=true selects counterUAV for CounterBuffer; initialCount=0 resets counter
            ctx->BindComputeUAV(0, m_backedBuffer.get(), /*appendMode=*/true, /*initialCount=*/0);
            ctx->BindComputeUAV(1, m_indirectComputeArgsBuffer.get());
            ctx->SetComputeShader(m_computePackParticle.get());
            ctx->Dispatch(32, 22, 1);
            ctx->SetComputeShader(nullptr);
            ctx->UnbindComputeSRV(0);
            ctx->UnbindComputeSRV(1);
            ctx->UnbindComputeUAV(0);
            ctx->UnbindComputeUAV(1);

            // Initialize indirect compute args (thread group count based on packed count)
            InitIndirectComputeArgs1DConstantBuffer initBufferData;
            initBufferData.nbThreadGroupX = 256; // see emit compute shader
            ctx->UpdateConstantBuffer(m_indirectComputeConstantBuffer.get(),
                                      &initBufferData, sizeof(initBufferData));
            ctx->BindConstantBuffer(4, m_indirectComputeConstantBuffer.get(), GfxStage_CS);
            ctx->BindComputeUAV(0, m_indirectComputeArgsBuffer.get());
            ctx->SetComputeShader(m_initIndirectComputeArgsShader.get());
            ctx->Dispatch(1, 1, 1);
            ctx->SetComputeShader(nullptr);
            ctx->UnbindComputeUAV(0);

            m_bakingDone = true;
        }

        //m_mengerRenderer->render();
        m_renderParticles->render();
        //m_renderForceField->render();

        //m_fullScreenQuad->setTexture(m_rtBakePositions.get());
        //m_fullScreenQuad->render();

        //m_renderModel->render();
    }

    void SceneMenger::RenderImGui(Camera* camera)
    {
        m_renderParticles->RenderImGui(camera);
        m_renderModel->RenderImGui(camera);
    }

    void SceneMenger::save(json& file)
    {
        m_renderParticles->save(file);
    }

    void SceneMenger::load(json& file)
    {
        m_renderParticles->load(file);
    }

    int SceneMenger::getCurrentParticlesCount()
    {
        return m_renderParticles->getCurrentParticlesCount();
    }
}
