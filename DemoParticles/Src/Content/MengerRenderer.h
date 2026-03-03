#pragma once

#include "IRenderable.h"

#include "ShaderStructures.h"
#include "Gfx/GfxShader.h"
#include "Gfx/GfxBuffer.h"

namespace DemoParticles
{
    class Camera;
    class Model;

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

        std::unique_ptr<Model>           m_quad;

        std::unique_ptr<GfxVertexShader> m_mengerShaderVS;
        std::unique_ptr<GfxPixelShader>  m_mengerShaderPS;

        DirectX::SimpleMath::Matrix m_posScale;
    };
}
