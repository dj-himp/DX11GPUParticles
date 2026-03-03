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
        void createWindowSizeDependentResources() override {}
        void releaseDeviceDependentResources() override {}

        void update(DX::StepTimer const& timer, Camera* camera = nullptr) override;
        void render() override;
        void RenderImGui(Camera* camera) override;

        GfxBuffer* getParticleBuffer()     { return m_particleBuffer.get(); }
        GfxBuffer* getIndirectArgsBuffer() { return m_indirectDispatchArgsBuffer.get(); }

        void setShowModel(bool show) { m_modelToEmitConstantBufferData.showModel = show; }

    private:
        std::unique_ptr<ModelLoader> m_modelLoader;
        std::unique_ptr<Model>       m_model;

        DirectX::SimpleMath::Matrix m_world;

        WorldConstantBuffer                m_constantBufferData;
        std::unique_ptr<GfxVertexShader>   m_modelVS;
        std::unique_ptr<GfxPixelShader>    m_modelPS;
        std::unique_ptr<GfxGeometryShader> m_modelGS;
        std::unique_ptr<GfxComputeShader>  m_modelResetArgsCS;
        std::unique_ptr<GfxComputeShader>  m_modelInitArgsCS;
        std::unique_ptr<GfxComputeShader>  m_modelEmitCS;

        std::unique_ptr<GfxBuffer>                     m_particleBuffer;
        std::unique_ptr<GfxBuffer>                     m_indirectDispatchArgsBuffer;
        InitIndirectComputeArgs1DConstantBuffer         m_indirectDispatchArgsConstantBufferData;
        std::unique_ptr<GfxBuffer>                     m_indirectDispatchArgsConstantBuffer;

        ModelToEmitConstantBuffer                      m_modelToEmitConstantBufferData;
        std::unique_ptr<GfxBuffer>                     m_modelToEmitConstantBuffer;

        SkinnedConstantBuffer                          m_skinnedConstantBufferData;
        std::unique_ptr<GfxBuffer>                     m_skinnedConstantBuffer;

        WorldConstantBuffer                            m_worldConstantBufferData;
        std::unique_ptr<GfxBuffer>                     m_worldConstantBuffer;

        DirectX::SimpleMath::Vector2 m_scaleDensity;
        DirectX::SimpleMath::Vector2 m_offsetDensity;

        std::unique_ptr<GfxTexture2D> m_diffuseTexture;
        std::unique_ptr<GfxTexture2D> m_ilumTexture;
    };
}
