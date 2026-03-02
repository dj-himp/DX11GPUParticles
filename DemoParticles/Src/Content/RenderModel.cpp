#include "pch.h"
#include "RenderModel.h"

#include "Model/ModelLoader.h"
#include "Model/Model.h"
#include "Camera/Camera.h"
#include "Common/InputManager.h"
#include "Common/VertexShader.h"
#include "Common/PixelShader.h"
#include "Gfx/DX11/DX11Device.h"   // escape hatch for partially-migrated class

using namespace DirectX;
using namespace DirectX::SimpleMath;

namespace DemoParticles
{
    RenderModel::RenderModel(GfxDevice* device)
        : IRenderable(device)
    {

    }

    void RenderModel::createDeviceDependentResources()
    {
        // Transitoire — sera supprimé quand ModelMesh sera migré
        auto* dr = static_cast<DX11Device*>(m_gfxDevice)->GetDeviceResources();

        m_modelLoader = std::make_unique<ModelLoader>(dr);
        m_model = m_modelLoader->load("cat.dae");

        m_modelVS = std::make_unique<VertexShader>(dr);
        m_modelVS->load(L"RenderModel_VS.cso", m_model->getInputElements());

        m_modelPS = std::make_unique<PixelShader>(dr);
        m_modelPS->load(L"RenderModel_PS.cso");

        CD3D11_BUFFER_DESC constantBufferDesc(sizeof(m_constantBufferData), D3D11_BIND_CONSTANT_BUFFER);
        DX::ThrowIfFailed(
            dr->GetD3DDevice()->CreateBuffer(
                &constantBufferDesc,
                nullptr,
                &m_constantBuffer
            )
        );

        CD3D11_BUFFER_DESC skinnedConstantBufferDesc(sizeof(m_skinnedConstantBufferData), D3D11_BIND_CONSTANT_BUFFER);
        DX::ThrowIfFailed(
            dr->GetD3DDevice()->CreateBuffer(
                &skinnedConstantBufferDesc,
                nullptr,
                &m_skinnedConstantBuffer
            )
        );

        CD3D11_BUFFER_DESC debugConstantBufferDesc(sizeof(m_debugBoneConstantBufferData), D3D11_BIND_CONSTANT_BUFFER);
        DX::ThrowIfFailed(
            dr->GetD3DDevice()->CreateBuffer(
                &debugConstantBufferDesc,
                nullptr,
                &m_debugBoneConstantBuffer
            )
        );

        m_world = DirectX::SimpleMath::Matrix::Identity;
    }

    void RenderModel::createWindowSizeDependentResources()
    {
    }

    void RenderModel::releaseDeviceDependentResources()
    {
    }

    void RenderModel::update(DX::StepTimer const& timer, Camera* /*camera*/)
    {
        m_constantBufferData.world = m_world.Transpose();

        std::vector<Matrix> transforms = m_model->getAnimator()->getTransforms((float)timer.GetTotalSeconds());
        for (int i = 0; i < (int)transforms.size(); ++i)
        {
            m_skinnedConstantBufferData.boneTransforms[i] = transforms[i].Transpose();
        }
    }

    void RenderModel::render()
    {
        auto* dr = static_cast<DX11Device*>(m_gfxDevice)->GetDeviceResources();
        auto context = dr->GetD3DDeviceContext();

        context->UpdateSubresource1(m_constantBuffer.Get(), 0, NULL, &m_constantBufferData, 0, 0, 0);
        context->UpdateSubresource1(m_skinnedConstantBuffer.Get(), 0, NULL, &m_skinnedConstantBufferData, 0, 0, 0);
        context->UpdateSubresource1(m_debugBoneConstantBuffer.Get(), 0, NULL, &m_debugBoneConstantBufferData, 0, 0, 0);

        for (int i = 0; i < m_model->getMeshCount(); ++i)
        {
            UINT stride = (UINT)m_model->getVertexStride();
            UINT offset = 0;
            context->IASetVertexBuffers(0, 1, m_model->getMesh(i)->getVertexBuffer().GetAddressOf(), &stride, &offset);
            context->IASetIndexBuffer(m_model->getMesh(i)->getIndexBuffer().Get(), DXGI_FORMAT_R32_UINT, 0);

            context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            context->IASetInputLayout(m_modelVS->getInputLayout());

            context->VSSetShader(m_modelVS->getVertexShader(), nullptr, 0);
            context->VSSetConstantBuffers(1, 1, m_constantBuffer.GetAddressOf());
            context->VSSetConstantBuffers(2, 1, m_skinnedConstantBuffer.GetAddressOf());

            context->RSSetState(RenderStatesHelper::CullClockwise().Get());
            const float blendFactor[4] = { 0.f, 0.f, 0.f, 0.f };
            context->OMSetBlendState(RenderStatesHelper::Opaque().Get(), blendFactor, 0xffffffff);
            context->OMSetDepthStencilState(RenderStatesHelper::DepthDefault().Get(), 0);

            context->PSSetShader(m_modelPS->getPixelShader(), nullptr, 0);
            context->PSSetConstantBuffers(1, 1, m_debugBoneConstantBuffer.GetAddressOf());

            context->DrawIndexed(m_model->getMesh(i)->getIndexCount(), 0, 0);
        }
    }

    void RenderModel::RenderImGui(Camera* /*camera*/)
    {
        ImGui::DragInt("debug bone ID", &m_debugBoneConstantBufferData.boneID);
        static int i = 0;
        ImGui::DragInt("animation ID", &i);
        m_model->getAnimator()->setAnimationIndex(i);
    }
}
