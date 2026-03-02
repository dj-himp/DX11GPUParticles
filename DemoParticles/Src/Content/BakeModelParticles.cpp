#include "pch.h"
#include "BakeModelParticles.h"

#include "Model/ModelLoader.h"
#include "Model/Model.h"
#include "Camera/Camera.h"
#include "Gfx/GfxContext.h"
#include "Gfx/DX11/DX11Device.h"    // escape: vertex/index from ModelMesh
#include "Gfx/DX11/DX11Shader.h"    // loadWithDX11Layout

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
        auto* dr = static_cast<DX11Device*>(m_gfxDevice)->GetDeviceResources();

        m_modelLoader = std::make_unique<ModelLoader>(dr);
        m_model = m_modelLoader->load("TrexByJoel3d.fbx");

        m_bakeVS = m_gfxDevice->CreateVertexShader();
        static_cast<DX11VertexShader*>(m_bakeVS.get())
            ->loadWithDX11Layout(L"BakeObjectParticles_VS.cso", m_model->getInputElements());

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
        auto* ctx    = m_gfxDevice->GetContext();
        auto* rawCtx = static_cast<DX11Device*>(m_gfxDevice)->GetRawContext();

        ctx->UpdateConstantBuffer(m_constantBuffer.get(), &m_constantBufferData, sizeof(m_constantBufferData));

        for (int i = 0; i < m_model->getMeshCount(); ++i)
        {
            UINT stride = (UINT)m_model->getVertexStride();
            UINT offset = 0;
            rawCtx->IASetVertexBuffers(0, 1, m_model->getMesh(i)->getVertexBuffer().GetAddressOf(), &stride, &offset);
            rawCtx->IASetIndexBuffer(m_model->getMesh(i)->getIndexBuffer().Get(), DXGI_FORMAT_R32_UINT, 0);
            rawCtx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            rawCtx->IASetInputLayout(static_cast<DX11VertexShader*>(m_bakeVS.get())->getInputLayout());

            ctx->SetVertexShader(m_bakeVS.get());
            ctx->BindConstantBuffer(1, m_constantBuffer.get(), GfxStage_VS);

            rawCtx->RSSetState(RenderStatesHelper::CullNone().Get());

            ctx->SetPixelShader(m_bakePS.get());

            rawCtx->DrawIndexed(m_model->getMesh(i)->getIndexCount(), 0, 0);
        }
    }
}
