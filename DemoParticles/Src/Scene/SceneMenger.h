#pragma once
#include "IScene.h"

#include "Content/ShaderStructures.h"
#include "Gfx/GfxShader.h"
#include "Gfx/GfxBuffer.h"
#include "Gfx/GfxTexture.h"

namespace DemoParticles
{
    class MengerRenderer;
    class BakeModelParticles;
    class RenderFullscreenQuad;
    class RenderParticles;
    class RenderModel;

    class SceneMenger : public IScene
    {
    public:
        SceneMenger(GfxDevice* device);
        ~SceneMenger();

        virtual void createDeviceDependentResources() override;
        virtual void createWindowSizeDependentResources() override;
        virtual void releaseDeviceDependentResources() override;

        virtual void update(DX::StepTimer const& timer, Camera* camera = nullptr) override;
        virtual void render() override;
        virtual void RenderImGui(Camera* camera) override;
        virtual void save(json& file) override;
        virtual void load(json& file) override;

        int getCurrentParticlesCount();

    private:

        std::unique_ptr<BakeModelParticles>     m_bakeModelParticles;
        std::unique_ptr<RenderFullscreenQuad>   m_fullScreenQuad;
        std::unique_ptr<RenderParticles>        m_renderParticles;
        std::unique_ptr<RenderModel>            m_renderModel;

        // Bake render targets
        std::unique_ptr<GfxRenderTarget>        m_rtBakePositions;
        std::unique_ptr<GfxRenderTarget>        m_rtBakeNormals;

        std::unique_ptr<GfxComputeShader>       m_computePackParticle;

        bool                                    m_bakingDone = false;

        SceneConstantBuffer                     m_sceneConstantBufferData;
        std::unique_ptr<GfxBuffer>              m_sceneConstantBuffer;

        // Baking
        struct BackedParticle
        {
            DirectX::SimpleMath::Vector4 position;
            DirectX::SimpleMath::Vector4 normal;
        };

        std::unique_ptr<GfxBuffer>              m_backedBuffer;

        std::unique_ptr<GfxBuffer>              m_indirectComputeArgsBuffer;
        std::unique_ptr<GfxBuffer>              m_indirectComputeConstantBuffer;

        std::unique_ptr<GfxComputeShader>       m_initIndirectComputeArgsShader;

        D3D11_VIEWPORT m_bakingViewport;

        int m_maxBakeBufferSize = 0;
    };
}
