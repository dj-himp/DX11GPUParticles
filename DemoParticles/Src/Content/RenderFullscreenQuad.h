#pragma once

#include "IRenderable.h"

#include "../Model/MeshFactory.h"
#include "ShaderStructures.h"
#include "Gfx/GfxShader.h"
#include "Gfx/GfxBuffer.h"
#include "Gfx/GfxTexture.h"

namespace DemoParticles
{
    class Model;
    class Camera;

    class RenderFullscreenQuad : public IRenderable
    {
    public:
        RenderFullscreenQuad(GfxDevice* device);

        void createDeviceDependentResources() override;
        void createWindowSizeDependentResources() override;
        void releaseDeviceDependentResources() override;

        void update(DX::StepTimer const& timer, Camera* camera = nullptr) override;
        void render() override;

        void setPosScale(const DirectX::SimpleMath::Matrix posScale);
        void setTexture(GfxRenderTarget* rt) { m_textureRT = rt; }

    private:

        std::unique_ptr<Model>           m_quad;
        std::unique_ptr<GfxVertexShader> m_quadVS;
        std::unique_ptr<GfxPixelShader>  m_quadPS;

        QuadConstantBuffer              m_constantBufferData;
        std::unique_ptr<GfxBuffer>      m_constantBuffer;

        DirectX::SimpleMath::Matrix m_posScale;
        GfxRenderTarget*            m_textureRT = nullptr;

        GfxSamplerState*            m_pointSamplerState = nullptr;
    };
}
