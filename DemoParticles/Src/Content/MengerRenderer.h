#pragma once

#include "IRenderable.h"

#include "../Model/MeshFactory.h"
#include "ShaderStructures.h"

namespace DemoParticles
{
    class Camera;
    class VertexShader;
    class PixelShader;

    class MengerRenderer : public IRenderable
    {
    public:
        MengerRenderer(GfxDevice* device);

        virtual void createDeviceDependentResources() override;
        virtual void createWindowSizeDependentResources() override;
        virtual void releaseDeviceDependentResources() override;

        virtual void update(DX::StepTimer const& timer, Camera* camera = nullptr) override;
        virtual void render() override;

    private:

        std::unique_ptr<MeshFactory> m_meshFactory;
        std::unique_ptr<Model>       m_quad;

        std::unique_ptr<VertexShader> m_mengerShaderVS;
        std::unique_ptr<PixelShader>  m_mengerShaderPS;

        DirectX::SimpleMath::Matrix m_posScale;
    };
}
