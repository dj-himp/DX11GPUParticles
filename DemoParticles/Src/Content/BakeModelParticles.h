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

    class BakeModelParticles : public IRenderable
    {
    public:
        BakeModelParticles(GfxDevice* device);

        void createDeviceDependentResources() override;
        void createWindowSizeDependentResources() override;
        void releaseDeviceDependentResources() override;

        void update(DX::StepTimer const& timer, Camera* camera = nullptr) override;
        void render() override;

    private:

        void updateConstantBuffer();

        std::unique_ptr<ModelLoader> m_modelLoader;
        std::unique_ptr<Model>       m_model;
        std::unique_ptr<Camera>      m_camera;

        DirectX::SimpleMath::Matrix m_world;

        DirectX::SimpleMath::Vector3 m_position = DirectX::SimpleMath::Vector3(0.0f);

        WorldConstantBuffer             m_constantBufferData;
        std::unique_ptr<GfxBuffer>      m_constantBuffer;

        std::unique_ptr<GfxVertexShader> m_bakeVS;
        std::unique_ptr<GfxPixelShader>  m_bakePS;
    };
}
