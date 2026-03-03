#pragma once

#include "IRenderable.h"
#include "ShaderStructures.h"
#include "Gfx/GfxShader.h"
#include "Gfx/GfxBuffer.h"

namespace DemoParticles
{
    class Model;
    class ModelLoader;
    class Camera;

    class RenderModel : public IRenderable
    {
    public:
        RenderModel(GfxDevice* device);

        void createDeviceDependentResources()       override;
        void createWindowSizeDependentResources()   override {}
        void releaseDeviceDependentResources()      override {}

        void update(DX::StepTimer const& timer, Camera* camera = nullptr) override;
        void render()                               override;
        void RenderImGui(Camera* camera)            override;

    private:
        std::unique_ptr<ModelLoader>     m_modelLoader;
        std::unique_ptr<Model>           m_model;

        std::unique_ptr<GfxVertexShader> m_modelVS;
        std::unique_ptr<GfxPixelShader>  m_modelPS;
        std::unique_ptr<GfxBuffer>       m_worldCB;
        std::unique_ptr<GfxBuffer>       m_skinnedCB;

        WorldConstantBuffer   m_worldData   = {};
        SkinnedConstantBuffer m_skinnedData = {};
        DirectX::SimpleMath::Matrix m_world = DirectX::SimpleMath::Matrix::Identity;

        // ImGui state
        int m_animIndex = 0;
    };
}
