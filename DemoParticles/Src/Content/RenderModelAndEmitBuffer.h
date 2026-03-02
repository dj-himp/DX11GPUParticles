#pragma once

#include "IRenderable.h"

#include "ShaderStructures.h"
#include "Gfx/GfxShader.h"
#include "Gfx/GfxBuffer.h"
#include "Gfx/GfxTexture.h"

namespace DemoParticles
{
    class Model;
    class ModelLoader;
    class Camera;

    class RenderModelAndEmitBuffer : public IRenderable
    {
    public:
        RenderModelAndEmitBuffer(GfxDevice* device);

        void createDeviceDependentResources() override;
        void createWindowSizeDependentResources() override;
        void releaseDeviceDependentResources() override;

        void update(DX::StepTimer const& timer, Camera* camera = nullptr) override;
        void render() override;
        void RenderImGui(Camera* camera);

        GfxBuffer* getParticleBuffer()       { return m_particleBuffer.get(); }
        GfxBuffer* getIndirectArgsBuffer()   { return m_indirectDispatchArgsBuffer.get(); }

        void setShowModel(bool showModel) { m_modelToEmitConstantBufferData.showModel = showModel; }

    private:

        std::unique_ptr<ModelLoader> m_modelLoader;
        std::unique_ptr<Model>       m_model;
        std::unique_ptr<Camera>      m_camera;

        DirectX::SimpleMath::Matrix m_world;

        DirectX::SimpleMath::Vector3 m_position = DirectX::SimpleMath::Vector3(0.0f);

        WorldConstantBuffer             m_constantBufferData;
        std::unique_ptr<GfxVertexShader>   m_modelVS;
        std::unique_ptr<GfxPixelShader>    m_modelPS;
        std::unique_ptr<GfxGeometryShader> m_modelGS;
        std::unique_ptr<GfxComputeShader>  m_modelResetArgsCS;
        std::unique_ptr<GfxComputeShader>  m_modelInitArgsCS;
        std::unique_ptr<GfxComputeShader>  m_modelEmitCS;

        std::unique_ptr<GfxBuffer>                          m_particleBuffer;
        std::unique_ptr<GfxBuffer>                          m_indirectDispatchArgsBuffer;
        InitIndirectComputeArgs1DConstantBuffer              m_indirectDispatchArgsConstantBufferData;
        std::unique_ptr<GfxBuffer>                          m_indirectDispatchArgsConstantBuffer;

        ModelToEmitConstantBuffer                           m_modelToEmitConstantBufferData;
        std::unique_ptr<GfxBuffer>                          m_modelToEmitConstantBuffer;

        SkinnedConstantBuffer                               m_skinnedConstantBufferData;
        std::unique_ptr<GfxBuffer>                          m_skinnedConstantBuffer;

        WorldConstantBuffer                                 m_worldConstantBufferData;
        std::unique_ptr<GfxBuffer>                          m_worldConstantBuffer;

        DirectX::SimpleMath::Vector2 m_scaleDensity;
        DirectX::SimpleMath::Vector2 m_offsetDensity;

        // Textures from model — still ComPtr because ModelMesh is partially migrated
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>    m_diffuseTextureSRV;
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>    m_ilumTextureSRV;

    };
}
